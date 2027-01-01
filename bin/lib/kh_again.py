"""bin/run-kh again [-n N] [-s SEED] ID...: the functions of a unit that `run -u` held with less than half of their blocks entered (thin) or found
void, once more alone: other numbers (seed 2 unless another is named) and more cases (1500), a third of them on lent memory (run.c). What it says stands beside the first answer (KH/ID/again.tsv, with the
text's SHA-256); `never` takes the better of the two, and a difference from either."""
import collections, hashlib, os


def weak(x):
    """A row of functions.tsv: void, or held with less than half of the blocks of gcc's object entered."""
    return x[2] in ('void', 'on lent memory') or x[2].startswith('held') and 2 * int(x[7]) < int(x[6])


def read(p):
    return {x[0]: x for x in (l.rstrip('\n').split('\t') for l in open(p) if not l.startswith(';;'))} if os.path.exists(p) else {}


def better(a, b):
    """The better of two answers for one function: a difference first, then held, by the blocks entered."""
    rank = lambda x: (x[2] == 'DIFFERS', x[2] == 'padding', x[2] == 'lacks a size check', x[2].startswith('held'), x[2] == 'on lent memory', int(x[7]))
    return b if b and rank(b) > rank(a) else a


def main(K, ids, n, seed):
    bad = 0
    for i in ids:
        was = {f: x for f, x in read('%s/%s/functions.tsv' % (K.KH, i)).items() if weak(x)}
        if not was: print('kh again %s: nothing thin or void' % i); continue
        u = K.Unit(i).build(); os.environ['KH_ONLY'] = ','.join(sorted(was))
        K.LENT = True
        try: ju, hits = K.run(u, n, seed)
        finally: os.environ.pop('KH_ONLY'); K.LENT = False
        rows = [[str(y) for y in x] for x in K.report(u, ju, hits)[0] if x[0] in was or x[2] in ('DIFFERS', 'padding')]
        with open('%s/%s/again.tsv' % (K.KH, i), 'w') as f:
            f.write(';; %s: %d cases, seed %d, of the text %s; the columns of functions.tsv\n' % (i, n, seed, hashlib.sha256(u.text.encode()).hexdigest()))
            for r in rows: f.write('\t'.join(r) + '\n')
        c = collections.Counter()
        for r in rows:
            a = was.get(r[0]); w = 'void' if a and a[2] == 'void' else 'thin'
            c['%s, now %s' % (w, r[2] if r[2] in ('DIFFERS', 'padding', 'void', 'lacks a size check', 'on lent memory') else 'thin' if weak(r) else 'held')] += 1
        bad += sum(c['%s, now %s' % (a, b)] for a in ('thin', 'void') for b in ('DIFFERS', 'padding'))
        print('kh again %s: %d functions: %s' % (i, len(rows), ', '.join('%d %s' % (v, k) for k, v in sorted(c.items()))))
        for (m, f) in sorted(ju.first):
            why, _, d = K.explain(u, m, f, ju)
            print('   %s %s: %s' % (m, u.funcs[f][0], why))
            for l in d[:6]: print('      ' + l[:200])
        for r in rows:
            if r[2] == 'lacks a size check': print('   lacks a size check: %s: %s; %s' % (r[0], r[11], K.lost_row(i, r[0])))
    return 1 if bad else 0
