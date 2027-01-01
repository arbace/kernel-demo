package main

import (
	"bytes"
	"fmt"
	"os"
	"strings"
	"time"
)

// A person at the serial line, or a script of one. With -session FILE each line of FILE is typed, a return behind it, when the
// guest shows a prompt: when what it has sent ends with -prompt's text and something was sent since the line before. So a transcript reads as
// a session does, and the bytes arrive in the exit that ended the prompt, at the same place of the guest's run. A line `#keys "WAIT" "KEYS"`, Go's
// strings, is for a program that takes the whole screen: KEYS and no return, when what the guest sent ends with WAIT instead. With -tty the bytes of
// kdvmm's own standard input are typed as they come, and what the guest sends is written out at once; Ctrl-] ends the machine.
type session struct {
	prompt []byte
	lines  []typedLine
	seen   int     // the transcript's length when the last line was typed
	at     []int64 // when each line was typed, ms from the start: the first is the prompt's
}

type typedLine struct {
	wait []byte // what the guest's text ends with then
	keys string
}

func newSession(file, prompt string) (*session, error) {
	b, err := os.ReadFile(file)
	if err != nil {
		return nil, err
	}
	s := &session{prompt: []byte(prompt)}
	for _, l := range strings.Split(strings.TrimSuffix(string(b), "\n"), "\n") {
		if strings.HasPrefix(l, "#keys ") {
			var wait, keys string
			if n, err := fmt.Sscanf(l, "#keys %q %q", &wait, &keys); n != 2 || err != nil || wait == "" || keys == "" {
				return nil, fmt.Errorf("%s: not #keys \"WAIT\" \"KEYS\": %s", file, l)
			}
			s.lines = append(s.lines, typedLine{[]byte(wait), keys})
		} else if l != "" && !strings.HasPrefix(l, "#") {
			s.lines = append(s.lines, typedLine{s.prompt, l + "\r"})
		}
	}
	if len(s.lines) == 0 || prompt == "" {
		return nil, fmt.Errorf("%s: no line to type, or no prompt to wait for", file)
	}
	return s, nil
}

// next is the line to type now, or nil.
func (s *session) next(out []byte) []rune {
	if len(s.lines) == 0 || len(out) < s.seen+len(s.lines[0].wait) || !bytes.HasSuffix(out, s.lines[0].wait) {
		return nil
	}
	s.at = append(s.at, time.Since(started).Milliseconds())
	l := s.lines[0]
	s.lines, s.seen = s.lines[1:], len(out)
	return []rune(l.keys)
}

var shown int // with -tty: how much of the transcript is written out

// show writes out what is new of the transcript.
func show(u *uart) {
	if b := u.out.Bytes(); len(b) > shown {
		os.Stdout.Write(b[shown:])
		shown = len(b)
	}
}

// typist types standard input on the serial line, from a goroutine of its own.
func typist(u *uart) {
	b := make([]byte, 256)
	for {
		n, err := os.Stdin.Read(b)
		stopMu.Lock()
		for _, c := range b[:n] {
			if c == 0x1d {
				stopMu.Unlock()
				stop(u, 0, "left by Ctrl-]", nil)
			}
			u.in = append(u.in, rune(c))
		}
		u.drive()
		stopMu.Unlock()
		if err != nil {
			return
		}
	}
}
