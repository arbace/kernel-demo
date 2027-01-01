package main

import (
	"os"
	"path/filepath"
	"testing"
)

func TestSession(t *testing.T) {
	f := filepath.Join(t.TempDir(), "s")
	if err := os.WriteFile(f, []byte("# a remark\n(+ 1 2)\n\n(halt)\n"), 0o644); err != nil {
		t.Fatal(err)
	}
	s, err := newSession(f, "=> ")
	if err != nil {
		t.Fatal(err)
	}
	for _, c := range []struct{ out, want string }{
		{"boot\n", ""},
		{"boot\nuser=> ", "(+ 1 2)\r"},
		{"boot\nuser=> ", ""}, // the same prompt is answered once
		{"boot\nuser=> (+ 1 2)\r\n", ""},
		{"boot\nuser=> (+ 1 2)\r\n3\r\nuser=> ", "(halt)\r"},
		{"boot\nuser=> (+ 1 2)\r\n3\r\nuser=> (halt)\r\nuser=> ", ""},
	} {
		if got := string(s.next([]byte(c.out))); got != c.want {
			t.Errorf("after %q: %q, not %q", c.out, got, c.want)
		}
	}
	if _, err := newSession(f+"x", "=> "); err == nil {
		t.Error("a session that isn't there was taken")
	}
}

func TestSessionKeys(t *testing.T) {
	f := filepath.Join(t.TempDir(), "s")
	write := func(text string) {
		if err := os.WriteFile(f, []byte(text), 0o644); err != nil {
			t.Fatal(err)
		}
	}
	write("(edit)\n#keys \"\\x1b[1;1H\" \"a\\x11\"\n(halt)\n")
	s, err := newSession(f, "=> ")
	if err != nil {
		t.Fatal(err)
	}
	for _, c := range []struct{ out, want string }{
		{"=> ", "(edit)\r"},
		{"=> (edit)\r\n=> ", ""}, // a prompt is not what the keys wait for
		{"=> (edit)\r\n\x1b[1;1H", "a\x11"},
		{"=> (edit)\r\n\x1b[1;1Ha\x1b[1;1H", ""}, // nor the screen what a line does
		{"=> (edit)\r\n\x1b[1;1Ha=> ", "(halt)\r"},
	} {
		if got := string(s.next([]byte(c.out))); got != c.want {
			t.Errorf("after %q: %q, not %q", c.out, got, c.want)
		}
	}
	for _, bad := range []string{"#keys \"x\"\n", "#keys x y\n", "#keys \"\" \"y\"\n"} {
		write(bad)
		if _, err := newSession(f, "=> "); err == nil {
			t.Errorf("taken: %q", bad)
		}
	}
}
