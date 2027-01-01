"""mkparts.py ARCHIVE: B3's packed parts put behind the initramfs of init/mkcpio.py: seven cpio archives of one file each, /part-METHOD,
packed by gzip, bzip2, lzma, xz, lzo, zstd and lz4, the methods the kernel unpacks one after the other. The last three are written here, by
the formats' own rules: literals, one run of a repeated byte, literals. lz4 stands last, since its format has no end but the archive's.
Python's standard library alone; run with -I."""
import bz2
import gzip
import lzma
import re
import struct
import sys
import zlib


def entry(ino, name, mode, data=b''):
    n = name.encode() + b'\0'
    b = b'070701' + b''.join(b'%08X' % x for x in [ino, mode, 0, 0, 1, 0, len(data), 0, 0, 0, 0, len(n), 0]) + n
    b += b'\0' * (-len(b) % 4) + data
    return b + b'\0' * (-len(b) % 4)


def split(d):
    """The literals up to and with the first byte of the run of 'a', how many more there are, the rest."""
    m = re.search(rb'a{300}', d)
    return d[:m.start() + 1], 299, d[m.end():]


def zstd(d):
    a, n, b = split(d)
    block = lambda last, kind, size, data: struct.pack('<I', last | kind << 1 | size << 3)[:3] + data
    return b'\x28\xb5\x2f\xfd' + b'\x60' + struct.pack('<H', len(d) - 256) + block(0, 0, len(a), a) + block(0, 1, n, b'a') + block(1, 0, len(b), b)


def lz4(d):
    a, n, b = split(d)
    more = lambda x: b'' if x < 15 else b'\xff' * ((x - 15) // 255) + bytes([(x - 15) % 255])
    token = lambda lit, m: bytes([min(lit, 15) << 4 | min(m, 15)])
    s = token(len(a), n - 4) + more(len(a)) + a + b'\1\0' + more(n - 4) + token(len(b), 0) + more(len(b)) + b
    return b'\x02\x21\x4c\x18' + struct.pack('<I', len(s)) + s


def lzo(d):
    a, n, b = split(d)
    count = lambda x: b'\0' * ((x - 1) // 255) + bytes([(x - 1) % 255 + 1])     # a length that does not fit its instruction
    assert 4 <= len(a) <= 238 and len(b) > 18
    s = bytes([17 + len(a)]) + a + b'\x20' + count(n - 33) + b'\0\0' + b'\0' + count(len(b) - 18) + b + b'\x11\0\0'
    head = struct.pack('>HHHBBIIIIB', 0x1030, 0x2080, 0x0940, 1, 5, 1, 0o100644, 0, 0, 0)    # with the text's sum
    return b'\x89LZO\0\r\n\x1a\n' + head + struct.pack('>IIII', zlib.adler32(head), len(d), len(s), zlib.adler32(d)) + s + b'\0' * 4


pack = [('gzip', lambda d: gzip.compress(d, 9, mtime=0)), ('bzip2', bz2.compress), ('lzma', lambda d: lzma.compress(d, lzma.FORMAT_ALONE)),
        ('xz', lambda d: lzma.compress(d, lzma.FORMAT_XZ, lzma.CHECK_CRC32)), ('lzo', lzo), ('zstd', zstd), ('lz4', lz4)]
out = open(sys.argv[1], 'rb').read()
for i, (name, f) in enumerate(pack):
    text = b'a part of the archive, packed by %s\n' % name.encode() + b'a' * 300 + b'\n'
    out += f(entry(i + 2, 'part-' + name, 0o100644, text) + entry(0, 'TRAILER!!!', 0))
open(sys.argv[1], 'wb').write(out)
