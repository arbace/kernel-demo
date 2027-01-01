#!/usr/bin/env python3
"""judge_smp.py OURS C C.. [--all] [--from-init] | --learn C C.. | --strength C C.. | --controls: a start on more than one processor against several starts of C's kernel on the same machine: the lines, and their order where C has one.
With two processors two starts of one kernel don't say their lines in one order, and a few lines come or stay away. What may vary is learned from C's starts and from nothing else; ours is never looked at for it.
 lines  a line (judge_q35.py's classes taken out: times, and what goes with the size of the image, which no start of C can show) that every start of C has as often, ours has as often. A line whose numbers or words differ among C's starts
        is held by the words that are alike in all of them. What C has in some starts only may be there or not; what C never has may not.
 order  every line belongs to a stream: what one processor (`cpu 1: ..`), one device or one part of the kernel says, by the words before its first colon. The lines after `init: begins` that are not the kernel's are one stream, since one process writes them.
        Within a stream, a line that stands before another in all of C's starts stands before it in ours.
        Between streams the same holds as soon as the two are further apart, in every start of C, than their streams were ever seen to roam. How far a stream roams is learned by holding each of C's starts against the others.
The verdict says how many lines and pairs were held: a judge that holds little says so. --learn prints which streams roam and how far, and what each of C's starts would have been told had it been ours, judged against the others: the rate of false alarms.
--strength: one start of C's altered in five ways at many places, each judged against all of them: how many of the changes are seen. Two starts of C are the least; what three or more agree on is worth more.
--from-init: only from process 1's first line on, for a kernel that was started another way (a vmlinux with a fault planted in it)."""
import collections, os, random, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from judge_q35 import cls, text, glued, SLOW
from judge_deep import words
SHAPE = re.compile(r'0x[0-9a-f]+|\b[0-9a-f]{8,}\b|\d+')
PART, BEGINS = re.compile(r'init: part (\w+)$'), re.compile(r'init: begins')
# Lines by name, each with its reason. A line without a place: held as often as C has it, wherever in the start it comes.
#   the clock's three: a timer begun early in the boot says them after so much time, whatever the boot has come to by then (plan/SMP.md, the timed starts)
#   the processor's speed: told early or late, by which way of measuring it answered first
#   the keyboard: found by a thread of its own, beside the clock card's four lines
PLACELESS = re.compile(r"tsc: (Refined TSC clocksource|Detected )|clocksource: (tsc: mask|Switched to clocksource tsc$)|input: AT Translated Set 2 keyboard")
#   and not judged, only counted: the watchdog that compares two emulated clocks of a busy host. It comes or stays away in C's own starts; which clock counts then is seen in no answer
WATCHDOG = re.compile(r"clocksource: (Marking clocksource tsc unstable|Watchdog |Clocksource +tsc interval|Switched to clocksource hpet)|sched_clock: Marking unstable|TSC found unstable|tsc: (Marking TSC unstable|using HPET reference)")
CPU = re.compile(r'(?:kernel: )?cpu (\d+): ')


def load(t):
    "{segment: [line]}: what stands before process 1, before its first part, and each part."
    out, at = collections.OrderedDict(), 'kernel'; dogs = 0
    for l in t:
        l = cls(l)[0].rstrip()
        if not l.strip() or SLOW.match(l): continue
        if at == 'kernel' and BEGINS.match(l): at = 'init'
        if WATCHDOG.match(l[8:] if l.startswith('kernel: ') else l): dogs += 1; continue
        m = PART.match(l)
        if m: at = 'part ' + m[1]
        out.setdefault(at, []).append(l)
    out.dogs = dogs; return out


def stream(seg, l):
    m = CPU.match(l)
    if m: return 'cpu ' + m[1]
    if seg != 'kernel' and not l.startswith('kernel: ') and not re.match(r'(\[ *\d+\.\d+\] )?(ata\d|sd |scsi |usb |pci |input:|random:|clocksource:|tsc:|sysrq:|\S+: module)', l): return 'process 1'
    l = l[8:] if l.startswith('kernel: ') else l; i = l.find(': '); return SHAPE.sub('#', l[:40]) if i < 0 or i > 48 else l[:i]


def bare(l): return SHAPE.sub('#', l[8:] if l.startswith('kernel: ') else l)


class Learned:
    "What C's starts have in common, segment by segment."
    def __init__(self, starts):
        # a line of the kernel's that C's starts have in one part here and in another there (the clock's, which come after so many seconds) belongs to no part: only how often a whole start has it is held
        at = [collections.Counter((s, bare(l)) for s in c for l in c[s] if s == 'kernel' or l.startswith('kernel: ')) for c in starts]; of = collections.defaultdict(set); raw = {bare(l): l[8:] if l.startswith('kernel: ') else l for c in starts for s in c for l in c[s]}
        for s, l in set().union(*at): of[l].add(s)
        self.loose = {}
        for l, ss in of.items():
            v = [sum(a[(s, l)] for s in ss) for a in at]
            if PLACELESS.match(raw[l]) or len(ss) > 1 and any(a[(s, l)] != at[0][(s, l)] for a in at for s in ss): self.loose[l] = (min(v), max(v))
        starts = [self.firm(c)[0] for c in starts]
        self.n, self.c, self.roam = len(starts), starts, {}; self.segs = list(dict.fromkeys(s for c in starts for s in c)); self.key = {}
        for s in self.segs: self.key[s] = self.keys(s)
        if self.n > 1: self.learn()
    def firm(self, c):
        "A start without the lines that belong to no part, and how often it has each of those."
        d, k = collections.OrderedDict(), collections.Counter()
        for s in c:
            d[s] = []
            for l in c[s]:
                b = bare(l)
                if b in self.loose and (s == 'kernel' or l.startswith('kernel: ')): k[b] += 1
                else: d[s].append(l)
        return d, k
    def keys(self, s):
        "The lines all starts have as often, exactly; then, by their shape, those with other numbers; then those that come or stay away."
        cs = [c.get(s, []) for c in self.c]; k = [collections.Counter(c) for c in cs]; exact = {l: k[0][l] for l in k[0] if all(x[l] == k[0][l] for x in k)}
        rest = [[l for l in c if l not in exact] for c in cs]; g = [collections.defaultdict(list) for _ in cs]
        for a, r in zip(g, rest):
            for l in r: a[SHAPE.sub('#', l)].append(l)
        by, some = {}, {}
        for h in dict.fromkeys(h for a in g for h in a):
            v = [a.get(h, []) for a in g]
            if len({len(x) for x in v}) == 1: by[h] = [[x[i] for x in v] for i in range(len(v[0]))]
            else: some[h] = v
        return exact, by, some
    def ident(self, s, ls):
        "Each line's name in the order: (text, how many before it), or (shape, how many before it); None for one that may stay away or is not known."
        exact, by, some = self.key[s]; k, o = collections.Counter(), []
        for l in ls:
            h = l if l in exact else SHAPE.sub('#', l)
            if l not in exact and h not in by: o.append(None); continue
            t = (l in exact, h); o.append(t + (k[t],)); k[t] += 1
        return o
    def places(self, s, ls):
        p, i = {}, 0
        for x in self.ident(s, ls):
            if x is not None: p[x] = i; i += 1
        return p
    def turned(self, s, ours, refs):
        "Pairs (x, y, how far apart at least) that stand as x, y in all of REFS (places by name) and as y, x in OURS."
        names = [x for x in sorted(refs[0], key=refs[0].get) if x in ours and all(x in r for r in refs)]; q = [ours[x] for x in names]; out = []; low = []
        m = 1 << 60       # (the least place of ours among the names after this one: most names have no pair at all)
        for v in reversed(q): low.append(m); m = min(m, v)
        low.reverse()
        for i, x in enumerate(names):
            if low[i] > q[i]: continue
            for j in range(i + 1, len(names)):
                if q[j] < q[i]:
                    d = min(r[names[j]] - r[x] for r in refs)
                    if d > 0: out.append((x, names[j], d))
        return out
    def learn(self):
        "Each start against the others: the line in most turned pairs is the one that roams, by the widest of them; its pairs go, and again until none is left."
        self.told = [0] * self.n; self.any = set()      # (any: shapes of lines alike but for a number, two of which C has turned: the order of such lines is chance, also of the pairs that so few starts happen to have one way)
        for s in self.segs:
            ps = [self.places(s, c.get(s, [])) for c in self.c]
            for i in range(self.n):
                t = self.turned(s, ps[i], ps[:i] + ps[i + 1:]); self.told[i] += len(t)
                same = lambda a, b: self.shape(s, a) == self.shape(s, b); self.any |= {(s, self.shape(s, a)) for a, b, _ in t if same(a, b)}
                name = lambda x: (s, stream(s, x[1] if x[0] else self.key[s][1][x[1]][x[2]][0]))
                while t:
                    k = collections.Counter(x for a, b, _ in t for x in (a, b)); top = max(k.values()); x = min((x for x in k if k[x] == top), key=str)
                    st = name(x); self.roam[st] = max(self.roam.get(st, 0), max(d for a, b, d in t if x in (a, b))); t = [p for p in t if x not in p[:2]]
    def shape(self, s, x): return SHAPE.sub('#', x[1])
    def free(self, s, a, b, d):
        if self.shape(s, a) == self.shape(s, b) and (s, self.shape(s, a)) in self.any: return True
        text_ = lambda x: x[1] if x[0] else self.key[s][1][x[1]][x[2]][0]
        u, v = stream(s, text_(a)), stream(s, text_(b)); 
        if u == v: return False
        return d <= max(self.roam.get((s, u), 0), self.roam.get((s, v), 0), self.usual(s))
    def usual(self, s):
        "A stream that was never seen to roam may still do so: the middle of what the others of its segment do."
        r = sorted(v for (t, _), v in self.roam.items() if t == s); return r[len(r) // 2] if r else 0
    def judge(self, o):
        bad, held, gone, new = [], collections.Counter(), collections.OrderedDict(), collections.OrderedDict(); held["lines of the clocks' watchdog, not judged"] = getattr(o, 'dogs', 0); o, k = self.firm(o)
        for l, (a, b) in self.loose.items():
            held['lines C has now in one part, now in another'] += k[l]
            if not a <= k[l] <= b: bad.append(('the whole start', 'said %s times by C, wherever it is, %d here' % (a if a == b else '%d to %d' % (a, b), k[l]), l, l if k[l] else ''))
        for s in dict.fromkeys(self.segs + list(o)):
            if s not in o or s not in self.key: bad.append((s, 'the whole part', 'not here' if s not in o else 'C has none', '')); continue
            if not all(s in c for c in self.c): held['parts that C has in some starts'] += 1; continue
            exact, by, some = self.key[s]; ls = o[s]; k = collections.Counter(ls); less, more = [], []
            for l, n in exact.items():
                if k[l] < n: less += [l] * (n - k[l])
                elif k[l] > n: more += [l] * (k[l] - n)
                held['lines'] += min(n, k[l])
            g = collections.defaultdict(list)
            for l in ls:
                if l not in exact: g[SHAPE.sub('#', l)].append(l)
            for h, w in g.items():
                if h in by:
                    v = by[h]; less += [x[0] for x in v[len(w):]]; more += w[len(v):]
                    for x, y in zip(v, w):
                        a, b = [words(z) for z in x], words(y); held['lines by their words'] += 1
                        if len({len(z) for z in a} | {len(b)}) == 1:
                            no = [j for j in range(len(b)) if all(z[j] == a[0][j] for z in a) and b[j] != a[0][j]]; free_ = sum(any(z[j] != a[0][j] for z in a) for j in range(len(b))); held['words free'] += free_
                            if no: bad.append((s, 'alike in all of C: %s, here: %s' % (' '.join(a[0][j] for j in no[:6]), ' '.join(b[j] for j in no[:6])), x[0], y))
                        else: bad.append((s, 'another number of words', x[0], y))
                elif h in some: held['lines C has in some starts'] += len(w)
                else: more += w
            for h, v in by.items():
                if h not in g: less += [x[0] for x in v]
            for h, v in some.items():
                if h not in g and all(v): less.append(v[0][0])
            gone[s], new[s] = less, more
            ps = [self.places(s, c[s]) for c in self.c]; me = self.places(s, ls); held['pairs'] += len(me) * (len(me) - 1) // 2; t = [p for p in self.turned(s, me, ps)]; tell = [p for p in t if not self.free(s, *p)]; held['pairs another way than in C, within what roams'] += len(t) - len(tell)
            while tell:
                c = collections.Counter(x for a, b, _ in tell for x in (a, b)); top = max(c.values()); x = min((x for x in c if c[x] == top), key=str); p = next(p for p in tell if x in p[:2]); tell = [q for q in tell if x not in q[:2]]
                y = p[1] if p[0] == x else p[0]; f = lambda x: x[1] if x[0] else by[x[1]][x[2]][0]
                bad.append((s, 'moved: C always has it %s, by %d lines or more' % ('before' if p[0] == x else 'after', p[2]), f(y), f(x)))
        for s in new:      # a line that came in another part than in every start of C: one line moved, not one missing and one that C never says
            for l in list(new[s]):
                z = next((z for z in gone if z != s and l in gone[z]), None)
                if z: new[s].remove(l); gone[z].remove(l); bad.append((s, 'moved here from "%s", where all of C have it' % z, l, l))
        for s in new:
            less, more, exact = gone[s], new[s], self.key[s][0]
            if less and more: less, more, n = glued(less, more); more, less, m = glued(more, less); held['pieces put together again'] += n + m
            for l in more: bad.append((s, 'C has it %s' % ('less often' if l in exact else 'never'), '', l))
            for l in less: bad.append((s, 'missing', l, ''))
        whole = lambda x: collections.Counter(l for ls in x.values() for l in ls); cs = [whole(c) for c in self.c]; me = whole(o)      # what C's starts have in one part or another, but as often in all
        for l in dict.fromkeys(l for s in self.key for v in self.key[s][2].values() for x in v for l in x):
            n = cs[0][l]
            if n and all(c[l] == n for c in cs) and me[l] != n: bad.append(('the whole start', 'said %d times by C, wherever it is, %d here' % (n, me[l]), l, l if me[l] else ''))
        return bad, held


def read(f):
    c = load(text(f))
    if '--from-init' not in sys.argv: return c
    d = collections.OrderedDict((s, [l for l in c[s] if not PLACELESS.match(l[8:] if l.startswith('kernel: ') else l)]) for s in c if s != 'kernel'); d.dogs = c.dogs; return d


def altered(c, seed, each):
    "One start altered in five ways at EACH places: (what, the start)."
    r = random.Random(seed); at = [(s, i) for s in c for i in range(len(c[s])) if len(c[s][i]) > 3]
    def put(s, ls): d = collections.OrderedDict(c); d[s] = ls; return d
    for _ in range(each):
        s, i = r.choice(at); ls = c[s]; l = ls[i]; yield 'a line out', (s, i), put(s, ls[:i] + ls[i + 1:]); yield 'a line twice', (s, i), put(s, ls[:i] + [l] + ls[i:])
        m = list(re.finditer(r'\d', l)); w = list(re.finditer(r'[a-z]', l))
        if m: j = r.choice(m).start(); yield 'a digit changed', (s, i), put(s, ls[:i] + [l[:j] + str((int(l[j]) + 1) % 10) + l[j + 1:]] + ls[i + 1:])
        if w: j = r.choice(w).start(); yield 'a letter changed', (s, i), put(s, ls[:i] + [l[:j] + ('q' if l[j] != 'q' else 'z') + l[j + 1:]] + ls[i + 1:])
        rest = ls[:i] + ls[i + 1:]
        for d in (1, 10, 100):
            if i + d < len(ls) and len(set(ls[i:i + d + 1])) > 1: yield 'a line %d later' % d, (s, i), put(s, rest[:i + d] + [l] + rest[i + d:])


def controls():      # (synthetic, so that each is known to be what it says; --strength does the same to real starts)
    k = ['Linux', 'smp: Bringing up secondary CPUs ...', 'smp: Brought up 1 node, 2 CPUs', 'ata1: SATA link up', 'ata2: SATA link down', 'net: one', 'net: two', 'serio: a port', 'clk: now 5 of 9', 'zz: ready']; e = ['init: begins, process 1', 'init: part race', 'race: 2 at work, sum 2000', 'cpu 0: takes', 'cpu 0: gives', 'cpu 1: takes', 'cpu 1: gives', 'init: part race: through', 'init: ends']
    def start(a, b, n, late): x = k[:]; x[3], x[4] = (x[4], x[3]) if a else (x[3], x[4]); x[8] = 'clk: now %d of 9' % n; x += ['tsc-ours: refined'] if late else []; y = e[:]; y[3:7] = (e[3], e[5], e[4], e[6]) if b else e[3:7]; y.insert(1 if n < 7 else 3, 'kernel: hpet-ours: slow'); return x + y
    C = Learned([load(start(*v)) for v in ((0, 0, 5, 0), (1, 1, 7, 1), (0, 1, 8, 0))]); r = start(1, 0, 6, 1); bad = 0
    def alt(f): x = r[:]; f(x); return x
    def swap(a, b):
        def g(x): i, j = x.index(a), x.index(b); x[i], x[j] = x[j], x[i]
        return g
    sub = lambda a, b: (lambda x: x.__setitem__(x.index(a), b)); rows = [('as C, in an order of its own where C has none', r, 0), ('without the line C has in some starts', alt(lambda x: x.remove('tsc-ours: refined')), 0), ('another number where C has several', alt(sub('clk: now 6 of 9', 'clk: now 3 of 9')), 0),
      ('the number C has alike', alt(sub('clk: now 6 of 9', 'clk: now 6 of 8')), 1), ('a line missing', alt(lambda x: x.remove('net: two')), 1), ('a line twice', alt(lambda x: x.insert(6, 'net: two')), 1), ('a line changed', alt(sub('smp: Brought up 1 node, 2 CPUs', 'smp: Brought up 1 node, 1 CPU')), 1), ('a line C never says', alt(lambda x: x.insert(6, 'BUG: late')), 1),
      ('two lines of one part of the kernel turned', alt(swap('net: one', 'net: two')), 1), ('a line moved to where C never has it', alt(lambda x: (x.remove('zz: ready'), x.insert(1, 'zz: ready'))), 1), ('two lines of one processor turned', alt(swap('cpu 1: takes', 'cpu 1: gives')), 1), ('a processor for the other', alt(sub('cpu 1: gives', 'cpu 0: gives')), 1), ('a lost addition', alt(sub('race: 2 at work, sum 2000', 'race: 2 at work, sum 1999')), 1),
      ('a clock\'s line in another part than in any start of C', alt(lambda x: (x.remove('kernel: hpet-ours: slow'), x.insert(x.index('init: ends'), 'kernel: hpet-ours: slow'))), 0), ('that line twice', alt(lambda x: (x.append('kernel: hpet-ours: slow'), x.append('kernel: hpet-ours: slow'))), 1), ('a line of the kernel\'s that came after process 1 began', (lambda x: (x.remove('zz: ready'), x.insert(x.index('init: part race'), 'zz: ready'), x)[2])(r[:]), 1), ('the two disks\' lines, which C has either way', alt(swap('ata1: SATA link up', 'ata2: SATA link down')), 0), ('the end lacks', r[:-1], 1), ('a part lacks', [x for x in r if not re.match('init: part|race|cpu ', x)], 1)]
    for w, t, want in rows: got = bool(C.judge(load(t))[0]); bad += got != bool(want); print('judge-smp: %s: %s: %s' % ('ok' if got == bool(want) else 'WRONG', w, 'refused' if got else 'passes'))
    print('judge-smp: %d of %d controls as they should be' % (len(rows) - bad, len(rows)))
    return 1 if bad else 0


if __name__ == '__main__':
    a = [x for x in sys.argv[1:] if x[:2] != '--']; many = '--all' in sys.argv
    if '--controls' in sys.argv: sys.exit(controls())
    if len(a) < 2 + ('--learn' not in sys.argv and '--strength' not in sys.argv): sys.exit(__doc__)
    if '--learn' in sys.argv:
        c = [read(f) for f in a]; L = Learned(c)
        for (s, t), v in sorted(L.roam.items(), key=lambda x: -x[1])[:None if many else 12]: print('judge-smp: %s: "%s" roams by %d' % (s, t, v))
        for i, f in enumerate(a):
            if len(a) > 2: b, h = Learned(c[:i] + c[i + 1:]).judge(c[i]); print('judge-smp: %s against the others: %d told' % (f, len(b))); [print('  %s: %s | %s | %s' % (s, w, x[:110], y[:110])) for s, w, x, y in b[:None if many else 6]]
        sys.exit(0)
    if '--strength' in sys.argv:
        c = [read(f) for f in a]; L = Learned(c); seen, n = collections.Counter(), collections.Counter()
        for what, where, d in altered(c[0], 7, 60): n[what] += 1; seen[what] += bool(L.judge(d)[0])
        print('judge-smp: seen: %s' % ', '.join('%s %d of %d' % (w, seen[w], n[w]) for w in sorted(n))); sys.exit(0)
    L = Learned([read(f) for f in a[1:]]); bad, held = L.judge(read(a[0]))
    for s, w, x, y in bad[:None if many else 40]: print('%s: %s\n< %s\n> %s' % (s, w, x[:300], y[:300]))
    print('judge-smp: %s: %d differences; %s; against %d starts of C' % ('NOT THE SAME' if bad else 'the same', len(bad), ', '.join('%d %s' % (v, k) for k, v in held.items()), len(a) - 1)); sys.exit(1 if bad else 0)
