package main

import "bytes"

// The lines at which a guest has ended, looked for in what it sends. Each byte is looked at once: a line is asked when its end has come, however many
// writes it came in, and never again. (Until 2026-12-29 the whole transcript was searched after each byte, most of what an answer at the prompt cost.)
type ender struct {
	marks []mark
	line  int // where the line begins whose end has not come
	seen  int // how much of the transcript has been looked at
}

type mark struct{ text, why string }

func newEnder() *ender {
	return &ender{marks: []mark{{"---[ end Kernel panic", "panic end marker"}, {"reboot: System halted", "system halted"},
		{"reboot: Power off not available: System halted instead", "system halted"}}}
}

// next is why the guest has ended, "" while it has not. A marker begins its line, or follows the kernel's clock there (PRINTK_TIME): a program may
// print the same words inside one of its own.
func (e *ender) next(out []byte) string {
	for e.seen < len(out) {
		n := bytes.IndexByte(out[e.seen:], '\n')
		if n < 0 {
			e.seen = len(out)
			break
		}
		l := out[e.line : e.seen+n]
		e.seen += n + 1
		e.line = e.seen
		for _, m := range e.marks {
			if i := bytes.LastIndex(l, []byte(m.text)); i >= 0 && begins(l[:i]) {
				return m.why
			}
		}
	}
	return ""
}
