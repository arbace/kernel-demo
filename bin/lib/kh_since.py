"""bin/run-kh since OLD: a unit printed again, judged by function: those whose text changed run, the others keep what they had.

OLD holds, of each unit, the text judged before (ID.rs) and what came of it (ID.functions.tsv, a run's functions.tsv). Run are the unit's
own functions whose text is new or another; those that reach, through functions of the headers (which have no row of their own: they are judged
inside their callers), one whose text is new or another; and those OLD has no row of, or that were absent from a side. A function whose own text is the
same keeps its row, also where it calls an own function that changed: that one is judged by itself.

With -u only the functions that no start enters are asked for (as `run -u`). Where OLD holds ID.run (FUNCTION TAB WHY), that list says what runs in
place of the comparison of the texts (made from the two builds' object code, or of functions to be asked again), and those without a row besides.
"""
import collections, hashlib, os, re
import kh_again

HEAD = re.compile(r'(?:pub(?:\(crate\))? )?(?:const )?(?:unsafe )?(?:extern "C" )?fn (\w+)')


def functions(s):
    """{name: text} of a print's top-level functions, each with the attributes before it."""
    r, cur, name = {}, [], None
    for l in s.split('\n'):
        cur.append(l)
        if name is None:
            m = HEAD.match(l)
            if m: name = m[1]
            elif not l.startswith('#[') and (l == '}' or l.endswith(';') or l and l[0] != ' ' and l.endswith('}')): cur = []
            if not m or not (l.endswith('}') and l.count('{') == l.count('}')): continue
        elif l != '}': continue
        r[name] = '\n'.join(cur); cur, name = [], None
    return r


def rows(p): return {x[0]: x for x in (l.rstrip('\n').split('\t') for l in open(p) if not l.startswith(';;'))}


def torun(old, new, had, own):
    """The unit's OWN functions to run: {name: why}."""
    a, b = functions(old), functions(new)
    why = {f: 'new' if f not in a else 'another text' for f in b if a.get(f) != b[f]}
    uses = {f: set(re.findall(r'\w+', t)) for f, t in b.items()}
    todo, seen = [f for f in why if f not in own], set(why)
    while todo:
        q = todo.pop()
        for f, u in uses.items():
            if q in u and f not in seen:
                seen.add(f)
                if f in own: why[f] = 'by a header'
                else: todo.append(f)
    for f in own:
        if f not in had or had[f][2] == 'absent': why.setdefault(f, 'no verdict before')
    return {f: w for f, w in why.items() if f in own}


def listed(p, had, own):
    """The same from a list; one without a row runs as well."""
    why = dict(l.rstrip('\n').split('\t')[:2] for l in open(p) if l.strip())
    for f in own:
        if f not in had or had[f][2] == 'absent': why.setdefault(f, 'no verdict before')
    return {f: w for f, w in why.items() if f in own}


def before(K, i, had):
    """A unit's rows as they stand, with the better ones of `again`, and the text that each was judged on."""
    was = next((x[-1] for x in (l.rstrip('\n').split('\t') for l in open(K.RES + '/units.tsv')) if x[0] == i), None) if os.path.exists(K.RES + '/units.tsv') else None
    d = '%s/%s/' % (K.KH, i); lines = lambda p: [l.rstrip('\n').split('\t') for l in open(d + p)] if os.path.exists(d + p) else []
    on = lines('on.tsv'); on = dict(x for x in on[1:]) if was and on and was in on[0][0] else dict.fromkeys(had, was or '-')
    if was and os.path.exists(d + 'again.tsv') and was in open(d + 'again.tsv').readline():
        for f, x in kh_again.read(d + 'again.tsv').items():
            if f in had and kh_again.better(had[f], x) is not had[f]: had[f] = kh_again.better(had[f], x); on[f] = was
    return had, on


def control(K):
    """torun on two small prints of our own; and each of its rules left out must show."""
    f = lambda n, b, h='unsafe fn': '#[inline]\n%s %s(x: i32) -> i32 {\n    %s\n}\n' % (h, n, b)
    old = 'static mut v: i32 = 0;\n' + f('same', 'x') + f('changed', 'x + 1') + f('head', 'x * 2') + f('mid', 'head(x)') + f('far', 'mid(x)') + f('calls', 'changed(x)') + f('gone', 'x - 1') + f('lost', 'x')
    new = old.replace('x + 1', 'x + 2').replace('x * 2', 'x * 3').replace(f('gone', 'x - 1'), '') + f('fresh', 'x', 'pub unsafe extern "C" fn') + 'fn one(x: i32) -> i32 { x }\n'
    had, own = {n: (n, '', 'absent' if n == 'lost' else 'held') for n in ('same', 'changed', 'far', 'calls', 'lost')}, {'same', 'changed', 'far', 'calls', 'fresh', 'lost', 'one'}
    want = {'changed': 'another text', 'far': 'by a header', 'fresh': 'new', 'lost': 'no verdict before', 'one': 'new'}
    good = [torun(old, new, had, own) == want, torun(new, new, dict(had, lost=had['same'], fresh=had['same'], one=had['same']), own) == {}]
    # a header whose text is the same must not carry a caller; one that changed must
    bad = [torun(old, new.replace('x * 3', 'x * 2'), had, own) == want, torun(old, new.replace('x + 2', 'x + 1'), had, own) == want, torun(old, new, dict(had, lost=had['same']), own) == want]
    # a difference in either object is the function's: an exported one that differs in the opened object alone was `held` until 27 December
    # one in bytes of padding alone is `padding`, never `held`; with another difference beside it, in the other object too, DIFFERS
    pad, res = ('g', 0, 0, 'the padding of a structure of ours: bytes 4 to 7'), ('g', 1, 0, 'the result')
    for first, state in ({}, 'held'), ({'built': [res]}, 'DIFFERS'), ({'open': [res]}, 'DIFFERS'), ({'built': [pad]}, 'padding'), ({'built': [pad, res]}, 'DIFFERS'), ({'built': [pad], 'open': [res]}, 'DIFFERS'):
        ju = K.Judge(1); ju.f[0]['ended'] = 1
        for m, l in first.items(): ju.first[(m, 0)] = l
        good.append(K.verdict(ju, 0) == state)
    print('kh since: control: %d of 8 as they must be, %d of 3 faults seen' % (sum(good), 3 - sum(bad))); return 0 if all(good) and not any(bad) else 1


def step(K, a, n, seed, write, less=False):
    if not a: return control(K)
    old, ids = os.path.join(K.HERE, a[0]), a[1:]
    bad, lines = 0, []
    if not K.PART[1]: raise SystemExit('kh: since: -p K/N')
    for i in ids:
        text, had, lst = open('%s/rs/%s.rs' % (K.WORK, i)).read(), rows('%s/%s.functions.tsv' % (old, i)), '%s/%s.run' % (old, i)
        had, on = before(K, i, had); lst = lst if os.path.exists(lst) else None; was = None if lst else open('%s/%s.rs' % (old, i)).read()
        mine = lambda u: K.unentered(u) if less else {f for f, _, _ in u.funcs}
        asked = lambda u: listed(lst, had, mine(u)) if lst else torun(was, text, had, mine(u))
        def turn(u, n, seed):
            os.environ['KH_ONLY'] = ','.join(sorted(asked(u))) or '-'
            try: return K.run(u, n, seed)
            finally: os.environ.pop('KH_ONLY')
        got = K.in_part(i, n, seed, turn, 'since', (lst or '%s/%s.rs' % (old, i), '%s/%s.functions.tsv' % (old, i), os.path.abspath(__file__)), repr([sorted(x) for x in K.booted(i)]) if less else '')
        if not got: continue
        u, ju, hits = got
        why, own = asked(u), mine(u)
        now, t = K.report(u, ju, hits)
        now, out, c = {r[0]: r for r in now}, [], collections.Counter()
        for f, _, _ in u.funcs:
            if f not in own and now[f][2] not in ('DIFFERS', 'padding'): continue
            r = [str(x) for x in now[f]] if f in why or f not in own else list(had[f]) + ['-'] * (12 - len(had[f]))
            if now[f][2] == 'DIFFERS': r[2] = 'DIFFERS'      # one that keeps its row is called inside the others' cases too
            c[r[2].split(',')[0]] += 1; c['no boot'] += r[10] == 'no boot'; c['no boot held'] += r[10] == 'no boot' and r[2].startswith('held')
            out.append(r)
        with open(u.d + '/functions.tsv', 'w') as f:
            f.write(';; function\tkind\tstate\tcalls the same\tvoid\tdiffering\tC blocks\treached\tRust blocks\treached\tthe boots\texcused cases\n')
            for r in out: f.write('\t'.join(r) + '\n')
        at = hashlib.sha256(text.encode()).hexdigest()
        with open(u.d + '/on.tsv', 'w') as f:        # the text each verdict is of: this one, or for a row that is kept the one it was judged on
            f.write(';; %s\n' % at + ''.join('%s\t%s\n' % (r[0], at if r[0] in why else on.get(r[0], '-')) for r in out))
        with open(u.d + '/since.tsv', 'w') as f:
            for x in sorted(why.items()): f.write('\t'.join(x + (str(now[x[0]][2]),)) + '\n')
        bad += sum(r[2] == 'DIFFERS' for r in now.values())
        ran = collections.Counter(now[f][2].split(',')[0] for f in why); s = lambda j: sum(int(r[j]) for r in out)
        # the blocks are the functions' own, added up from functions.tsv: the two runs were of two objects
        lines.append((i, len(out), c['held'], c['void'], c['DIFFERS'], c['absent'], len(u.untyped), c['no boot'], c['no boot held'], s(6), s(7), s(6), s(7), s(8), s(9), s(3), len(u.data['both']), len(u.data['c alone']), n, seed,
                      K.printer(i), 'padding judged, %d of %d by function' % (len(why), len(own)), hashlib.sha256(text.encode()).hexdigest()))
        print('kh since %s: %d functions, %d run (%s): %d held, %d void, %d differ, %d absent; with the others %d held, %d void, %d differ, %d absent; %d calls compared' % (
            i, len(out), len(why), ', '.join('%d %s' % (v, k) for k, v in collections.Counter(why.values()).most_common()), ran['held'], ran['void'], ran['DIFFERS'], ran['absent'], c['held'], c['void'], c['DIFFERS'], c['absent'], ju.compared))
        if why and not ju.compared: print('kh since %s: no call was compared' % i); bad += not less
        for m, f in sorted(ju.first):
            w, _, d = K.explain(u, m, f, ju)
            print('   %s %s: %s' % (m, u.funcs[f][0], w))
            for l in d[:6]: print('      ' + l[:200])
        for j, (f, _, _) in enumerate(u.funcs):
            if f in why and now[f][2] == 'void': print('   void: %s: %s' % (f, ', '.join('%s %d' % (k[3:], v) for k, v in ju.f[j].most_common() if k.startswith('by '))))
        for f in sorted(why):
            if now[f][2] == 'lacks a size check': print('   lacks a size check: %s: %s; %s' % (f, now[f][11], K.lost_row(i, f)))
        if lst:
            left = {x[0] for x in rows(lst).values()} - set(why) if os.path.getsize(lst) else set()        # asked for, and no function that the harness can call
            if left: print('   no entry: %d: %s' % (len(left), ' '.join(sorted(left))))
        gone = [f for f in why if now[f][2] == 'absent']
        if gone: print('   absent: ' + ' '.join(sorted(gone)))
    if write: K.record(lines)
    return 1 if bad else 0
