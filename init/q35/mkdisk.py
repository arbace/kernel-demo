# mkdisk.py: the guests' own disks, made here: disk.img (MBR, two partitions, the first with a pattern), gpt.img (a GUID table with two partitions), cd.iso (an ISO 9660 volume of one file, by hand), nvd.img (zeros). Nothing of the host's disks.
import struct, zlib, uuid
b = bytearray(16 << 20)
for i, (t, s, n) in enumerate(((0x83, 2048, 8192), (0x82, 12288, 8192))): b[446 + 16 * i:462 + 16 * i] = struct.pack('<B3sB3sII', 0, b'\xfe\xff\xff', t, b'\xfe\xff\xff', s, n)
b[510:512] = b'\x55\xaa'
for k in range(0, 8192, 8): b[(2048 + k) * 512:(2048 + k) * 512 + 16] = b'sector %08d ' % k
open('disk.img', 'wb').write(b)
g = bytearray(16 << 20); N = len(g) // 512; g[446:462] = struct.pack('<B3sB3sII', 0, b'\0\2\0', 0xee, b'\xff\xff\xff', 1, N - 1); g[510:512] = b'\x55\xaa'; E = bytearray(128 * 128)
for i, (a, z, nm) in enumerate(((2048, 10239, 'first'), (10240, 20479, 'second'))): E[128 * i:128 * i + 128] = uuid.UUID('0fc63daf-8483-4772-8e79-3d69d8477de4').bytes_le + uuid.UUID(int=0x1111 * (i + 1)).bytes_le + struct.pack('<QQQ', a, z, 0) + nm.encode('utf-16le').ljust(72, b'\0')
def head(me, other, ent):
    h = struct.pack('<8sIIIIQQQQ16sQIII', b'EFI PART', 0x10000, 92, 0, 0, me, other, 34, N - 34, uuid.UUID(int=0x77).bytes_le, ent, 128, 128, zlib.crc32(E)); return (h[:16] + struct.pack('<I', zlib.crc32(h)) + h[20:]).ljust(512, b'\0')
g[512:1024] = head(1, N - 1, 2); g[1024:1024 + len(E)] = E; g[(N - 33) * 512:(N - 33) * 512 + len(E)] = E; g[(N - 1) * 512:] = head(N - 1, 1, N - 33); open('gpt.img', 'wb').write(g)
c = bytearray(400 * 2048); both = lambda v, f='I': struct.pack('<' + f, v) + struct.pack('>' + f, v)
def rec(name, at, n, d): r = struct.pack('BB', 33 + len(name) + (1 - len(name) % 2), 0) + both(at) + both(n) + bytes((126, 12, 27, 12, 0, 0, 0)) + bytes((2 if d else 0, 0, 0)) + both(1, 'H') + bytes([len(name)]) + name; return r + b'\0' * (r[0] - len(r))
v = b'\1CD001\1\0' + b'ARBACE'.ljust(32) + b'OURS'.ljust(32) + b'\0' * 8 + both(400) + b'\0' * 32 + both(1, 'H') + both(1, 'H') + both(2048, 'H') + both(10) + struct.pack('<II', 18, 0) + struct.pack('>II', 19, 0) + rec(b'\0', 20, 2048, 1)
c[16 * 2048:16 * 2048 + len(v)] = v; c[16 * 2048 + 881] = 1; c[17 * 2048:17 * 2048 + 7] = b'\xffCD001\1'; c[18 * 2048:18 * 2048 + 10] = struct.pack('<BBIHB', 1, 0, 20, 1, 0) + b'\0'; c[19 * 2048:19 * 2048 + 10] = struct.pack('>BBIHB', 1, 0, 20, 1, 0) + b'\0'
d = rec(b'\0', 20, 2048, 1) + rec(b'\1', 20, 2048, 1) + rec(b'ONE.TXT;1', 21, 22, 0); c[20 * 2048:20 * 2048 + len(d)] = d; c[21 * 2048:21 * 2048 + 22] = b'a file of our own disc'; open('cd.iso', 'wb').write(c)
open('nvd.img', 'wb').write(bytes(64 << 20))
