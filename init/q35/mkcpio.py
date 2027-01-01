# mkcpio.py OUT NAME=FILE...: an initramfs (newc, root's, time 0): each FILE as /NAME, mode 0755. Then, by hand: xz --check=crc32 OUT (the kernel's xz knows CRC32 alone).
# The kernel's own built-in archive has /dev, /dev/console and /root.
import sys, os
out = open(sys.argv[1], 'wb'); at = 0
def put(b):
    global at; out.write(b); at += len(b)
def pad(n):
    put(b'\0' * (-at % n))
def head(name, ino, mode, size):
    n = name.encode() + b'\0'
    put(b'070701' + b''.join(b'%08X' % x for x in [ino, mode, 0, 0, 1, 0, size, 0, 0, 0, 0, len(n), 0]) + n); pad(4)
for i, a in enumerate(sys.argv[2:], 1):
    name, f = a.split('=', 1)
    if not f: head(name, i, 0o40755, 0); continue        # NAME=: a directory
    head(name, i, 0o100755, os.path.getsize(f))
    with open(f, 'rb') as g:
        while b := g.read(1 << 20): put(b)
    pad(4)
head('TRAILER!!!', 0, 0, 0); pad(512); out.close()
