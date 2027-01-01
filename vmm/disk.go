// The disk (-disk FILE): a virtio block device on virtio's MMIO transport (Virtual I/O Device 1.2, 4.2 and 5.2), version 2 of its registers,
// one queue, split rings. The guest learns of it from its command line ("virtio_mmio.device=4K@0xd0000000:5"), which main adds: there is no
// ACPI and no device tree here. The file is read whole and never written: what the guest writes stays in memory, so that each boot
// starts from the same bytes; -disk-out FILE keeps the disk as the guest left it. With -disk-dma it offers two features more, which change what the
// guest's driver does and not what it gets: requests of many pieces, and addresses that the guest makes through its DMA layer (here the same ones).
//
// With -disk2 FILE there is a second one behind it, at the next page and the interrupt 6, that is only read: it says so (VIRTIO_BLK_F_RO), a request to
// write gets an I/O error, and the file is mapped, opened for reading, so several machines share its pages and none holds a copy. Nobody may
// shorten the file while a machine runs.
//
// With -disk-keep COMMAND a request to flush, which says that all written before must last, keeps the disk outside before it is answered: FILE of -disk-out
// is written, then COMMAND, a shell's, must do its part (check it, give it its name) and end with 0; otherwise the request fails, and so does the guest's fsync. Only a
// file system that is whole on the disk is kept so, one that ext2 has marked clean: a guest that freezes it asks for that. Any other flush is answered as without.
//
// A request is served in the exit that notifies the queue, on the vCPU's thread: complete before the guest's next instruction, so
// at the same place of its run each time. Nothing of the guest's is believed: a descriptor outside memory, a chain with a loop or a request of
// another shape ends the run by name (exit 4).
package main

import (
	"encoding/binary"
	"fmt"
	"os"
	"os/exec"
	"syscall"
	"time"
)

const (
	diskAddr  = 0xd0000000
	diskIRQ   = 5
	disk2Addr = diskAddr + 0x1000
	disk2IRQ  = 6
	diskQueue = 128 // the most descriptors the queue may have

	featRO    = 1 << 5 // VIRTIO_BLK_F_RO
	featFlush = 1 << 9 // VIRTIO_BLK_F_FLUSH
	featV1    = 1 << 32

	featSegMax = 1 << 2  // VIRTIO_BLK_F_SEG_MAX: -disk-dma's
	featAccess = 1 << 33 // VIRTIO_F_ACCESS_PLATFORM: -disk-dma's
	diskPieces = diskQueue - 2
)

// memRefusal says why a guest with a disk can't have so much memory: over its devices' addresses the kernel finds memory and no disk. "" when it can.
func memRefusal(mib int, disk bool) string {
	if most := diskAddr >> 20; disk && mib > most {
		return fmt.Sprintf("-mem %d with -disk: at most %d MiB, for the disk's registers stand at %#x", mib, most, uint64(diskAddr))
	}
	return ""
}

type disk struct {
	mem, data []byte
	ro, dma   bool
	line      func(level bool)

	devSel, drvSel    uint32
	status, isr       uint32
	num, ready        uint32
	desc, avail, used uint64
	seen              uint16
	requests          [3]int       // reads, writes, flushes
	refused           int          // of the writes
	keep              func() error // -disk-keep's, or nil
	kept              []int64      // how long each keeping took, in ms
}

func (d *disk) features() uint64 {
	f := uint64(featV1 | featFlush)
	if d.ro {
		f |= featRO
	}
	if d.dma {
		f |= featSegMax | featAccess
	}
	return f
}

func (d *disk) read(off uint64, size int) uint32 {
	switch off {
	case 0x000:
		return 0x74726976 // "virt"
	case 0x004:
		return 2
	case 0x008:
		return 2 // a block device
	case 0x00c:
		return 0x4d56444b // "KDVM"
	case 0x010:
		if d.devSel > 1 {
			return 0
		}
		return uint32(d.features() >> (32 * d.devSel))
	case 0x034:
		return diskQueue
	case 0x044:
		return d.ready
	case 0x060:
		return d.isr
	case 0x070:
		return d.status
	case 0x0fc:
		return 0
	}
	if off >= 0x100 && off <= 0x10c { // the capacity, in sectors of 512; the most pieces of a request's data; the rest of the configuration reads as zeros
		var c [16]byte
		binary.LittleEndian.PutUint64(c[:], uint64(len(d.data)/512))
		if d.dma {
			binary.LittleEndian.PutUint32(c[12:], diskPieces)
		}
		return binary.LittleEndian.Uint32(c[off-0x100:]) & uint32(1<<(8*size)-1)
	}
	return 0
}

func (d *disk) write(off uint64, v uint32) (err error) {
	part := func(p *uint64, high bool) {
		if high {
			*p = *p&0xffffffff | uint64(v)<<32
		} else {
			*p = *p&^0xffffffff | uint64(v)
		}
	}
	switch off {
	case 0x014:
		d.devSel = v
	case 0x020:
		if d.drvSel > 1 && v != 0 || d.drvSel <= 1 && uint64(v)<<(32*d.drvSel)&^d.features() != 0 {
			return fmt.Errorf("the driver takes features %#x (word %d) that were not offered", v, d.drvSel)
		}
	case 0x024:
		d.drvSel = v
	case 0x030:
		if v != 0 {
			return fmt.Errorf("queue %d of one", v)
		}
	case 0x038:
		d.num = v
	case 0x044:
		if v == 1 && (d.num == 0 || d.num > diskQueue || d.num&(d.num-1) != 0) {
			return fmt.Errorf("a queue of %d", d.num)
		}
		d.ready = v
	case 0x050:
		return d.serve()
	case 0x064:
		d.isr &^= v
		if d.isr == 0 {
			d.line(false)
		}
	case 0x070:
		if d.status = v; v == 0 { // reset
			d.num, d.ready, d.desc, d.avail, d.used, d.seen, d.isr = 0, 0, 0, 0, 0, 0, 0
			d.line(false)
		}
	case 0x080, 0x084:
		part(&d.desc, off&4 != 0)
	case 0x090, 0x094:
		part(&d.avail, off&4 != 0)
	case 0x0a0, 0x0a4:
		part(&d.used, off&4 != 0)
	}
	return nil
}

func (d *disk) at(addr, n uint64) ([]byte, error) {
	if size := uint64(len(d.mem)); addr > size || n > size-addr {
		return nil, fmt.Errorf("%d bytes at %#x are no memory", n, addr)
	}
	return d.mem[addr : addr+n], nil
}

type piece struct {
	b      []byte
	device bool // the device writes it
}

// serve answers every request in the available ring.
func (d *disk) serve() error {
	if d.ready == 0 {
		return fmt.Errorf("a notification of a queue that is not ready")
	}
	le, n := binary.LittleEndian, uint64(d.num)
	desc, err := d.at(d.desc, 16*n)
	if err != nil {
		return err
	}
	avail, err := d.at(d.avail, 6+2*n)
	if err != nil {
		return err
	}
	used, err := d.at(d.used, 6+8*n)
	if err != nil {
		return err
	}
	done := false
	for ; d.seen != le.Uint16(avail[2:]); d.seen++ {
		head := le.Uint16(avail[4+2*(uint64(d.seen)%n):])
		var chain []piece
		for i, left := head, n; ; left-- {
			if uint64(i) >= n || left == 0 {
				return fmt.Errorf("a chain that leaves the table or does not end")
			}
			e := desc[16*uint64(i):]
			b, err := d.at(le.Uint64(e), uint64(le.Uint32(e[8:])))
			if err != nil {
				return err
			}
			flags := le.Uint16(e[12:])
			if flags&4 != 0 {
				return fmt.Errorf("an indirect table, which was not offered")
			}
			chain = append(chain, piece{b, flags&2 != 0})
			if flags&1 == 0 {
				break
			}
			i = le.Uint16(e[14:])
		}
		wrote, err := d.request(chain)
		if err != nil {
			return err
		}
		at := le.Uint16(used[2:])
		u := used[4+8*(uint64(at)%n):]
		le.PutUint32(u, uint32(head))
		le.PutUint32(u[4:], uint32(wrote))
		le.PutUint16(used[2:], at+1) // the guest does not run meanwhile: no barrier is needed
		done = true
	}
	if done && le.Uint16(avail)&1 == 0 {
		d.isr |= 1
		d.line(true)
	}
	return nil
}

// request serves one chain: a header of 16 bytes, the data, a status byte. It returns how many bytes it wrote into the guest's memory.
func (d *disk) request(chain []piece) (int, error) {
	last := len(chain) - 1
	if last < 1 || len(chain[0].b) != 16 || chain[0].device || len(chain[last].b) != 1 || !chain[last].device {
		return 0, fmt.Errorf("a request of another shape (%d pieces)", len(chain))
	}
	kind := binary.LittleEndian.Uint32(chain[0].b)
	sector := binary.LittleEndian.Uint64(chain[0].b[8:])
	status, wrote := byte(0), 1
	const ioerr, unsupported = 1, 2
	switch kind {
	case 0, 1: // to read, to write
		d.requests[kind]++
		if kind == 1 && d.ro {
			d.refused++
			status = ioerr
			break
		}
		if sector > uint64(len(d.data)/512) {
			status = ioerr
			break
		}
		at := sector * 512
		for _, p := range chain[1:last] {
			if p.device != (kind == 0) {
				return 0, fmt.Errorf("data of request %d in the other direction", kind)
			}
			if uint64(len(p.b)) > uint64(len(d.data))-at {
				status = ioerr
				break
			}
			if kind == 0 {
				wrote += copy(p.b, d.data[at:])
			} else {
				copy(d.data[at:], p.b)
			}
			at += uint64(len(p.b))
		}
	case 4: // flush
		d.requests[2]++
		if d.keep != nil && d.whole() {
			t := time.Now()
			if err := d.keep(); err != nil {
				fmt.Fprintf(os.Stderr, "kdvmm: the disk is not kept: %v\n", err)
				status = ioerr
			} else {
				d.kept = append(d.kept, time.Since(t).Milliseconds())
			}
		}
	case 8: // its name, 20 bytes
		if last != 2 || !chain[1].device {
			return 0, fmt.Errorf("a request for the name of another shape")
		}
		clear(chain[1].b)
		copy(chain[1].b, "kdvmm")
		wrote += len(chain[1].b)
	default:
		status = unsupported
	}
	chain[last].b[0] = status
	return wrote, nil
}

// whole says whether the disk is an ext2 (its magic at 56 of the superblock) that is marked clean (bit 0 at 58): unmounted, read-only or frozen.
func (d *disk) whole() bool {
	const at = 1024
	return len(d.data) >= at+1024 && binary.LittleEndian.Uint16(d.data[at+56:]) == 0xef53 && d.data[at+58]&1 == 1
}

// keeper writes the disk to file and has the command finish.
func (d *disk) keeper(file, command string) func() error {
	return func() error {
		if err := os.WriteFile(file, d.data, 0o644); err != nil {
			return err
		}
		c := exec.Command("bash", "-c", command)
		c.Stdout, c.Stderr = os.Stderr, os.Stderr
		return c.Run()
	}
}

func newDisk(file string, ro, dma bool, mem []byte, line func(bool)) *disk {
	b, err := os.ReadFile(file)
	if err != nil {
		fail("%v", err)
	}
	if len(b) == 0 || len(b)%512 != 0 {
		fail("%s: %d bytes are no disk of whole sectors", file, len(b))
	}
	return &disk{mem: mem, data: b, ro: ro, dma: dma, line: line}
}

// newDisk2 is -disk2's: the file mapped, not read.
func newDisk2(file string, mem []byte, line func(bool)) *disk {
	f, err := os.Open(file)
	if err != nil {
		fail("%v", err)
	}
	defer f.Close()
	st, err := f.Stat()
	if err != nil {
		fail("%v", err)
	}
	if n := st.Size(); !st.Mode().IsRegular() || n == 0 || n%512 != 0 {
		fail("%s: %d bytes are no disk of whole sectors", file, n)
	}
	b, err := syscall.Mmap(int(f.Fd()), 0, int(st.Size()), syscall.PROT_READ, syscall.MAP_SHARED)
	if err != nil {
		fail("%s: %v", file, err)
	}
	return &disk{mem: mem, data: b, ro: true, line: line}
}
