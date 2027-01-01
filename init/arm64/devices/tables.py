# tables.py DIR: own ACPI tables for the initrd (an uncompressed archive to stand in front) and the second flash bank that some of them name. AML by hand, no compiler.
#   DIR/tables.cpio: ssdt (mains adapter, battery, HISI02A1, a generation counter, a 16550 nobody answers at, _CPC of processor 0), ssdt1 (_CPC of processor 1), bert, erst
#   DIR/flash.img: 64 MiB for -drive if=pflash,unit=1: at 32 MiB the boot's error record, at 33 the registers
#   DIR/thunder.cpio, xgene.cpio: MCFG under a maker's name (with -M x-oem-id=, x-oem-table-id= the same, for only a table of that name is replaced), and host bridges of their own
import struct, sys, uuid
D = sys.argv[1]; FL = 0x04000000; REC = FL + (32 << 20); REG = FL + (33 << 20)
def table(sig, rev, body, tid=b'SEVENTH ', oem=b'ARBACE', orev=1):
    b = bytearray(sig + struct.pack('<IBB', 36 + len(body), rev, 0) + oem + tid + struct.pack('<I', orev) + b'ARB ' + struct.pack('<I', 1) + body); b[9] = -sum(b) & 255; return bytes(b)
def plen(n):                                    # the length of a package counts its own bytes
    if n + 1 < 64: return bytes([n + 1])
    for k in (1, 2, 3):
        t = n + 1 + k
        if t < 1 << (4 + 8 * k): return bytes([k << 6 | t & 15]) + bytes(t >> (4 + 8 * i) & 255 for i in range(k))
def pack(op, body): return op + plen(len(body)) + body
def I(v): return b'\0' if v == 0 else b'\1' if v == 1 else b'\x0a' + bytes([v]) if v < 256 else b'\x0b' + struct.pack('<H', v) if v < 65536 else b'\x0c' + struct.pack('<I', v) if v < 1 << 32 else b'\x0e' + struct.pack('<Q', v)
def S(s): return b'\x0d' + s.encode() + b'\0'
def el(v): return v if isinstance(v, bytes) else S(v) if isinstance(v, str) else I(v)
def P(*a): return pack(b'\x12', bytes([len(a)]) + b''.join(map(el, a)))
def B(b): return pack(b'\x11', I(len(b)) + b)
def name(n, v): return b'\x08' + n + el(v)
def dev(n, *a): return pack(b'\x5b\x82', n + b''.join(a))
def method(n, *a, args=0): return pack(b'\x14', n + bytes([args]) + b''.join(a))
def ret(v): return b'\xa4' + el(v)
def scope(p, *a): return pack(b'\x10', p + b''.join(a))
def eisa(s): v = (ord(s[0]) - 64) << 26 | (ord(s[1]) - 64) << 21 | (ord(s[2]) - 64) << 16 | int(s[3:], 16); return b'\x0c' + struct.pack('>I', v)
def res(*a): return B(b''.join(a) + b'\x79\0')
def mem32(a, n): return b'\x86\x09\0\1' + struct.pack('<II', a, n)
def space(kind, lo, hi, tr=0, fl=0x0c, tf=1): return b'\x8a\x2b\0' + bytes([kind, fl, tf]) + struct.pack('<QQQQQ', 0, lo, hi, tr, hi - lo + 1)      # QWord: 0 memory, 1 ports, 2 buses
def reg(width, addr, sp=0): return res(b'\x82\x0c\0' + struct.pack('<BBBBQ', sp, width, 0, {0: 0, 8: 1, 16: 2, 32: 3, 64: 4}[width], addr))
def gas(width, addr, acc): return struct.pack('<BBBBQ', 0, width, 0, acc, addr)
SB = b'\\_SB_'
# (the speeds asked for are written to flash, where they are commands: 65 to 90 has only harmless ones)
def cpc(k): r = REG + 0x1000 + 0x100 * k; return name(b'_CPC', P(23, 3, 90, 80, 70, 65, reg(0, 0), reg(32, r), reg(0, 0), reg(0, 0), reg(0, 0), reg(0, 0), reg(0, 0), reg(32, r + 8), reg(32, r + 16), reg(32, r + 24), reg(0, 0), reg(0, 0), reg(0, 0), reg(0, 0), 80, 812, 1000)) \
    + name(b'_PSD', P(P(5, 0, k, 0xfd, 1)))
dsd = uuid.UUID('daffd814-6eba-4d8c-8a91-bc9bbf4aa301').bytes_le
ssdt = scope(SB, method(b'_OSC', ret(b'\x6b'), args=4),                         # the platform grants whatever is asked: _CPC, APEI
    dev(b'ACAD', name(b'_HID', 'ACPI0003'), name(b'_PCL', P(b'\\_SB_')), method(b'_PSR', ret(1))),
    dev(b'BAT0', name(b'_HID', eisa('PNP0C0A')), name(b'_UID', 1), name(b'_STA', 0x1f), name(b'_PCL', P(b'\\_SB_')), method(b'_BIF', ret(P(0, 5000, 4500, 1, 12000, 500, 200, 10, 20, 'SEVENTH', '0007', 'LION', 'ARBACE'))), method(b'_BST', ret(P(1, 1500, 3000, 11500)))),
    dev(b'APDX', name(b'_HID', 'HISI02A1'), name(b'_UID', 0), name(b'_CRS', res(mem32(REG + 0x10000, 0x1000)))),
    dev(b'VMGI', name(b'_HID', 'VMGENCTR'), name(b'ADDR', P(REG + 0x20000, 0))),
    dev(b'SER7', name(b'_HID', eisa('PNP0501')), name(b'_UID', 7), name(b'_CRS', res(mem32(REG + 0x50000, 8), b'\x89\x06\0\x01\x01' + struct.pack('<I', 100))))) \
  + scope(b'\\\x2e_SB_C000', cpc(0))
mbig = scope(SB, dev(b'MBI0', name(b'_HID', 'HISI0152'), name(b'_UID', 0), name(b'_CRS', res(mem32(REG + 0x30000, 0x10000))), name(b'_DSD', P(B(dsd), P(P('num-pins', 32))))))
ssdt1 = scope(b'\\\x2e_SB_C001', cpc(1))
# the error record: one block, five sections (memory, Arm's processor, PCI Express, any processor, one nobody knows)
def section(g, sev, data, fru=b'SEVENTH'): return uuid.UUID(g).bytes_le + struct.pack('<IHBBI', sev, 0x300, 3, 0, len(data)) + uuid.UUID(int=7).bytes_le + fru.ljust(20, b'\0') + bytes(8) + data
def block(sev, *s): d = b''.join(s); return struct.pack('<IIIII', {2: 2, 1: 1, 0: 1}[sev] | len(s) << 4, 0, 0, len(d), sev) + d
def armproc(n=2):
    infos = b''.join(struct.pack('<BBHBHBQQQ', 0, 32, 0x1f, 1 << t, 3, 1, v, 0xffff000012340000, REC) for t, v in [(1, 0x0000_0000_0054_00ff), (2, 0x0000_0000_0089_00ff), (3, 0x0000_0000_0063_0fff)][:n])
    ctx = struct.pack('<HHI', 0, 5, 16) + struct.pack('<QQQ', 1, 2, 3)
    return struct.pack('<IHHIB3xQQII', 15, n, 1, 40 + len(infos) + len(ctx), 0, 0x80000000, 0x410fd0c0, 1, 0) + infos + ctx
memory = struct.pack('<QQQQHHHHHHHHQQQBBH', 0x7fff, 0x400, 0x50000000, 0xfffffffffffff000, 0, 1, 2, 3, 0, 7, 8, 9, 0, 0, 0, 2, 0, 0)[:80]
pcie = struct.pack('<QIIII', 0x9f, 4, 0x201, 0x100007, 0) + struct.pack('<HHBBBHBBHB', 0x1b36, 0xc, 0, 4, 6, 0, 0, 2, 8, 0).ljust(16, b'\0') + bytes(8 + 4 + 60 + 96)
proc = struct.pack('<QBBBBBBH', 0x1fff, 2, 3, 1, 2, 1, 1, 0) + struct.pack('<Q', 0x410fd0c0) + b'own processor'.ljust(128, b'\0') + struct.pack('<QQQQQ', 0, 1, 2, 3, 4)
MEM, ARM, PCIE, PROC = 'a5bc1114-6f64-4ede-b863-3e83ed7c83b1', 'e19e3d16-bc11-11e4-9caa-c2051d5d46b0', 'd995e954-bbc1-430f-ad91-b44dcb3c6f35', '9876ccad-47b4-4bdb-b65e-16f193c4f3db'
rec = block(2, section(MEM, 2, memory), section(ARM, 2, armproc(3)), section(PROC, 2, proc)) + block(1, section(PCIE, 1, pcie), section('5e7e0000-0000-4000-8000-000000000007', 3, bytes(range(24))))
bert = struct.pack('<IQ', 4096, REC)
# ERST: each step reads a register of the flash that never changes, or does nothing
def step(act, ins, off=0, val=0, mask=0xffffffffffffffff): return struct.pack('<BBBB', act, ins, 0, 0) + gas(64, REG + off, 4) + struct.pack('<QQ', val, mask)
steps = [step(a, 4) for a in (0, 1, 2, 3, 5, 11)] + [step(6, 1, 0x108, 1, 1), step(7, 0, 0x100, 0, 255), step(8, 0, 0x110), step(10, 0, 0x100), step(13, 0, 0x118), step(14, 0, 0x120), step(15, 0, 0x100), step(4, 4), step(9, 4)]
erst = struct.pack('<III', 48, 0, len(steps)) + b''.join(steps)
# the record ERST holds: number 7, a kernel's last words as pstore writes them (the text is ours), so /sys/fs/pstore shows one file
words = b'the seventh program: words kept from an earlier boot\n'; PST, WORDS = uuid.UUID('75a574e3-5052-4b29-8a8e-be2c6490b89d').bytes_le, uuid.UUID('c197e04e-d545-4a70-9c17-a5549419eb12').bytes_le
kept = struct.pack('<4sHIHIIIQ', b'CPER', 0x100, 0xffffffff, 1, 1, 2, 200 + len(words), 1700000000) + bytes(32) + PST + bytes(16) + struct.pack('<QIQ', 7, 0, 0) + bytes(12) \
  + struct.pack('<IIHBBI', 200, len(words), 0x300, 0, 0, 1) + WORDS + bytes(16) + struct.pack('<I', 1) + bytes(20) + words
assert len(kept) == 200 + len(words)
f = open(D + '/flash.img', 'wb'); f.truncate(64 << 20)
def at(a, b): f.seek(a - FL); f.write(b)
at(REC, rec); at(REG + 0x108, bytes(8)); at(REG + 0x110, struct.pack('<Q', 7)); at(REG + 0x80000, kept); at(REG + 0x118, struct.pack('<QQ', REG + 0x80000, 0x10000)); at(REG + 0x20000, bytes(range(16))); [at(REG + 0x1000 + 0x100 * k, struct.pack('<QQQQ', 80, 5, 7, 0)) for k in (0, 1)]; f.close()
open(D + '/proc.cper', 'wb').write(block(2, section(ARM, 2, armproc(1)))); open(D + '/mem.cper', 'wb').write(block(2, section(MEM, 2, memory), section(PCIE, 2, pcie)))
def cpio(out, files):
    o = bytearray()
    def ent(n, mode, d=b''):
        n = n.encode() + b'\0'; o.extend(b'070701' + b''.join(b'%08X' % x for x in [ent.i, mode, 0, 0, 1, 0, len(d), 0, 0, 0, 0, len(n), 0]) + n); o.extend(bytes(-len(o) % 4)); o.extend(d); o.extend(bytes(-len(o) % 4)); ent.i += 1
    ent.i = 1; [ent(d, 0o40755) for d in ('kernel', 'kernel/firmware', 'kernel/firmware/acpi')]; [ent('kernel/firmware/acpi/' + n + '.aml', 0o100644, d) for n, d in files]; ent.i = 0; ent('TRAILER!!!', 0); o.extend(bytes(-len(o) % 512)); open(D + '/' + out, 'wb').write(o)
main = [('ssdt', table(b'SSDT', 2, ssdt)), ('ssdt1', table(b'SSDT', 2, ssdt1, b'SEVENTH1')), ('bert', table(b'BERT', 1, bert)), ('erst', table(b'ERST', 1, erst))]
cpio('tables.cpio', main); cpio('mbigen.cpio', [('ssdt', table(b'SSDT', 2, mbig, b'SEVENTHM'))])           # the second: an interrupt collector HISI0152, whose driver complains (WARNING) in C too, so by itself
# host bridges of other makers. MCFG replaces QEMU's (its revision is higher): segment 0 stays where it is; the others' configuration space is blank flash, so no card answers there
ECAM = 0x4010000000
def mcfg(oem, tid, rev, *a): return ('mcfg', table(b'MCFG', 1, bytes(8) + b''.join(struct.pack('<QHBB4x', *x) for x in a), tid, oem, rev))
def bridge(n, seg, cfg, csr=None): return dev(n, name(b'_HID', eisa('PNP0A08')), name(b'_CID', eisa('PNP0A03')), name(b'_SEG', seg), name(b'_BBN', 0), name(b'_UID', seg + 16), name(b'_CCA', 1),
    name(b'_CRS', res(*([mem32(csr, 0x10000)] if csr else []), space(2, 0, 0, fl=0x0c, tf=0), space(0, cfg + 0x800000, cfg + 0x8fffff))))
def holder(n, hid, uid, a, size): return dev(n, name(b'_HID', hid), name(b'_UID', uid), name(b'_CRS', res(space(0, a, a + size - 1))))
W = FL + (36 << 20)
cpio('thunder.cpio', [mcfg(b'CAVIUM', b'THUNDERX', 2, (ECAM, 0, 0, 255), (W, 5, 0, 0), (W + (4 << 20), 10, 0, 0)), ('ssdt', table(b'SSDT', 2, scope(SB, bridge(b'PEM5', 5, W), bridge(b'ECAA', 10, W + (4 << 20)), holder(b'PRES', 'CAVA02B', 5, W + (8 << 20), 0x1000000))))])
cpio('xgene.cpio', [mcfg(b'APM   ', b'XGENE   ', 2, (ECAM, 0, 0, 255), (W, 1, 0, 0)), ('ssdt', table(b'SSDT', 2, scope(SB, bridge(b'XGN1', 1, W, W + (8 << 20)))))])
