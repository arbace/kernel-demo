// The keyboard and the mouse (-ps2 FILE): an 8042 controller at the ports 0x60 and 0x64, a keyboard of the scan code set 2 and a plain PS/2
// mouse of three buttons, after the data sheets and the PS/2 protocol as IBM's reference describes it. FILE is a script (parsePS2), so that
// each boot sees the same keys at the same place: what happens is given in the exit that ends a line of the transcript, as -type's text is.
//
// The mouse knows no maker's extension: it is what a driver finds when every other protocol's question has had no answer it knows. Nothing here
// takes time: a byte sent to a device is answered at once. The controller holds one byte for the reader; a device's further bytes wait in
// the device, and the interrupt's line (1 the keyboard's, 12 the mouse's) falls when the byte is read and rises again with the next.
package main

import (
	"fmt"
	"os"
	"strconv"
	"strings"
)

// The controller's command byte and its status.
const (
	ctrKbdInt = 1 << 0
	ctrAuxInt = 1 << 1
	ctrKbdDis = 1 << 4
	ctrAuxDis = 1 << 5
	ctrXlate  = 1 << 6

	strFull     = 1 << 0
	strSystem   = 1 << 2
	strCommand  = 1 << 3
	strUnlocked = 1 << 4
	strAux      = 1 << 5
)

// ps2dev is what stands at one end of a cable.
type ps2dev struct {
	out  []byte // sent, not taken by the controller yet
	last byte   // the last byte taken, for a resend
	arg  byte   // the command whose argument is awaited, or 0
	on   bool   // it reports
}

func (d *ps2dev) say(b ...byte) { d.out = append(d.out, b...) }

type keyboard struct {
	ps2dev
	set, leds, rate byte
}

type mouse struct {
	ps2dev
	res, rate    byte
	twice, asked bool // scaling 2:1; the remote mode
	buttons      byte
	dx, dy       int // what a poll finds
}

// moment is one step of the script: what is done once a line that holds after has gone out whole.
type moment struct {
	after string
	do    []func()
}

type i8042 struct {
	ctr, cmd byte // cmd: the controller's command whose byte is awaited, or 0
	wrote    byte // the status' command bit: the last write was one
	k        keyboard
	m        mouse

	buf        byte
	full, aux  bool // the output buffer holds a byte; it is the mouse's
	irq        bool // and it interrupts, where its port may
	broke      bool // translation: the next byte ends a key
	line       [2]func(bool)
	level      [2]bool
	script     []moment
	from       int // where in the transcript the next moment's line is looked for
	given      int // the events given
	unattended int // and those that no driver was listening to
}

func newI8042(file string, kbd, aux func(bool)) *i8042 {
	c := &i8042{ctr: ctrKbdInt | ctrAuxInt | 4 | ctrXlate, line: [2]func(bool){kbd, aux}} // as a PC's firmware leaves it
	c.k.reset()
	c.m.reset()
	t, err := os.ReadFile(file)
	if err == nil {
		c.script, err = c.parsePS2(string(t))
	}
	if err != nil {
		fail("%s: %v", file, err)
	}
	return c
}

// drive gives the reader the next byte when the last one was read, and sets the two lines.
func (c *i8042) drive() {
	for !c.full {
		switch {
		case len(c.k.out) > 0 && c.ctr&ctrKbdDis == 0:
			b := c.k.out[0]
			c.k.out, c.k.last = c.k.out[1:], b
			if c.ctr&ctrXlate != 0 {
				if b == 0xf0 {
					c.broke = true
					continue
				}
				b = translate(b)
				if c.broke {
					b, c.broke = b|0x80, false
				}
			}
			c.buf, c.full, c.aux, c.irq = b, true, false, true
		case len(c.m.out) > 0 && c.ctr&ctrAuxDis == 0:
			c.buf, c.m.last = c.m.out[0], c.m.out[0]
			c.m.out = c.m.out[1:]
			c.full, c.aux, c.irq = true, true, true
		default:
			c.lines()
			return
		}
	}
	c.lines()
}

func (c *i8042) lines() {
	want := [2]bool{c.full && c.irq && !c.aux && c.ctr&ctrKbdInt != 0, c.full && c.irq && c.aux && c.ctr&ctrAuxInt != 0}
	for i, l := range want {
		if l != c.level[i] {
			c.level[i] = l
			c.line[i](l)
		}
	}
}

// answer puts the controller's own byte where it is read. It interrupts nobody but for the two loops, which look like the port's.
func (c *i8042) answer(b byte, aux, irq bool) { c.buf, c.full, c.aux, c.irq = b, true, aux, irq }

func (c *i8042) read(port uint16) byte {
	if port == 0x64 {
		s := strSystem | strUnlocked | c.wrote
		if c.full {
			s |= strFull
			if c.aux {
				s |= strAux
			}
		}
		return s
	}
	b := c.buf // an empty buffer gives the last byte again
	c.full = false
	c.lines()
	c.drive()
	return b
}

func (c *i8042) write(port uint16, v byte) error {
	defer c.drive()
	if port == 0x64 {
		c.wrote, c.cmd = strCommand, 0
		switch {
		case v == 0x20:
			c.answer(c.ctr, false, false)
		case v == 0x60, v >= 0xd1 && v <= 0xd4: // a byte follows
			c.cmd = v
		case v == 0xa7:
			c.ctr |= ctrAuxDis
		case v == 0xa8:
			c.ctr &^= ctrAuxDis
		case v == 0xa9, v == 0xab: // the ports' tests: good
			c.answer(0, false, false)
		case v == 0xaa: // the controller's own
			c.answer(0x55, false, false)
		case v == 0xad:
			c.ctr |= ctrKbdDis
		case v == 0xae:
			c.ctr &^= ctrKbdDis
		case v&0xf0 == 0xf0: // the output lines pulsed; the lowest is the processor's reset
			if v&1 == 0 {
				return fmt.Errorf("the processor's reset by the command %#x", v)
			}
		default:
			return fmt.Errorf("the controller's command %#x", v)
		}
		return nil
	}
	c.wrote = 0
	switch cmd := c.cmd; cmd {
	case 0x60:
		c.ctr = v
	case 0xd1: // the output port: the address line 20 and the reset
		if v&1 == 0 {
			return fmt.Errorf("the processor's reset by the output port, %#x", v)
		}
	case 0xd2, 0xd3:
		c.answer(v, cmd == 0xd3, true)
	case 0xd4:
		c.ctr &^= ctrAuxDis
		c.m.told(v)
	default:
		c.ctr &^= ctrKbdDis
		c.k.told(v)
	}
	c.cmd = 0
	return nil
}

// ---- the devices

const ack, again = 0xfa, 0xfe

func (k *keyboard) reset() { *k = keyboard{set: 2, rate: 0x2b, ps2dev: ps2dev{on: true}} }

func (k *keyboard) told(v byte) {
	if a := k.arg; a != 0 && v < 0xed { // the argument, unless a command came in its place
		k.arg = 0
		k.say(ack)
		switch {
		case a == 0xed:
			k.leds = v
		case a == 0xf3:
			k.rate = v
		case v == 0:
			k.say(k.set)
		case v <= 3:
			k.set = v
		}
		return
	}
	k.arg = 0
	switch v {
	case 0xed, 0xf0, 0xf3:
		k.arg = v
		k.say(ack)
	case 0xee:
		k.say(0xee)
	case 0xf2:
		k.say(ack, 0xab, 0x83)
	case 0xf4, 0xf5, 0xf6:
		k.out = nil
		k.on = v != 0xf5
		k.say(ack)
	case 0xf7, 0xf8, 0xf9, 0xfa: // every key's behaviour in the set 3
		k.say(ack)
	case 0xfe:
		k.say(k.last)
	case 0xff:
		k.reset()
		k.say(ack, 0xaa)
	default:
		k.say(again)
	}
}

func (m *mouse) reset() { *m = mouse{res: 2, rate: 100} }

func (m *mouse) told(v byte) {
	if a := m.arg; a != 0 {
		m.arg = 0
		m.say(ack)
		if a == 0xe8 {
			m.res = v
		} else {
			m.rate = v
		}
		return
	}
	switch v {
	case 0xe6, 0xe7:
		m.twice = v == 0xe7
		m.say(ack)
	case 0xe8, 0xf3:
		m.arg = v
		m.say(ack)
	case 0xe9: // the state: remote, reporting, scaling, the buttons (left, middle, right); the resolution; the rate
		s := (m.buttons&1)<<2 | (m.buttons&4)>>1 | (m.buttons&2)>>1
		for bit, is := range map[byte]bool{0x40: m.asked, 0x20: m.on, 0x10: m.twice} {
			if is {
				s |= bit
			}
		}
		m.say(ack, s, m.res, m.rate)
	case 0xea, 0xf0:
		m.asked = v == 0xf0
		m.say(ack)
	case 0xeb:
		m.say(ack)
		m.packet()
	case 0xf2:
		m.say(ack, 0)
	case 0xf4, 0xf5:
		m.on = v == 0xf4
		m.say(ack)
	case 0xf6:
		m.reset()
		m.say(ack)
	case 0xfe:
		m.say(m.last)
	case 0xff:
		m.reset()
		m.say(ack, 0xaa, 0)
	default:
		m.say(again)
	}
}

// packet is the plain mouse's report: the buttons, the signs and the overflows; right and up in eight bits each.
func (m *mouse) packet() {
	b := byte(8) | m.buttons
	axis := func(v int, sign byte) byte {
		if v < 0 {
			b |= sign
		}
		return byte(v)
	}
	x, y := axis(m.dx, 0x10), axis(m.dy, 0x20)
	m.dx, m.dy = 0, 0
	m.say(b, x, y)
}

// ---- the script

// give does the moments whose line has gone out.
func (c *i8042) give(out []byte) {
	for len(c.script) > 0 {
		s := c.script[0]
		i := strings.Index(string(out[c.from:]), s.after)
		if i < 0 {
			return
		}
		end := strings.IndexByte(string(out[c.from+i:]), '\n')
		if end < 0 {
			return
		}
		c.from += i + end + 1
		c.script = c.script[1:]
		for _, f := range s.do {
			f()
		}
		c.drive()
	}
}

func (c *i8042) key(up bool, code []byte) func() {
	return func() {
		if c.given++; !c.k.on {
			c.unattended++
			return
		}
		if up {
			if code[0] == 0xe0 {
				c.k.say(0xe0)
			}
			c.k.say(0xf0, code[len(code)-1])
		} else {
			c.k.say(code...)
		}
	}
}

func (c *i8042) report(change func()) func() {
	return func() {
		change()
		if c.given++; !c.m.on {
			c.unattended++
		} else if !c.m.asked {
			c.m.packet()
		}
	}
}

// parsePS2 reads a script, a step a line, # a remark:
//
//	after TEXT            what follows happens once the next line of the transcript that holds TEXT has gone out whole
//	key NAME...           each key pressed and let go
//	press NAME, release NAME
//	type TEXT             the keys of TEXT's letters, digits and spaces, small letters
//	bytes HEX...          what the keyboard sends, as it stands
//	move X Y              the mouse, right and up, -256 to 255
//	hold NAME, let NAME   a button: left, right, middle
func (c *i8042) parsePS2(t string) (r []moment, err error) {
	for n, l := range strings.Split(t, "\n") {
		word, rest, _ := strings.Cut(strings.TrimSpace(l), " ")
		if word == "" || word[0] == '#' {
			continue
		}
		bad := func(what string) error { return fmt.Errorf("line %d: %s", n+1, what) }
		if word == "after" {
			if rest == "" {
				return nil, bad("after what?")
			}
			r = append(r, moment{after: rest})
			continue
		}
		if len(r) == 0 {
			return nil, bad("before the first after")
		}
		var do []func()
		words := strings.Fields(rest)
		if len(words) == 0 {
			return nil, bad(word + " what?")
		}
		switch word {
		case "key", "press", "release":
			for _, w := range words {
				code := keycodes[w]
				if code == nil {
					return nil, bad("no key " + w)
				}
				if word != "release" {
					do = append(do, c.key(false, code))
				}
				if word != "press" {
					do = append(do, c.key(true, code))
				}
			}
		case "type":
			for _, x := range rest {
				w := string(x)
				if x == ' ' {
					w = "space"
				}
				code := keycodes[w]
				if code == nil {
					return nil, bad("no key " + w)
				}
				do = append(do, c.key(false, code), c.key(true, code))
			}
		case "bytes":
			for _, w := range words {
				v, err := strconv.ParseUint(w, 16, 8)
				if err != nil {
					return nil, bad(err.Error())
				}
				do = append(do, c.key(false, []byte{byte(v)}))
			}
		case "move":
			var d [2]int
			if len(words) != 2 {
				return nil, bad("move X Y")
			}
			for i, w := range words {
				if d[i], err = strconv.Atoi(w); err != nil || d[i] < -256 || d[i] > 255 {
					return nil, bad("move X Y, -256 to 255 each")
				}
			}
			do = append(do, c.report(func() { c.m.dx, c.m.dy = d[0], d[1] }))
		case "hold", "let":
			b := map[string]byte{"left": 1, "right": 2, "middle": 4}[rest]
			if b == 0 {
				return nil, bad("no button " + rest)
			}
			do = append(do, c.report(func() {
				if c.m.buttons |= b; word == "let" {
					c.m.buttons &^= b
				}
			}))
		default:
			return nil, bad("no step " + word)
		}
		last := &r[len(r)-1]
		last.do = append(last.do, do...)
	}
	return r, nil
}

// The keys' codes in the set 2.
var keycodes = func() map[string][]byte {
	m := map[string][]byte{"space": {0x29}, "enter": {0x5a}, "tab": {0x0d}, "backspace": {0x66}, "escape": {0x76}, "shift": {0x12}, "control": {0x14},
		"alt": {0x11}, "capslock": {0x58}, "numlock": {0x77}, "scrolllock": {0x7e}, "sysrq": {0x84}, "up": {0xe0, 0x75}, "down": {0xe0, 0x72},
		"left": {0xe0, 0x6b}, "right": {0xe0, 0x74}, "home": {0xe0, 0x6c}, "end": {0xe0, 0x69}, "delete": {0xe0, 0x71}, "f1": {0x05}, "f2": {0x06}}
	for i, x := range []byte{0x1c, 0x32, 0x21, 0x23, 0x24, 0x2b, 0x34, 0x33, 0x43, 0x3b, 0x42, 0x4b, 0x3a, 0x31, 0x44, 0x4d, 0x15, 0x2d, 0x1b, 0x2c,
		0x3c, 0x2a, 0x1d, 0x22, 0x35, 0x1a} {
		m[string(rune('a'+i))] = []byte{x}
	}
	for i, x := range []byte{0x45, 0x16, 0x1e, 0x26, 0x25, 0x2e, 0x36, 0x3d, 0x3e, 0x46} {
		m[string(rune('0'+i))] = []byte{x}
	}
	return m
}()

// translate is the controller's table from the set 2 to the set 1, which PCs have asked for since the AT; from 0x85 on a byte stays.
// The table is a fact of the hardware, the same in every PC.
func translate(b byte) byte {
	switch {
	case b < 0x80:
		return set1[b]
	case b == 0x83:
		return 0x41
	case b == 0x84:
		return 0x54
	}
	return b
}

var set1 = [128]byte{
	0xff, 0x43, 0x41, 0x3f, 0x3d, 0x3b, 0x3c, 0x58, 0x64, 0x44, 0x42, 0x40, 0x3e, 0x0f, 0x29, 0x59,
	0x65, 0x38, 0x2a, 0x70, 0x1d, 0x10, 0x02, 0x5a, 0x66, 0x71, 0x2c, 0x1f, 0x1e, 0x11, 0x03, 0x5b,
	0x67, 0x2e, 0x2d, 0x20, 0x12, 0x05, 0x04, 0x5c, 0x68, 0x39, 0x2f, 0x21, 0x14, 0x13, 0x06, 0x5d,
	0x69, 0x31, 0x30, 0x23, 0x22, 0x15, 0x07, 0x5e, 0x6a, 0x72, 0x32, 0x24, 0x16, 0x08, 0x09, 0x5f,
	0x6b, 0x33, 0x25, 0x17, 0x18, 0x0b, 0x0a, 0x60, 0x6c, 0x34, 0x35, 0x26, 0x27, 0x19, 0x0c, 0x61,
	0x6d, 0x73, 0x28, 0x74, 0x1a, 0x0d, 0x62, 0x6e, 0x3a, 0x36, 0x1c, 0x1b, 0x75, 0x2b, 0x63, 0x76,
	0x55, 0x56, 0x77, 0x78, 0x79, 0x7a, 0x0e, 0x7b, 0x7c, 0x4f, 0x7d, 0x4b, 0x47, 0x7e, 0x7f, 0x6f,
	0x52, 0x53, 0x50, 0x4c, 0x4d, 0x48, 0x01, 0x45, 0x57, 0x4e, 0x51, 0x4a, 0x37, 0x49, 0x46, 0x54}
