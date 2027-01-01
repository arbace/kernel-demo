# bases.py: the maps, their types, and programs written by hand that are meant to be right; programs.py spoils each in one place, many times. Ours.
import struct
from asm import *
A = types_a = Types(); INT = A.int('int', 4, 1); U64 = A.int('u64', 8); U32 = A.int('u32', 4); CHAR = A.int('char', 1, 1)
LOCK = A.struct('bpf_spin_lock', 4, [('val', U32, 0)]); LV = A.struct('locked', 24, [('l', LOCK, 0), ('n', U32, 32), ('x', U64, 64), ('y', U64, 128)])
OPQ = A.array(U64, INT, 2); TIMER = A.struct('bpf_timer', 16, [('__opaque', OPQ, 0)]); TV = A.struct('timed', 32, [('t', TIMER, 0), ('x', U64, 128), ('y', U64, 192)])
VOID1 = A.proto(U64, [('ctx', A.ptr(0)), ('n', INT)]); PSK = A.struct('__sk_buff', 4, [('len', U32, 0)]); PPSK = A.ptr(PSK); MAINP = A.proto(INT, [('skb', PPSK)]); MAIN = A.func('main', MAINP); SUB1P = A.proto(INT, [('a', INT)]); SUBS = A.func('helped', SUB1P); SUBG = A.func('global', SUB1P, 1)
CTXG = A.func('with_ctx', MAINP, 1); PV = A.struct('pair', 16, [('a', U64, 0), ('b', U64, 64)]); PPV = A.ptr(PV); MEMP = A.proto(INT, [('p', PPV), ('k', INT)]); MEMG = A.func('with_mem', MEMP, 1); VOIDP = A.proto(0, [('a', INT)]); VOIDG = A.func('nothing', VOIDP, 1)
TAGD = A.func('sure', MEMP, 1); A.tag('arg:nonnull', TAGD, 0); PCH = A.ptr(CHAR); SCH = A.func('text', A.proto(INT, [('s', PCH)]), 1); CBP = A.proto(INT, [('i', U32), ('c', A.ptr(0))]); CB = A.func('round', CBP); EXC = A.func('mainx', MAINP)
KTASK = A.struct('task_struct', 4, [('x', INT, 0)]); KPT = A.ptr(A.of(18, KTASK, 'kptr')); KV = A.struct('keeps', 16, [('t', KPT, 0), ('n', U64, 64)])
def attr(*w): return struct.pack('<%dI' % len(w), *[x & 0xffffffff for x in w])
def mk(name, fd, t, k, v, n, flags=0, inner=0, btf=0, kt=0, vt=0, extra=0): return (name, 0, attr(t, k, v, n, flags, inner, 0, 0x6d, 0, 0, 0, 0, btf, kt, vt, 0, extra, 0), fd, 0, 1)
maps = [mk('array', 100, 2, 4, 64, 4), mk('hash', 101, 1, 4, 64, 8, 64), mk('array of each', 102, 6, 4, 64, 4), mk('array read only', 103, 2, 4, 64, 4, 128), mk('programs', 104, 3, 4, 4, 4), mk('ring', 105, 27, 0, 0, 4096), mk('maps', 106, 12, 4, 4, 2, 0, 100),
  mk('locked', 107, 2, 4, 24, 2, 0, 0, 160, INT, LV), mk('timed', 108, 2, 4, 32, 2, 0, 0, 160, INT, TV), mk('queue', 109, 22, 0, 8, 4), mk('stacks', 110, 7, 4, 64, 4), mk('events', 111, 4, 4, 4, 4), mk('of a socket', 112, 24, 4, 8, 0, 1, 0, 160, INT, U64), mk('groups', 113, 8, 4, 4, 2),
  mk('sockets', 114, 15, 4, 4, 2), mk('devices', 115, 14, 4, 4, 2), mk('prefixes', 116, 11, 8, 8, 4, 1), mk('bloom', 117, 30, 0, 4, 16), mk('small hash', 118, 1, 4, 4, 4, 64), mk('write only', 119, 2, 4, 8, 4, 256), mk('ring of users', 122, 31, 0, 0, 4096), mk('of a task', 123, 29, 4, 8, 0, 1, 0, 160, INT, U64), mk('wide', 124, 2, 4, 4096, 2), mk('fixed', 125, 2, 4, 16, 1, 128), mk('one', 120, 2, 4, 64, 1), mk('one read only', 127, 2, 4, 64, 1, 128), mk('keeps', 126, 2, 4, 16, 2, 0, 0, 160, INT, KV),
  ('fixed: a value', 2, attr(125, 0, 0, 0x50000000, 1024, 0x50000000, 0, 0), 0, 0, 0), ('fixed: frozen', 22, attr(125), 0, 0, 0)]

def look(p, fd=100, key=1, slot=-4):
    'r0 the value, not 0; the label for none'
    z = p.label(); p.map('r1', fd).st('r10', slot, key, 4).mov('r2', 'r10').alu('add', 'r2', slot).call(1).j('eq', 'r0', 0, z); return z
def bases():
    B = []
    def P(name, type=1, **k): p = Prog(name, type, **k); B.append(p); return p
    P('nothing').ret(0)
    p = P('look'); z = look(p); p.ld('r1', 'r0', 8).ld('r2', 'r0', 60, 4).alu('add', 'r1', 'r2').st('r0', 16, 'r1').mov('r0', 'r1').exit().at(z).ret(1)
    p = P('look, hash'); z = look(p, 101, 2); p.ld('r1', 'r0', 0).st('r0', 63, 5, 1).st('r0', 62, 'r1', 1).mov('r0', 'r1').exit().at(z).ret(1)
    for how in range(7):
        p = P('index %d' % how); z = look(p); p.mov('r6', 'r0').ld('r7', 'r0', 0, 4)
        if how == 0: p.alu('and_', 'r7', 31)
        if how == 1: p.j('gt', 'r7', 56, z)
        if how == 2: p.j('sgt', 'r7', 56, z).j('slt', 'r7', 0, z)
        if how == 3: p.alu('rsh', 'r7', 27)
        if how == 4: p.alu('mod', 'r7', 57)
        if how == 5: p.j('ge', 'r7', 57, z, 32).mov('r7', 'r7', 32)
        if how == 6: p.alu('and_', 'r7', 7).alu('lsh', 'r7', 3)
        p.alu('add', 'r6', 'r7').ld('r0', 'r6', 0).st('r6', 0, 'r7', 8).exit().at(z).ret(0)
    p = P('stack'); p.st('r10', -8, 7).st('r10', -16, 9).st('r10', -12, 3, 4).ld('r1', 'r10', -8).ld('r2', 'r10', -16, 4).ld('r3', 'r10', -11, 1).alu('add', 'r1', 'r2').alu('add', 'r1', 'r3').mov('r0', 'r1').exit()
    p = P('stack kept'); p.st('r10', -8, 'r1').st('r10', -16, 'r10').ld('r6', 'r10', -8).ld('r7', 'r10', -16).ld('r0', 'r6', 0, 4).st('r7', -24, 'r0').ld('r0', 'r7', -24, 4).exit()
    p = P('stack indexed'); [p.st('r10', o, o) for o in range(-64, 0, 8)]; p.ld('r1', 'r1', 0, 4).alu('and_', 'r1', 7).alu('lsh', 'r1', 3).mov('r2', 'r10').alu('add', 'r2', 'r1').ld('r0', 'r2', -64).st('r2', -64, 'r1').ld('r3', 'r10', -32).alu('add', 'r0', 'r3').exit()
    p = P('number kept narrow'); p.ld('r7', 'r1', 0, 4).st('r10', -8, 'r7').ld('r2', 'r10', -8, 4).z = 0; l = p.label(); p.j('gt', 'r2', 40, l).ld('r3', 'r10', -8).ld('r4', 'r10', -8, 2).mapval('r5', 120, 8).alu('add', 'r5', 'r3').ld('r0', 'r5', 0, 4).exit().at(l).ret(0)
    p = P('loop'); a = p.label(); p.mov('r0', 0).mov('r1', 0).at(a).alu('add', 'r0', 'r1').alu('add', 'r1', 1).j('lt', 'r1', 12, a).exit()
    p = P('loop, unknown end'); a, b = p.label(), p.label(); p.ld('r6', 'r1', 0, 4).alu('and_', 'r6', 15).mov('r0', 0).mov('r1', 0).at(a).j('ge', 'r1', 'r6', b).alu('add', 'r0', 'r1').alu('add', 'r1', 1).ja(a).at(b).exit()
    p = P('loop over a map'); z = look(p); a = p.label(); p.mov('r6', 0).mov('r7', 0).at(a).mov('r1', 'r0').alu('add', 'r1', 'r6').ld('r2', 'r1', 0, 1).alu('add', 'r7', 'r2').alu('add', 'r6', 1).j('ne', 'r6', 64, a).mov('r0', 'r7').exit().at(z).ret(0)
    p = P('loop while it may'); a, b = p.label(), p.label(); p.mov('r6', 0).at(a).may_goto(b).alu('add', 'r6', 1).j('lt', 'r6', 100, a).at(b).ret(0)
    p = P('ways that meet'); p.mov('r6', 'r1').mov('r7', 0)
    for i in range(6): l = p.label(); p.ld('r2', 'r6', 48 + 4 * (i % 5), 4).j('sgt', 'r2', i, l, 32).alu('add', 'r7', 1 << i).at(l)
    p.mapval('r3', 120, 0).alu('add', 'r3', 'r7').ld('r0', 'r3', 0, 1).exit()
    p = P('called'); f = p.label(); p.ld('r1', 'r1', 0, 4).mov('r6', 5).mov('r2', 3).sub(f).alu('add', 'r0', 'r6').exit().at(f).mov('r0', 'r1').alu('mul', 'r0', 'r2').st('r10', -8, 'r0').ld('r0', 'r10', -8).exit()
    p = P('called with a place'); f, g = p.label(), p.label(); p.mov('r6', 'r1').st('r10', -16, 0).mov('r1', 'r10').alu('add', 'r1', -16).mov('r2', 'r6').sub(f).ld('r0', 'r10', -16).exit().at(f).ld('r3', 'r2', 0, 4).st('r1', 0, 'r3').mov('r6', 'r1').mov('r1', 'r3').sub(g).ld('r1', 'r6', 0).alu('add', 'r1', 'r0').st('r6', 0, 'r1').ret(0).at(g).mov('r0', 'r1').alu('rsh', 'r0', 1).exit()
    p = P('called, gives a value'); f, z = p.label(), p.label(); p.mov('r1', 1).sub(f).j('eq', 'r0', 0, z).ld('r0', 'r0', 0).exit().at(z).ret(3).at(f).st('r10', -4, 'r1', 4).map('r1', 100).mov('r2', 'r10').alu('add', 'r2', -4).call(1).exit()
    p = P('tail call'); p.map('r2', 104).mov('r3', 1).call(12).ret(9)
    p = P('tail call, unknown'); p.ld('r3', 'r1', 0, 4).alu('and_', 'r3', 7).map('r2', 104).call(12).ret(9)
    p = P('skb: bytes', 3); p.mov('r6', 'r1').st('r10', -8, 0).mov('r2', 12).mov('r3', 'r10').alu('add', 'r3', -8).mov('r4', 8).call(26).ld('r7', 'r10', -8).mov('r1', 'r6').mov('r2', 0).mov('r3', 'r10').alu('add', 'r3', -8).mov('r4', 4).mov('r5', 0).call(9).mov('r0', 'r7').exit()
    p = P('skb: old loads'); p.mov('r6', 'r1').raw(0x28, imm=12).mov('r7', 'r0').raw(0x40, 0, 7, 0, 4).raw(0x30, imm=0).alu('add', 'r0', 'r7').exit()
    for t in (3, 6):
        for how in range(6):
            p = P('packet %d %d' % (t, how), t); o, e = (76, 80) if t == 3 else (0, 4); z = p.label(); p.ld('r2', 'r1', o, 4).ld('r3', 'r1', e, 4)
            if how == 0: p.mov('r4', 'r2').alu('add', 'r4', 14).j('gt', 'r4', 'r3', z).ld('r0', 'r2', 12, 2).exit()
            if how == 1: p.mov('r4', 'r2').alu('add', 'r4', 14).j('lt', 'r3', 'r4', z).ld('r0', 'r2', 13, 1).st('r2', 0, 'r0', 1).exit()
            if how == 2: y = p.label(); p.mov('r4', 'r2').alu('add', 'r4', 14).j('le', 'r4', 'r3', y).ret(1).at(y).ld('r0', 'r2', 6, 4).exit()
            if how == 3: y = p.label(); p.mov('r4', 'r2').alu('add', 'r4', 14).j('gt', 'r3', 'r4', y).ret(1).at(y).ld('r0', 'r2', 14, 1).exit()
            if how == 4: p.mov('r5', 'r2').alu('add', 'r5', 1).j('gt', 'r5', 'r3', z).ld('r4', 'r2', 0, 1).alu('and_', 'r4', 63).alu('add', 'r2', 'r4').mov('r5', 'r2').alu('add', 'r5', 8).j('gt', 'r5', 'r3', z).ld('r0', 'r2', 0).exit()
            if how == 5: a = p.label(); p.mov('r0', 0).mov('r5', 0).at(a).mov('r4', 'r2').alu('add', 'r4', 'r5').alu('add', 'r4', 1).j('gt', 'r4', 'r3', z).ld('r4', 'r4', -1, 1).alu('add', 'r0', 'r4').alu('add', 'r5', 1).j('lt', 'r5', 20, a).exit()
            if how not in (2, 3): p.at(z).ret(0)
    p = P('packet changed', 6); z = p.label(); p.mov('r6', 'r1').mov('r2', -4).call(44).j('ne', 'r0', 0, z).ld('r2', 'r6', 0, 4).ld('r3', 'r6', 4, 4).mov('r4', 'r2').alu('add', 'r4', 4).j('gt', 'r4', 'r3', z).st('r2', 0, 0, 4).ld('r7', 'r6', 8, 4).at(z).ret(2)
    p = P('ring'); z = p.label(); p.map('r1', 105).mov('r2', 24).mov('r3', 0).call(131).j('eq', 'r0', 0, z).st('r0', 0, 5).st('r0', 16, 'r10' if 0 else 7).mov('r1', 'r0').mov('r2', 0).call(132).at(z).ret(0)
    p = P('ring given back'); z, y = p.label(), p.label(); p.mov('r6', 'r1').map('r1', 105).mov('r2', 8).mov('r3', 0).call(131).mov('r7', 'r0').j('eq', 'r7', 0, z).ld('r1', 'r6', 0, 4).st('r7', 0, 'r1').j('gt', 'r1', 100, y).mov('r1', 'r7').mov('r2', 1).call(132).ja(z).at(y).mov('r1', 'r7').mov('r2', 0).call(133).at(z).ret(0)
    p = P('ring by a pointer', 3); y = p.label(); p.map('r1', 105).mov('r2', 16).mov('r3', 0).mov('r4', 'r10').alu('add', 'r4', -16).call(198).mov('r1', 'r10').alu('add', 'r1', -16).mov('r2', 0).mov('r3', 8).call(203).j('eq', 'r0', 0, y).st('r0', 0, 3).at(y).mov('r1', 'r10').alu('add', 'r1', -16).mov('r2', 0).call(199).ret(0)
    p = P('socket', 3); z = p.label(); p.mov('r6', 'r1'); [p.st('r10', o, 0) for o in range(-40, 0, 8)]; p.mov('r2', 'r10').alu('add', 'r2', -40).mov('r3', 12).mov('r4', -1).mov('r5', 0).call(84).j('eq', 'r0', 0, z).mov('r7', 'r0').ld('r8', 'r7', 4, 4).mov('r1', 'r7').call(86).at(z).ret(0)
    p = P('lock', 3); z = look(p, 107); p.mov('r6', 'r0').mov('r1', 'r6').call(93).ld('r7', 'r6', 8).alu('add', 'r7', 1).st('r6', 8, 'r7').mov('r1', 'r6').call(94).at(z).ret(0)
    p = P('timer', 3, btf=160); f = p.label(); z = look(p, 108); p.mov('r6', 'r0').mov('r1', 'r6').map('r2', 108).mov('r3', 1).call(169).mov('r1', 'r6').fnptr('r2', f).call(170).mov('r1', 'r6').big('r2', 1 << 50).mov('r3', 0).call(171).mov('r1', 'r6').call(172).at(z).ret(0).at(f).ld('r1', 'r3', 16).ret(0); p.funcs = [(0, MAIN), (f, CB)]
    p = P('rounds', 3, btf=160); f = p.label(); p.st('r10', -8, 0).mov('r1', 10).fnptr('r2', f).mov('r3', 'r10').alu('add', 'r3', -8).mov('r4', 0).call(181).ld('r0', 'r10', -8).exit().at(f).ld('r3', 'r2', 0).alu('add', 'r3', 'r1').st('r2', 0, 'r3').ret(0); p.funcs = [(0, MAIN), (f, CB)]
    p = P('each of a map', 3, btf=160); f = p.label(); p.st('r10', -8, 0).map('r1', 100).fnptr('r2', f).mov('r3', 'r10').alu('add', 'r3', -8).mov('r4', 0).call(164).ld('r0', 'r10', -8).exit().at(f).ld('r1', 'r3', 8).ld('r5', 'r4', 0).alu('add', 'r5', 'r1').st('r4', 0, 'r5').ret(0); p.funcs = [(0, MAIN), (f, CB)]
    p = P('at once'); z = look(p); p.mov('r6', 'r0').mov('r1', 5).atomic(0, 'r6', 0, 'r1').atomic(1, 'r6', 8, 'r1').alu('and_', 'r1', 0xff).atomic(0xe1, 'r6', 16, 'r1').mov('r0', 9).atomic(0xf1, 'r6', 24, 'r1').atomic(0x41, 'r6', 32, 'r1', 4).atomic(0x51, 'r6', 36, 'r1', 4).atomic(0xa1, 'r6', 40, 'r1').atomic(0x110, 'r6', 48, 'r1').alu('add', 'r0', 'r1').exit().at(z).ret(0)
    p = P('at once, on the stack'); p.st('r10', -8, 3).st('r10', -16, 4).mov('r1', 5).atomic(1, 'r10', -8, 'r1').mov('r0', 4).atomic(0xf1, 'r10', -16, 'r1').ld('r2', 'r10', -8).alu('add', 'r0', 'r2').exit()
    p = P('pointers apart', 3); z = p.label(); p.ld('r2', 'r1', 76, 4).ld('r3', 'r1', 80, 4).mov('r0', 'r3').alu('sub', 'r0', 'r2').mov('r4', 'r10').alu('add', 'r4', -8).mov('r5', 'r10').alu('sub', 'r5', 'r4').alu('add', 'r0', 'r5').exit()
    p = P('signs'); z = look(p); p.ld('r1', 'r0', 0, 1, True).ld('r2', 'r0', 4, 2, True).ld('r3', 'r0', 8, 4, True).mov('r4', 'r1', 32, 8).mov('r5', 'r2', 64, 16).alu('div', 'r3', 'r5', 64, 1).alu('mod', 'r4', 7, 32, 1).mov('r0', 'r1').alu('xor', 'r0', 'r2').alu('sub', 'r0', 'r3').alu('add', 'r0', 'r4').raw(0xd7, 0, 0, 0, 32).raw(0xdc, 0, 0, 0, 16).exit().at(z).ret(0)
    p = P('fixed value'); y = p.label(); p.mapval('r1', 125, 0).ld('r2', 'r1', 0, 4).j('eq', 'r2', 12345, y).ret(4).at(y).ret(5)
    p = P('map in a map'); z = look(p, 106, 0); p.mov('r1', 'r0').st('r10', -4, 1, 4).mov('r2', 'r10').alu('add', 'r2', -4).call(1).j('eq', 'r0', 0, z).ld('r0', 'r0', 0).exit().at(z).ret(0)
    p = P('update, delete'); p.st('r10', -4, 2, 4); [p.st('r10', o, o) for o in range(-72, -8, 8)]; p.map('r1', 101).mov('r2', 'r10').alu('add', 'r2', -4).mov('r3', 'r10').alu('add', 'r3', -72).mov('r4', 0).call(2).mov('r6', 'r0').map('r1', 101).mov('r2', 'r10').alu('add', 'r2', -4).call(3).alu('add', 'r0', 'r6').exit()
    p = P('length unknown', 3); z = p.label(); p.mov('r6', 'r1'); [p.st('r10', o, 0) for o in range(-64, 0, 8)]; p.ld('r4', 'r6', 0, 4).alu('and_', 'r4', 63).j('eq', 'r4', 0, z).mov('r1', 'r6').mov('r2', 0).mov('r3', 'r10').alu('add', 'r3', -64).call(26).ld('r0', 'r10', -64, 2).exit().at(z).ret(0)
    p = P('sums', 3); p.st('r10', -8, 1).st('r10', -16, 2).mov('r1', 'r10').alu('add', 'r1', -8).mov('r2', 8).mov('r3', 'r10').alu('add', 'r3', -16).mov('r4', 8).mov('r5', 0).call(28).exit()
    p = P('a name', 5, run=0); p.mov('r1', 'r10').alu('add', 'r1', -16).mov('r2', 16).call(16).ld('r0', 'r10', -16).call(35).mov('r6', 'r0').mov('r1', 'r10').alu('add', 'r1', -8).mov('r2', 8).mov('r3', 'r6').call(4).ld('r0', 'r10', -8).exit()
    p = P('of a socket kept', 3); z, y = p.label(), p.label(); p.ld('r2', 'r1', 168).j('eq', 'r2', 0, z).mov('r1', 'r2').call(95).j('eq', 'r0', 0, z).mov('r2', 'r0').map('r1', 112).mov('r3', 0).mov('r4', 1).call(107).j('eq', 'r0', 0, z).st('r0', 0, 5).at(z).ret(0)
    p = P('group', 8); p.ld('r0', 'r1', 0, 4).alu('and_', 'r0', 1).exit()
    # with types: functions named, one checked by itself
    def T(name, funcs, type=3, **k): p = P(name, type, btf=160, **k); p.funcs = funcs; return p
    p = T('named', [(0, MAIN), ('f', SUBS)]); f = 'f'; p.mov('r1', 4).sub(f).exit().at(f).mov('r0', 'r1').alu('lsh', 'r0', 2).exit(); p.lines = [(0, 1, 1, 1 << 10 | 1), (1, 1, 1, 2 << 10), (3, 1, 1, 3 << 10)]
    p = T('global', [(0, MAIN), ('f', SUBG)]); p.ld('r1', 'r1', 0, 4).sub('f').alu('and_', 'r0', 7).exit().at('f').mov('r0', 'r1').alu('mul', 'r0', 3, 32).exit()
    p = T('global, the context', [(0, MAIN), ('f', CTXG)]); p.sub('f').mov('r0', 'r0').exit().at('f').ld('r0', 'r1', 0, 4).exit()
    p = T('global, a place', [(0, MAIN), ('f', MEMG)]); p.st('r10', -8, 1).st('r10', -16, 2).mov('r1', 'r10').alu('add', 'r1', -16).mov('r2', 3).sub('f').ld('r1', 'r10', -16).alu('add', 'r0', 'r1').exit().at('f'); z = p.label(); p.j('eq', 'r1', 0, z).ld('r3', 'r1', 8).alu('add', 'r3', 'r2').st('r1', 0, 'r3').at(z).ret(0)
    p = T('global, a sure place', [(0, MAIN), ('f', TAGD)]); p.st('r10', -8, 1).st('r10', -16, 2).mov('r1', 'r10').alu('add', 'r1', -16).mov('r2', 3).sub('f').exit().at('f').ld('r0', 'r1', 8).exit()
    p = T('global, nothing back', [(0, MAIN), ('f', VOIDG)]); p.mov('r1', 4).sub('f').ret(0).at('f').mov('r0', 0).exit()
    p = T('rounds, named', [(0, MAIN), ('f', CB)]); p.mov('r1', 3).fnptr('r2', 'f').mov('r3', 0).mov('r4', 0).call(181).ret(0).at('f').ret(0)
    # the kernel's own functions
    p = P('counted', 3); a, b = p.label(), p.label(); p.mov('r7', 0).mov('r1', 'r10').alu('add', 'r1', -8).mov('r2', 0).mov('r3', 10).kfunc('bpf_iter_num_new').at(a).mov('r1', 'r10').alu('add', 'r1', -8).kfunc('bpf_iter_num_next').j('eq', 'r0', 0, b).ld('r1', 'r0', 0, 4).alu('add', 'r7', 'r1').ja(a).at(b).mov('r1', 'r10').alu('add', 'r1', -8).kfunc('bpf_iter_num_destroy').mov('r0', 0).exit()
    p = P('packet by a pointer', 3); z = p.label(); p.mov('r2', 0).mov('r3', 'r10').alu('add', 'r3', -16).kfunc('bpf_dynptr_from_skb').mov('r1', 'r10').alu('add', 'r1', -16).mov('r2', 0).mov('r3', 'r10').alu('add', 'r3', -32).mov('r4', 14).st('r10', -32, 0).st('r10', -24, 0).kfunc('bpf_dynptr_slice').j('eq', 'r0', 0, z).ld('r0', 'r0', 12, 2).exit().at(z).ret(0)
    p = P('a task', 31, flags=16); z = p.label(); p.mov('r1', 1).kfunc('bpf_task_from_pid').j('eq', 'r0', 0, z).mov('r6', 'r0').ld('r7', 'r6', 0).mov('r1', 'r6').kfunc('bpf_task_release').at(z).ret(0)
    p = P('reading together', 31, flags=16); p.kfunc('bpf_rcu_read_lock').mov('r6', 0).kfunc('bpf_rcu_read_unlock').ret(0)
    p = P('not put off', 3); p.kfunc('bpf_preempt_disable').mov('r6', 1).kfunc('bpf_preempt_enable').ret(0)
    p = P('interrupts off', 3); p.mov('r1', 'r10').alu('add', 'r1', -8).kfunc('bpf_local_irq_save').mov('r1', 'r10').alu('add', 'r1', -8).kfunc('bpf_local_irq_restore').ret(0)
    p = P('a set of processors', 31, flags=16); z = p.label(); p.kfunc('bpf_cpumask_create').j('eq', 'r0', 0, z).mov('r6', 'r0').mov('r1', 0).mov('r2', 'r6').kfunc('bpf_cpumask_set_cpu').mov('r1', 'r6').kfunc('bpf_cpumask_first').mov('r7', 'r0').mov('r1', 'r6').kfunc('bpf_cpumask_release').mov('r0', 'r7').exit().at(z).ret(0)
    p = P('kept in a map', 31, flags=16); z, y = p.label(), p.label(); z = look(p, 126, 0); p.mov('r7', 'r0').mov('r1', 1).kfunc('bpf_task_from_pid').j('eq', 'r0', 0, z).mov('r1', 'r7').mov('r2', 'r0').call(194).j('eq', 'r0', 0, z).mov('r1', 'r0').kfunc('bpf_task_release').at(z).ret(0)
    p = P('thrown', 3); z = p.label(); p.ld('r6', 'r1', 0, 4).j('lt', 'r6', 1000000, z).mov('r1', 5).kfunc('bpf_throw').at(z).ret(2)
    # entered where the kernel says, its own types read
    p = P('entry of a function', 26, attach=24, run=0); p.rels.append((0xffff, 12, 'ksys_read')); z = p.label(); p.ld('r6', 'r1', 0).ld('r7', 'r1', 16).call(158).j('eq', 'r0', 0, z).ld('r1', 'r0', 0).at(z).ret(0)
    p = P('a trace point', 26, attach=23, run=0); p.rels.append((0xffff, 8, 'btf_trace_sched_switch')); p.ld('r6', 'r1', 8).ld('r7', 'r6', 0).ld('r8', 'r1', 16).ld('r0', 'r8', 64, 4).ret(0)
    p = P('a question of safety', 29, attach=27, run=0); p.rels.append((0xffff, 12, 'bpf_lsm_file_open')); p.ld('r6', 'r1', 0).ld('r7', 'r6', 16).ret(0)
    p = P('raw trace point', 17); p.ld('r0', 'r1', 0).ld('r1', 'r1', 8).alu('and_', 'r0', 1).exit()
    p = P('raw, bytes at an address', 17, run=0); p.ld('r6', 'r1', 0).mov('r1', 'r10').alu('add', 'r1', -16).mov('r2', 16).mov('r3', 'r6').call(113).ret(0)
    return B
