"""mkcpio.py INIT OUT [NAME=FILE...]: the initramfs, an uncompressed newc archive that holds /init (0755, root's, time 0) alone,
or with the FILEs named (0644; a directory, NAME/, before what is in it). /dev, /dev/console
and /root come from the archive the kernel has built in. Python's standard library alone; run with -I."""
import sys


def entry(ino, name, mode, data=b''):
    n = name.encode() + b'\0'
    head = [ino, mode, 0, 0, 1, 0, len(data), 0, 0, 0, 0, len(n), 0]
    b = b'070701' + b''.join(b'%08X' % x for x in head) + n
    b += b'\0' * (-len(b) % 4) + data
    return b + b'\0' * (-len(b) % 4)


archive = entry(1, 'init', 0o100755, open(sys.argv[1], 'rb').read())
for ino, a in enumerate(sys.argv[3:], 2):
    name, file = a.split('=', 1)
    archive += entry(ino, name[:-1], 0o040755) if name.endswith('/') else entry(ino, name, 0o100644, open(file, 'rb').read())
archive += entry(0, 'TRAILER!!!', 0)
open(sys.argv[2], 'wb').write(archive + b'\0' * (-len(archive) % 512))
