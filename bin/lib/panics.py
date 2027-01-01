"""The places where the units' Rust can panic, by reading their objects: every call of a panic of core, with its place. A panic is an oops of the kernel (rust/rt.rs), and
some are where C goes on (Arbace's doc/core/LIMITS.md), so their number is watched: plan/panics.tsv holds a line a unit, and `bin/ladder names` says a kind that nobody
has read, and a unit with more than its line.
    python3 -I bin/lib/panics.py make REF OBJECT...   REF's lines of these units, new, in the table; the others stay
    python3 -I bin/lib/panics.py show OBJECT...       each place: function, kind, line and column in the Rust"""
import bisect, collections, os, re, struct, sys
REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TABLE = REPO + '/plan/panics.tsv'
COL = ['index', 'null', 'divide', 'other']       # an index past its array, a call of a null function pointer, a division by zero (or MIN / -1)
KNOWN = {'panic_bounds_check': 'index', 'unwrap_failed': 'null', 'null_call': 'null', 'panic': 'divide'}


def cstr(b, o): return b[o:b.index(b'\0', o)].decode('latin1')
class Elf:
    def __init__(s, path):
        b = s.b = open(path, 'rb').read()
        assert b[:4] == b'\x7fELF' and b[4] == 2, path
        off, = struct.unpack_from('<Q', b, 40); n, x = struct.unpack_from('<HH', b, 60)
        s.sh = [struct.unpack_from('<IIQQQQIIQQ', b, off + 64 * i) for i in range(n)]
        s.name = [cstr(b, s.sh[x][4] + h[0]) for h in s.sh]
        s.sym = []; s.rel = {}
        for h in s.sh:
            if h[1] == 2:
                st = s.sh[h[6]][4]
                for o in range(h[4], h[4] + h[5], 24):
                    nm, info, oth, sx, v, sz = struct.unpack_from('<IBBHQQ', b, o)
                    s.sym.append((cstr(b, st + nm), info & 15, sx, v, sz))
        for h in s.sh:
            if h[1] == 4:
                s.rel[h[7]] = sorted((o, i & 0xffffffff, i >> 32, a) for o, i, a in struct.iter_unpack('<QQq', b[h[4]:h[4] + h[5]]))
def short(n):
    m = re.findall(r'(?<=\D)(\d+)(_?[A-Za-z_][A-Za-z0-9_]*)', n)
    # the path's last part: walk the v0 mangling's lengths
    out = []; i = 0
    if not n.startswith('_R'): return n
    for m in re.finditer(r's[0-9a-zA-Z]*_|\d+', n):
        if m.start() < i or not m.group()[0].isdigit(): continue
        k = int(m.group()); j = m.end()
        if j < len(n) and n[j] == '_': j += 1
        if 0 < k <= len(n) - j: out.append(n[j:j + k]); i = j + k
    return out[-1] if out else n
PAN = re.compile(r'core9panicking|core6option|core6result|core5slice|core3str|core3num|core4cell|core3fmt|core4iter|core4char|panic')
def scan(path):
    e = Elf(path); rows = []
    fns = {}
    for n, t, sx, v, sz in e.sym:
        if t == 2 and 0 < sx < 0xff00: fns.setdefault(sx, []).append((v, sz, n))
    for l in fns.values(): l.sort()
    def loc(sx, off):
        for o, t, sy, a in e.rel.get(sx, ()):
            if o == off and t == 1:
                S = e.sym[sy]
                if not 0 < S[2] < 0xff00: return
                at = e.sh[S[2]][4] + S[3] + a; ln, li, co = struct.unpack_from('<QII', e.b, e.sh[sx][4] + off + 8)
                if not 3 < ln <= 300 or not li or not co or at + ln > len(e.b) or e.b[at + ln - 3:at + ln] != b".rs": return
                return e.b[at:at + ln].decode('latin1'), li, co
    for sx, rels in e.rel.items():
        if not e.sh[sx][2] & 4: continue
        code = e.sh[sx][4]; last = None; pend = []
        F = fns.get(sx, []); starts = [f[0] for f in F]
        for o, t, sy, a in rels:
            S = e.sym[sy]; k = bisect.bisect_right(starts, o) - 1
            fn = F[k][2] if k >= 0 else '?' + e.name[sx]
            if 0 < S[2] < 0xff00:
                x = S[3] + a + (4 if t in (2, 4) else 0)
                if 0 <= x and x + 24 <= e.sh[S[2]][5] and not e.sh[S[2]][2] & 4:
                    L = loc(S[2], x)
                    if L: pend.append((L, fn, o))
            elif S[2] == 0 and PAN.search(S[0]) and S[0].startswith('_R'):
                op = e.b[code + o - 1]
                kind = short(S[0]) if op in (0xe8, 0xe9) else 'address of ' + short(S[0])
                mine = [p for p in pend if p[1] == fn] 
                L = mine[-1][0] if mine else ('?', 0, 0)
                bound = ''
                if 'bounds' in kind and mine:
                    c = e.b[code + max(0, mine[-1][2] - 24):code + o]
                    m = re.findall(rb'\xbe(....)', c, re.S)
                    if m: bound = str(struct.unpack('<I', m[-1])[0])
                rows.append((fn, kind, L, bound, len(mine) > 1 and [p[0][1:] for p in mine[:-1]] or []))
                pend = [p for p in pend if p[1] != fn]
        for p in pend: rows.append((p[1], 'location without its call', p[0], '', []))
        # a call of c2r_rt's null_call, a function of its own that panics: the caller is what matters
        for o, t, sy, a in rels:
            S = e.sym[sy]
            if t in (2, 4) and 0 < S[2] < 0xff00 and e.b[code + o - 1] in (0xe8, 0xe9):
                G = fns.get(S[2], []); j = bisect.bisect_right([g[0] for g in G], S[3] + a + 4) - 1
                if j >= 0 and short(G[j][2]) == 'null_call' and G[j][0] == S[3] + a + 4:
                    k = bisect.bisect_right(starts, o) - 1
                    rows.append((F[k][2] if k >= 0 else '?' + e.name[sx], 'null_call', ('', 0, 0), '', []))
    return rows


def count(o):
    """({kind of COL: number}, the kinds of core's that KNOWN has not, {kind: functions}) of the object O."""
    c, new, f = collections.Counter(), set(), collections.defaultdict(set)
    for fn, kind, at, bound, more in scan(o):
        if kind == 'panic' and short(fn) == 'null_call': continue        # (its callers are counted)
        k = KNOWN.get(kind)
        if k is None: new.add(kind); k = 'other'
        c[k] += 1 + len(more); f[k].add(short(fn))
    return c, new, f


def table():
    return {(r[0], r[1]): [int(x) for x in r[2:]] for r in (l.rstrip('\n').split('\t') for l in open(TABLE) if l[0] != ';')}


def over(ref, objs):
    """What is wrong with the panics of {unit: object}, lines; [] when each unit has at most its line's, of known kinds."""
    old, r = table(), []
    for u, o in sorted(objs.items()):
        c, new, f = count(o); was = old.get((ref, u))
        if new: r.append('%s: a kind of panic nobody has read: %s' % (u, ' '.join(sorted(new))))
        if was is None:
            if c: r.append('%s: not in plan/panics.tsv: %s' % (u, ', '.join('%s %d' % (k, c[k]) for k in COL if c[k])))
            continue
        for k, a in zip(COL, was):
            if c[k] > a: r.append('%s: %s %d, the table has %d: in %s' % (u, k, c[k], a, ' '.join(sorted(f[k]))[:300]))
    return r


def make(ref, objs):
    t = table() if os.path.exists(TABLE) else {}
    for u, o in objs.items(): c = count(o)[0]; t[ref, u] = [c[k] for k in COL]
    with open(TABLE, 'w') as f:
        f.write(";; bin/lib/panics.py make: how often a unit's Rust can panic, by its object: a reference, a unit, %s\n" % ', '.join(COL))
        for (r, u), v in sorted(t.items()): f.write('\t'.join([r, u] + [str(x) for x in v]) + '\n')


def main(argv):
    if len(argv) > 2 and argv[0] == 'make': make(argv[1], {os.path.basename(o)[:-2]: o for o in argv[2:]}); return 0
    if len(argv) > 1 and argv[0] == 'show':
        for o in argv[1:]:
            for fn, kind, (file, line, col), bound, more in scan(o):
                for at in [(line, col)] + list(more): print(os.path.basename(o)[:-2], short(fn), kind, *at, bound, sep='\t')
        return 0
    print(__doc__); return 2


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
