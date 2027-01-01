"""The variables of a unit, gcc's object beside the Rust's: each name's size, its bytes, and what its pointers point to, in whatever section it lies (plan/LADDER.md, "The initialised data").

  data.py --list FILE OUT      for each line of FILE (unit, gcc's object, ours, between tabs) a row a difference to OUT; to stdout the counts
  data.py --record FILE OUT NAME   the same as a record: the counts first, then unit, kind, variable, bytes; no word of the C's
  data.py --unread RECORD PLAN     the rows of a record whose kind PLAN (plan/data.tsv) doesn't allow and that it doesn't name either: nobody has read them; status 1
  data.py --one GCC OURS [PLAIN]   the rows of one pair
  data.py --controls LIST      in our object of each unit of LIST (as above) a byte, a pointer's target and its addend changed, a variable shorter, a variable's name gone: each must be told, by its name

A line of FILE may name a fourth, PLAIN: rustc's object of the same text without LLVM's passes (-C no-prepopulate-passes), which has the variables that LLVM took apart or into the code.

A row: unit, kind, variable, bytes (gcc's), gcc's section, what differs. Compared are named objects, by the C's name; of several with one name (statics of functions) each of gcc's is held to one of
ours that is equal, then the rest in turn. A pointer is its place, its width, whether it is relative, and what it means: a string by its text, all else by the C's name and the distance from it.
Python's standard library alone; run with -I. It reads the objects themselves, no other tool."""
import bisect, collections, os, re, struct, subprocess, sys, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rows
from rows import own

WIDTH = {False: {1: 8, 24: 8, 10: 4, 11: 4, 2: 4, 4: 4, 12: 2, 13: 2}, True: {257: 8, 260: 8, 258: 4, 261: 4, 314: 4, 259: 2, 262: 2}}
RELATIVE = {2, 4, 24, 13, 260, 261, 262, 314}
STRING = re.compile(r'c2r_str_\d+|__func__|__FUNCTION__|__PRETTY_FUNCTION__')


class Obj(rows.Obj):
    def vars(s):
        """{the C's name: [(name, section, offset, size, global)]}"""
        r, seen = collections.defaultdict(list), set()
        for y, (nm, ty, shn, v, z) in enumerate(s.syms):
            if ty not in (1, 6) or not 0 < shn < 0xff00 or nm.startswith(('.L', '$')) or not s.sec[shn][2] & 2 or s.sec[shn][0].startswith('.discard') or (nm, shn, v) in seen: continue
            seen.add((nm, shn, v)); r[own(nm)].append((nm, shn, v, z))
        return r

    def means(s, y, a):
        """All that a pointer may be said to mean: names with a distance; a place where one thing ends and another begins is both"""
        nm, ty, shn, v, _ = s.syms[y]
        if not 0 < shn < 0xff00: return {own(nm) + ('%+d' % a if a else '')}
        off, x, r = v + a, s.sec[shn], set()
        w = s.named.get(shn, ()); k = bisect.bisect_right(s.nstart.get(shn, ()), off) - 1; text, in_one = x[2] & 0x20 or x[0] == '__tracepoints_strings', False
        while k >= 0 and w[k][0] >= off - (1 << 22):
            b, z, n = w[k]; d = off - b
            if d < z or d == 0:
                in_one = True
                if STRING.search(n): text = 1
                else: r.add(own(n) + ('%+d' % d if d else ''))
            elif d == z: r.add(own(n) + '%+d' % d)
            k -= 1
        if (text or not in_one) and x[1] == 1 and not x[2] & 4 and 0 <= off < x[5]: r.add(repr(s.b[x[4] + off:s.b.index(b'\0', x[4] + off)])[1:])   # (naming takes a string's name away)
        return r or {re.sub(r'(\.rodata|\.text|\.data|\.bss)\..*', r'\1', x[0]) + '?'}

    def value(s, v):
        """(the bytes without the pointers' own, {offset: (width, relative, meanings)})"""
        _, shn, off, z = v; x = s.sec[shn]; b = bytearray(z) if x[1] == 8 else bytearray(s.b[x[4] + off:x[4] + off + z]); p = {}
        q = s.order.setdefault(shn, sorted(s.r.get(shn, {})))
        for o in q[bisect.bisect_left(q, off):bisect.bisect_left(q, off + z)]:
            t, y, a = s.r[shn][o]; w = WIDTH[s.a64].get(t)
            if w is None: p[o - off] = (t, '?', {'relocation %d' % t}, None); continue
            b[o - off:o - off + w] = bytes(min(w, z - o + off)); p[o - off] = (w, t in RELATIVE, s.means(y, a), (s,) + s.place(y, a))
        return bytes(b), p


    def whole(s, shn, off):
        """The variable that holds a place, or None"""
        return next(((n, shn, v, z) for v, z, n in s.named.get(shn, ()) if v <= off < v + z), None)

    def found(s, val):
        """Whether a value stands anywhere in this object's data, under whatever name"""
        x, p = val
        if not p: return any(x in s.b[h[4]:h[4] + h[5]] for h in s.sec if h[1] == 1 and h[2] & 6 == 2 or h[1] == 1 and h[2] & 6 == 3)
        o = min(p)
        for shn, r in s.r.items():
            if shn >= len(s.sec) or s.sec[shn][2] & 6 not in (2, 3): continue
            for k, (t, y, a) in r.items():
                if k >= o and k - o + len(x) <= s.sec[shn][5] and WIDTH[s.a64].get(t) == p[o][0] and s.means(y, a) & p[o][2] and not beside(val, s.value((None, shn, k - o, len(x)))): return True
        return False


def literal(g, h, deep):
    """Whether two pointers mean one value without a name of the C's: what gcc calls __compound_literal, by its bytes and pointers"""
    if not g or not h or not g[1] or not h[1] or deep > 6: return False
    s, shn, off = g; v = s.whole(shn, off)
    if not v or not own(v[0]).startswith('__compound_literal'): return False
    o, q, at = h; d = off - v[2]
    if at < d or at - d + v[3] > o.sec[q][5]: return False
    s.reached.add(v[:3]); return not beside(s.value(v), o.value((None, q, at - d, v[3])), deep + 1)


def beside(a, b, deep=0):
    """What differs between two values, in words; '' if nothing"""
    (x, p), (y, q) = a, b; r = []
    if len(x) != len(y): return 'size %d' % len(y)
    if x != y:
        d = [i for i in range(len(x)) if x[i] != y[i]]; i = d[0]; r.append('bytes: %d, at %d: %s, ours %s' % (len(d), i, x[i & ~7:(i & ~7) + 8].hex(), y[i & ~7:(i & ~7) + 8].hex()))
    d = [o for o in sorted(set(p) | set(q)) if o not in p or o not in q or p[o][:2] != q[o][:2] or not p[o][2] & q[o][2] and not literal(p[o][3], q[o][3], deep)]
    if d:
        say = lambda t: '|'.join(sorted(t[2]))[:90] + (' (%s%s)' % (t[0], ' relative' if t[1] else '') if t[0] != 8 or t[1] else '') if t else 'none'
        r.append('pointers: %d, at %d: %s, ours %s' % (len(d), d[0], say(p.get(d[0])), say(q.get(d[0]))))
    return '; '.join(r)


def longer(p, q):
    """Whether ours is gcc's value and zeros after it: a type of the Rust is as long as its alignment asks, a variable of gcc's isn't"""
    n = len(p[0]); return len(q[0]) > n and not any(q[0][n:]) and all(k < n for k in q[1]) and not beside(p, (q[0][:n], q[1]))


def place(n): return re.sub(r'^(\.(?:init\.|exit\.|ref\.)?(?:rodata|data|bss))(\.(?!\.)|$).*', r'\1', n)


def home(n):
    """What a section is to the kernel: thrown away after the start, written never, seldom or by each processor; and .bss is .data that begins as zeros"""
    n = place(n); return '.data' if n in ('.bss', '.rodata') or n.startswith('.rodata.') else '.init.data' if n == '.init.rodata' else n


def differ(c, o, plain=None):
    """([(kind, variable, bytes, section, what)], Counter). PLAIN: the object of the same text without LLVM's passes, where a variable stands that they took apart"""
    a, b = Obj(c), Obj(o); e = Obj(plain) if plain else None; out, n = [], collections.Counter()
    for s in (a, b, e):
        if s: s.order, s.reached = {}, set()
    u, v, w = a.vars(), b.vars(), e.vars() if e else {}
    def text(i, p):
        """The variable in the object without the passes: 'text' if it is gcc's there"""
        m = own(i[0]); q = [e.value(j) for k, v in w.items() if k == m or k.startswith('c2r_static_') and k.endswith('__' + m) for j in v]
        return any(not beside(p, z) or longer(p, z) for z in q) or bool(e) and own(i[0]).startswith('__compound_literal') and e.found(p)
    late = []
    for name in sorted(set(u) | set(v)):
        x, y = [(i, a.value(i)) for i in u.get(name, ())], [(i, b.value(i)) for i in v.get(name, ())]
        n['gcc'] += len(x); n['ours'] += len(y); n['bytes'] += sum(i[3] for i, _ in x); left = []
        for i, p in x:
            k = next((k for k, (_, q) in enumerate(y) if not beside(p, q)), None)
            if k is None: left.append((i, p)); continue
            n['equal'] += 1; n['equal bytes'] += i[3]; n['pointers'] += len(p[1]); j, _ = y.pop(k)
            if home(a.sec[i[1]][0]) != home(b.sec[j[1]][0]): out.append(('section', name, i[3], a.sec[i[1]][0], b.sec[j[1]][0]))
        for i, p in left:
            row = (name, i[3], a.sec[i[1]][0])
            if y:
                k = next((k for k, (_, q) in enumerate(y) if longer(p, q)), None); j, q = y.pop(k or 0)
                if k is not None: out.append(('longer',) + row + ('size %d%s' % (j[3], '' if home(row[2]) == home(b.sec[j[1]][0]) else ' [%s]' % place(b.sec[j[1]][0])),)); continue
                if not i[3] and j[3] == 1: out.append(('no size',) + row + ('size 1',)); continue
                out.append(('text' if text(i, p) else 'differs',) + row + (beside(p, q) + ' [%s]' % place(b.sec[j[1]][0]),))
            else: late.append((i, p, row, '-' if name not in v else 'one of %d' % len(x)))
        for j, q in y:
            kind = 'part' if x and left and all(text(i, p) for i, p in left) else 'our literal' if name.startswith('c2r_literal_') and a.found(q) else 'ours alone'
            out.append((kind, name, j[3], place(b.sec[j[1]][0]), '-' if name not in u else 'gcc has %d' % len(x)))
    for i, p, row, w_ in late:
        kind = 'switch' if row[0] == 'CSWTCH' else 'string' if STRING.match(row[0]) and b.found(p) else 'literal' if row[0].startswith('__compound_literal') and (i[:3] in a.reached or b.found(p)) else 'text' if text(i, p) else 'not ours'
        out.append((kind,) + row + (w_,))
    for r in out: n[r[0]] += 1
    return out, n


def controls(lst):
    """A fault of each kind planted in each unit's object that has a variable to bear it: how many, and which weren't told"""
    n, bad = collections.Counter(), 0
    with tempfile.TemporaryDirectory() as d:
        for l in open(lst):
            u, c, o = l.rstrip('\n').split('\t')[:3]; e = Obj(o); e.order, e.reached = {}, set(); had = collections.Counter(differ(c, o)[0]); C = Obj(c).vars()
            so = struct.unpack_from('<Q', e.b, 40)[0]; tab = next(x for x in e.sec if x[1] == 2)
            v = [x for k, xs in sorted(e.vars().items()) for x in xs if len(xs) == 1 and len(C.get(k, ())) == 1 and x[3] == C[k][0][3] and e.sec[x[1]][1] != 8 and x[3] >= 8]
            def told(kind, x, change):
                nonlocal bad
                b = bytearray(e.b); change(b); f = d + '/x.o'; open(f, 'wb').write(b); new = collections.Counter(differ(c, f)[0]) - had; n[kind] += 1
                if not any(r[1] == own(x[0]) and r[0] in ('differs', 'not ours', 'switch', 'string', 'literal') for r in new): bad += 1; print('WRONG: %s: %s of %s not told: %s' % (u, kind, x[0], list(new)[:2]))
            plain = next((x for x in v if not e.value(x)[1]), None)
            if plain: told('a byte', plain, lambda b: b.__setitem__(e.sec[plain[1]][4] + plain[2] + plain[3] - 1, b[e.sec[plain[1]][4] + plain[2] + plain[3] - 1] ^ 1))
            def entry(x):                                                                          # (the first pointer of a variable that means a function or a variable: where its relocation stands, and that)
                y = next(y for y in e.sec if y[1] == 4 and y[7] == x[1])
                for k in range(y[5] // 24):
                    at, i, a = struct.unpack_from('<QQq', e.b, y[4] + 24 * k)
                    if x[2] <= at < x[2] + x[3] and not any(m[:1] in '\'"' or m.startswith('__compound') for m in e.means(i >> 32, a)): return y[4] + 24 * k, i, a
            ptr = next(((x, q) for x in v if e.value(x)[1] for q in [entry(x)] if q), None)
            if ptr:
                x, (at, i, a) = ptr; was = e.means(i >> 32, a)
                other = next((k for k, s in enumerate(e.syms) if s[1] == 2 and s[0] and not e.means(k, 0) & was and own(s[0]) not in {re.sub(r'[-+]\d+$', '', m) for m in was}), None)
                if other: told('a target', x, lambda b: struct.pack_into('<QQq', b, at, struct.unpack_from('<Q', b, at)[0], other << 32 | i & 0xffffffff, 0))
                told('an addend', x, lambda b: struct.pack_into('<q', b, at + 16, a + 1))
            if v:
                x = v[0]; k = next(k for k, s in enumerate(e.syms) if (s[0], s[2], s[3]) == x[:3])
                told('a size', x, lambda b: struct.pack_into('<Q', b, tab[4] + 24 * k + 16, x[3] - 1)); told('a name', x, lambda b: struct.pack_into('<I', b, tab[4] + 24 * k, 0))
    print('planted: %s; not told %d' % (', '.join('%s %d' % x for x in n.items()), bad)); return 1 if bad or len(n) < 5 else 0


def unread(rec, plan):
    kinds, read, n, k = set(), set(), collections.Counter(), 0
    for l in open(plan):
        if l.startswith(';') or not l.strip(): continue
        u, kind, v, _ = l.rstrip('\n').split('\t'); kinds.add(kind) if u == v == '*' else read.add((u, kind, v))
    for l in open(rec):
        if l.startswith(';'): k += 'variables compared' in l; continue
        u, kind, v, _ = l.rstrip('\n').split('\t'); ok = kind in kinds or (u, kind, v) in read; n[ok] += 1
        if not ok: print('NOT READ\t%s\t%s\t%s' % (u, kind, v))
    if not k or not n: print('data: %s is no record' % rec); return 1
    print('%d rows, %d not read' % (sum(n.values()), n[False])); return 1 if n[False] else 0


def main(a):
    if a[:1] == ['--unread'] and len(a) == 3: return unread(*a[1:])
    if a[:1] == ['--list'] and len(a) == 3 or a[:1] == ['--record'] and len(a) == 4:
        t, k, rs = collections.Counter(), 0, []
        for l in open(a[1]):
            u, c, o, *e = l.rstrip('\n').split('\t')[:4]; r, n = differ(c, o, *e); t += n; k += 1; rs += [(u,) + x for x in r]
        said = '%d units: %s' % (k, ', '.join('%s %d' % x for x in sorted(t.items())))
        with open(a[2], 'w') as f:
            if len(a) == 4: f.write(";; bin/lib/data.py: %s: gcc's variables beside the Rust's, all variables compared by size, bytes and pointers; a row for each that is not equal in the objects: unit, kind, variable, bytes (plan/data.tsv says what a kind is)\n;; %s\n" % (a[3], said))
            for x in rs: f.write('\t'.join(map(str, x[:4] if len(a) == 4 else x)) + '\n')
        print(said); return 0
    if a[:1] == ['--one'] and len(a) in (3, 4):
        r, n = differ(*a[1:])
        for x in r: print('\t'.join(map(str, x)))
        print(dict(n)); return 0
    if a[:1] == ['--controls'] and len(a) == 2: return controls(a[1])
    sys.stderr.write(__doc__ + '\n'); return 2


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
