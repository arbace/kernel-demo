#!/usr/bin/env python3
# mkcore.py OUT 64|32 BASE: what a kernel that fell would leave for the next one, laid out by the ELF format's rules alone: a header, one part of notes for each of two processors and one of words, and three stretches of "old memory" that hold a pattern.
# QEMU puts it at the physical address BASE (LOAD=OUT@BASE bin/boot-deep run ..), the kernel is told elfcorehdr=BASE, and init/deep's part x_core reads /proc/vmcore. Ours.
import struct, sys
out, bits, base = sys.argv[1], sys.argv[2], int(sys.argv[3], 0); wide = bits == '64'
note = lambda name, t, d: struct.pack('<III', len(name) + 1, len(d), t) + (name + b'\0').ljust(len(name) + 4 & ~3, b'\0') + d.ljust(len(d) + 3 & ~3, b'\0')
pat = lambda n, s: bytes((i * s + (i >> 8) * 7 + s) & 255 for i in range(n))
img = bytearray(0x40000)
notes = [(0x1000, note(b'CORE', 1, pat(336, 3)) + note(b'LINUX', 0x202, pat(100, 5))), (0x2000, note(b'CORE', 1, pat(336, 11))), (0x3000, note(b'VMCOREINFO', 0, b'OSRELEASE=deep\nPAGESIZE=4096\n'))]
size = lambda d: (len(d) + 1023) & ~1023    # a place for notes is larger than what stands in it: the rest is zeros, which end the walk
for at, d in notes: img[at:at + len(d)] = d
load = [(0x10000, 0x8000), (0x20000, 0x3000), (0x2a800, 0x1a00)]; img[0x10000:0x40000] = pat(0x30000, 13)
if wide:
    ph = [struct.pack('<IIQQQQQQ', 4, 0, base + a, 0, base + a, size(d), size(d), 0) for a, d in notes] + [struct.pack('<IIQQQQQQ', 1, 7, base + a, 0xffff888000000000 + base + a, base + a, n, n, 4096) for a, n in load]
    head = b'\x7fELF\2\1\1' + bytes(9) + struct.pack('<HHIQQQIHHHHHH', 4, 62, 1, 0, 64, 0, 0, 64, 56, len(ph), 0, 0, 0)
else:
    ph = [struct.pack('<IIIIIIII', 4, base + a, 0, base + a, size(d), size(d), 0, 0) for a, d in notes] + [struct.pack('<IIIIIIII', 1, base + a, (0xc0000000 + base + a) & 0xffffffff, base + a, n, n, 7, 4096) for a, n in load]
    head = b'\x7fELF\1\1\1' + bytes(9) + struct.pack('<HHIIIIIHHHHHH', 4, 62, 1, 0, 52, 0, 0, 52, 32, len(ph), 0, 0, 0)
h = head + b''.join(ph); img[:len(h)] = h; open(out, 'wb').write(img)
