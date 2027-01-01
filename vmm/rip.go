package main

import (
	"encoding/binary"
	"fmt"
	"runtime"
	"strings"
	"sync/atomic"
	"syscall"
	"unsafe"
)

// Where a guest that stopped short stands: its RIP, and the words of its stack that may be return addresses into the kernel's text, for
// a kernel that dies silent (bin/ladder names them against its System.map). At the timeout the vCPU's thread is kicked out of KVM_RUN by
// a signal, for its registers can be read by that thread alone while it runs. After a triple fault an AMD host's KVM has reset the vCPU:
// its RIP then says nothing (0xfff0), and -trace's order of first runs is what is left.
const kvmTranslate = 0xC018AE85

// kicker holds the vCPU's thread and what the timeout asks of it.
type kicker struct {
	tid   int
	asked atomic.Bool
}

func newKicker() *kicker {
	runtime.LockOSThread()
	return &kicker{tid: syscall.Gettid()}
}

// kick asks for the stop; the signal is Go's own preemption signal, whose handler ignores one it did not ask for.
func (k *kicker) kick() {
	k.asked.Store(true)
	syscall.Tgkill(syscall.Getpid(), k.tid, syscall.SIGURG)
}

// where is " at rip X" and the stack's text-looking words, innermost first.
func where(vcpu uintptr, mem []byte) string {
	var r regs
	if _, err := ioctl(vcpu, kvmGetRegs, uintptr(unsafe.Pointer(&r))); err != nil {
		return ""
	}
	var st []string
	for i := uint64(0); i < 512 && len(st) < 24; i++ {
		a := r.RSP&^7 + 8*i
		t := [3]uint64{a} // struct kvm_translation: linear, physical, valid and two more bytes
		if _, err := ioctl(vcpu, kvmTranslate, uintptr(unsafe.Pointer(&t))); err != nil || t[2]&0xff == 0 || t[1]+8 > uint64(len(mem)) {
			break
		}
		if v := binary.LittleEndian.Uint64(mem[t[1]:]); v >= kernelMap+kernelAddr && v < kernelMap+uint64(len(mem)) {
			st = append(st, fmt.Sprintf("%#x", v))
		}
	}
	return fmt.Sprintf(" at rip %#x, stack [%s]", r.RIP, strings.Join(st, " "))
}
