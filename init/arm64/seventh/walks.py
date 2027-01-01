# walks.py: a program of many steps made by chance, with a small notion of what each register holds, so that most of it means something. Ours.
from asm import *
C = [0, 1, 2, 3, 4, 7, 8, 12, 16, 31, 32, 56, 57, 63, 64, 100, 127, 128, 255, 256, 1000, 65535, 65536, 0x7fffffff, -0x80000000, -1, -2, -7, -64, -4096]
class Walk:
    def __init__(w, name, R, plain, loops=True): w.R = R; w.plain = plain; w.loops = loops and not plain; t = 1 if plain else R.choice([1, 1, 3, 3, 3, 6, 8]); w.p = Prog(name, t, flags=R.choice([0, 0, 8, 8, 0x80, 0x88, 1])); w.t = t; w.reg = {}; w.st = set(); w.subs = []; w.held = set(); w.deep = 0
    def nums(w): return [r for r, k in w.reg.items() if k == 'n' and r not in w.held]
    def of(w, k): return [r for r, x in w.reg.items() if x == k]
    def free(w, low=0): R = w.R; c = ['r%d' % i for i in range(low, 10) if i != 6 and 'r%d' % i not in w.held]; e = [r for r in c if r not in w.reg]; return R.choice(e) if e and R.random() < .8 else R.choice(c)
    def num(w):
        n = w.nums()
        if n and w.R.random() < .9: return w.R.choice(n)
        return w.fresh()
    def fresh(w):
        d = w.free(); R = w.R; p = w.p; k = R.randrange(3, 6) if not w.t else R.randrange(6)
        if k < 3 and w.t in (1, 3, 8): p.ld(d, 'r6', R.choice([0, 4, 8, 16, 48, 52, 56, 60, 64]), 4)
        elif k < 3: p.ld(d, 'r6', R.choice([12, 16]), 4)
        elif k == 3: p.mov(d, R.choice(C))
        elif k == 4: p.big(d, R.getrandbits(64) & R.choice([(1 << 64) - 1, 0xffff0000ffff, 0xffffffff]))
        elif w.st: s = R.choice(sorted(w.st)); p.ld(d, 'r10', s + R.choice([0, 0, 0, 4]), R.choice([4, 4, 1])) if R.random() < .5 else p.ld(d, 'r10', s, 8)
        else: p.mov(d, R.choice(C), 32)
        w.reg[d] = 'n'; return d
    def alu(w):
        R = w.R; p = w.p; d = w.num(); W = R.choice([64, 64, 32]); op = R.choice(['add', 'add', 'sub', 'mul', 'and_', 'and_', 'or_', 'xor', 'lsh', 'rsh', 'arsh', 'mov', 'div', 'mod', 'neg', 'sx', 'end'])
        if op == 'neg': p.alu(op, d, 0, W)
        elif op == 'sx': p.mov(d, R.choice(w.nums()), W, R.choice([8, 16, 32] if W == 64 else [8, 16]))
        elif op == 'end': p.raw(R.choice([0xd4, 0xdc, 0xd7]), int(d[1:]), 0, 0, R.choice([16, 32, 64]))
        elif op in ('lsh', 'rsh', 'arsh') and R.random() < .8: p.alu(op, d, R.randrange(W), W)
        elif op in ('div', 'mod'): p.alu(op, d, R.choice([R.choice(w.nums()), R.choice(C) or 3]), W, R.choice([0, 1]))
        else: p.alu(op, d, R.choice([R.choice(w.nums()), R.choice(C), R.choice(C)]), W)
    def copy(w):
        d = w.free(); s = w.num()
        if d != s: w.p.mov(d, s, w.R.choice([64, 64, 32])); w.reg[d] = 'n'
    def spill(w):
        R = w.R; o = -8 * R.randrange(1, 9); s = w.num()
        if R.random() < .7: w.p.st('r10', o, s); w.st.add(o)
        elif o in w.st: w.p.st('r10', o + R.choice([0, 4]), R.choice([s, 5]), 4) if R.random() < .6 else w.p.st('r10', o + R.randrange(8), s, 1)
        else: w.p.st('r10', o, R.choice(C)); w.st.add(o)
    def fill(w):
        if w.st: d = w.free(); w.p.ld(d, 'r10', w.R.choice(sorted(w.st)), 8); w.reg[d] = 'n'
        else: w.spill()
    def keep(w): return dict(w.reg), set(w.st)
    def meet(w, s): w.reg = {r: k for r, k in w.reg.items() if s[0].get(r) == k}; w.st &= s[1]
    def cond(w, l):
        R = w.R; d = w.num(); n = w.nums(); w.p.j(R.choice(list(JOP)), d, R.choice([R.choice(n), R.choice(C), R.choice(C)]), l, R.choice([64, 32]))
    def branch(w):
        p = w.p; l = p.label(); w.cond(l); s = w.keep(); w.steps(w.R.randrange(1, 5))
        if w.R.random() < .5: m = p.label(); p.ja(m).at(l); e = w.keep(); w.reg, w.st = dict(s[0]), set(s[1]); w.steps(w.R.randrange(1, 4)); p.at(m); w.meet(e)
        else: p.at(l); w.meet(s)
    def leave(w):
        l = w.p.label(); w.cond(l); w.p.mov('r0', w.R.choice([0, 1, 2])).exit().at(l)
    def loop(w):
        R = w.R; p = w.p; c = w.free(7)
        if c in w.reg and w.reg[c] != 'n' or w.deep > 1 or not w.loops: return w.alu()
        w.held.add(c); w.reg[c] = 'n'; p.mov(c, 0); a, b = p.label(), p.label(); s = w.keep(); K = R.choice([2, 3, 5, 9]); k = R.randrange(3); w.deep += 1; p.at(a)
        if k == 2: p.may_goto(b)
        w.steps(R.randrange(1, 4)); p.alu('add', c, 1); w.deep -= 1
        for r in list(s[0]):
            if s[0][r] == 'n' and w.reg.get(r) != 'n': p.mov(r, 1); w.reg[r] = 'n'
        p.j(R.choice(['lt', 'ne', 'slt']), c, K, a, R.choice([64, 32])).at(b); w.held.discard(c); w.meet(s)
    def after_call(w):
        for i in range(6): w.reg.pop('r%d' % i, None)
    def value(w):
        R = w.R; p = w.p; fd = R.choice([100, 100, 101, 102, 103]); z = p.label(); 
        if R.random() < .3 and fd in (100, 103): fd = 120 if fd == 100 else 127; d = w.free(7); d = d if d not in w.held else 'r7'; p.mapval(d, fd, 0); w.reg[d] = 'v'; return w.use(d, fd)
        p.map('r1', fd)
        if R.random() < .5 and w.nums(): n = R.choice(w.nums()); (n != 'r1') and p.st('r10', -76, n, 4) or p.st('r10', -76, 1, 4)
        else: p.st('r10', -76, R.randrange(6), 4)
        p.mov('r2', 'r10').alu('add', 'r2', -76).call(1); w.after_call(); s = w.keep(); p.j('eq', 'r0', 0, z); w.reg['r0'] = 'v'; w.use('r0', fd)
        if R.random() < .5: w.steps(R.randrange(0, 3))
        p.at(z); w.meet(s); w.reg.pop('r0', None)
    def use(w, v, fd):
        R = w.R; p = w.p
        for _ in range(R.randrange(1, 4)):
            n = R.choice([1, 2, 4, 8]); b, o, top = v, R.randrange(0, 64 // n) * n, 64
            if R.random() < .6:
                cand = [r for r in w.nums() if r != v]
                if not cand: continue
                i = R.choice(cand); k = R.randrange(7); m = R.choice([7, 15, 31, 63]); l = p.label()
                if k == 0: p.alu('and_', i, m)
                elif k == 1: p.j('gt', i, m, l)
                elif k == 2: p.j('sgt', i, m, l).j('slt', i, 0, l)
                elif k == 3: p.alu('rsh', i, 58); m = 63
                elif k == 4: p.alu('mod', i, m + 1)
                elif k == 5: p.j('gt', i, m, l, 32).mov(i, i, 32)
                else: p.alu('and_', i, 0xff).j('ge', i, m + 1, l, R.choice([32, 64]))
                q = w.free(1)
                if q in (v, i) or q in w.held: p.at(l); continue
                p.mov(q, v).alu('add', q, i); o = R.choice([0, 0, 64 - n - m]) if 64 - n - m >= 0 else 0; n = n if m + n <= 64 else 1; w.reg.pop(q, None); w.mem(q, o, n, fd); p.at(l); w.reg.pop(q, None); w.wrote and w.reg.pop(w.wrote, None); continue
            w.mem(b, o, n, fd)
    def mem(w, b, o, n, fd):
        R = w.R; p = w.p; k = R.randrange(6); w.wrote = None
        if k < 3 or fd in (103, 127):
            d = w.free()
            if d == b or w.reg.get(d) not in (None, 'n'): d = b if w.reg.get(b) is None and b != 'r0' else 'r9' if 'r9' not in w.held and b != 'r9' else None
            if d is None: return
            sx = n < 8 and R.random() < .3; p.ld(d, b, o, n, sx); w.reg[d] = 'n'; w.wrote = d
        elif k < 5: s = w.nums(); p.st(b, o, R.choice(s) if s and R.random() < .7 else R.choice(C), n)
        else:
            s = w.nums()
            if s and n >= 4 and o % n == 0: p.atomic(R.choice([0, 0x40, 0x50, 0xa0, 1, 0x41, 0x51, 0xa1, 0xe1]), b, o, R.choice(s), n)
    def packet(w):
        if w.t not in (3, 6): return w.alu()
        R = w.R; p = w.p; o, e = (76, 80) if w.t == 3 else (0, 4); z = p.label(); s = w.keep(); a, b, c = 'r2', 'r3', 'r4'; [w.reg.pop(x, None) for x in (a, b, c)]; K = R.choice([1, 2, 8, 14, 20, 54]); p.ld(a, 'r6', o, 4).ld(b, 'r6', e, 4)
        if R.random() < .4 and [r for r in w.nums()]: i = R.choice(w.nums()); p.alu('and_', i, R.choice([15, 63, 255])).alu('add', a, i)
        p.mov(c, a).alu('add', c, K); R.random() < .5 and p.j('gt', c, b, z) or p.j('lt', b, c, z) if R.random() < .7 else p.j('ge', c, b, z)
        for _ in range(R.randrange(1, 3)): n = R.choice([x for x in (1, 2, 4, 8) if x <= K]); d = R.choice(['r5', 'r1']) if 'r5' not in w.held else 'r1'; q = R.randrange(0, K - n + 1); (R.random() < .7 or w.reg.get(d) != 'n') and p.ld(d, a, q, n) or p.st(a, q, d, n); w.reg[d] = 'n'
        p.at(z); s2 = w.keep(); w.reg, w.st = {r: k for r, k in s[0].items() if r not in (a, b, c)}, s[1]; w.meet(s2)
    def helper(w):
        R = w.R; p = w.p; k = R.randrange(4)
        if k == 0: p.call(8); w.after_call(); w.reg['r0'] = 'n'
        elif k == 1 and w.t in (1, 3): p.mov('r1', 'r6').mov('r2', R.choice([0, 4, 14, 300])).mov('r3', 'r10').alu('add', 'r3', -96).mov('r4', R.choice([1, 8, 16])).call(26); w.after_call(); w.reg['r0'] = 'n'
        elif k == 2: p.st('r10', -76, R.randrange(6), 4).mov('r2', 'r10').alu('add', 'r2', -76).map('r1', 101).call(3); w.after_call(); w.reg['r0'] = 'n'
        else:
            z = p.label(); s = R.choice([8, 16, 24]); p.map('r1', 105).mov('r2', s).mov('r3', 0).call(131); w.after_call(); p.j('eq', 'r0', 0, z); n = [r for r in w.nums()]; p.st('r0', R.randrange(0, s // 8) * 8, R.choice(n) if n and not w.plain else 3).mov('r1', 'r0').mov('r2', 1).call(R.choice([132, 133])).at(z)
    def called(w):
        if len(w.subs) > 3 or w.deep > 1 or w.plain: return w.alu()
        p = w.p; n = w.num(); l = p.label(); (n != 'r1') and p.mov('r1', n); p.mov('r2', 'r10' if w.R.random() < .5 else 7); k = p.ins[-1][0] & 8
        if k: p.alu('add', 'r2', -88).st('r2', 0, 5)
        p.sub(l); w.after_call(); w.reg['r0'] = 'n'; w.subs.append((l, bool(k)))
    def steps(w, n):
        for _ in range(n):
            if len(w.p.ins) > 260: return
            w.R.choice([w.alu, w.alu, w.alu, w.alu, w.copy, w.spill, w.fill, w.branch, w.branch, w.leave, w.loop, w.value, w.value, w.packet, w.helper, w.called])()
    def end(w):
        n = w.num(); (n != 'r0') and w.p.mov('r0', n)
        if w.t == 8 or w.R.random() < .3: w.p.alu('and_', 'r0', 1)
        w.p.exit()
    def go(w):
        w.p.mov('r6', 'r1'); w.steps(w.R.randrange(4, 22)); w.end(); done = 0
        while done < len(w.subs):
            l, k = w.subs[done]; done += 1; w.p.at(l); w.reg = {'r1': 'n'}; w.st = set(); w.held = {'r6'}; w.deep = 2; t, w.t = w.t, 0
            if k: w.p.ld('r3', 'r2', 0).alu('add', 'r3', 'r1').st('r2', 0, 'r3'); w.reg['r3'] = 'n'
            for _ in range(w.R.randrange(1, 7)): w.R.choice([w.alu, w.copy, w.spill, w.branch, w.leave])()
            w.end(); w.t = t
        return w.p.done()
def walk(name, R, plain=False, loops=True): return Walk(name, R, plain, loops).go()
