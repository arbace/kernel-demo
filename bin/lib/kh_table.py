"""run-kh table ENTERED: who checked each Rust function of a kernel: a boot that entered it, this harness, both or neither.
ENTERED is bin/ladder's record of a boot (UNIT, function, rust | c | core, bytes, entered | unwatched | -); the harness's side is KH/UNIT/functions.tsv of
the run each row of results/kh/units.tsv records. Writes results/kh/table.tsv (a unit a line, the sums last) and results/kh/neither.tsv (UNIT, function, why), and results/kh/thin.tsv:
the functions held of whose blocks in gcc's object the inputs entered less than half. The functions of two units are counted and not named (NAMELESS)."""
import collections, os, re, sys

CLONE = re.compile(r'(\.(isra|rust|constprop|part|cold|llvm|c2r_weak)(\.\d+)?)+$')
NAMELESS = ('lib__vsprintf', 'arch__x86__kernel__e820')      # names these records do not carry
name = lambda u, f: '-' if u in NAMELESS else f
WHY = ('not run', 'void', 'differs', 'absent', 'header', 'support', 'no type')


def main(K, a):
    rows = [l.rstrip('\n').split('\t') for l in open(a[0]) if not l.startswith(';;')]
    done = {l.split('\t')[0] for l in open(K.RES + '/units.tsv') if not l.startswith(';;')}
    t, left, thin = collections.defaultdict(collections.Counter), [], []
    state = {}
    for u in {r[0] for r in rows}:
        p = '%s/%s/functions.tsv' % (K.KH, u)
        if u in done and os.path.exists(p): state[u] = {x[0]: (x[2], int(x[3]), int(x[6]), int(x[7])) for x in (l.split('\t') for l in open(p) if not l.startswith(';;'))}
    for u, f, by, n, e in (r[:5] for r in rows):
        if by != 'rust': t[u][by] += 1; continue
        c = t[u]; c['rust'] += 1
        s, calls, blocks, hit = state.get(u, {}).get(CLONE.sub('', f), (None, 0, 0, 0))
        judged, seen = (s or '').startswith('held'), e == 'entered'
        if judged:
            c['blocks'] += blocks; c['hit'] += hit; c['whole'] += hit >= blocks
            if 2 * hit < blocks: c['thin'] += 1; thin.append((u, name(u, f), calls, blocks, hit, 'boot' if seen else 'no boot'))
        c['entered'] += seen; c['judged'] += judged; c['both'] += seen and judged
        if seen or judged: continue
        why = 'not run' if u not in state else ('support' if re.search('c2r_rt|c2r_ra_|^null_call$', f) else 'header') if s is None else 'no type' if s == 'untyped' else {'DIFFERS': 'differs', 'padding': 'differs'}.get(s, s)
        if why not in WHY: raise SystemExit('kh: table: %s %s: %s' % (u, f, why))
        c['neither'] += 1; c[why] += 1; left.append((u, name(u, f), why + (', unwatched' if e == 'unwatched' else '')))
    cols = ('rust', 'entered', 'judged', 'both', 'neither') + WHY + ('blocks', 'hit', 'whole', 'thin')
    al = sum(t.values(), collections.Counter())
    if al['rust'] != al['entered'] + al['judged'] - al['both'] + al['neither']: raise SystemExit('kh: table: the sums disagree')
    with open(K.RES + '/table.tsv', 'w') as f:
        f.write(';; bin/run-kh table: a unit, its Rust functions in the image (c2r\'s of its own file, and a header\'s where rustc kept one), those a boot enters, those this harness holds,\n')
        f.write(';; both, neither; and neither by cause: the unit not run, void (no input ends in C), differs, absent from a side, a header\'s (judged inside its callers alone), c2r\'s own support (a guard\'s release, a wrapper), without a type;\n;; of those held: the basic blocks of their code in gcc\'s object, those the inputs entered, the functions with every block entered, those with less than half\n')
        for u in sorted(t): f.write('\t'.join([u] + [str(t[u][c]) for c in cols]) + '\n')
        f.write('\t'.join(['all'] + [str(al[c]) for c in cols]) + '\n')
    with open(K.RES + '/neither.tsv', 'w') as f:
        f.write(';; bin/run-kh table: a unit, a Rust function neither a boot enters nor this harness holds, why the harness does not\n')
        for x in sorted(left): f.write('\t'.join(x) + '\n')
    with open(K.RES + '/thin.tsv', 'w') as f:
        f.write(';; bin/run-kh table: a function held of whose blocks the inputs entered less than half: its unit, its name, the calls the same, the blocks of its code in gcc\'s object, those entered, whether a boot enters it\n')
        for x in sorted(thin): f.write('\t'.join(map(str, x)) + '\n')
    print('kh table: ' + ', '.join('%s %d' % (c, al[c]) for c in cols))
    return 0
