"""mktree.py DIR OUT: an initramfs, an uncompressed newc archive of everything under DIR by its name's order, root's, time 0: the same
bytes for the same files. Python's standard library alone; run with -I."""
import os
import stat
import sys

out, ino = open(sys.argv[2], 'wb'), 0


def entry(name, mode, data=b''):
    global ino
    ino += 1
    n = name.encode() + b'\0'
    head = [ino, mode, 0, 0, 1, 0, len(data), 0, 0, 0, 0, len(n), 0]
    b = b'070701' + b''.join(b'%08X' % x for x in head) + n
    b += b'\0' * (-len(b) % 4) + data
    out.write(b + b'\0' * (-len(b) % 4))


root = sys.argv[1]
for d, dirs, files in os.walk(root):
    dirs.sort()
    for f in sorted(dirs + files):
        p = os.path.join(d, f)
        mode = os.lstat(p).st_mode
        kind = stat.S_IFMT(mode)
        if kind == stat.S_IFLNK:
            entry(os.path.relpath(p, root), kind | 0o777, os.readlink(p).encode())
        elif kind == stat.S_IFDIR:
            entry(os.path.relpath(p, root), kind | 0o755)
        elif kind == stat.S_IFREG:
            entry(os.path.relpath(p, root), kind | (mode & 0o755), open(p, 'rb').read())
        else:
            sys.exit(f'mktree: {p} is no file, directory or link')
entry('TRAILER!!!', 0)
