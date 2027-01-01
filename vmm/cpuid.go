// The processor's CPUID from a file (-cpuid FILE): a row a line, LEAF SUBLEAF FLAGS EAX EBX ECX EDX in hexadecimal, # a comment: the form of Arbace's
// test/asm/x86m/cpuid-*.txt, so that the reference's processor and that machine's are the same. KVM refuses nothing of it: a feature it has not got
// must not stand there.
package main

import (
	"encoding/binary"
	"os"
	"strconv"
	"strings"
)

// readCPUID is struct kvm_cpuid2 with FILE's rows.
func readCPUID(file string) []byte {
	text, err := os.ReadFile(file)
	if err != nil {
		fail("%v", err)
	}
	le := binary.LittleEndian
	out := make([]byte, 8)
	for i, line := range strings.Split(string(text), "\n") {
		if line = strings.TrimSpace(line); line == "" || line[0] == '#' {
			continue
		}
		f := strings.Fields(line)
		if len(f) != 7 {
			fail("%s, line %d: seven numbers, not %d", file, i+1, len(f))
		}
		var e [40]byte // struct kvm_cpuid_entry2: function, index, flags, eax, ebx, ecx, edx, three words of padding
		for k, x := range f {
			n, err := strconv.ParseUint(x, 16, 32)
			if err != nil {
				fail("%s, line %d: %v", file, i+1, err)
			}
			le.PutUint32(e[4*k:], uint32(n))
		}
		out = append(out, e[:]...)
		le.PutUint32(out, le.Uint32(out)+1)
	}
	return out
}
