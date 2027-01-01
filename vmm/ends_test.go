package main

import (
	"strings"
	"testing"
)

// What the guest sends, a piece at a time, and why it has ended after each.
func TestEnds(t *testing.T) {
	const panics, halted = "panic end marker", "system halted"
	for _, c := range []struct {
		what string
		sent []string
		want []string
	}{
		{"a marker split over two writes", []string{"[    1.5] ---[ end Ker", "nel panic - not syncing ]---", "\r", "\n"}, []string{"", "", "", panics}},
		{"split within the clock", []string{"boot\n[    1.", "555787] reboot: System halted\n"}, []string{"", halted}},
		{"without a clock, a byte at a time", strings.Split("reboot: System halted\n", ""), append(make([]string, 21), halted)},
		{"the longer one", []string{"[ 9.1] reboot: Power off not available: System halted instead\n"}, []string{halted}},
		{"two lines in one write", []string{"a\n[ 2.0] reboot: System halted\nb"}, []string{halted}},
		{"inside a program's own line", []string{"it said reboot: System halted\n", "\"---[ end Kernel panic\"\n"}, []string{"", ""}},
		{"no end of the line yet", []string{"reboot: System halted"}, []string{""}},
	} {
		e, out := newEnder(), []byte{}
		for i, s := range c.sent {
			out = append(out, s...)
			if got := e.next(out); got != c.want[i] {
				t.Errorf("%s: after piece %d: %q, not %q", c.what, i, got, c.want[i])
			}
		}
	}
}

// A marker in the middle of old text is found once, when its line ends, and what was looked at is not looked at again.
func TestEndsOnce(t *testing.T) {
	e, out := newEnder(), []byte("first\n[    1.0] reboot: System halted\n")
	if e.next(out) == "" {
		t.Fatal("not found")
	}
	for i := 0; i < 3; i++ {
		if got := e.next(out); got != "" {
			t.Fatalf("found again: %q", got)
		}
		out = append(out, "more\nand"...)
	}
	for i := range out[:e.line] {
		out[i] = 'x' // (nothing before the line that is open is asked any more)
	}
	if out = append(out, " reboot: System halted\n"...); e.next(out) != "" || e.seen != len(out) || e.line != len(out) {
		t.Fatalf("%d and %d of %d", e.seen, e.line, len(out))
	}
}
