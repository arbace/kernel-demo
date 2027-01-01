package main

import (
	"encoding/binary"
	"testing"
)

// The BIOS's answers, without a processor: the memory's list to its end, the older ways, what it doesn't know.
func TestBIOS(t *testing.T) {
	le := binary.LittleEndian
	mem, img := make([]byte, 0x110000), make([]byte, 40*512)
	img[0x211] = 1
	list := []e820Entry{{0, 0x9fc00, 1}, {0xf0000, 0x10000, 2}, {0x100000, 127 << 20, 1}}
	b, err := newBIOS(mem, img, 30, list, 0x20000, [2]uint32{0x5000000, 77})
	if err != nil {
		t.Fatal(err)
	}
	h := mem[setupAddr:]
	if le.Uint32(h[0x228:]) != 0x20000 || le.Uint32(h[0x218:]) != 0x5000000 || le.Uint32(h[0x21c:]) != 77 || h[0x211] != 0x81 || h[0x210] != 0xff {
		t.Error("the loader's fields")
	}
	if at := le.Uint32(mem[4*0x15:]); (at>>16)<<4+at&0xffff != biosAddr+4*0x15 {
		t.Errorf("the vector of 15h is %x", at)
	}
	r := regs{RDX: 0x534d4150, RDI: 0x100}
	for i, e := range list {
		r.RAX, r.RCX = 0xe820, 20
		if c := b.call(0x15, &r, 0x1000); c != 0 || r.RAX != 0x534d4150 || r.RCX != 20 {
			t.Fatalf("entry %d: carry %d, %+v", i, c, r)
		}
		p := mem[0x1100:]
		if got := (e820Entry{le.Uint64(p), le.Uint64(p[8:]), le.Uint32(p[16:])}); got != e {
			t.Errorf("entry %d is %v, not %v", i, got, e)
		}
		if (r.RBX == 0) != (i == len(list)-1) {
			t.Errorf("entry %d goes on with %d", i, r.RBX)
		}
	}
	r = regs{RAX: 0xe820, RBX: 3, RCX: 20, RDX: 0x534d4150}
	if b.call(0x15, &r, 0) != 1 {
		t.Error("an entry behind the last")
	}
	r = regs{RAX: 0xe801}
	if b.call(0x15, &r, 0) != 0 || r.RAX != 15<<10 || r.RBX != (127-15)<<4 || r.RCX != r.RAX || r.RDX != r.RBX {
		t.Errorf("e801: %+v", r)
	}
	r = regs{RAX: 0x8800}
	if b.call(0x15, &r, 0) != 0 || r.RAX != 0xffff {
		t.Errorf("88: %+v", r)
	}
	r = regs{RAX: 0x12344100}
	if b.call(0x13, &r, 0) != 1 || r.RAX != 0x12348600 {
		t.Errorf("a disk's call: %+v", r)
	}
	if got := b.about(); got != "13/41:1 15/8800:1 15/e801:1 15/e820:4" {
		t.Errorf("asked: %s", got)
	}
	img[0x211] = 0
	if _, err := newBIOS(mem, img, 30, list, 0, [2]uint32{}); err == nil {
		t.Error("a kernel that is not loaded high was taken")
	}
	if _, err := newBIOS(mem, img, 120, list, 0, [2]uint32{}); err == nil {
		t.Error("a setup part longer than its place was taken")
	}
}
