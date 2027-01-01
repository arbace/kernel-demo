package main

import "testing"

func TestRTC(t *testing.T) {
	c := newRTC()
	at := func(i byte) byte { c.write(0x70, i); return c.read(0x71) }
	set := func(i, v byte) { c.write(0x70, i); c.write(0x71, v) }
	for i, v := range map[byte]byte{0: 0, 2: 0, 4: 0x12, 6: 1, 7: 6, 8: 0x12, 9: 0x26, 0x32: 0x20, 0x0a: 0x26, 0x0b: 2, 0x0c: 0, 0x0d: 0x80, 0x0f: 0, 0x7f: 0, 0x84: 0x12} {
		if g := at(i); g != v {
			t.Errorf("register %#x: %#x, not %#x", i, g, v)
		}
	}
	set(0x0a, 0xff)
	set(0x0b, 0x72)
	set(0x0c, 0xff)
	set(0x0d, 0)
	set(0x40, 0x5a)
	for i, v := range map[byte]byte{0x0a: 0x7f, 0x0b: 0x72, 0x0c: 0, 0x0d: 0x80, 0x40: 0x5a} {
		if g := at(i); g != v {
			t.Errorf("register %#x after a write: %#x, not %#x", i, g, v)
		}
	}
	if c.read(0x70) != 0xff {
		t.Error("the index can be read")
	}
}
