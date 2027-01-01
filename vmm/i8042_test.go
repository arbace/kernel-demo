package main

import (
	"strings"
	"testing"
)

func bench(t *testing.T, script string) (*i8042, *[2]int) {
	raised := new([2]int)
	count := func(i int) func(bool) {
		return func(l bool) {
			if l {
				raised[i]++
			}
		}
	}
	c := &i8042{ctr: ctrKbdInt | ctrAuxInt | ctrXlate, line: [2]func(bool){count(0), count(1)}}
	c.k.reset()
	c.m.reset()
	var err error
	if c.script, err = c.parsePS2(script); err != nil {
		t.Fatal(err)
	}
	return c, raised
}

// all reads what the controller has: the keyboard's bytes and the mouse's.
func (c *i8042) all() (k, m []byte) {
	for {
		s := c.read(0x64)
		if s&strFull == 0 {
			return
		}
		if b := c.read(0x60); s&strAux != 0 {
			m = append(m, b)
		} else {
			k = append(k, b)
		}
	}
}

func (c *i8042) ask(b ...byte) []byte {
	for _, x := range b {
		c.write(0x64, 0xd4)
		c.write(0x60, x)
	}
	_, m := c.all()
	return m
}

func is(t *testing.T, what string, got []byte, want ...byte) {
	t.Helper()
	if string(got) != string(want) {
		t.Errorf("%s: % x, not % x", what, got, want)
	}
}

func TestController(t *testing.T) {
	c, raised := bench(t, "")
	for _, x := range [][2]byte{{0xaa, 0x55}, {0xab, 0}, {0xa9, 0}, {0x20, c.ctr}} {
		c.write(0x64, x[0])
		k, _ := c.all()
		is(t, "a command's answer", k, x[1])
	}
	if raised[0]+raised[1] != 0 {
		t.Error("the controller's own answers interrupt")
	}
	c.write(0x64, 0xd3)
	c.write(0x60, 0xa5)
	if _, m := c.all(); len(m) != 1 || m[0] != 0xa5 || raised[1] != 1 {
		t.Errorf("the mouse's loop: % x, %d interrupts", m, raised[1])
	}
	c.write(0x64, 0xa7)
	if c.ctr&ctrAuxDis == 0 {
		t.Error("the mouse's port isn't off")
	}
	if c.write(0x64, 0xfe) == nil || c.write(0x64, 0x01) == nil {
		t.Error("a reset, or a command it has not, isn't refused")
	}
}

func TestKeyboard(t *testing.T) {
	c, raised := bench(t, "after go\ntype a1\nkey up\nafter go\npress shift\nafter none")
	c.write(0x60, 0xf2)
	k, _ := c.all()
	is(t, "its name", k, 0xfa, 0xab, 0x41) // through the controller's table, as a PC sees it
	was := raised[0]
	c.give([]byte("go"))
	if c.given != 0 {
		t.Error("keys before the line's end")
	}
	out := []byte("they go\r\n")
	c.give(out)
	k, _ = c.all()
	is(t, "a, 1, up", k, 0x1e, 0x9e, 0x02, 0x82, 0xe0, 0x48, 0xe0, 0xc8)
	if raised[0]-was != 8 {
		t.Errorf("%d interrupts for 8 bytes", raised[0]-was)
	}
	out = append(out, "go again\n"...)
	c.give(out)
	c.give(out)
	k, _ = c.all()
	is(t, "shift", k, 0x2a)
	c.write(0x60, 0xed)
	c.write(0x60, 5)
	c.write(0x60, 0xf0)
	c.write(0x60, 0)
	if k, _ = c.all(); c.k.leds != 5 {
		t.Error("the lights")
	}
	is(t, "the lights' and the set's answers", k, 0xfa, 0xfa, 0xfa, 0xfa, 0x41)
	c.write(0x64, 0xad)
	c.k.say(0x1c)
	c.drive()
	if k, _ = c.all(); len(k) != 0 {
		t.Error("a port that is off gives a byte")
	}
}

func TestMouse(t *testing.T) {
	c, _ := bench(t, "after go\nmove 5 -3\nhold right\nafter go\nmove 1 1\nlet right")
	is(t, "reset", c.ask(0xff), 0xfa, 0xaa, 0)
	c.give([]byte("go\n"))
	is(t, "off, it reports nothing", c.ask())
	is(t, "on", c.ask(0xf4), 0xfa)
	c.give([]byte("go\ngo\n"))
	is(t, "a move, a button let go", c.ask(), 0x08|2, 1, 1, 0x08, 0, 0)
	is(t, "the state", c.ask(0xe8, 3, 0xf3, 40, 0xe7, 0xe9), 0xfa, 0xfa, 0xfa, 0xfa, 0xfa, 0xfa, 0x30, 3, 40)
	is(t, "a question of a maker's", c.ask(0xe1), 0xfe)
	if c.given != 4 || c.unattended != 2 {
		t.Errorf("given %d, unattended %d", c.given, c.unattended)
	}
}

func TestScript(t *testing.T) {
	c, _ := bench(t, "")
	for _, s := range []string{"key a", "after", "after x\nkey nokey", "after x\nmove 1", "after x\nmove 1 999", "after x\nhold up", "after x\ntype A", "after x\ndance x", "after x\nbytes 1ff", "after x\nkey"} {
		if _, err := c.parsePS2(s); err == nil || !strings.HasPrefix(err.Error(), "line ") {
			t.Errorf("%q: %v", s, err)
		}
	}
}
