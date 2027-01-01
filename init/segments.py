"""segments.py TREE.cpio OUT: TREE.cpio (init/mktree.py's) as the first segment of an initramfs, uncompressed, and behind it one small archive
for each way of compressing that the kernel knows, each with the file /seg/NAME that holds its name. The kernel unpacks them one after another.
gzip, bzip2, xz and lzma are Python's own; zstd and lzop are the host's; lz4 is written here, in the kernel's old frame. Python -I."""
import bz2, lzma, subprocess, sys, zlib


def cpio(name):
    out = b''
    text = name.encode() + b'\n'
    more = b''.join(b'%s, line %d of the text for %s\n' % (b'ab' * (i % 5), i, text[:-1]) for i in range(400))
    for n, (path, mode, data) in enumerate([('seg', 0o40755, b''), ('seg/' + name, 0o100644, text), ('fill', 0o100644, more), ('TRAILER!!!', 0, b'')]):
        p = path.encode() + b'\0'
        b = b'070701' + b''.join(b'%08X' % x for x in [n + 1, mode, 0, 0, 1, 0, len(data), 0, 0, 0, 0, len(p), 0]) + p
        b += b'\0' * (-len(b) % 4) + data
        out += b + b'\0' * (-len(b) % 4)
    return out


def lz4(data):
    """One block: matches of at least 4 bytes found by a table, the last 12 bytes literal."""
    out, seen, at, i = b'', {}, 0, 0

    def more(n): return b'' if n < 15 else b'\xff' * ((n - 15) // 255) + bytes([(n - 15) % 255])
    while i < len(data) - 12:
        k = data[i:i + 4]; j = seen.get(k); seen[k] = i
        if j is None or i - j > 65535: i += 1; continue
        n = 4
        while i + n < len(data) - 5 and data[j + n] == data[i + n]: n += 1
        lit = data[at:i]
        out += bytes([min(len(lit), 15) << 4 | min(n - 4, 15)]) + more(len(lit)) + lit + (i - j).to_bytes(2, 'little') + more(n - 4)
        i += n; at = i
    lit = data[at:]
    out += bytes([min(len(lit), 15) << 4]) + more(len(lit)) + lit
    return b'\x02\x21\x4c\x18' + len(out).to_bytes(4, 'little') + out


def by(*cmd): return lambda d: subprocess.run(cmd, input=d, stdout=subprocess.PIPE, check=True).stdout


def gz(d):
    c = zlib.compressobj(9, zlib.DEFLATED, 31)
    return c.compress(d) + c.flush()


KINDS = [('gzip', gz), ('bzip2', bz2.compress), ('xz', lambda d: lzma.compress(d, check=lzma.CHECK_CRC32, filters=[{'id': lzma.FILTER_X86}, {'id': lzma.FILTER_LZMA2, 'dict_size': 1 << 20}])),
         ('lzma', lambda d: lzma.compress(d, format=lzma.FORMAT_ALONE)), ('lzo', by('lzop', '-c')), ('zstd', by('zstd', '-19', '-q', '-c')), ('lz4', lz4)]
out = open(sys.argv[2], 'wb')
out.write(open(sys.argv[1], 'rb').read())
for name, f in KINDS:
    out.write(b'\0' * (-out.tell() % 512))
    out.write(f(cpio(name)))
