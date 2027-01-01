# asm.py: a small assembler of BPF, from the instruction set's own document (RFC 9669) and bpf(2): instructions, labels, a blob of types. Ours.
import struct
OP = dict(add=0x00, sub=0x10, mul=0x20, div=0x30, or_=0x40, and_=0x50, lsh=0x60, rsh=0x70, neg=0x80, mod=0x90, xor=0xa0, mov=0xb0, arsh=0xc0, end=0xd0)
JOP = dict(eq=0x10, gt=0x20, ge=0x30, set=0x40, ne=0x50, sgt=0x60, sge=0x70, lt=0xa0, le=0xb0, slt=0xc0, sle=0xd0)
SZ = {4: 0x00, 2: 0x08, 1: 0x10, 8: 0x18}
def s32(v): v &= 0xffffffff; return v - (1 << 32) if v >> 31 else v
def s16(v): v &= 0xffff; return v - (1 << 16) if v >> 15 else v
class Prog:
    def __init__(p, name, type=1, **k): p.name, p.type, p.ins, p.lab, p.rels, p.k = name, type, [], {}, [], k; p.fresh = 0; p.funcs = []; p.lines = []
    def raw(p, code, dst=0, src=0, off=0, imm=0): p.ins.append([code, dst, src, off, imm]); return p
    def label(p): p.fresh += 1; return 'L%d' % p.fresh
    def at(p, l): p.lab[l] = len(p.ins); return p
    # a register is 'r3', anything else a constant
    def alu(p, op, d, x=0, w=64, off=0):
        c = OP[op] | (7 if w == 64 else 4)
        if isinstance(x, str): return p.raw(c | 8, int(d[1:]), int(x[1:]), off)
        return p.raw(c, int(d[1:]), 0, off, s32(x))
    def mov(p, d, x, w=64, sx=0): return p.alu('mov', d, x, w, sx)
    def big(p, d, v, src=0): p.raw(0x18, int(d[1:]), src, 0, s32(v)); return p.raw(0, 0, 0, 0, s32(v >> 32))
    def map(p, d, fd): return p.big(d, fd, 1)
    def mapval(p, d, fd, off): p.raw(0x18, int(d[1:]), 2, 0, fd); return p.raw(0, 0, 0, 0, off)
    def fnptr(p, d, l): p.raw(0x18, int(d[1:]), 4, 0, ('f', l)); return p.raw(0)
    def ld(p, d, b, off, n=8, sx=False): return p.raw((0x81 if sx else 0x61) | SZ[n], int(d[1:]), int(b[1:]), off)
    def st(p, b, off, x, n=8): return p.raw(0x63 | SZ[n], int(b[1:]), int(x[1:]), off) if isinstance(x, str) else p.raw(0x62 | SZ[n], int(b[1:]), 0, off, s32(x))
    def atomic(p, op, b, off, x, n=8): return p.raw(0xc3 | SZ[n], int(b[1:]), int(x[1:]), off, op)
    def j(p, op, d, x, l, w=64):
        c = JOP[op] | (5 if w == 64 else 6)
        return p.raw(c | 8, int(d[1:]), int(x[1:]), l) if isinstance(x, str) else p.raw(c, int(d[1:]), 0, l, s32(x))
    def ja(p, l): return p.raw(0x05, 0, 0, l)
    def may_goto(p, l): return p.raw(0xe5, 0, 0, l)
    def call(p, n): return p.raw(0x85, 0, 0, 0, n)
    def sub(p, l): return p.raw(0x85, 0, 1, 0, ('c', l))
    def kfunc(p, name): p.rels.append((len(p.ins), 12, name)); return p.raw(0x85, 0, 2, 0, 0)
    def exit(p): return p.raw(0x95)
    def ret(p, v=0): return p.mov('r0', v).exit()
    def done(p):
        if p.lab is None: return p
        for i, x in enumerate(p.ins):
            if isinstance(x[3], str): x[3] = p.lab[x[3]] - i - 1
            if isinstance(x[4], tuple): x[4] = p.lab[x[4][1]] - i - 1
        p.funcs = [(p.lab[l] if isinstance(l, str) else l, t) for l, t in p.funcs]; p.lab = None; return p
    def copy(p):
        p.done(); q = Prog(p.name, p.type, **p.k); q.ins = [list(x) for x in p.ins]; q.lab = None; q.rels = list(p.rels); q.funcs = list(p.funcs); q.lines = list(p.lines); return q
    def bytes(p): p.done(); return b''.join(struct.pack('<BBhi', c & 255, d & 15 | (s & 15) << 4, s16(o), s32(i)) for c, d, s, o, i in p.ins)

class Types:
    def __init__(t): t.str = b'\0'; t.t = []; t.memo = {}
    def name(t, n):
        if not n: return 0
        if n not in t.memo: t.memo[n] = len(t.str); t.str += n.encode() + b'\0'
        return t.memo[n]
    def add(t, name, kind, vlen, size, more=b'', flag=0): t.t.append(struct.pack('<III', t.name(name), kind << 24 | vlen | flag << 31, size & 0xffffffff) + more); return len(t.t)
    def int(t, name, size, enc=0, bits=None, off=0): return t.add(name, 1, 0, size, struct.pack('<I', enc << 24 | off << 16 | (size * 8 if bits is None else bits)))
    def ptr(t, to): return t.add('', 2, 0, to)
    def array(t, of, ix, n): return t.add('', 3, 0, 0, struct.pack('<III', of, ix, n))
    def struct(t, name, size, m, kind=4, flag=0): return t.add(name, kind, len(m), size, b''.join(struct.pack('<III', t.name(a), b, c) for a, b, c in m), flag)
    def enum(t, name, m, size=4, flag=0): return t.add(name, 6, len(m), size, b''.join(struct.pack('<Ii', t.name(a), b) for a, b in m), flag)
    def enum64(t, name, m, flag=0): return t.add(name, 19, len(m), 8, b''.join(struct.pack('<III', t.name(a), b & 0xffffffff, b >> 32 & 0xffffffff) for a, b in m), flag)
    def fwd(t, name, union=0): return t.add(name, 7, 0, 0, flag=union)
    def of(t, kind, to, name=''): return t.add(name, kind, 0, to)                    # 8 typedef, 9 volatile, 10 const, 11 restrict, 18 type tag
    def proto(t, ret, args): return t.add('', 13, len(args), ret, b''.join(struct.pack('<II', t.name(a), b) for a, b in args))
    def func(t, name, proto, link=0): return t.add(name, 12, link, proto)
    def var(t, name, ty, link=1): return t.add(name, 14, 0, ty, struct.pack('<I', link))
    def sec(t, name, size, m): return t.add(name, 15, len(m), size, b''.join(struct.pack('<III', *x) for x in m))
    def float(t, name, size): return t.add(name, 16, 0, size)
    def tag(t, name, ty, ix=-1): return t.add(name, 17, 0, ty, struct.pack('<i', ix))
    def bytes(t): b = b''.join(t.t); return struct.pack('<HBBIIIII', 0xeb9f, 1, 0, 24, 0, len(b), len(b), len(t.str)) + b + t.str
