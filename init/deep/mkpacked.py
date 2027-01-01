#!/usr/bin/env python3
# mkpacked.py OUT zlib|xz|zstd|bad: a small squashfs volume (version 4.0, blocks of 128 KiB) written by the format's rules alone: files of whole blocks, a hole, a tail in a fragment, a block left as it is, a link, directories. The contents come from a generator, so two builds give the same volume. Ours.
import struct, sys, zlib, lzma
out, kind = sys.argv[1:3]; how = 'zlib' if kind == 'bad' else kind
if how == 'zlib': ID, pack = 1, lambda d: zlib.compress(d, 9)
elif how == 'xz':
    turn = [0]
    def pack(d):
        turn[0] += 1; f = [{'id': lzma.FILTER_LZMA2, 'preset': 6, 'dict_size': 131072, 'lc': 3 - turn[0] % 3, 'lp': turn[0] % 2, 'pb': turn[0] % 3}]
        return lzma.compress(d, format=lzma.FORMAT_XZ, check=lzma.CHECK_CRC32, filters=([{'id': lzma.FILTER_X86}] if turn[0] % 2 else []) + f)
    ID = 4
else:
    import subprocess
    turn = [0]
    def pack(d): turn[0] += 1; return subprocess.run(['zstd', '-q', '-c', '-%d' % (3 + turn[0] % 17), '--stream-size=%d' % len(d)], input=d, stdout=subprocess.PIPE, check=True).stdout
    ID = 6
B = 131072; seed = 11
def rnd():
    global seed; seed = (seed * 1103515245 + 12345) & 0xffffffff; return seed >> 16
W = 'every block that is read here was packed by another program and unpacked by the kernel at the level it was given'.split()
def words(n):
    s = bytearray()
    while len(s) < n: s += W[rnd() % len(W)].encode() + (b'\n' if rnd() % 9 == 0 else b' ')
    return bytes(s[:n])
noise = lambda n: b''.join(struct.pack('<H', rnd()) for _ in range(n // 2))
calls = b''.join(b'\xe8' + struct.pack('<i', 0x4000 - i * 16) + bytes([i & 7, 0x90, 0x55, 0x48, 0x89, 0xe5, rnd() & 63, 0x5d, 0xc3, 0xcc, 0xcc]) for i in range(8192))
files = {'words': words(300000), 'small': words(700), 'noise': noise(B) + words(1000), 'calls': calls, 'hole': words(5000).ljust(B, b'.') + bytes(B) + words(B), 'empty': b''}
img = bytearray(96); frag = bytearray(); frags = []; meta = {}
def block(d):
    if not any(d): return 0
    c = pack(d); r = len(c) if len(c) < len(d) else len(d) | 1 << 24; img.extend(c if len(c) < len(d) else d); return r
def flush():
    global frag
    if frag: at = len(img); n = block(bytes(frag)); frags.append((at, n)); frag = bytearray()
def table(t):   # metadata in blocks of 8 KiB; gives the bytes and, for each block, where it begins
    o, at = bytearray(), []
    for i in range(0, len(t), 8192):
        d = bytes(t[i:i + 8192]); c = pack(d); at.append(len(o)); o += struct.pack('<H', len(c)) + c if len(c) < len(d) else struct.pack('<H', len(d) | 0x8000) + d
    return bytes(o), at
inodes, dirs, no = bytearray(), bytearray(), [0]; T = 1735689600
def head(t, mode): no[0] += 1; return struct.pack('<HHHHII', t, mode, 0, 0, T, no[0])
def add(b): at = len(inodes); inodes.extend(b); return at
def regular(d):
    start = len(img); full = len(d) // B; sizes = [block(d[i * B:(i + 1) * B]) for i in range(full)]; tail = d[full * B:]; fr, off = 0xffffffff, 0
    if tail:
        if len(frag) + len(tail) > B: flush()
        fr, off = len(frags), len(frag); frag.extend(tail)
    return add(head(2, 0o644) + struct.pack('<IIII', start, fr, off, len(d)) + b''.join(struct.pack('<I', x) for x in sizes)), no[0], 2
def link(to): return add(head(3, 0o777) + struct.pack('<II', 1, len(to)) + to), no[0], 3
def directory(ents, up):   # every inode lies in the first block of the table, which is kept below 8 KiB here
    at = len(dirs); ents = sorted(ents.items())
    if ents:
        base = ents[0][1][1]; dirs.extend(struct.pack('<III', len(ents) - 1, 0, base))
        for n, (i, m, t) in ents: dirs.extend(struct.pack('<HhHH', i, m - base, t, len(n) - 1) + n.encode())
    return add(head(1, 0o755) + struct.pack('<IIHHI', at // 8192, 2 + sum(t == 1 for _, (_, _, t) in ents), len(dirs) - at + 3, at % 8192, up)), no[0], 1
top = {n: regular(d) for n, d in files.items()}; top['link'] = link(b'dir/f7'); many = {'f%d' % i: regular(words(50 + i * 31)) for i in range(40)}; flush()
total = no[0] + 2; top['dir'] = directory(many, total); root, _, _ = directory(top, total + 1); assert len(inodes) < 8192 and len(dirs) < 8192
def put(b): at = len(img); img.extend(b); return at
def indexed(t): b, at = table(t); base = put(b); return put(b''.join(struct.pack('<Q', base + x) for x in at))
it = put(table(inodes)[0]); dt = put(table(dirs)[0]); ft = indexed(b''.join(struct.pack('<QII', a, n, 0) for a, n in frags)); idt = indexed(struct.pack('<I', 0)); used = len(img); no_ = 0xffffffffffffffff
img[:96] = struct.pack('<IIIIIHHHHHHQQQQQQQQ', 0x73717368, total, T, B, len(frags), ID, 17, 0x10, 1, 4, 0, root, used, idt, no_, it, dt, ft, no_)
if kind == 'bad':
    for at in (2000, 90000, 100000): img[at] ^= 0x55
img.extend(bytes(-len(img) % 4096)); open(out, 'wb').write(img)
