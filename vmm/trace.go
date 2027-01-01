package main

import (
	"bufio"
	"encoding/binary"
	"fmt"
	"os"
	"strconv"
	"strings"
	"time"
	"unsafe"
)

// The executed set (K3-Q5, plan/K3.md): one-shot software breakpoints. A hardware breakpoint at the kernel's entry (startup_64,
// physical) stops the guest once the compressed image is unpacked; there int3 is written over the first byte of each listed
// instruction, each byte first compared with the image's. A listed address run stops the guest (KVM_EXIT_DEBUG), is reported in the
// order of the first hits, and gets its byte back, so an address costs one exit however often it runs. A #BP of the guest's own (the
// kernel's int3 self-test) goes back to it.
const (
	kvmSetGuestDebug = 0x4048AE9B
	exitDebug        = 4

	dbgEnable   = 0x00001
	dbgSW       = 0x10000
	dbgHW       = 0x20000
	dbgInjectBP = 0x80000

	kernelMap = 0xffffffff80000000 // __START_KERNEL_map: a kernel text address less this is its physical one
)

type guestDebug struct {
	Control, Pad uint32
	Reg          [8]uint64
}

type tracer struct {
	vcpu  uintptr
	mem   []byte
	entry uint64                   // startup_64, virtual
	want  map[uint64]uint8         // the listed addresses not yet hit, each with its byte
	hold  map[uint64]time.Duration // the pause at an address's hit
	hits  *bufio.Writer
	set   bool
	own   int // the guest's own #BPs, sent back
}

func (t *tracer) debug(control uint32, regs ...uint64) {
	d := guestDebug{Control: control}
	copy(d.Reg[:], regs)
	must(t.vcpu, kvmSetGuestDebug, uintptr(unsafe.Pointer(&d)), "KVM_SET_GUEST_DEBUG")
}

// newTracer reads LIST: its first line the entry's address, then one line an address, "HEXADDR HEXBYTE" or "HEXADDR HEXBYTE MS": the
// guest held for MS milliseconds at that address's first run, its clock and timers going on (a host that takes the CPU away, at a
// chosen place).
func newTracer(list, hits string, vcpu uintptr, mem []byte) *tracer {
	b, err := os.ReadFile(list)
	if err != nil {
		fail("%v", err)
	}
	f, err := os.Create(hits)
	if err != nil {
		fail("%v", err)
	}
	t := &tracer{vcpu: vcpu, mem: mem, want: map[uint64]uint8{}, hold: map[uint64]time.Duration{}, hits: bufio.NewWriter(f)}
	for i, l := range strings.Split(strings.TrimSpace(string(b)), "\n") {
		w := strings.Fields(l)
		a, err := strconv.ParseUint(w[0], 16, 64)
		if err != nil || a < kernelMap || a-kernelMap >= uint64(len(mem)) || i == 0 && len(w) != 1 || i > 0 && len(w) != 2 && len(w) != 3 {
			fail("%s: line %d: %q", list, i+1, l)
		}
		if i == 0 {
			t.entry = a
			continue
		}
		v, err := strconv.ParseUint(w[1], 16, 8)
		if err != nil {
			fail("%s: line %d: %q", list, i+1, l)
		}
		t.want[a] = uint8(v)
		if len(w) == 3 {
			ms, err := strconv.Atoi(w[2])
			if err != nil {
				fail("%s: line %d: %q", list, i+1, l)
			}
			t.hold[a] = time.Duration(ms) * time.Millisecond
		}
	}
	// DR7: breakpoint 0 on execution, global
	t.debug(dbgEnable|dbgHW, t.entry-kernelMap, 0, 0, 0, 0, 0, 0, 0x402)
	return t
}

// exit handles a KVM_EXIT_DEBUG; a reason to stop, or "".
func (t *tracer) exit(run []byte) string {
	le := binary.LittleEndian
	pc := le.Uint64(run[40:])
	if pc < uint64(len(t.mem)) { // the identity mapping of the first instructions
		pc += kernelMap
	}
	if !t.set {
		if pc != t.entry {
			return fmt.Sprintf("a debug exit at %#x before the entry", pc)
		}
		for a, v := range t.want {
			if g := t.mem[a-kernelMap]; g != v {
				return fmt.Sprintf("the text at %#x is %#x, not the image's %#x", a, g, v)
			}
			t.mem[a-kernelMap] = 0xcc
		}
		t.set = true
		t.debug(dbgEnable | dbgSW)
		return ""
	}
	if v, ok := t.want[pc]; ok {
		t.mem[pc-kernelMap] = v
		delete(t.want, pc)
		fmt.Fprintf(t.hits, "%x\n", pc)
		time.Sleep(t.hold[pc])
		return ""
	}
	t.own++
	t.debug(dbgEnable | dbgSW | dbgInjectBP)
	return ""
}

// close writes the hits and the addresses the guest wrote over ("lost ADDR": neither hit nor holding the int3 at the stop).
func (t *tracer) close() {
	for a := range t.want {
		if t.set && t.mem[a-kernelMap] != 0xcc {
			fmt.Fprintf(t.hits, "lost %x\n", a)
		}
	}
	fmt.Fprintf(t.hits, "own %d\nend\n", t.own)
	t.hits.Flush()
}
