// ACPI (-acpi full|reduced): the least set of tables that Linux takes, and the registers they name. In the BIOS area, 0xf0000, which e820 reserves and
// the kernel searches: the RSDP, the XSDT, the FADT (ACPI 6.5, 5.2.9), the MADT with the one processor and KVM's I/O APIC, and a DSDT of our own,
// written by the few functions below in ACPI's machine language (AML, chapter 20): the state S5, the processor, the serial port, the CMOS clock's
// place with -rtc, and a device that is no device (amlTest): its methods compute, and the kernel shows what came out as the device's number. `full` is the hardware of a PC: the event, control and general-purpose registers, the timer of 3.579545 MHz and the interrupt 9;
// the machine is in ACPI's mode from the start (no SMI command). `reduced` has the sleep registers alone (HW_REDUCED_ACPI).
//
// A write that asks for S5 is the machine's power switch: the run ends, exit 0, "powered off".
package main

import (
	"encoding/binary"
	"fmt"
	"time"
)

const (
	acpiAddr = 0xf0000
	acpiIRQ  = 9

	pmEvent = 0x600 // PM1a: 2 bytes of status, 2 of enable
	pmCntl  = 0x604
	pmTimer = 0x608
	pmSleep = 0x610 // reduced: the sleep control register, and the status register behind it
	pmGPE   = 0x620 // 16 general-purpose events: 2 bytes of status, 2 of enable
	pmBell  = 0x62e // no PC's: what is written there raises those of the 16 events (amlTest's method rings the event 1)
	pmEnd   = 0x630

	scratch = 0xf1000 // 64 bytes of the BIOS area, amlTest's

	sleepS5 = 5 // what \_S5 names
)

type acpi struct {
	reduced                        bool
	status, enable, cntl, gsts, ge uint16
	began                          time.Time
	line                           func(level bool)
	level                          bool
}

// ---- AML

func amlLen(body []byte) []byte { // a package's length, which counts itself, and the body
	switch n := len(body); {
	case n+1 < 0x40:
		return append([]byte{byte(n + 1)}, body...)
	case n+2 < 0x1000:
		return append([]byte{0x40 | byte((n+2)&15), byte((n + 2) >> 4)}, body...)
	default:
		return append([]byte{0x80 | byte((n+3)&15), byte((n + 3) >> 4), byte((n + 3) >> 12)}, body...)
	}
}

func join(parts ...[]byte) (b []byte) {
	for _, p := range parts {
		b = append(b, p...)
	}
	return b
}

func amlInt(v uint32) []byte {
	switch {
	case v < 2:
		return []byte{byte(v)}
	case v < 1<<8:
		return []byte{0x0a, byte(v)}
	case v < 1<<16:
		return []byte{0x0b, byte(v), byte(v >> 8)}
	}
	return binary.LittleEndian.AppendUint32([]byte{0x0c}, v)
}

func amlName(name string, v []byte) []byte { return join([]byte{0x08}, []byte(name), v) }
func amlString(s string) []byte            { return join([]byte{0x0d}, []byte(s), []byte{0}) }
func amlBuffer(b []byte) []byte {
	return join([]byte{0x11}, amlLen(join(amlInt(uint32(len(b))), b)))
}
func amlPackage(v ...[]byte) []byte {
	return join([]byte{0x12}, amlLen(join([]byte{byte(len(v))}, join(v...))))
}
func amlScope(name string, body ...[]byte) []byte {
	return join([]byte{0x10}, amlLen(join([]byte(name), join(body...))))
}
func amlDevice(name string, body ...[]byte) []byte {
	return join([]byte{0x5b, 0x82}, amlLen(join([]byte(name), join(body...))))
}

// eisa is a device's number as EISA packs it: three letters of 5 bits, four hexadecimal digits.
func eisa(id string) []byte {
	var d uint32
	fmt.Sscanf(id[3:], "%x", &d)
	v := uint32(id[0]-0x40)<<26 | uint32(id[1]-0x40)<<21 | uint32(id[2]-0x40)<<16 | d
	return amlInt(v>>24 | v>>8&0xff00 | v<<8&0xff0000 | v<<24)
}

// ports are a device's resources: N ports at BASE, and an interrupt.
func ports(base uint16, n byte, irq uint) []byte {
	b, m := byte(base), uint16(1)<<irq
	return amlBuffer([]byte{0x47, 1, b, byte(base >> 8), b, byte(base >> 8), 1, n, 0x23, byte(m), byte(m >> 8), 1, 0x79, 0})
}

// aml joins opcodes (ints, a byte each), names (strings) and parts.
func aml(parts ...any) (b []byte) {
	for _, p := range parts {
		switch p := p.(type) {
		case int:
			b = append(b, byte(p))
		case string:
			b = append(b, p...)
		case []byte:
			b = append(b, p...)
		}
	}
	return b
}

func amlMethod(name string, args int, body ...any) []byte {
	return aml(0x14, amlLen(aml(name, args, aml(body...))))
}
func amlBlock(op int, body ...any) []byte { return aml(op, amlLen(aml(body...))) } // If, Else, While
func amlField(region string, parts ...any) []byte { // of 32-bit accesses at most, the rest of a write kept; NAME, bits
	return aml(0x5b, 0x81, amlLen(aml(region, 0, aml(parts...))))
}

// amlTest is the device KDEM0001. Its _INI computes with each kind of operation and stores the results in memory and names; its _UID, which the kernel
// shows in sysfs, is their text, so that the interpreter's answers stand in the transcript. It rings the event 1, whose method notifies the device.
func amlTest() []byte {
	n := amlInt
	l0, l1, l2, l3, l4 := 0x60, 0x61, 0x62, 0x63, 0x64
	more := func(v ...any) []byte {
		return aml(0x73, "TXT_", aml(v...), "TXT_", 0x73, "TXT_", amlString(" "), "TXT_")
	} // the text, V and a blank
	ini := amlMethod("_INI", 0,
		0x70, amlString(""), "TXT_",
		// numbers: (7 + 5) * 6 - 2 = 70; 70 / 9 = 7, 7 over; shifts, bits
		0x72, n(7), n(5), l0, 0x77, l0, n(6), l0, 0x74, l0, n(2), l0, more(0x97, l0, 0),
		0x78, l0, n(9), l1, l2, more(0x97, l1, 0), more(0x97, l2, 0),
		0x79, n(1), n(9), l0, 0x7a, l0, n(3), l0, 0x7d, l0, n(3), l0, 0x7b, l0, n(0x42), l0, 0x7f, l0, n(0xff), l0, more(0x98, l0, 0), // (64 | 3) & 0x42 ^ 0xff = 0xbd
		0x81, n(0x50), l1, more(0x97, l1, 0), 0x82, n(0x50), l1, more(0x97, l1, 0), 0x85, n(23), n(7), l1, more(0x97, l1, 0),
		0x5b, 0x29, n(42), l1, 0x5b, 0x28, l1, l2, more(0x98, l1, 0), more(0x97, l2, 0), // BCD and back
		// a loop: 1 + ... + 10, the 5 left out
		0x70, n(0), l0, 0x70, n(0), l1,
		amlBlock(0xa2, 0x95, l0, n(10), 0x75, l0, amlBlock(0xa0, 0x93, l0, n(5), 0x9f), 0x72, l1, l0, l1), more(0x97, l1, 0),
		amlBlock(0xa0, 0x90, 0x94, l1, n(9), 0x92, 0x93, l1, n(10), more(amlString("yes"))), amlBlock(0xa1, more(amlString("no"))),
		// strings and buffers
		0x9e, amlString("a longer text"), n(2), n(6), l2, more(l2), 0x99, amlString("0x1F"), l2, more(0x97, l2, 0), 0x70, amlString("four"), l2, more(0x97, 0x87, l2, 0),
		0x70, amlBuffer([]byte{1, 2, 3, 4, 0x35, 0x36, 0, 0}), l3, 0x8a, l3, n(0), "BFD_", 0x8b, l3, n(4), "BFW_", 0x8c, l3, n(1), "BFB_", 0x8d, l3, n(0), "BFT_", 0x5b, 0x13, l3, n(4), n(12), "BFX_",
		more(0x98, "BFD_", 0), more(0x98, "BFX_", 0), 0x70, n(0x41), "BFB_", 0x73, l3, amlBuffer([]byte{9}), l4, more(0x97, 0x87, l4, 0), 0x96, amlString("ab"), l4, more(0x97, 0x87, l4, 0),
		0x9c, amlBuffer([]byte("made of bytes")), n(4), l4, more(l4), 0x84, "RES_", "RES_", l4, more(0x97, 0x87, l4, 0),
		// a package, a reference
		0x70, 0x83, 0x88, "PKG_", n(1), 0, l2, more(0x97, l2, 0), 0x70, 0x89, "PKG_", 1, n(22), 0, n(0), n(0), l2, more(0x97, l2, 0), 0x70, n(77), 0x88, "PKG_", n(0), 0, more(0x97, 0x83, 0x88, "PKG_", n(0), 0, 0), 0x9d, amlString("copied"), "ANY_", more("ANY_"),
		0x70, 0x71, l2, l4, more(0x97, 0x8e, "PKG_", 0), amlBlock(0xa0, 0x5b, 0x12, "NONE", l4, more(amlString("there"))), // CondRefOf of what is not
		// the regions: memory, ports, fields across their borders
		0x70, n(0x12345678), "MEM0", 0x70, n(5), "MEM1", 0x70, n(0x1ff), "MEM2", more(0x98, "MEM0", 0), more(0x97, "MEM1", 0), more(0x98, "MEM2", 0), 0x70, n(1), "IDX_", 0x70, n(0x5a), "THRU", more(0x98, "THRU", 0),
		0x70, amlBuffer([]byte{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12}), "WIDE", 0x70, "WIDE", l4, more(0x97, 0x87, l4, 0),
		// waiting
		0x5b, 0x23, "MTX_", 0xff, 0xff, 0x5b, 0x21, n(10), 0x5b, 0x22, n(1), 0x5b, 0x27, "MTX_", 0x5b, 0x24, "EVT_", 0x5b, 0x25, "EVT_", n(100), 0x5b, 0x26, "EVT_", 0x70, 0x5b, 0x33, l4,
		0x70, amlString("a word for the debugger"), 0x5b, 0x31, 0x70, n(2), "BELL")
	return amlDevice("TST0", amlName("_HID", amlString("KDEM0001")), amlName("TXT_", amlString("")), amlName("ANY_", n(0)), amlName("PKG_", amlPackage(n(11), n(22), amlString("three"))),
		amlName("RES_", amlBuffer([]byte{0x47, 1, 0x80, 0, 0x80, 0, 1, 1, 0x79, 0})),
		amlName("_CRS", amlBuffer(aml(0x87, 0x17, 0, 0, 0x0c, 1, make([]byte, 4), 0, 0, 0, 0xd1, 0xff, 0x0f, 0, 0xd1, make([]byte, 4), 0, 0x10, 0, 0, 0x79, 0))), // 4 KiB at 0xd1000000
		aml(0x5b, 0x01, "MTX_", 0, 0x5b, 0x02, "EVT_"),
		aml(0x5b, 0x80, "RAM_", 0, n(scratch), n(64)), amlField("RAM_", "MEM0", 32, "MEM1", 3, "MEM2", 9, 0, 20, "IDX_", 8, "DAT_", 8, 0, 48, "WIDE", 0x40|0, 6), // WIDE: 96 bits
		aml(0x5b, 0x86, amlLen(aml("IDX_", "DAT_", 1, 0, 8, "THRU", 8))),
		aml(0x5b, 0x80, "IO__", 1, n(pmBell), n(2)), aml(0x5b, 0x81, amlLen(aml("IO__", 2, "BELL", 16))),
		ini, amlMethod("_UID", 0, 0xa4, "TXT_"), amlName("_STR", amlBuffer([]byte{'k', 0, 'd', 0, 0, 0})), amlMethod("_STA", 0, 0xa4, n(15)))
}

func dsdt(rtc bool) []byte {
	devices := [][]byte{
		amlDevice("CPU0", amlName("_HID", amlString("ACPI0007")), amlName("_UID", amlInt(0))),
		amlDevice("COM1", amlName("_HID", eisa("PNP0501")), amlName("_UID", amlInt(1)), amlName("_CRS", ports(uartBase, 8, 4))),
	}
	if rtc {
		devices = append(devices, amlDevice("RTC0", amlName("_HID", eisa("PNP0B00")), amlName("_CRS", ports(0x70, 2, 8))))
	}
	return join(amlName("\\_S5_", amlPackage(amlInt(sleepS5), amlInt(sleepS5), amlInt(0), amlInt(0))), amlScope("\\_SB_", append(devices, amlTest())...),
		amlScope("\\_GPE", amlMethod("_L01", 0, 0x86, "\\\x2e_SB_TST0", amlInt(0x80))))
}

// ---- the tables

func checksum(b []byte) (c byte) {
	for _, v := range b {
		c -= v
	}
	return c
}

// table is a table with its head: the signature, the length, the revision, the sum, whose it is.
func table(sig string, rev byte, body []byte) []byte {
	b := make([]byte, 36, 36+len(body))
	copy(b, sig)
	b[8] = rev
	copy(b[10:], "KDEMO KDVMM   ")
	binary.LittleEndian.PutUint32(b[24:], 1)
	copy(b[28:], "KDVM")
	binary.LittleEndian.PutUint32(b[32:], 1)
	b = append(b, body...)
	binary.LittleEndian.PutUint32(b[4:], uint32(len(b)))
	b[9] = checksum(b)
	return b
}

// newACPI writes the tables into the guest's memory.
func newACPI(mem []byte, mode string, rtc bool, line func(bool)) (*acpi, error) {
	if mode != "full" && mode != "reduced" {
		return nil, fmt.Errorf("-acpi %q: full or reduced", mode)
	}
	a := &acpi{reduced: mode == "reduced", began: time.Now(), line: line}
	le := binary.LittleEndian
	at := uint32(acpiAddr + 64) // behind the RSDP
	put := func(b []byte) uint32 {
		p := at
		copy(mem[p:], b)
		at = (p + uint32(len(b)) + 63) &^ 63
		return p
	}

	facs := make([]byte, 64)
	copy(facs, "FACS")
	le.PutUint32(facs[4:], 64)
	facs[32] = 2
	facsAt, dsdtAt := put(facs), put(table("DSDT", 2, dsdt(rtc)))

	f := make([]byte, 276-36) // the FADT; offsets are the specification's, from the table's start
	w := func(off int, v uint32) { le.PutUint32(f[off-36:], v) }
	gas := func(off int, port uint64, bits, access byte) {
		copy(f[off-36:], []byte{1, bits, 0, access})
		le.PutUint64(f[off-36+4:], port)
	}
	w(40, dsdtAt)
	le.PutUint64(f[140-36:], uint64(dsdtAt))
	flags := uint32(1 | 1<<2 | 1<<5) // WBINVD, C1 on each processor, no sleep button
	boot := uint16(1 | 1<<2)         // legacy devices, no VGA
	if !rtc {
		boot |= 1 << 5
	}
	le.PutUint16(f[109-36:], boot)
	f[131-36] = 5 // the minor revision
	if a.reduced {
		flags |= 1 << 20
		gas(244, pmSleep, 8, 1)
		gas(256, pmSleep+1, 8, 1)
	} else {
		flags |= 1 << 8 // the timer has 32 bits
		w(36, facsAt)
		le.PutUint16(f[46-36:], acpiIRQ)
		w(56, pmEvent)
		w(64, pmCntl)
		w(76, pmTimer)
		w(80, pmGPE)
		f[88-36], f[89-36], f[91-36], f[92-36] = 4, 2, 4, 4
		le.PutUint16(f[96-36:], 0xffff) // no C2, no C3
		le.PutUint16(f[98-36:], 0xffff)
	}
	w(112, flags)
	fadtAt := put(table("FACP", 6, f))

	m := le.AppendUint32(nil, 0xfee00000)
	m = le.AppendUint32(m, 1)                   // the two 8259s are there
	m = append(m, 0, 8, 0, 0, 1, 0, 0, 0)       // the processor 0, enabled
	m = append(m, 1, 12, 1, 0)                  // the I/O APIC 1
	m = le.AppendUint32(m, 0xfec00000)          //
	m = le.AppendUint32(m, 0)                   // its first interrupt
	m = append(m, 2, 10, 0, acpiIRQ)            // ACPI's interrupt:
	m = le.AppendUint32(m, acpiIRQ)             //
	m = append(m, 0x0d, 0, 4, 6, 0xff, 0, 0, 1) // high, by its level; the NMI at LINT1 of every processor
	madtAt := put(table("APIC", 5, m))

	x := le.AppendUint64(nil, uint64(fadtAt))
	xsdtAt := put(table("XSDT", 1, le.AppendUint64(x, uint64(madtAt))))
	if at > kernelAddr {
		return nil, fmt.Errorf("the tables do not fit: %#x", at)
	}

	p := make([]byte, 36) // the RSDP
	copy(p, "RSD PTR ")
	copy(p[9:], "KDEMO ")
	p[15] = 2
	le.PutUint32(p[20:], 36)
	le.PutUint64(p[24:], uint64(xsdtAt))
	p[8] = checksum(p[:20])
	p[32] = checksum(p)
	copy(mem[acpiAddr:], p)
	return a, nil
}

// ---- the registers

func (a *acpi) has(port uint16) bool { return port >= pmEvent && port < pmEnd }

func (a *acpi) word(port uint16) uint16 { // the 16 bits at an even port
	if a.reduced {
		return 0
	}
	switch port {
	case pmEvent:
		return a.status
	case pmEvent + 2:
		return a.enable
	case pmCntl:
		return a.cntl | 1 // SCI_EN: ACPI's mode
	case pmGPE:
		return a.gsts
	case pmGPE + 2:
		return a.ge
	}
	return 0
}

func (a *acpi) read(port uint16, b []byte) {
	if port == pmTimer && !a.reduced {
		t := uint64(time.Since(a.began)) * 3579545 / 1e9
		for i := range b {
			b[i] = byte(t >> (8 * i))
		}
		return
	}
	for i := range b {
		p := port + uint16(i)
		b[i] = byte(a.word(p&^1) >> (8 * (p & 1)))
	}
}

// write does what the guest writes; off is true when it asks for S5.
func (a *acpi) write(port uint16, b []byte) (off bool) {
	for i, c := range b {
		p := port + uint16(i)
		if a.reduced {
			off = off || p == pmSleep && c == sleepS5<<2|1<<5
			continue
		}
		v, keep := uint16(c), uint16(0xff00)
		if p&1 != 0 {
			v, keep = v<<8, 0xff
		}
		switch p &^ 1 {
		case pmEvent: // a status is cleared by writing a 1
			a.status &^= v
		case pmEvent + 2:
			a.enable = a.enable&keep | v
		case pmCntl:
			a.cntl = a.cntl&keep | v
			off = off || p&1 != 0 && v&(1<<13) != 0 && a.cntl>>10&7 == sleepS5
			a.cntl &^= 1 << 13 // SLP_EN reads as 0
		case pmGPE:
			a.gsts &^= v
		case pmGPE + 2:
			a.ge = a.ge&keep | v
		case pmBell:
			a.gsts |= v
		}
	}
	if l := a.status&a.enable != 0 || a.gsts&a.ge != 0; l != a.level {
		a.level = l
		a.line(l)
	}
	return off
}
