"""kh_faults.py: the control of bin/run-kh: faults planted in a unit's Rust, each to be found (`mutants`). A part of kh.py in a file of its own, so
that the judged parts of a unit, kept by the digest of what judges, outlive a change of the control."""
import collections, hashlib, os, pickle, re, subprocess

import kh, kh_types as ty
from kh import GEN, KH, KREF, unentered, Judge, Unit, REC, digest, equal, lines_run, out, planted, process, show


class Kept:
    """What each fault of a unit came to, in the scratch: of one text, one harness, one draw."""
    def __init__(self, i, text, *draw):
        h = hashlib.sha256(text.encode())
        for p in (__file__, kh.__file__, ty.__file__, GEN + 'run.c', GEN + 'stub.S', GEN + 'world.tsv'): h.update(open(p, 'rb').read())
        self.p, self.key, self.at = '%s/%s.faults-%d-%d-%d' % (KH, i, *draw), h.hexdigest(), {}
        if os.path.exists(self.p):
            with open(self.p, 'rb') as f: was, at = pickle.load(f)
            if was == self.key: self.at = at
    def get(self, k): return self.at.get(k)
    def put(self, k, v):
        self.at[k] = v
        with open(self.p + '.new', 'wb') as f: pickle.dump((self.key, self.at), f)
        os.replace(self.p + '.new', self.p)


def call(shown, q):
    """The lines of one call of a case shown."""
    at = [n for n, l in enumerate(shown) if re.match(r'call \d+: ', l)] + [len(shown)]
    n = next((n for n, i in enumerate(at[:-1]) if shown[i].startswith('call %d: ' % q)), None)
    return None if n is None else shown[at[n]:at[n + 1]]


def find(u, whole, f, known):
    """The first call a planted fault makes different, of a function that did not differ before it: seen again in a run of its own. A call that
    differs without the fault too (an excused one: a load gcc leaves out, C past its array) is no find."""
    j = [n for n, _, _ in u.funcs].index(f)
    for m in ('open', 'built') if u.funcs[j][2] else ('built', 'open'):
        w, at = '%s/%s' % (whole.d, m), 0
        if not os.path.exists(w + '.g.cases') or not os.path.getsize(w + '.g.cases'): continue      # (cases for functions of the other pair alone)
        for _ in range(500):
            e = '%s/%s-r' % (u.d, m)
            r = subprocess.run([e, w + '.spec', e + '.side', 'check', w + '.g.cases', w + '.g.c.out', str(j), str(at)], capture_output=True, text=True, errors='replace')
            if r.returncode == 0: break
            if r.returncode == 2:       # the runner itself gave up: no case is left after the last that differed, or a fault of the harness
                if at and r.stderr.strip().endswith('no case'): break
                raise SystemExit('kh: %s: the runner gave up: %s' % (u.i, r.stderr.strip()[-200:]))
            if r.returncode != 1: return 'found: the run ended by %d' % r.returncode
            k, at, q = map(int, r.stdout.split())
            with open(w + '.g.c.out', 'rb') as o: o.seek(k * REC.size); g = REC.unpack(o.read(REC.size))[2 + 8 * q]
            if g in known: continue
            a, b = (call(x, q) for x in show(u, m, 'g', k))         # (that call alone: a later one may fault in C and say nothing)
            if a == b: continue
            a, b = (call(x, q) for x in show(whole, m, 'g', k))
            if a == b: return 'found by ' + u.funcs[g][0]
    return 'PASSES'


def draw(u, n, seed, own=False):
    """The cases of the control: drawn under gcc's blocks and replayed in the Rust without a fault, on a clean stack alone."""
    ju, hits = Judge(len(u.funcs)), {}
    for m in 'built', 'open':
        if not any(st == (m == 'open') for _, _, st in u.funcs): continue
        process(u, m, 'c', 'gen', 'g', n, seed, env={'KH_OWN': '1'} if own else {}); process(u, m, 'r', 'replay', 'g'); ju.pair(u, m, 'g')
        for s in 'cr': hits[m + s] = {int(x, 16) for x in open('%s/%s.g.%s.hits' % (u.d, m, s))}
    if not ju.compared: raise SystemExit('kh: %s: no call was compared' % u.i)
    return ju, hits


def code(u):
    """A unit's two Rust objects, code and data, as text. A source's path stands in its data: only texts compiled at one path compare."""
    return ['\n'.join(out(['objdump', '-d', '-r', '-s', o]).splitlines()[3:]) for o in (u.rust_o, u.open_o)]


TRAP = 'unsafe { core::arch::asm!("ud2") }; '


def trapped(plain, text, kind, what=''):
    """The text with a trap where the fault stands: what no case of a run sees was never run. For an operator it stands in the
    right operand, a word or a number; None where that is something else."""
    p = next((k for k, (a, b) in enumerate(zip(plain, text)) if a != b), None)
    if kind == 'store': return plain[:p] + ' ' + TRAP + plain[p:]       # (the fault begins in the blanks before its statement)
    if p is None: return None
    if kind == 'operator':
        op = what.split(' to ')[0]; p = plain.find(op, max(0, p - len(op)))
        if p < 0: return None
        if op in ('&&', '||'): return plain[:p] + '%s { %s%s } ' % (op, TRAP, 'true' if op == '&&' else 'false') + plain[p:]
        m = re.compile(r'\s*(\w+)(?![\w.(\[!]|\s*::|\s+as\b)').match(plain, p + len(op)) if re.fullmatch(r'[=!<>&|+*/^-]+', op) else None
        return plain[:m.start(1)] + '{ ' + TRAP + m[1] + ' }' + plain[m.end():] if m else None
    if kind not in ('constant', 'arguments'): return None
    s = p
    while re.match(r'\w', plain[s - 1]): s -= 1
    m = re.compile(r'\w+').match(plain, s)
    return plain[:s] + '{ ' + TRAP + m[0] + ' }' + plain[m.end():] if m else None


def reached(i, rs, whole, x, known, drawn):
    """Whether the run came by a planted fault's place: by a trap there; where none can stand, by the lines the run reached (True when they do not say)."""
    text = trapped(whole.text, x[4], x[2], x[3])
    if text:
        open(rs, 'w').write(text); u = Unit(i, rs, whole)
        try:
            if u.planted(): return find(u, whole, x[0], known) != 'PASSES'
        except (SystemExit, subprocess.CalledProcessError): pass
    ran = lines_run(whole, drawn[1])
    at = next((l for l in range(x[1], x[1] + 4) if l in ran[1]), None)
    return at is None or at in ran[0]


def step_mutants(ids, n, seed, cases):
    """Each planted fault must be found by the unit's own functions; one that passes is tried again on four times the cases, and then named
    with whether its line was run and whether it is an edit known to change nothing. What each came to is kept in the scratch, of the same text and
    harness: a run cut short is gone on with."""
    rows, bad, known_equal = [], 0, equal()
    for i in ids:
        whole, todo = Unit(i).build(), None
        there = lambda f, only=unentered(whole) if KREF != 'k0' else None: f not in getattr(whole, 'missing', ()) and (only is None or f in only)      # another kernel's: what run -u judges
        if len(whole.funcs) > 60:       # a large unit: cases for the functions with a fault alone
            todo = planted(whole.text, [f for f, _, _ in whole.funcs if there(f)], n, seed)
            os.environ['KH_ONLY'] = ','.join(sorted({x[0] for x in todo}))
        before = {}
        plain = None        # the code of the text without a fault, compiled at the faults' path
        kept = Kept(i, whole.text, n, seed, cases)
        # a third look: the unit's own integers drawn too (bin/run-kh own)
        for more in (1, 4, 'own') if getattr(whole, 'drawn', 0) else (1, 4):
            last = more == 'own' or more == 4 and not getattr(whole, 'drawn', 0)
            drawn, again = None, []
            if more != 1 and todo and len(whole.funcs) > 60: os.environ['KH_ONLY'] = ','.join(sorted({x[0] for x in todo}))
            names = [f for f, _, _ in whole.funcs if there(f)]
            for x in planted(whole.text, names, n, seed) if todo is None else todo:
                f, line, kind, what, text = x
                v = kept.get((more, f, line, kind, what))
                if v is None:
                    drawn = drawn or draw(whole, cases * (4 if more == 'own' else more), seed, more == 'own')        # (nothing is drawn for what is kept)
                    known = {f for _, f in drawn[0].first}      # a function that differs already shows nothing
                    rs = '%s/%s.mutant.rs' % (KH, i)
                    if plain is None: open(rs, 'w').write(whole.text); u = Unit(i, rs, whole); u.planted(); plain = code(u)
                    open(rs, 'w').write(text)
                    u = Unit(i, rs, whole)
                    try: fits = u.planted()
                    except SystemExit as e: v = 'not Rust' if 'rustc refuses' in str(e) and '/rt.rs' not in str(e) else 'refused by objtool' if 'objtool' in str(e) else 'the harness failed: ' + str(e)[-100:]
                    except subprocess.CalledProcessError: v = 'refused by the link'
                    else: v = 'the same code' if code(u) == plain else find(u, whole, f, known) if fits else 'found: other imports or variables'
                    if v == 'PASSES' and more != 1 and not reached(i, rs, whole, x, known, drawn): v = 'not reached'
                    if not v.startswith('the harness'): kept.put((more, f, line, kind, what), v)
                if v == 'PASSES':
                    if (i, f, kind, digest(what)) in known_equal: v = 'changes nothing'
                    elif more == 1: again.append(x); continue
                if v in ('PASSES', 'not reached') and not last: again.append(x); before[x[:4]] = v; continue
                if v == 'not reached': v = before.get(x[:4], v)       # (reached by one of the two looks is reached)
                bad += v == 'PASSES' or v.startswith('the harness')
                rows.append((i, f, str(line), kind, re.sub(r'\s+', ' ', what), v + ((' in more cases' if more == 4 else " with the unit's own integers drawn") if more != 1 and v.startswith('found') else '')))
                print('  %s %s line %s, %s: %s: %s' % rows[-1] + (' ' + digest(what) if v == 'PASSES' else ''), flush=True)
            todo = again
            if not todo: break
        os.environ.pop('KH_ONLY', None)
    t = collections.Counter(('found' if r[5].startswith(('found', 'refused')) else r[5] if r[5] in ('not Rust', 'the same code', 'not reached', 'changes nothing') else 'passes', r[3]) for r in rows)
    print('kh mutants: %d faults: %s' % (len(rows), ', '.join('%s %s %d' % (k, a, v) for (a, k), v in sorted(t.items()))))
    return rows, bad
