#!/usr/bin/env python3
"""judge_deep.py OURS C C.. [--all] | --controls: what init/deep's parts printed on a kernel (OURS) against several starts of the C kernel on the same machine. python3 -I.
Nothing is written down here as allowed to vary: a word or a number of a line is held when every start of C's has it alike, and is free when they differ among themselves. So:
- a line is known within its part by what stands before its first `: ` or ` = `, or its second, where that is said once; else by its shape, numbers left out, and its place among those of that shape;
- where C's starts have the line as often as one another, OURS must have it as often, and each word that is alike in all of C's must be OURS' too;
- where they have it more or less often, OURS must have it if all of C's do, and may not have it if none does;
- a line whose number of words itself varies in C's is held by the words that all of C's have in it.
Numbers of processes and times of day in the kernel's own lines are not compared. Two classes are let pass and counted, because the two images are not of one size: PLACE, a kernel address and what stands behind a symbol in a stack (`+0x12/0x340`); AMOUNT, a number of 1000 or more that is less than C's by at most half a percent (limits the kernel works out from the memory that its image leaves).
The answer names each difference, and counts the words held and free: a part whose words are all free judges nothing, and is told."""
import re, sys, collections

TOK = re.compile(r'0x[0-9a-f]+|[A-Za-z_][A-Za-z_]*|\d+|[^\sA-Za-z_0-9]')
LOST = re.compile(r'\*\* \d+ printk messages dropped \*\*\n?')


PLACE = re.compile(r'\+0x[0-9a-f]+/0x[0-9a-f]+|(?:0x)?ffff[89cef][0-9a-f]{11}(?![0-9a-f])')
let = collections.Counter()


# numbers of processes and times of day in the kernel's own lines: two starts of C may have them alike by chance
WHO = [(re.compile(r'\baudit\(\d+\.\d+:'), 'audit(WHEN:'), (re.compile(r'\b(p?pid)=\d+'), r'\1=WHO'), (re.compile(r'(?<=kernel: )(.*\b)(init|traps: init)\[\d+\]'), r'\1\2[WHO]'), (re.compile(r'\bPID: \d+'), 'PID: WHO'), (re.compile(r'\(elapsed \d+\.\d+ seconds\)'), '(elapsed WHEN)'), (re.compile(r'\bata\d+: SATA link down'), 'ataN: SATA link down'), (re.compile(r'[0-9a-f]{8}-[0-9a-f]{8} : Kernel (code|rodata|data|bss)'), r'PLACE : Kernel \1'),
  (re.compile(r'(?<=Memory: )\d+K(/\d+K available) \(.*'), r'SIZE\1 (SIZES)'), (re.compile(r'(Freeing unused kernel image \([^)]*\) memory:) \d+K'), r'\1 SIZE'), (re.compile(r'likely on CPU \d+ \(core \d+, socket \d+\)'), 'likely on CPU ANY'),
  (re.compile(r'\d+\.\d+ BogoMIPS( \(lpj=\d+\))?'), 'SPEED BogoMIPS'), (re.compile(r'(setting system clock to ).*'), r'\1WHEN'), (re.compile(r'\binit\[\d+\]'), 'init[WHO]'), (re.compile(r'\btsc-early\b'), 'tsc'),
  # the state of the whole machine, as sysrq and an oops tell it: which number a thread of the kernel got, its times, and what depends on the image's size
  (re.compile(r'\b(t?gid|pid|ppid):\s*\d+'), r'\1:WHO'), (re.compile(r'^((?:kernel: )?[ >]?[ SDRTXZPI] +\S+) +\d+ +\d+ .*'), r'\1 TIMES'), (re.compile(r'lowmem_reserve\[\]:.*'), 'lowmem_reserve[]: SIZES'), (re.compile(r'\d+ pages reserved'), 'SIZE pages reserved'), (re.compile(r'\b(min|low|high):\d+kB'), r'\1:SIZE'), (re.compile(r'^((?:kernel: )?  \.(?:base|last_tick|idle_\w+|next_timer|last_jiffies|tick_stopped|expires_next|nr_\w+)\s*:).*'), r'\1 WHEN'), (re.compile(r'^(?:kernel: )?(Workqueue: ).*'), r'\1WORK')]
def wholess(l):
    for a, b in WHO: l = a.sub(b, l)
    return l


# what the compiler decides, not the kernel: the registers of a dump, the bytes of its code, the calls it unwinds and what else lay on the stack. Left out and counted; where it happened (RIP) and what was said of it stay.
DUMP = re.compile(r'(kernel: )?(Code: |R(AX|DX|BP|10|13): [0-9a-fP]|RSP: |(<TASK>|</TASK>|<IRQ>|</IRQ>)$| (\? )?[A-Za-z_][\w.]*(PLACE| ?\+)|Call Trace:|FS:  |CS:  |CR2: |DR[03]: )')
def amount(x, y):
    if not (x.isdigit() and y.isdigit()) or int(x) < 1000 or not 0.995 * int(x) <= int(y) <= int(x): return False
    let['amount'] += 1; return True


def parts(t):
    out, name = collections.OrderedDict(), 'init'
    for l in PLACE.sub('PLACE', re.sub(r'(?<=\d)(sysrq: )', r'\n\1', LOST.sub('', t.replace('\r', '')))).split('\n'):
        m = re.match(r'init: part (\w+)$', l)
        if m: name = m.group(1)
        if DUMP.match(l): let['dump'] += 1; continue
        if l and not CLOCK.match(l): out.setdefault(name, []).append(wholess(l))
    return out


def shape(l): return re.sub(r'0x[0-9a-f]+|\b[0-9a-f]{8,}\b|\d+', '#', l)


def heads(l):
    m = [x.start() for x in re.finditer(r': | = ', l)]; return [l[:i] for i in m[:2]]


# long runs of hex digits, as words of four bytes; the clock's own words, which come when they come, and what a mount says again each time it is begun anew
BLOB = re.compile(r'(?<![0-9A-Za-z])(?:[0-9a-f]{8}){2,}(?![0-9A-Za-z])')
CLOCK = re.compile(r'kernel: (tsc: Refined|cgroup: Unknown subsys name|clocksource: |hrtimer: interrupt took|workqueue: .* hogged|audit: type=\d+ audit\(\d+\.\d+:\d+\): apparmor="STATUS")')
def words(l): return TOK.findall(BLOB.sub(lambda m: ' '.join('0x' + m.group()[i:i + 8] for i in range(0, len(m.group()), 8)), l))


def judge(ours, refs):
    R, C = parts(ours), [parts(c) for c in refs]; bad, stat = [], {}
    names = [n for n in C[0]] + [n for c in C[1:] for n in c if n not in C[0]]; names = list(dict.fromkeys(names + list(R)))
    for n in names:
        cs, r = [c.get(n, []) for c in C], R.get(n, [])
        if not r or not all(cs): bad.append((n, 'the part', 'in %d of %d starts of C' % (sum(map(bool, cs)), len(cs)), 'here' if r else 'not here')); continue
        once = None
        for c in cs:
            k = collections.Counter(h for l in c for h in heads(l)); u = {h for h, m in k.items() if m == 1}; once = u if once is None else once & u
        def table(ls):
            t, at = collections.OrderedDict(), []
            for l in ls: h = next((h for h in heads(l) if h in once), None); t.setdefault(('head', h) if h else ('shape', shape(l)), []).append(l)
            return t
        tc, tr = [table(c) for c in cs], table(r); held = free = weak = 0
        for k in dict.fromkeys([k for t in tc for k in t] + list(tr)):
            v, w = [t.get(k, []) for t in tc], tr.get(k, []); m = [len(x) for x in v]
            if not any(m): bad.append((n, 'C never says', '', w[0])); continue
            if min(m) == max(m):
                if len(w) != m[0]: bad.append((n, 'said %d times by C, %d here' % (m[0], len(w)), v[0][0], w[0] if w else '')); continue
                for i, l in enumerate(w):
                    x, y = [words(a[i]) for a in v], words(l)
                    if len({len(a) for a in x}) == 1:
                        if len(y) != len(x[0]): bad.append((n, 'another number of words', v[0][i], l)); continue
                        no = [j for j in range(len(y)) if all(a[j] == x[0][j] for a in x) and y[j] != x[0][j] and not amount(x[0][j], y[j])]
                        fr = sum(any(a[j] != x[0][j] for a in x) for j in range(len(y))); free += fr; held += len(y) - fr
                        if no: bad.append((n, 'C alike: %s, here: %s' % (' '.join(x[0][j] for j in no[:6]), ' '.join(y[j] for j in no[:6])), v[0][i], l))
                    else:
                        weak += 1; all_ = set(x[0]).intersection(*x[1:]); miss = [a for a in all_ if a not in y and not a.isdigit() and a[:2] != '0x']; held += len(all_)
                        if miss: bad.append((n, 'words of all of C missing: %s' % ' '.join(sorted(miss)[:6]), v[0][i], l))
            elif min(m) and not w: bad.append((n, 'said by each of C, not here', v[0][0], ''))
            else: weak += len(w)
        stat[n] = (len(r), held, free, weak)
    return bad, stat


def controls():
    c = ['init: begins\ninit: part one\na: 1 at 0x%x\nb: %d of 9\nmany %d\nmany %d\nl: x%s\ninit: part one: through\ninit: ends' % (a, b, a, a + 1, d) + '\nkernel: audit: type=1300 audit(1798761607.927:49): pid=560 uid=7 ppid=4\nrow: 0011223300aa55ff%08x\nlimit: 40000 stack: f+0x1%d/0x200 ffffffff8123456%d' % (a, b, b) for a, b, d in ((77, 3, ''), (78, 5, ' y'))]; c[1] = c[1]
    r = c[0].replace('0x4d', '0x99').replace('b: 3', 'b: 8'); T = lambda a, b: r.replace(a, b, 1)
    rows = [('another process at another time', T('607.927:49): pid=560', '609.1:49): pid=99'), 0), ('another user in such a line', T('uid=7', 'uid=8'), 1), ('another number of the record', T('927:49', '927:50'), 1), ('as C, with other values where C differs', r, 0), ('a value C has alike', T('a: 1', 'a: 2'), 1), ('a word', T('of 9', 'or 9'), 1), ('a line less', T('b: 8 of 9\n', ''), 1), ('a line more', T('b: 8', 'warning\nb: 8'), 1), ('one of many less', T('many 77\n', ''), 1), ('bytes in a row', T('a: 1 at', 'a: 1 at'), 0), ('one of them', T('00aa55ff', '00aa55fe'), 1), ('the end lacks', T('init: part one: through\n', ''), 1), ('a part less', 'init: begins\ninit: ends', 1), ('the word every one has', T('l: x', 'l: z'), 1), ('a limit by memory', T('40000', '39900'), 0), ('a limit too small', T('40000', '39000'), 1), ('a limit greater', T('40000', '40100'), 1), ('a small number less', T('a: 1', 'a: 0'), 1), ('another place', T('+0x13/', '+0x77/'), 0), ('another function', T('stack: f+', 'stack: g+'), 1), ('a word more on a line', T('of 9', 'of 9 9'), 1)]
    bad = 0
    for w, t, want in rows: got = bool(judge(t, c)[0]); bad += got != bool(want); print('judge-deep: %s: %s: %s' % ('ok' if got == bool(want) else 'WRONG', w, 'refused' if got else 'passes'))
    return 1 if bad else 0


if __name__ == '__main__':
    a = [x for x in sys.argv[1:] if x[:2] != '--']
    if '--controls' in sys.argv: sys.exit(controls())
    if len(a) < 3: sys.exit(__doc__)
    t = [open(f, errors='replace').read() for f in a]; bad, stat = judge(t[0], t[1:])
    for n, what, x, y in bad[:None if '--all' in sys.argv else 40]: print('%s: %s\n< %s\n> %s' % (n, what, x[:400], y[:400]))
    for n, (l, h, f, w) in stat.items():
        if h * 4 < f or not h: print('judge-deep: %s judges little: %d words held, %d free' % (n, h, f))
    s = [sum(v[i] for v in stat.values()) for i in range(4)]
    print('judge-deep: %s: %d differences; %d parts, %d lines, %d words held, %d free, %d lines held loosely, %d amounts of memory let pass; against %d starts of C' % ('NOT THE SAME' if bad else 'the same', len(bad), len(stat), *s, let['amount'], len(a) - 1)); sys.exit(1 if bad else 0)
