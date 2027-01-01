"""bin/run-kh never [-r]: of the functions of a kernel's Rust that no start of it enters (KH_REF's WORK/entered.tsv: a unit, a function of the Rust
object, 1 when a start enters it, 2 when a program written since does), how many the harness has judged, and how, in one count; -r writes them to results/kh/REF/never.tsv (by unit) and
functions.tsv (each judged one). Read from what `run -u` left (KH/UNIT/functions.tsv); a unit whose row in units.tsv is of another text has none.
Apart, by name: a system call that is not there (kernel/sys_ni: each returns one number), and what is c2r's own (its runtime, a check it was asked for)."""
import collections, hashlib, os, re
import kh_again

OURS = re.compile(r'c2r_|null_call$|__WARN_validate')
STATES = 'held', 'held, never returning', 'void', 'lacks a size check', 'DIFFERS', 'padding', 'untyped', 'absent', 'on lent memory'


def main(K, write):
    if K.KREF == 'k0': raise SystemExit('kh never: for a reference with an entered.tsv (KH_REF=alp)')
    never, since, old = collections.defaultdict(set), collections.defaultdict(set), collections.defaultdict(set)
    name = lambda n: re.sub(r'\.(isra|constprop|part|cold|rust|c2r_weak)\b.*', '', K.base(n) or n)
    for l in open(K.WORK + '/entered.tsv'):
        u, f, e = l.rstrip('\n').split('\t')
        if e == '0': never[u].add(name(f))
        elif e == '2': since[u].add(name(f))
        elif e == '3': old[u].add(name(f))
    text = {x[0]: x[-1] for x in (l.rstrip('\n').split('\t') for l in open(K.RES + '/units.tsv')) if not x[0].startswith(';;')}
    rows, funcs, tot = [], [], collections.Counter()
    for u in sorted({*never, *since, *old}):
        p, rs, c = '%s/%s/functions.tsv' % (K.KH, u), '%s/rs/%s.rs' % (K.WORK, u), collections.Counter()
        there = u in text and os.path.exists(p) and os.path.exists(rs) and hashlib.sha256(open(rs, 'rb').read()).hexdigest() == text[u]
        seen = {x[0]: x for x in (l.rstrip('\n').split('\t') for l in open(p)) if not x[0].startswith(';;')} if there else {}
        more = kh_again.read('%s/%s/again.tsv' % (K.KH, u)) if seen and os.path.exists('%s/%s/again.tsv' % (K.KH, u)) and text[u] in open('%s/%s/again.tsv' % (K.KH, u)).readline() else {}
        seen = {f: kh_again.better(x, more.get(f)) for f, x in seen.items()}
        held = {f for f in since[u] | old[u] if f in seen and seen[f][2].startswith('held')}; never[u] |= held; since[u] -= held       # entered by a program or in an older kernel, and held: a verdict of its own
        on = [l.rstrip('\n').split('\t') for l in open('%s/%s/on.tsv' % (K.KH, u))] if seen and os.path.exists('%s/%s/on.tsv' % (K.KH, u)) else []        # the text each row was judged on
        on = {x[0]: x[1] for x in on[1:]} if on and text[u] in on[0][0] else {}
        for f in sorted(never[u]):
            if OURS.match(f): c['ours'] += 1; continue
            x = seen.get(f)
            if not x: c['no entry' if there else 'not run'] += 1; continue
            s = x[2]; b, r = int(x[6]), int(x[7])
            if s not in STATES: raise SystemExit('kh never: %s %s: a state not known: %s' % (u, f, s))
            how = ('whole' if r >= b else 'thin' if 2 * r < b else 'half') if s.startswith('held') else ''
            c['held' if how else s] += 1; c[how or '-'] += 1; funcs.append((u, f, s, r, b, x[11] if len(x) > 11 else '-', (text[u] if x is more.get(f) else on.get(f, text[u]))[:12]))
        rows.append((u, len(never[u] | since[u]), c['held'], c['whole'], c['thin'], c['void'], c['lacks a size check'], c['DIFFERS'], c['untyped'] + c['absent'] + c['no entry'], c['ours'], c['not run'], len(since[u] - never[u]), c['padding'], c['on lent memory']))
        if u != 'kernel__sys_ni': tot.update(dict(zip(range(1, 14), rows[-1][1:]))); tot['units'] += there
        else: tot['ni'] = len(never[u]); tot['ni held'] = c['held']
    if tot[2] + tot[5] + tot[6] + tot[7] + tot[8] + tot[9] + tot[10] + tot[11] + tot[12] + tot[13] != tot[1]: raise SystemExit('kh never: the parts do not add up')
    all_ = ('all but kernel__sys_ni',) + tuple(tot[j] for j in range(1, 14))
    print('kh never %s: %d functions that no start enters (and %d system calls that are not there, %d of them held): %d held (%d with every block entered, %d thin), %d void, %d lack a size check, %d differ, %d differ in padding alone, %d on lent memory alone, %d without an entry, %d c2r\'s own, %d entered since by a program, %d not run; %d units judged' % (
        K.KREF, tot[1], tot['ni'], tot['ni held'], tot[2], tot[3], tot[4], tot[5], tot[6], tot[7], tot[12], tot[13], tot[8], tot[9], tot[11], tot[10], tot['units']))
    if not tot[2]: raise SystemExit('kh never: nothing is held: no scratch of `run -u` here?')
    if write:
        with open(K.RES + '/never.tsv', 'w') as f:
            f.write(";; The functions of this kernel's Rust that no start of it enters, and what the generated harness says of them (bin/run-kh never): a unit, those functions,\n"
                    ";; held on drawn inputs, of these with every block of gcc's object entered, with less than half of them (thin); void (gcc's object ended on no input, so C has no\n"
                    ";; answer), lacking a size check of gcc's, differing, without an entry (no type, or in one of the two objects alone), c2r's own (its runtime), not run yet, and entered since by a program (before the harness came to the unit).\n"
                    ";; unit\tnever entered\theld\twhole\tthin\tvoid\tlacks a check\tdiffer\tno entry\tc2r's own\tnot run\tentered since\tdiffer in padding alone\ton lent memory alone\n")
            for x in [all_] + rows: f.write('\t'.join(map(str, x)) + '\n')
        with open(K.RES + '/functions.tsv', 'w') as f:
            f.write(";; Each of them judged (bin/run-kh never): a unit, a function, its state, the blocks of gcc's object entered, all, the cases excused and why, the beginning of the digest of the Rust text it was judged on\n")
            for x in funcs: f.write('\t'.join(map(str, x)) + '\n')
    return 1 if tot[7] or tot[12] else 0
