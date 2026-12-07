// kdvmm: kernel-demo's reference VMM (KDS4 (c), the user, 2026-12-07).
//
// It boots a bzImage on /dev/kvm by Linux's 32-bit boot protocol (Documentation/arch/x86/boot.rst) and writes the guest's
// serial transcript to stdout, byte for byte as the guest sent it (CR LF line ends included). The machine:
//
//   - one vCPU with KVM's supported CPUID, the host thread's APIC ID zeroed in leaves 1, 0xb, 0x1f and 0x8000001e (else the
//     kernel reports "[Firmware Bug]: CPU 0: APIC ID mismatch" with the host CPU's number, which varies from run to run);
//   - KVM's in-kernel irqchip and PIT;
//   - -mem MiB of memory (128 by default) with a four-entry e820 map;
//   - a 16550A at 0x3f8, emulated in the exit loop: polled, no interrupts, LSR always ready, the FIFO reported, loopback
//     honoured; the other I/O ports read as 0xff, unbacked MMIO reads as all ones;
//   - the bzImage's protected-mode part at 1 MiB, the zero page at 0x7000 with the setup header copied, type_of_loader 0xff,
//     the command line at 0x20000, flat __BOOT_CS/__BOOT_DS segments in a GDT at 0x500, %esi the zero page.
//
// It stops at the panic's end marker ("---[ end Kernel panic", once its line is complete: exit 0), at a HLT exit (3), at any
// other exit (4), or at the -timeout (124). On stderr it reports one line: why it stopped, the nanoseconds from
// KVM_CREATE_VM to the stop ("elapsed_ns N", the judge's bound for the kvm-clock sched offset), and the exits by reason.
//
// Built by TamaGo's go1.27.1 with CGO_ENABLED=0 (bin/kdvmm), never the host's go. Evolved from the survey's 349-line
// prototype (Arbace's doc/KERNEL-DEMO-SURVEY.md §1.4); at K7 its parts move into Arbace's box as general machinery.
package main

import (
	"bytes"
	"encoding/binary"
	"flag"
	"fmt"
	"os"
	"sync"
	"syscall"
	"time"
	"unsafe"
)

// KVM's ioctls (linux/kvm.h) and exit reasons.
const (
	kvmCreateVM            = 0xAE01
	kvmGetVcpuMmapSize     = 0xAE04
	kvmGetSupportedCPUID   = 0xC008AE05
	kvmCreateVCPU          = 0xAE41
	kvmSetUserMemoryRegion = 0x4020AE46
	kvmSetTSSAddr          = 0xAE47
	kvmSetIdentityMapAddr  = 0x4008AE48
	kvmCreateIRQChip       = 0xAE60
	kvmCreatePIT2          = 0x4040AE77
	kvmRun                 = 0xAE80
	kvmGetRegs             = 0x8090AE81
	kvmSetRegs             = 0x4090AE82
	kvmGetSregs            = 0x8138AE83
	kvmSetSregs            = 0x4138AE84
	kvmSetCPUID2           = 0x4008AE90

	exitIO   = 2
	exitHLT  = 5
	exitMMIO = 6
)

// The guest's physical layout.
const (
	kernelAddr  = 0x100000 // the protected-mode kernel
	zeroPage    = 0x7000   // struct boot_params
	cmdlineAddr = 0x20000
	gdtAddr     = 0x500
	tssAddr     = 0xfffbd000
	idmapAddr   = 0xfffbc000
	uartBase    = 0x3f8
)

type segment struct {
	Base                                                uint64
	Limit                                               uint32
	Selector                                            uint16
	Type, Present, DPL, DB, S, L, G, AVL, Unusable, Pad uint8
}

type dtable struct {
	Base  uint64
	Limit uint16
	Pad   [3]uint16
}

type sregs struct {
	CS, DS, ES, FS, GS, SS, TR, LDT         segment
	GDT, IDT                                dtable
	CR0, CR2, CR3, CR4, CR8, EFER, APICBase uint64
	IntBitmap                               [4]uint64
}

type regs struct {
	RAX, RBX, RCX, RDX, RSI, RDI, RSP, RBP, R8, R9, R10, R11, R12, R13, R14, R15, RIP, RFLAGS uint64
}

type memRegion struct {
	Slot, Flags         uint32
	GPA, Size, UserAddr uint64
}

func ioctl(fd, req, arg uintptr) (uintptr, error) {
	r, _, e := syscall.Syscall(syscall.SYS_IOCTL, fd, req, arg)
	if e != 0 {
		return r, e
	}
	return r, nil
}

func fail(format string, a ...any) {
	fmt.Fprintf(os.Stderr, "kdvmm: "+format+"\n", a...)
	os.Exit(1)
}

func must(fd, req, arg uintptr, what string) uintptr {
	r, err := ioctl(fd, req, arg)
	if err != nil {
		fail("%s: %v", what, err)
	}
	return r
}

// uart is a 16550A, enough for the 8250 driver's autoconfiguration and the polled console.
type uart struct {
	ier, lcr, mcr, scr, fcr, dll, dlm uint8
	out                               bytes.Buffer
}

func (u *uart) read(off uint16) uint8 {
	dlab := u.lcr&0x80 != 0
	switch off {
	case 0: // RBR: nothing received
		if dlab {
			return u.dll
		}
		return 0
	case 1:
		if dlab {
			return u.dlm
		}
		return u.ier
	case 2: // IIR: no interrupt pending, the FIFO when enabled
		if u.fcr&1 != 0 {
			return 0xc1
		}
		return 0x01
	case 3:
		return u.lcr
	case 4:
		return u.mcr
	case 5: // LSR: THR and transmitter empty
		return 0x60
	case 6: // MSR: loopback maps MCR's outputs, else CTS, DSR and DCD
		if u.mcr&0x10 != 0 {
			var s uint8
			if u.mcr&1 != 0 {
				s |= 0x20
			}
			if u.mcr&2 != 0 {
				s |= 0x10
			}
			if u.mcr&4 != 0 {
				s |= 0x40
			}
			if u.mcr&8 != 0 {
				s |= 0x80
			}
			return s
		}
		return 0xb0
	case 7:
		return u.scr
	}
	return 0xff
}

func (u *uart) write(off uint16, v uint8) {
	dlab := u.lcr&0x80 != 0
	switch off {
	case 0:
		if dlab {
			u.dll = v
		} else if u.mcr&0x10 == 0 { // in loopback the byte goes nowhere
			u.out.WriteByte(v)
		}
	case 1:
		if dlab {
			u.dlm = v
		} else {
			u.ier = v & 0x0f
		}
	case 2:
		u.fcr = v
	case 3:
		u.lcr = v
	case 4:
		u.mcr = v
	case 7:
		u.scr = v
	}
}

// The transcript is written once, by whichever of the exit loop and the timeout stops first.
var (
	stopMu  sync.Mutex
	started time.Time
)

func stop(u *uart, code int, why string, exits map[uint32]int) {
	stopMu.Lock()
	os.Stdout.Write(u.out.Bytes())
	fmt.Fprintf(os.Stderr, "kdvmm: %s; elapsed_ns %d; exits %v\n", why, time.Since(started).Nanoseconds(), exits)
	os.Exit(code)
}

func main() {
	memMiB := flag.Int("mem", 128, "guest memory in MiB")
	cmdline := flag.String("cmdline", "console=ttyS0", "kernel command line")
	timeout := flag.Duration("timeout", 30*time.Second, "wall-clock limit")
	flag.Parse()
	if flag.NArg() != 1 {
		fmt.Fprintln(os.Stderr, "usage: kdvmm [-mem MiB] [-cmdline S] [-timeout D] bzImage")
		os.Exit(2)
	}
	img, err := os.ReadFile(flag.Arg(0))
	if err != nil {
		fail("%v", err)
	}
	if len(img) < 0x264 || string(img[0x202:0x206]) != "HdrS" {
		fail("%s: not a bzImage", flag.Arg(0))
	}

	kvm, err := syscall.Open("/dev/kvm", syscall.O_RDWR|syscall.O_CLOEXEC, 0)
	if err != nil {
		fail("/dev/kvm: %v", err)
	}
	vm := must(uintptr(kvm), kvmCreateVM, 0, "KVM_CREATE_VM")
	started = time.Now()
	must(vm, kvmSetTSSAddr, tssAddr, "KVM_SET_TSS_ADDR")
	idmap := uint64(idmapAddr)
	must(vm, kvmSetIdentityMapAddr, uintptr(unsafe.Pointer(&idmap)), "KVM_SET_IDENTITY_MAP_ADDR")
	must(vm, kvmCreateIRQChip, 0, "KVM_CREATE_IRQCHIP")
	var pit [64]byte // struct kvm_pit_config, flags 0
	must(vm, kvmCreatePIT2, uintptr(unsafe.Pointer(&pit[0])), "KVM_CREATE_PIT2")

	size := uint64(*memMiB) << 20
	mem, err := syscall.Mmap(-1, 0, int(size), syscall.PROT_READ|syscall.PROT_WRITE,
		syscall.MAP_PRIVATE|syscall.MAP_ANONYMOUS|syscall.MAP_NORESERVE)
	if err != nil {
		fail("mmap: %v", err)
	}
	region := memRegion{Slot: 0, GPA: 0, Size: size, UserAddr: uint64(uintptr(unsafe.Pointer(&mem[0])))}
	must(vm, kvmSetUserMemoryRegion, uintptr(unsafe.Pointer(&region)), "KVM_SET_USER_MEMORY_REGION")

	// The kernel: the protected-mode part after the setup sectors, at 1 MiB.
	setupSects := int(img[0x1f1])
	if setupSects == 0 {
		setupSects = 4
	}
	copy(mem[kernelAddr:], img[(setupSects+1)*512:])

	// The zero page: the setup header copied, then the loader's fields.
	le := binary.LittleEndian
	hdrEnd := 0x202 + int(img[0x201])
	copy(mem[zeroPage+0x1f1:], img[0x1f1:hdrEnd])
	le.PutUint16(mem[zeroPage+0x1fa:], 0xffff) // vid_mode: normal
	mem[zeroPage+0x210] = 0xff                 // type_of_loader: undefined
	mem[zeroPage+0x211] |= 0x01 | 0x80         // loadflags: LOADED_HIGH, CAN_USE_HEAP
	le.PutUint16(mem[zeroPage+0x224:], 0xfe00) // heap_end_ptr
	copy(mem[cmdlineAddr:], *cmdline+"\x00")
	le.PutUint32(mem[zeroPage+0x228:], cmdlineAddr) // cmd_line_ptr

	// e820: low memory, the EBDA, the BIOS area, the rest above 1 MiB.
	e820 := []struct {
		addr, size uint64
		typ        uint32
	}{{0, 0x9fc00, 1}, {0x9fc00, 0x400, 2}, {0xf0000, 0x10000, 2}, {kernelAddr, size - kernelAddr, 1}}
	for i, e := range e820 {
		o := zeroPage + 0x2d0 + 20*i
		le.PutUint64(mem[o:], e.addr)
		le.PutUint64(mem[o+8:], e.size)
		le.PutUint32(mem[o+16:], e.typ)
	}
	mem[zeroPage+0x1e8] = byte(len(e820))

	// The GDT: null, null, __BOOT_CS (0x10), __BOOT_DS (0x18), flat 4 GiB.
	le.PutUint64(mem[gdtAddr+0x10:], 0x00cf9b000000ffff)
	le.PutUint64(mem[gdtAddr+0x18:], 0x00cf93000000ffff)

	vcpu := must(vm, kvmCreateVCPU, 0, "KVM_CREATE_VCPU")

	// CPUID: what KVM supports, the APIC ID zeroed.
	const nent = 256
	cpuid := make([]byte, 8+nent*40)
	le.PutUint32(cpuid, nent)
	must(uintptr(kvm), kvmGetSupportedCPUID, uintptr(unsafe.Pointer(&cpuid[0])), "KVM_GET_SUPPORTED_CPUID")
	for i := 0; i < int(le.Uint32(cpuid)); i++ {
		e := cpuid[8+40*i:] // struct kvm_cpuid_entry2: function, index, flags, eax, ebx, ecx, edx
		switch le.Uint32(e) {
		case 1: // EBX[31:24], the initial APIC ID
			le.PutUint32(e[16:], le.Uint32(e[16:])&0x00ffffff)
		case 0xb, 0x1f: // EDX, the x2APIC ID
			le.PutUint32(e[28:], 0)
		case 0x8000001e: // EAX, the extended APIC ID
			le.PutUint32(e[12:], 0)
		}
	}
	must(vcpu, kvmSetCPUID2, uintptr(unsafe.Pointer(&cpuid[0])), "KVM_SET_CPUID2")

	runSize := must(uintptr(kvm), kvmGetVcpuMmapSize, 0, "KVM_GET_VCPU_MMAP_SIZE")
	run, err := syscall.Mmap(int(vcpu), 0, int(runSize), syscall.PROT_READ|syscall.PROT_WRITE, syscall.MAP_SHARED)
	if err != nil {
		fail("mmap kvm_run: %v", err)
	}

	// 32-bit protected mode, paging off, at the kernel's 32-bit entry.
	var s sregs
	must(vcpu, kvmGetSregs, uintptr(unsafe.Pointer(&s)), "KVM_GET_SREGS")
	code := segment{Limit: 0xffffffff, Selector: 0x10, Type: 0xb, Present: 1, DB: 1, S: 1, G: 1}
	data := segment{Limit: 0xffffffff, Selector: 0x18, Type: 0x3, Present: 1, DB: 1, S: 1, G: 1}
	s.CS = code
	s.DS, s.ES, s.FS, s.GS, s.SS = data, data, data, data, data
	s.GDT = dtable{Base: gdtAddr, Limit: 0x1f}
	s.CR0 = s.CR0&^0x80000000 | 1 // PE, not PG
	must(vcpu, kvmSetSregs, uintptr(unsafe.Pointer(&s)), "KVM_SET_SREGS")
	r := regs{RIP: kernelAddr, RSI: zeroPage, RFLAGS: 2}
	must(vcpu, kvmSetRegs, uintptr(unsafe.Pointer(&r)), "KVM_SET_REGS")

	u := &uart{}
	exits := map[uint32]int{}
	go func() {
		time.Sleep(*timeout)
		stop(u, 124, "timeout", nil)
	}()
	end := []byte("---[ end Kernel panic")
	for {
		if _, err := ioctl(vcpu, kvmRun, 0); err != nil {
			if err == syscall.EINTR || err == syscall.EAGAIN {
				continue
			}
			stop(u, 4, fmt.Sprintf("KVM_RUN: %v", err), exits)
		}
		reason := le.Uint32(run[8:])
		stopMu.Lock()
		exits[reason]++
		switch reason {
		case exitIO: // struct kvm_run's io: direction, size, port, count, data_offset
			dir, sz, port := run[32], run[33], le.Uint16(run[34:])
			count, off := le.Uint32(run[36:]), le.Uint64(run[40:])
			for i := uint32(0); i < count; i++ {
				p := run[off+uint64(i)*uint64(sz):]
				switch {
				case port >= uartBase && port < uartBase+8 && dir == 1:
					u.write(port-uartBase, p[0])
				case port >= uartBase && port < uartBase+8:
					p[0] = u.read(port - uartBase)
				case dir == 0:
					for j := 0; j < int(sz); j++ {
						p[j] = 0xff
					}
				}
			}
			out := u.out.Bytes()
			if i := bytes.LastIndex(out, end); i >= 0 && bytes.IndexByte(out[i:], '\n') >= 0 {
				stopMu.Unlock()
				stop(u, 0, "panic end marker", exits)
			}
		case exitMMIO: // unbacked: reads all ones, writes ignored
			if run[32+8+8+4] == 0 {
				for j := 0; j < 8; j++ {
					run[32+8+j] = 0xff
				}
			}
		case exitHLT:
			stopMu.Unlock()
			stop(u, 3, "HLT", exits)
		default:
			var rr regs
			ioctl(vcpu, kvmGetRegs, uintptr(unsafe.Pointer(&rr)))
			stopMu.Unlock()
			stop(u, 4, fmt.Sprintf("exit %d at rip %#x", reason, rr.RIP), exits)
		}
		stopMu.Unlock()
	}
}
