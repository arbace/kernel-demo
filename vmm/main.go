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
// With -initrd FILE the machine has an initial RAM disk, as a loader gives it: FILE's bytes page-aligned at the end of memory, named
// by the zero page's ramdisk_image and ramdisk_size. With -irq the 16550A raises its interrupts (below), nothing typed: a kernel
// whose programs write to /dev/console sends their bytes from the transmitter's interrupt, and without it they wait for ever.
//
// With -disk FILE it has a disk, virtio's on its MMIO transport (disk.go), and with -disk2 FILE a second that is only read. With -ps2 FILE it has a keyboard and a mouse at an 8042, moved by FILE's
// script (i8042.go). With -rtc it has a CMOS clock that stands still (rtc.go), with -acpi ACPI's tables and a power switch (acpi.go). With -cpuid FILE its processor
// is what FILE says, as Arbace's x86-64 machine is told it (cpuid.go).
//
// With -setup the kernel is entered at its setup part, in real mode, and a small BIOS answers it (setup.go).
//
// It stops at the panic's end marker ("---[ end Kernel panic", once its line is complete: exit 0, "panic end marker"), at the
// kernel's last word when it halts ("reboot: System halted", or the same after a power-off it has no means for: exit 0, "system
// halted"; the guest then waits in HLT with its interrupts off, inside KVM), at a HLT exit (3), at any other exit (4), or at the
// -timeout (124), the last two with where the guest stands (rip.go). On stderr it reports one line: why it stopped, the nanoseconds from
// KVM_CREATE_VM to the stop ("elapsed_ns N", the judge's bound for the kvm-clock sched offset), and the exits by reason.
//
// With -type TEXT -after LINE the machine has a keyboard: once a line holding LINE has gone out whole, TEXT is received by the
// 16550A, which then (and only with this option or -irq) raises its interrupts, IRQ 4, as the real one does: received data, the transmitter
// empty. The bytes arrive in the exit that ended the line, so at the same place of the guest's run every time. TEXT is a Go string's
// inside (\r, \x03); U+2407 in it is a break.
//
// With -session FILE a session is typed, a line at each prompt; with -tty a person types it (session.go).
//
// With -trace LIST -hits FILE it also reports which listed addresses of the kernel's text the boot runs (trace.go).
//
// Built by TamaGo's go1.27.1 with CGO_ENABLED=0 (bin/kdvmm), never the host's go. Evolved from the survey's 349-line
// prototype (Arbace's doc/KERNEL-DEMO-SURVEY.md §1.4).
package main

import (
	"bytes"
	"encoding/binary"
	"flag"
	"fmt"
	"os"
	"os/signal"
	"strconv"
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
	kvmIRQLine             = 0x4008AE61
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
	for err == syscall.EINTR { // a signal of Go's own runtime came first (seen of KVM_CREATE_VM on a loaded host): nothing was done
		r, err = ioctl(fd, req, arg)
	}
	if err != nil {
		fail("%s: %v", what, err)
	}
	return r
}

// uart is a 16550A, enough for the 8250 driver's autoconfiguration and the polled console.
type uart struct {
	ier, lcr, mcr, scr, fcr, dll, dlm uint8
	out                               bytes.Buffer

	// the keyboard's (-type): the interrupts, and what is received; the zero values are the polled console's
	irqs  bool
	in    []rune // not read yet; brk is a break
	thri  bool   // the transmitter's empty interrupt, pending
	level bool   // the line, as KVM has it
	line  func(level bool)
}

const brk = '\u2407'

// pending is the IIR's identification of the highest interrupt, 1 when there is none.
func (u *uart) pending() uint8 {
	switch {
	case u.ier&4 != 0 && len(u.in) > 0 && u.in[0] == brk:
		return 6
	case u.ier&1 != 0 && len(u.in) > 0:
		return 4
	case u.ier&2 != 0 && u.thri:
		return 2
	}
	return 1
}

// drive sets the interrupt line from the state; MCR's OUT2 gates it, as on a PC.
func (u *uart) drive() {
	if !u.irqs {
		return
	}
	if l := u.pending() != 1 && u.mcr&0x18 == 8; l != u.level {
		u.level = l
		u.line(l)
	}
}

func (u *uart) read(off uint16) uint8 {
	dlab := u.lcr&0x80 != 0
	switch off {
	case 0: // RBR: nothing received
		if dlab {
			return u.dll
		}
		if len(u.in) > 0 {
			c := u.in[0]
			u.in = u.in[1:]
			if c != brk {
				return uint8(c)
			}
		}
		return 0
	case 1:
		if dlab {
			return u.dlm
		}
		return u.ier
	case 2: // IIR: no interrupt pending, the FIFO when enabled
		id := uint8(1)
		if u.irqs {
			if id = u.pending(); id == 2 {
				u.thri = false
			}
		}
		if u.fcr&1 != 0 {
			return 0xc0 | id
		}
		return id
	case 3:
		return u.lcr
	case 4:
		return u.mcr
	case 5: // LSR: THR and transmitter empty; data ready, a break
		if len(u.in) > 0 {
			if u.in[0] == brk {
				return 0x71
			}
			return 0x61
		}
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
		} else {
			u.thri = true        // sent at once: empty again
			if u.mcr&0x10 == 0 { // in loopback the byte goes nowhere
				u.out.WriteByte(v)
			}
		}
	case 1:
		if dlab {
			u.dlm = v
		} else {
			if v&2 != 0 && u.ier&2 == 0 {
				u.thri = true
			}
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
	stopMu   sync.Mutex
	started  time.Time
	drive    *disk    // -disk's, or nil
	drive2   *disk    // -disk2's, or nil
	driveOut string   // -disk-out's file
	hands    *i8042   // -ps2's, or nil
	typing   *session // -session's, or nil
	trace    *tracer  // -trace's, or nil (trace.go)
	firmware *bios    // -setup's, or nil (setup.go)
)

func stop(u *uart, code int, why string, exits map[uint32]int) {
	stopMu.Lock()
	if trace != nil {
		trace.close()
	}
	show(u)
	elapsed, about := time.Since(started).Nanoseconds(), ""
	if drive != nil {
		about = fmt.Sprintf("; disk read %d written %d flushed %d", drive.requests[0], drive.requests[1], drive.requests[2])
		if drive.keep != nil {
			about += fmt.Sprintf(" kept_ms %v", drive.kept)
		}
		if driveOut != "" {
			signal.Ignore(syscall.SIGHUP, syscall.SIGTERM) // the terminal may go now: the disk is written to its end
			if err := os.WriteFile(driveOut, drive.data, 0o644); err != nil {
				fail("%v", err)
			}
		}
	}
	if drive2 != nil {
		about += fmt.Sprintf("; second disk read %d refused %d", drive2.requests[0], drive2.refused)
	}
	if firmware != nil {
		about += "; bios " + firmware.about()
	}
	if typing != nil {
		about += fmt.Sprintf("; typed_ms %v left %d", typing.at, len(typing.lines))
	}
	if hands != nil {
		about += fmt.Sprintf("; ps2 given %d unattended %d left %d lights %d rate %d resolution %d", hands.given, hands.unattended, len(hands.script),
			hands.k.leds, hands.m.rate, hands.m.res)
	}
	fmt.Fprintf(os.Stderr, "kdvmm: %s; elapsed_ns %d%s; exits %v\n", why, elapsed, about, exits)
	os.Exit(code)
}

// irqLine is an interrupt's line into the irqchip.
func irqLine(vm uintptr, n uint32) func(level bool) {
	return func(level bool) { // struct kvm_irq_level: the line, its level
		l := [2]uint32{n, 0}
		if level {
			l[1] = 1
		}
		must(vm, kvmIRQLine, uintptr(unsafe.Pointer(&l)), "KVM_IRQ_LINE")
	}
}

// begins says whether what follows the transcript so far would begin a line of the kernel's: at the line's start, or behind the time
// the kernel puts there, "[    1.555787] ".
func begins(out []byte) bool {
	l := out[bytes.LastIndexByte(out, '\n')+1:]
	return len(l) == 0 || l[0] == '[' && bytes.HasSuffix(l, []byte("] ")) && len(bytes.Trim(l[1:len(l)-2], " .0123456789")) == 0
}

func main() {
	memMiB := flag.Int("mem", 128, "guest memory in MiB")
	cmdline := flag.String("cmdline", "console=ttyS0", "kernel command line")
	timeout := flag.Duration("timeout", 30*time.Second, "wall-clock limit")
	list := flag.String("trace", "", "the executed set: a list of kernel text addresses, each reported when first run (trace.go)")
	hits := flag.String("hits", "", "-trace's report")
	typed := flag.String("type", "", "what is typed on the serial line, and its interrupts with it (a Go string's inside)")
	after := flag.String("after", "", "-type's moment: the end of the first line that holds this")
	initrd := flag.String("initrd", "", "the initial RAM disk's file")
	irq := flag.Bool("irq", false, "the serial line's interrupts, with nothing typed")
	diskFile := flag.String("disk", "", "a disk's file, read and never written (disk.go)")
	diskOut := flag.String("disk-out", "", "where -disk's disk is kept as the guest left it")
	diskKeep := flag.String("disk-keep", "", "a shell's command: at the guest's flush of a clean disk -disk-out's file is written and the command run, before the answer (disk.go)")
	diskDMA := flag.Bool("disk-dma", false, "-disk's disk offers requests of many pieces and addresses made by the DMA layer")
	diskRO := flag.Bool("disk-ro", false, "-disk's disk refuses to be written")
	disk2File := flag.String("disk2", "", "a second disk's file, behind -disk's, that is only read: mapped, never copied or written")
	ps2 := flag.String("ps2", "", "a keyboard and a mouse, and the script of what they do (i8042.go)")
	rows := flag.String("cpuid", "", "the processor's CPUID, a row a line, instead of all that KVM supports (cpuid.go)")
	talk := flag.String("session", "", "what is typed on the serial line, a line at each prompt (session.go)")
	prompt := flag.String("prompt", "=> ", "-session's prompt: the end of what the guest sent when it waits for a line")
	live := flag.Bool("tty", false, "standard input is typed on the serial line, and the transcript written as it comes; Ctrl-] ends")
	cmos := flag.Bool("rtc", false, "a CMOS clock that stands still (rtc.go)")
	setup := flag.Bool("setup", false, "the kernel is entered at its setup part, in real mode, with a small BIOS (setup.go)")
	tables := flag.String("acpi", "", "ACPI's tables and registers: full (a PC's) or reduced (acpi.go)")
	flag.Parse()
	if why := memRefusal(*memMiB, *diskFile != ""); why != "" {
		fail(why)
	}
	if *disk2File != "" { // named behind the first, so the guest finds it second
		if *diskFile == "" {
			fail("-disk2 without -disk")
		}
		*cmdline = fmt.Sprintf("virtio_mmio.device=4K@%#x:%d %s", uint64(disk2Addr), disk2IRQ, *cmdline)
	}
	if *diskFile != "" { // the device's place and interrupt
		*cmdline = fmt.Sprintf("virtio_mmio.device=4K@%#x:%d %s", uint64(diskAddr), diskIRQ, *cmdline)
	}
	if flag.NArg() != 1 {
		fmt.Fprintln(os.Stderr, "usage: kdvmm [-mem MiB] [-cmdline S] [-timeout D] [-initrd FILE] [-disk FILE [-disk-ro] [-disk-dma] [-disk-out FILE [-disk-keep COMMAND]] [-disk2 FILE]] [-irq] [-ps2 SCRIPT] [-rtc] [-acpi full|reduced] [-setup] [-cpuid FILE] [-type TEXT -after LINE] [-session FILE [-prompt TEXT]] [-tty] bzImage")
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
	regions := []memRegion{{Slot: 0, GPA: 0, Size: size}}
	if *setup { // no memory where a display's would be (setup.go)
		regions = []memRegion{{Slot: 0, GPA: 0, Size: holeAddr}, {Slot: 1, GPA: holeEnd, Size: size - holeEnd}}
	}
	for i := range regions {
		regions[i].UserAddr = uint64(uintptr(unsafe.Pointer(&mem[regions[i].GPA])))
		must(vm, kvmSetUserMemoryRegion, uintptr(unsafe.Pointer(&regions[i])), "KVM_SET_USER_MEMORY_REGION")
	}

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

	var ramdisk [2]uint32
	if *initrd != "" {
		disk, err := os.ReadFile(*initrd)
		if err != nil {
			fail("%v", err)
		}
		// at the end of memory, or below the kernel's initrd_addr_max when there is more, and well above where the kernel unpacks itself
		at := (min(size, uint64(le.Uint32(img[0x22c:]))+1) - uint64(len(disk))) &^ 4095
		if len(disk) == 0 || uint64(len(disk)) > size/2 {
			fail("%s: %d bytes do not fit as an initial RAM disk", *initrd, len(disk))
		}
		copy(mem[at:], disk)
		le.PutUint32(mem[zeroPage+0x218:], uint32(at))        // ramdisk_image
		le.PutUint32(mem[zeroPage+0x21c:], uint32(len(disk))) // ramdisk_size
		ramdisk = [2]uint32{uint32(at), uint32(len(disk))}
	}

	// e820: low memory, the EBDA, the BIOS area, the rest above 1 MiB.
	e820 := []e820Entry{{0, 0x9fc00, 1}, {0x9fc00, 0x400, 2}, {0xf0000, 0x10000, 2}, {kernelAddr, size - kernelAddr, 1}}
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
	if *rows != "" {
		cpuid = readCPUID(*rows)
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
	reset := s
	code := segment{Limit: 0xffffffff, Selector: 0x10, Type: 0xb, Present: 1, DB: 1, S: 1, G: 1}
	data := segment{Limit: 0xffffffff, Selector: 0x18, Type: 0x3, Present: 1, DB: 1, S: 1, G: 1}
	s.CS = code
	s.DS, s.ES, s.FS, s.GS, s.SS = data, data, data, data, data
	s.GDT = dtable{Base: gdtAddr, Limit: 0x1f}
	s.CR0 = s.CR0&^0x80000000 | 1 // PE, not PG
	must(vcpu, kvmSetSregs, uintptr(unsafe.Pointer(&s)), "KVM_SET_SREGS")
	r := regs{RIP: kernelAddr, RSI: zeroPage, RFLAGS: 2}
	must(vcpu, kvmSetRegs, uintptr(unsafe.Pointer(&r)), "KVM_SET_REGS")

	if *setup { // the same machine, entered before its setup: what stands above in the zero page is the setup's to say
		clear(mem[zeroPage : zeroPage+4096])
		if firmware, err = newBIOS(mem, img, setupSects, e820, cmdlineAddr, ramdisk); err != nil {
			fail("%v", err)
		}
		must(vcpu, kvmSetSregs, uintptr(unsafe.Pointer(&reset)), "KVM_SET_SREGS")
		firmware.start(vcpu, run)
	}

	if *list != "" {
		trace = newTracer(*list, *hits, vcpu, mem)
	}

	u := &uart{}
	var keys []rune
	if *typed != "" {
		t, err := strconv.Unquote(`"` + *typed + `"`)
		if err != nil || *after == "" {
			fail("-type %s -after %q: %v", *typed, *after, err)
		}
		keys = []rune(t)
	}
	if *talk != "" {
		if typing, err = newSession(*talk, *prompt); err != nil {
			fail("-session: %v", err)
		}
	}
	if *irq || keys != nil || typing != nil || *live {
		u.irqs = true
		u.line = irqLine(vm, 4)
	}
	if *diskFile != "" {
		drive, driveOut = newDisk(*diskFile, *diskRO, *diskDMA, mem, irqLine(vm, diskIRQ)), *diskOut
		if *diskKeep != "" {
			if driveOut == "" {
				fail("-disk-keep without -disk-out: no file to write")
			}
			drive.keep = drive.keeper(driveOut, *diskKeep)
		}
	}
	if *disk2File != "" {
		drive2 = newDisk2(*disk2File, mem, irqLine(vm, disk2IRQ))
	}
	if *ps2 != "" {
		hands = newI8042(*ps2, irqLine(vm, 1), irqLine(vm, 12))
	}
	var clock *rtc
	if *cmos {
		clock = newRTC()
	}
	var firm *acpi
	if *tables != "" {
		if firm, err = newACPI(mem, *tables, *cmos, irqLine(vm, acpiIRQ)); err != nil {
			fail("%v", err)
		}
	}
	if *live {
		go typist(u)
	}
	exits := map[uint32]int{}
	k := newKicker()
	go func() {
		time.Sleep(*timeout)
		k.kick() // the vCPU's thread stops, with where the guest stands (rip.go)
		time.Sleep(time.Second)
		stop(u, 124, "timeout", nil)
	}()
	ends := newEnder()
	for {
		if _, err := ioctl(vcpu, kvmRun, 0); err != nil {
			if err == syscall.EINTR || err == syscall.EAGAIN {
				if k.asked.Load() {
					stop(u, 124, "timeout"+where(vcpu, mem), exits)
				}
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
				case port == biosPort && dir == 1 && firmware != nil:
					if ok, err := firmware.answer(); err != nil || !ok {
						stopMu.Unlock()
						stop(u, 4, fmt.Sprintf("a BIOS's port written from outside it (%v)%s", err, where(vcpu, mem)), exits)
					}
				case port >= uartBase && port < uartBase+8 && dir == 1:
					u.write(port-uartBase, p[0])
				case port >= uartBase && port < uartBase+8:
					p[0] = u.read(port - uartBase)
				case firm != nil && firm.has(port):
					if dir == 0 {
						firm.read(port, p[:sz])
					} else if firm.write(port, p[:sz]) {
						stopMu.Unlock()
						stop(u, 0, "powered off", exits)
					}
				case clock != nil && (port == 0x70 || port == 0x71) && sz == 1:
					if dir == 0 {
						p[0] = clock.read(port)
					} else {
						clock.write(port, p[0])
					}
				case hands != nil && (port == 0x60 || port == 0x64) && sz == 1:
					if dir == 0 {
						p[0] = hands.read(port)
					} else if err := hands.write(port, p[0]); err != nil {
						stopMu.Unlock()
						stop(u, 4, "i8042: "+err.Error(), exits)
					}
				case dir == 0:
					for j := 0; j < int(sz); j++ {
						p[j] = 0xff
					}
				}
			}
			out := u.out.Bytes()
			if keys != nil {
				if i := bytes.Index(out, []byte(*after)); i >= 0 && bytes.IndexByte(out[i:], '\n') >= 0 {
					u.in, keys = append(u.in, keys...), nil
				}
			}
			if typing != nil {
				u.in = append(u.in, typing.next(out)...)
			}
			if *live {
				show(u)
			}
			if hands != nil {
				hands.give(out)
			}
			u.drive()
			if why := ends.next(out); why != "" {
				stopMu.Unlock()
				stop(u, 0, why, exits)
			}
		case exitMMIO: // struct kvm_run's mmio: address, data, length, whether it writes
			if at := le.Uint64(run[32:]); drive != nil && at >= diskAddr && at < diskAddr+0x1000 || drive2 != nil && at >= disk2Addr && at < disk2Addr+0x1000 {
				d := drive
				if at >= disk2Addr {
					d = drive2
				}
				at &= 0xfff
				b, n := run[32+8:32+16], int(le.Uint32(run[32+16:]))
				if run[32+8+8+4] == 0 {
					clear(b)
					le.PutUint32(b, d.read(at, min(n, 4)))
				} else if err := d.write(at, le.Uint32(b)); err != nil {
					stopMu.Unlock()
					stop(u, 4, "disk: "+err.Error(), exits)
				}
				break
			}
			// unbacked: reads all ones, writes ignored
			if run[32+8+8+4] == 0 {
				for j := 0; j < 8; j++ {
					run[32+8+j] = 0xff
				}
			}
		case exitDebug:
			why := "a debug exit with no -trace"
			if trace != nil {
				why = trace.exit(run)
			}
			if why != "" {
				stopMu.Unlock()
				stop(u, 4, why, exits)
			}
		case exitHLT:
			stopMu.Unlock()
			stop(u, 3, "HLT", exits)
		default:
			stopMu.Unlock()
			stop(u, 4, fmt.Sprintf("exit %d%s", reason, where(vcpu, mem)), exits)
		}
		stopMu.Unlock()
	}
}
