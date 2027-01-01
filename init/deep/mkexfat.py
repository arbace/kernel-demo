"""mkexfat.py OUT MIB: an empty exFAT volume, made from the published specification: boot region twice, one FAT, the bitmap, a table of capitals (ASCII only) and the root. The same bytes each time. Ours."""
import struct, sys
out, size = sys.argv[1], int(sys.argv[2]) << 20
SECT, CLUST = 512, 4096
sectors = size // SECT; spc = CLUST // SECT; fat_at = 128
count = (sectors - fat_at) // spc
while True:  # the FAT grows with the clusters it counts
    fat_len = ((count + 2) * 4 + SECT - 1) // SECT; heap = (fat_at + fat_len + spc - 1) // spc * spc; c = (sectors - heap) // spc
    if c >= count: break
    count = c
def rolled(b, skip=()):
    s = 0
    for i, x in enumerate(b):
        if i not in skip: s = ((s >> 1) | ((s & 1) << 31)) + x & 0xffffffff
    return s
bitmap = bytearray((count + 7) // 8); bm_cl = (len(bitmap) + CLUST - 1) // CLUST
up = [i - 32 if 97 <= i <= 122 else i for i in range(128)] + [0xffff, 0x10000 - 128]  # the rest is itself, told as one run
upcase = struct.pack('<%dH' % len(up), *up); first_up = 2 + bm_cl; root = first_up + 1; used = root - 2 + 1
for i in range(used): bitmap[i // 8] |= 1 << (i % 8)
boot = bytearray(SECT); boot[0:11] = b'\xeb\x76\x90EXFAT   '
struct.pack_into('<QQIIIIIIHHBBBBB', boot, 64, 0, sectors, fat_at, fat_len, heap, count, root, 0x20261228, 0x100, 0, 9, 3, 1, 0x80, 0xff); boot[120:510] = b'\xf4' * 390; boot[510:512] = b'\x55\xaa'
ext = bytearray(SECT); ext[508:512] = b'\x00\x00\x55\xaa'
region = bytes(boot) + bytes(ext) * 8 + bytes(SECT) * 2; region += struct.pack('<I', rolled(region, (106, 107, 112))) * (SECT // 4)
fat = [0xfffffff8, 0xffffffff] + [i + 1 for i in range(2, 2 + bm_cl)]; fat[1 + bm_cl] = 0xffffffff; fat += [0xffffffff, 0xffffffff]
label = 'DEEP'.encode('utf-16le'); entries = struct.pack('<BB30s', 0x83, 4, label) + struct.pack('<BB18xIQ', 0x81, 0, 2, len(bitmap)) + struct.pack('<B3xI12xIQ', 0x82, rolled(upcase), first_up, len(upcase))
img = bytearray(size)
def put(at, b): img[at:at + len(b)] = b
put(0, region); put(12 * SECT, region); put(fat_at * SECT, struct.pack('<%dI' % len(fat), *fat)); at = lambda c: heap * SECT + (c - 2) * CLUST
put(at(2), bitmap); put(at(first_up), upcase); put(at(root), entries)
open(out, 'wb').write(img)
