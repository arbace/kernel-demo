package main

import (
	"encoding/binary"
	"os"
	"strings"
	"testing"
)

// A guest's side by hand: memory with a table at 0x1000, the rings at 0x2000 and 0x3000, a header at 0x4000, data at 0x5000, a status at 0x6000.
func rig(ro bool) (*disk, []byte, *int) {
	mem, raised := make([]byte, 0x8000), 0
	d := &disk{mem: mem, data: []byte(strings.Repeat("0123456789abcdef", 128)), ro: ro, line: func(l bool) {
		if l {
			raised++
		}
	}}
	for _, w := range [][2]uint32{{0x38, 8}, {0x80, 0x1000}, {0x90, 0x2000}, {0xa0, 0x3000}, {0x44, 1}} {
		if err := d.write(uint64(w[0]), w[1]); err != nil {
			panic(err)
		}
	}
	return d, mem, &raised
}

func desc(mem []byte, i int, addr uint64, n uint32, flags, next uint16) {
	e, le := mem[0x1000+16*i:], binary.LittleEndian
	le.PutUint64(e, addr)
	le.PutUint32(e[8:], n)
	le.PutUint16(e[12:], flags)
	le.PutUint16(e[14:], next)
}

// ask puts the chain that starts at descriptor 0 in the ring, for a request of the kind at the sector, and notifies.
func ask(d *disk, mem []byte, kind uint32, sector uint64) error {
	le := binary.LittleEndian
	le.PutUint32(mem[0x4000:], kind)
	le.PutUint64(mem[0x4008:], sector)
	mem[0x6000] = 0xee
	le.PutUint16(mem[0x2002:], le.Uint16(mem[0x2002:])+1)
	return d.write(0x50, 0)
}

func chain(mem []byte, n uint32, device uint16) {
	desc(mem, 0, 0x4000, 16, 1, 1)
	desc(mem, 1, 0x5000, n, 1|device, 2)
	desc(mem, 2, 0x6000, 1, 2, 0)
}

func TestRequests(t *testing.T) {
	d, mem, raised := rig(false)
	chain(mem, 512, 2)
	if err := ask(d, mem, 0, 1); err != nil || mem[0x6000] != 0 || string(mem[0x5000:0x5010]) != "0123456789abcdef" {
		t.Fatal("read", err, mem[0x6000])
	}
	if u := binary.LittleEndian.Uint32(mem[0x3008:]); u != 513 || *raised != 1 || d.read(0x60, 4) != 1 {
		t.Fatal("used", u, *raised)
	}
	chain(mem, 512, 0)
	copy(mem[0x5000:], "written")
	if err := ask(d, mem, 1, 3); err != nil || mem[0x6000] != 0 || string(d.data[1536:1543]) != "written" {
		t.Fatal("write", err)
	}
	for _, c := range []struct {
		kind   uint32
		sector uint64
		status byte
	}{{1, 4, 1}, {1, 1 << 63, 1}, {1, ^uint64(0), 1}, {77, 0, 2}} { // past the end, far past it, no such request
		if err := ask(d, mem, c.kind, c.sector); err != nil || mem[0x6000] != c.status {
			t.Error(c, err, mem[0x6000])
		}
	}
	d, mem, _ = rig(true)
	chain(mem, 512, 0)
	if err := ask(d, mem, 1, 0); err != nil || mem[0x6000] != 1 || d.data[0] != '0' {
		t.Error("a write to a disk that refuses them", err, mem[0x6000])
	}
}

func TestRefusals(t *testing.T) {
	for name, f := range map[string]func(mem []byte){
		"no memory":       func(m []byte) { desc(m, 1, 0x7fff, 512, 3, 2) },
		"are no memory":   func(m []byte) { desc(m, 1, ^uint64(0)-3, 512, 3, 2) },
		"leaves the":      func(m []byte) { desc(m, 1, 0x5000, 512, 3, 8) },
		"does not end":    func(m []byte) { desc(m, 1, 0x5000, 512, 3, 0) },
		"indirect":        func(m []byte) { desc(m, 1, 0x5000, 512, 7, 2) },
		"other direction": func(m []byte) { desc(m, 1, 0x5000, 512, 1, 2) },
		"another shape":   func(m []byte) { desc(m, 0, 0x4000, 15, 1, 1) },
	} {
		d, mem, _ := rig(false)
		chain(mem, 512, 2)
		f(mem)
		if err := ask(d, mem, 0, 0); err == nil || !strings.Contains(err.Error(), name) {
			t.Errorf("%s: %v", name, err)
		}
	}
	d, _, _ := rig(false)
	for _, w := range [][2]uint32{{0x20, 1}, {0x30, 1}} { // a feature and a queue that were not offered
		if d.write(uint64(w[0]), w[1]) == nil {
			t.Error("taken", w)
		}
	}
	if d.write(0x38, 7); d.write(0x44, 1) == nil {
		t.Error("a queue of 7")
	}
	if d.write(0x70, 0); d.write(0x50, 0) == nil {
		t.Error("a notification after a reset")
	}
}

func TestDiskDMA(t *testing.T) {
	d, _, _ := rig(false)
	word := func(sel uint32) uint32 {
		if err := d.write(0x14, sel); err != nil {
			t.Fatal(err)
		}
		return d.read(0x10, 4)
	}
	if a, b, c := word(0), word(1), d.read(0x10c, 4); a != featFlush || b != 1 || c != 0 {
		t.Errorf("without -disk-dma: features %#x %#x, pieces %d", a, b, c)
	}
	d.dma = true
	if a, b, c := word(0), word(1), d.read(0x10c, 4); a != featFlush|featSegMax || b != 3 || c != diskPieces {
		t.Errorf("with -disk-dma: features %#x %#x, pieces %d", a, b, c)
	}
	if d.read(0x100, 4) != uint32(len(d.data)/512) || d.read(0x108, 4) != 0 {
		t.Error("the capacity, or the size of a piece")
	}
}

func TestSecondDisk(t *testing.T) { // mapped: read as it is, a write refused, the file as before
	file := t.TempDir() + "/two"
	was := strings.Repeat("0123456789abcdef", 64)
	if err := os.WriteFile(file, []byte(was), 0o600); err != nil {
		t.Fatal(err)
	}
	r, mem, _ := rig(false)
	d := newDisk2(file, mem, func(bool) {})
	d.num, d.ready, d.desc, d.avail, d.used = r.num, r.ready, r.desc, r.avail, r.used
	if d.features()&featRO == 0 {
		t.Error("it doesn't say that it is only read")
	}
	chain(mem, 512, 2)
	if err := ask(d, mem, 0, 1); err != nil || mem[0x6000] != 0 || string(mem[0x5000:0x5010]) != "0123456789abcdef" {
		t.Error("read", err, mem[0x6000])
	}
	chain(mem, 512, 0)
	copy(mem[0x5000:], "written")
	if err := ask(d, mem, 1, 0); err != nil || mem[0x6000] != 1 || d.refused != 1 {
		t.Error("a write isn't refused", err, mem[0x6000], d.refused)
	}
	if b, _ := os.ReadFile(file); string(b) != was {
		t.Error("the file changed")
	}
}

func TestDiskKeep(t *testing.T) { // a flush of a clean ext2 is answered when the file is there and the command has done its part, else with an error
	d, mem, _ := rig(false)
	d.data = make([]byte, 4096)
	at := t.TempDir()
	d.keep = d.keeper(at+"/out", "test ! -e '"+at+"/no' && mv '"+at+"/out' '"+at+"/kept'")
	flush := func() byte {
		desc(mem, 0, 0x4000, 16, 1, 1)
		desc(mem, 1, 0x6000, 1, 2, 0)
		if err := ask(d, mem, 4, 0); err != nil {
			t.Fatal(err)
		}
		return mem[0x6000]
	}
	there := func() bool { b, err := os.ReadFile(at + "/kept"); return err == nil && string(b) == string(d.data) }
	if flush() != 0 || there() {
		t.Error("no file system: kept, or refused")
	}
	copy(d.data[1024+56:], []byte{0x53, 0xef, 0})
	if flush() != 0 || there() {
		t.Error("one that isn't clean: kept, or refused")
	}
	d.data[1024+58] = 1
	if flush() != 0 || !there() || len(d.kept) != 1 {
		t.Error("a clean one isn't kept")
	}
	d.data[3000] = 7
	if err := os.WriteFile(at+"/no", nil, 0o644); err != nil {
		t.Fatal(err)
	}
	if flush() != 1 || there() || len(d.kept) != 1 {
		t.Error("the command fails and the guest isn't told")
	}
}

func TestMemRefusal(t *testing.T) {
	for _, c := range []struct {
		mib     int
		disk    bool
		refused bool
	}{{128, true, false}, {3328, true, false}, {3329, true, true}, {4096, true, true}, {4096, false, false}} {
		if why := memRefusal(c.mib, c.disk); (why != "") != c.refused {
			t.Errorf("%d MiB, a disk %v: %q", c.mib, c.disk, why)
		}
	}
}
