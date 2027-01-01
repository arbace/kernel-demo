"""wide_kernels.py REF/WIDE [--write | --controls]: the wide program's lines (from `wide: begins` to `wide: ends`, the kernel's own left out)
in the records of B4's kernel and of Alpine's: as many, in the same order, with the same words; and the lines whose answers differ are those
of kernels.tsv, a line's number and both answers and why, and no others. --controls: one row less and one more are refused. Python -I."""
import re, sys, os


def lines(p):
    t = [l for l in open(p, encoding='latin-1').read().split('\n') if not re.match(r'\[ *\d+\.\d+\] ', l)]
    return t[t.index('wide: begins, process 1'):t.index('wide: ends') + 1]


def judge(a, b, rows):
    bad = []
    if len(a) != len(b): bad.append('%d lines and %d' % (len(a), len(b)))
    said = {r[0]: r for r in rows}
    for i, (x, y) in enumerate(zip(a, b), 1):
        r = said.pop(str(i), None)
        if x == y:
            if r: bad.append('line %d is the same on both, and in the table' % i)
        elif not r: bad.append('line %d differs and is not in the table: %s | %s' % (i, x, y))
        elif r[1:3] != [x, y] or not r[3].strip(): bad.append('line %d is not as the table has it' % i)
    return bad + ['no line %s' % k for k in said]


d = sys.argv[1]; T = os.path.join(d, 'kernels.tsv')
a, b = lines(d + '/b4.txt'), lines(d + '/alp.txt')
rows = [l.rstrip('\n').split('\t') for l in open(T, encoding='latin-1') if not l.startswith('#')] if os.path.exists(T) else []
if '--write' in sys.argv:       # the reasons are kept by the line's words; a new one is left empty, which the judge refuses
    why = {r[1].split(':')[0]: r[3] for r in rows}
    with open(T, 'w', encoding='latin-1') as f:
        f.write('# line\tB4\'s kernel\tAlpine\'s kernel\twhy\n')
        for i, (x, y) in enumerate(zip(a, b), 1):
            if x != y: f.write('%d\t%s\t%s\t%s\n' % (i, x, y, why.get(x.split(':')[0], '')))
elif '--controls' in sys.argv:
    less, more = judge(a, b, rows[1:]), judge(a, b, rows + [['1', a[0], b[0], 'none']])
    for w, r in (('a row taken out', less), ('a row too many', more)): print('ok: %s: refused: %s' % (w, r[0][:60]) if r else 'WRONG: %s: passes' % w)
    sys.exit(not (less and more))
else:
    bad = judge(a, b, rows)
    print('\n'.join('WRONG: ' + x for x in bad[:9]) if bad else 'ok: %d lines, %d the same on both kernels, %d by the table' % (len(a), len(a) - len(rows), len(rows)))
    sys.exit(bool(bad))
