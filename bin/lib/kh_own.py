"""kh_own.py: bin/run-kh own. The functions of a unit on cases that begin with half of the unit's own integers (flags, masks, counts) at another value than
the one they start with, the same on both sides. A step apart from `run`, with a table of its own (results/kh/own.tsv): what `run` says is of the values
a unit starts with. Every case is run by gcc's object with its own checks of array bounds too: from the call on in which C leaves an array the case is
void, under that function's name, neither a difference nor a pass."""
import os, re, struct, subprocess, hashlib


def bounds(K, u, m, tag, ju):
    """The cases cut where the checked object traps and the plain one does not; False when the unit has no checked object."""
    v = u.checked(m)
    if not v: return False
    c, w = '%s/%s.%s' % (u.d, m, tag), '%s/%s.%s' % (v.d, m, tag)
    r = subprocess.run(['%s/%s-c' % (v.d, m), '%s/%s.spec' % (u.d, m), '%s/%s-c.side' % (v.d, m), 'replay', c + '.cases', w + '.c.out', w + '.c.hits'], capture_output=True, text=True, errors='replace')
    if r.returncode: raise SystemExit('kh: %s %s: the checked side ended by %d: %s' % (u.i, m, r.returncode, r.stderr[-600:]))
    a, b = bytearray(open(c + '.c.out', 'rb').read()), open(w + '.c.out', 'rb').read()
    if len(a) != len(b): raise SystemExit('kh: %s %s: %d and %d bytes of records: a side is short' % (u.i, m, len(a), len(b)))
    for k in range(0, len(a), K.REC.size):
        x, y = K.REC.unpack_from(a, k), K.REC.unpack_from(b, k)
        for q in range(min(x[0], y[0])):
            if y[1 + 8 * q] in K.TRAPS and x[1 + 8 * q] not in K.TRAPS:
                ju.f[x[2 + 8 * q]]['C leaves an array'] += 1; struct.pack_into('<i', a, k, q); break
            if x[1 + 8 * q] != y[1 + 8 * q]: break
    with open(c + '.c.out', 'wb') as f: f.write(a)
    return True


def turn(K):
    def run(u, n, seed):
        if not getattr(u, 'drawn', 0): raise SystemExit('kh own %s: no integer of its own that both sides hold: nothing to draw' % u.i)
        ju, hits = K.Judge(len(u.funcs)), {}
        env, end = {'KH_OWN': '1'}, ''
        if K.PART[1]: env['KH_PART'], end = '%d/%d' % tuple(K.PART), str(K.PART[0])
        for m in 'built', 'open':
            if not any(st == (m == 'open') and (not K.PART[1] or j % K.PART[1] == K.PART[0] - 1) for j, (_, _, st) in enumerate(u.funcs)): continue
            tag = 'v' + end
            K.process(u, m, 'c', 'gen', tag, n, seed, env=env); K.process(u, m, 'r', 'replay', tag)
            if not bounds(K, u, m, tag, ju): hits['unchecked ' + m] = {1}
            ju.pair(u, m, tag)
            for s in 'cr': K.process(u, m, s, 'replay', tag, old=K.OLD)
            ju.pair_old(u, m, tag)
            for s in 'cr': hits.setdefault(m + s, set()).update(int(x, 16) for x in open('%s/%s.%s.%s.hits' % (u.d, m, tag, s)))
        return ju, hits
    return run


def step(K, ids, n, seed, write):
    bad, lines = 0, []
    for i in ids:
        if K.PART[1]:
            got = K.in_part(i, n, seed, turn(K), 'own', (os.path.abspath(__file__),))
            if not got: continue
            u, ju, hits = got
        else: u = K.Unit(i).build(); ju, hits = turn(K)(u, n, seed)
        if not getattr(u, 'drawn', 0): print('kh own %s: no integer of its own that both sides hold: nothing to draw' % i)
        names = [f for f, _, _ in u.funcs]
        differ = sorted({f for _, f in ju.first}); left = [j for j, e in enumerate(ju.f) if e['C leaves an array'] or e['past an array']]
        held = [j for j, e in enumerate(ju.f) if (e['ended'] or e['same'] or e['endless']) and j not in differ]
        void = [j for j in range(len(names)) if j not in held and j not in differ]
        bad += len(differ)
        lines.append((i, getattr(u, 'drawn', 0), len(names), len(held), len(void), len(differ), ju.compared, sum(ju.f[j]['C leaves an array'] + ju.f[j]['past an array'] for j in left), ' '.join(names[j] for j in left) or '-',
                      ' '.join(sorted(k[10:] for k in hits if k.startswith('unchecked'))) or '-', n, seed, K.printer(i), hashlib.sha256(u.text.encode()).hexdigest()))
        print('kh own %s: %d integers drawn; %d functions: %d held, %d void, %d differ; %d calls compared, %d excused at a load gcc leaves out, %d at a constant only gcc knows, %d at a division by zero gcc leaves out, %d at a misaligned pointer; C leaves an array in %d cases%s%s' % (
            lines[-1][:7] + (ju.nulls, ju.sizes, ju.zeros, ju.skew, lines[-1][7], ': ' + lines[-1][8] if left else '', '; no check of bounds: ' + lines[-1][9] if lines[-1][9] != '-' else '')))
        for m, f in sorted(ju.first):
            why, _, d = K.explain(u, m, f, ju); print('   %s %s: %s' % (m, names[f], why))
            for l in d[:8]: print('      ' + l[:200])
    if write and lines:
        import fcntl
        with open(K.KH + '/record.lock', 'w') as lock:
            fcntl.flock(lock, fcntl.LOCK_EX); p = K.RES + '/own.tsv'
            old = {l.split('\t')[0]: l for l in open(p) if not l.startswith(';;')} if os.path.exists(p) else {}
            for x in lines: old[x[0]] = '\t'.join(map(str, x)) + '\n'
            with open(p, 'w') as f:
                f.write(";; bin/run-kh own: a unit's functions on cases that begin with half of its own integers at another value (units.tsv is of the values they start with):\n"
                        ";; the unit, the integers drawn, its functions, those held, void (no such case on which gcc's object ended), differing; the calls compared; the cases void from a\n"
                        ";; call on in which C itself leaves an array, and the functions that do ('-': none); the pairs without a check of bounds; cases a function, seed, c2r, the Rust's SHA-256\n")
                f.writelines(old[k] for k in sorted(old))
    return 1 if bad else 0
