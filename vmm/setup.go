// The setup part (-setup): the machine enters the kernel where a PC's loader does, in real mode at the image's own 16-bit code, not behind it. That code asks
// a BIOS what the machine is, writes the zero page itself, goes to protected mode and jumps to the kernel. Without -setup kdvmm does all this in its place.
//
// The BIOS here is of a PC without a display, a keyboard's keys or a BIOS disk: it says what memory there is (int 15h, by the list the zero page has without
// -setup, and by the two older ways), the shift keys (none), the clock's ticks, a text mode's numbers; to the rest it answers "not supported" with the
// carry, as a BIOS does. Each vector's code is two instructions in the BIOS area, `out %al, $0xb1; iret`; the output ends the processor's run and the
// answer is written here. Where a PC has the display's memory (0xa0000 to 0xbffff) this one has nothing: what is read there is ones.
package main

import (
	"encoding/binary"
	"fmt"
	"sort"
	"strings"
	"syscall"
	"unsafe"
)

const (
	setupAddr  = 0x90000 // where the image's setup sectors are, segment 0x9000
	setupStack = 0xe000  // its stack's top there; the heap ends 512 bytes below
	biosPort   = 0xb1
	biosAddr   = 0xfe000 // the vectors' code, 4 bytes each, behind ACPI's tables
	holeAddr   = 0xa0000
	holeEnd    = 0xc0000
)

type e820Entry struct {
	addr, size uint64
	typ        uint32
}

type bios struct {
	mem   []byte
	e820  []e820Entry
	vcpu  uintptr
	run   []byte
	asked map[string]int // each call, by its interrupt and AH (AX, for 15h), how often
}

// newBIOS puts the setup of the image IMG and the vectors into MEM, and the loader's fields into the setup's header: the zero page's, which
// the setup copies from there. LINE and DISK are where the command line and the RAM disk are (at, size).
func newBIOS(mem, img []byte, sects int, e820 []e820Entry, line uint32, disk [2]uint32) (*bios, error) {
	le := binary.LittleEndian
	n := (sects + 1) * 512
	if n > setupStack-0x1000 || n > len(img) {
		return nil, fmt.Errorf("a setup part of %d bytes", n)
	}
	copy(mem[setupAddr:], img[:n])
	h := mem[setupAddr:]
	le.PutUint16(h[0x1fa:], 0xffff) // vid_mode: normal
	h[0x210] = 0xff                 // type_of_loader: undefined
	h[0x211] |= 0x80                // loadflags: CAN_USE_HEAP
	if h[0x211]&1 == 0 {
		return nil, fmt.Errorf("a kernel that is not loaded high")
	}
	le.PutUint16(h[0x224:], setupStack-0x200) // heap_end_ptr
	le.PutUint32(h[0x228:], line)
	le.PutUint32(h[0x218:], disk[0])
	le.PutUint32(h[0x21c:], disk[1])
	for i := range 256 {
		copy(mem[biosAddr+4*i:], []byte{0xe6, biosPort, 0xcf, 0xf4})
		le.PutUint32(mem[4*i:], 0xf000<<16|uint32(biosAddr-0xf0000+4*i))
	}
	return &bios{mem: mem, e820: e820, asked: map[string]int{}}, nil
}

// start sets the processor at the setup's entry, 512 bytes into it.
func (b *bios) start(vcpu uintptr, run []byte) {
	b.vcpu, b.run = vcpu, run
	var s sregs
	must(vcpu, kvmGetSregs, uintptr(unsafe.Pointer(&s)), "KVM_GET_SREGS")
	s.CS.Selector, s.CS.Base = setupAddr>>4+0x20, setupAddr+0x200
	for _, d := range []*segment{&s.DS, &s.ES, &s.FS, &s.GS, &s.SS} {
		d.Selector, d.Base = setupAddr>>4, setupAddr
	}
	must(vcpu, kvmSetSregs, uintptr(unsafe.Pointer(&s)), "KVM_SET_SREGS")
	r := regs{RSP: setupStack, RFLAGS: 2}
	must(vcpu, kvmSetRegs, uintptr(unsafe.Pointer(&r)), "KVM_SET_REGS")
}

// answer is called at an output to biosPort: the call the processor stands in is answered. false: it stands in no vector's code.
func (b *bios) answer() (bool, error) {
	// the output is ended first: until KVM is entered again the registers are those of its middle
	b.run[1] = 1 // immediate_exit
	_, err := ioctl(b.vcpu, kvmRun, 0)
	b.run[1] = 0
	if err != syscall.EINTR {
		return false, fmt.Errorf("the output's end: %v", err)
	}
	var s sregs
	var r regs
	must(b.vcpu, kvmGetSregs, uintptr(unsafe.Pointer(&s)), "KVM_GET_SREGS")
	must(b.vcpu, kvmGetRegs, uintptr(unsafe.Pointer(&r)), "KVM_GET_REGS")
	at := s.CS.Base + r.RIP
	if s.CR0&1 != 0 || at < biosAddr || at >= biosAddr+4*256 || at%4 != 2 {
		return false, nil
	}
	carry := b.call(int(at-biosAddr)/4, &r, s.ES.Base)
	flags := b.mem[s.SS.Base+(r.RSP+4)&0xffff:] // the caller's, on its stack
	flags[0] = flags[0]&^1 | carry
	must(b.vcpu, kvmSetRegs, uintptr(unsafe.Pointer(&r)), "KVM_SET_REGS")
	return true, nil
}

func low(x *uint64, v uint64) { *x = *x&^0xffff | v&0xffff }

// call answers the interrupt N with the registers R, ES the base of that segment; the carry it returns is the caller's.
func (b *bios) call(n int, r *regs, es uint64) byte {
	ax := r.RAX & 0xffff
	ah := ax >> 8
	name := fmt.Sprintf("%02x/%02x", n, ah)
	if n == 0x15 {
		name = fmt.Sprintf("%02x/%04x", n, ax)
	}
	b.asked[name]++
	le := binary.LittleEndian
	above := uint64(0) // KiB from 1 MiB on
	for _, e := range b.e820 {
		if e.addr == 0x100000 && e.typ == 1 {
			above = e.size >> 10
		}
	}
	switch {
	case n == 0x10 && ah == 0x0f: // the mode: text, 80 columns, page 0
		low(&r.RAX, 0x5003)
		low(&r.RBX, r.RBX&0xff)
		return 0
	case n == 0x10 && ah == 0x03: // the cursor
		low(&r.RCX, 0x0607)
		low(&r.RDX, 0)
		return 0
	case n == 0x10: // no display: nothing is done, and what a call would change says that it isn't known
		return 0
	case n == 0x15 && ax == 0xe820 && r.RDX&0xffffffff == 0x534d4150:
		i := int(r.RBX & 0xffffffff)
		if i >= len(b.e820) || r.RCX&0xffffffff < 20 {
			break
		}
		p := b.mem[es+r.RDI&0xffff:]
		le.PutUint64(p, b.e820[i].addr)
		le.PutUint64(p[8:], b.e820[i].size)
		le.PutUint32(p[16:], b.e820[i].typ)
		r.RAX, r.RCX, r.RBX = 0x534d4150, 20, uint64(i+1)
		if i+1 == len(b.e820) {
			r.RBX = 0
		}
		return 0
	case n == 0x15 && ax == 0xe801: // KiB to 16 MiB, then blocks of 64 KiB
		lo, hi := min(above, 15<<10), uint64(0)
		if above > 15<<10 {
			hi = min((above-15<<10)>>6, 0xffff)
		}
		low(&r.RAX, lo)
		low(&r.RCX, lo)
		low(&r.RBX, hi)
		low(&r.RDX, hi)
		return 0
	case n == 0x15 && ah == 0x88:
		low(&r.RAX, min(above, 0xffff))
		return 0
	case n == 0x16 && ah == 0x02: // no shift key is down
		low(&r.RAX, ah<<8)
		return 0
	case n == 0x16 && ah == 0x03:
		return 0
	case n == 0x1a && ah == 0: // the ticks since midnight
		r.RCX, r.RDX = r.RCX&^0xffff, r.RDX&^0xffff
		low(&r.RAX, 0)
		return 0
	}
	low(&r.RAX, 0x8600|ax&0xff)
	return 1
}

// about says what was asked, for the report.
func (b *bios) about() string {
	var ks []string
	for k, n := range b.asked {
		ks = append(ks, fmt.Sprintf("%s:%d", k, n))
	}
	sort.Strings(ks)
	return strings.Join(ks, " ")
}
