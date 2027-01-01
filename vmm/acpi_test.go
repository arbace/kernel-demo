package main

import (
	"bytes"
	"encoding/binary"
	"testing"
)

func TestTables(t *testing.T) {
	le := binary.LittleEndian
	for _, mode := range []string{"full", "reduced"} {
		mem := make([]byte, kernelAddr)
		if _, err := newACPI(mem, mode, true, func(bool) {}); err != nil {
			t.Fatal(err)
		}
		p := mem[acpiAddr:]
		if string(p[:8]) != "RSD PTR " || checksum(p[:20]) != 0 || checksum(p[:36]) != 0 {
			t.Fatalf("%s: the RSDP", mode)
		}
		at := func(a uint64, sig string) []byte {
			b := mem[a:]
			b = b[:le.Uint32(b[4:])]
			if string(b[:4]) != sig || checksum(b) != 0 {
				t.Fatalf("%s: %q at %#x, not %s, or its sum", mode, b[:4], a, sig)
			}
			return b
		}
		x := at(le.Uint64(p[24:]), "XSDT")
		f := at(le.Uint64(x[36:]), "FACP")
		at(le.Uint64(x[44:]), "APIC")
		at(le.Uint64(f[140:]), "DSDT")
		if r := le.Uint32(f[112:])>>20&1 == 1; r != (mode == "reduced") || len(f) != 276 {
			t.Errorf("%s: the FADT's flags %#x, %d bytes", mode, le.Uint32(f[112:]), len(f))
		}
	}
	if _, err := newACPI(nil, "some", false, nil); err == nil {
		t.Error("a mode that is none is taken")
	}
}

func TestAML(t *testing.T) {
	if g := eisa("PNP0501"); !bytes.Equal(g, []byte{0x0c, 0x41, 0xd0, 0x05, 0x01}) {
		t.Errorf("PNP0501: % x", g)
	}
	for _, n := range []int{0, 62, 63, 4093, 4094} { // the length read back is the package's
		b, l := amlLen(make([]byte, n)), 0
		if k := int(b[0] >> 6); k == 0 {
			l = int(b[0])
		} else {
			l = int(b[0] & 15)
			for i := 0; i < k; i++ {
				l |= int(b[1+i]) << (4 + 8*i)
			}
		}
		if l != len(b) {
			t.Errorf("%d bytes: a length of %d for %d", n, l, len(b))
		}
	}
}

func TestPowerOff(t *testing.T) {
	level := false
	f := &acpi{line: func(l bool) { level = l }}
	b := make([]byte, 2)
	if f.read(pmCntl, b); b[0] != 1 {
		t.Error("not in ACPI's mode")
	}
	if f.write(pmCntl, []byte{0, sleepS5 << 2}) || f.write(pmCntl, []byte{0, 1<<5 | 1<<2}) {
		t.Error("off without SLP_EN, or by another state")
	}
	if !f.write(pmCntl, []byte{0, 1<<5 | sleepS5<<2}) {
		t.Error("S5 does not turn it off")
	}
	f.status = 1 << 8
	if f.write(pmEvent+2, []byte{0, 1}); !level {
		t.Error("an enabled event raises no interrupt")
	}
	if f.write(pmEvent, []byte{0, 1}); level || f.status != 0 {
		t.Error("a status written as 1 stays")
	}
	r := &acpi{reduced: true}
	if r.write(pmSleep, []byte{sleepS5 << 2}) || !r.write(pmSleep, []byte{sleepS5<<2 | 1<<5}) {
		t.Error("the sleep control register")
	}
}

func TestTestDevice(t *testing.T) { // the bell raises an event, and the line once it is enabled; the scratch memory is the BIOS area's
	level := false
	a := &acpi{line: func(l bool) { level = l }}
	if a.write(pmBell, []byte{2, 0}); level || a.gsts != 2 {
		t.Error("the bell alone")
	}
	if a.write(pmGPE+2, []byte{2, 0}); !level {
		t.Error("the bell, enabled, raises no interrupt")
	}
	if a.write(pmGPE, []byte{2, 0}); level {
		t.Error("the event stays")
	}
	mem := make([]byte, kernelAddr)
	if _, err := newACPI(mem, "full", true, nil); err != nil {
		t.Fatal(err)
	}
	for i, b := range mem[scratch : scratch+64] {
		if b != 0 {
			t.Fatalf("a table lies in the scratch memory, byte %d", i)
		}
	}
}
