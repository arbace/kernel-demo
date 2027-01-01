"""The kernel's C units through Arbace's preprocessor, held to gcc -E's tokens (bin/pp-units).

  ref [REGEX]     WORK/ref/UNIT.tok: the tokens of gcc -E's text by the unit's own command, one a line, a pragma `#pragma TEXT`,
                  the line markers left out
  run [REGEX]     WORK/out/UNIT.tok: Arbace's, by its bin/repr-c pp-units, for the units that have none yet, PP_PORTION a process
  record          every unit's two token files compared; results/k4/pp-units.tsv written: the unit, its tokens, their SHA-256's
                  first 16 digits (gcc's), same or the place of the first difference, the seconds of the run. Status 1 unless all are same
  control         three changes of one unit's tokens (one dropped, one doubled, one respelled), each of which the comparison must find

Python's standard library alone; run with -I."""
import concurrent.futures as cf
import hashlib
import os
import re
import shlex
import subprocess
import sys

REPO = sys.argv[1]
sys.path.insert(0, REPO + '/bin/lib')
import units

W, OUT, SRC = os.environ['PP_WORK'], os.environ['KERNEL_DEMO_WORK'] + '/k0/a/out', os.environ['KERNEL_DEMO_TREE']
TOK = re.compile(r'''[ \t\f\v]+|(?P<t>(?:u8|[uUL])?"(?:[^"\\]|\\.)*"|(?:u8|[uUL])?'(?:[^'\\]|\\.)*'|\.?[0-9](?:[eEpP][+-]|[0-9A-Za-z_.$])*'''
                 r'''|[A-Za-z_$\x80-\xff][A-Za-z0-9_$\x80-\xff]*|%:%:|\.\.\.|%:|<:|:>|<%|%>|<<=|>>=|->|\+\+|--|<<|>>|<=|>=|==|!='''
                 r'''|&&|\|\||\*=|/=|%=|\+=|-=|&=|\^=|\|=|\#\#|.)''')


def tokens(text):
    """The C tokens of gcc -E's text, one a line."""
    r = []
    for l in text.split('\n'):
        if l.startswith('# '): continue
        if l.startswith('#pragma'): r.append('#pragma ' + ' '.join(l[7:].split())); continue
        r.extend(m.group('t') for m in TOK.finditer(l) if m.group('t'))
    return ''.join(t + '\n' for t in r)


def path(kind, row): return '%s/%s/%s.tok' % (W, kind, row[1].replace('@out/', '@').replace('/', '__'))


def ref(row):
    p = path('ref', row)
    if os.path.exists(p): return
    cmd = re.sub(r' -Wp,-MMD,\S+', '', row[3]).replace(' -c -o ' + row[2] + ' ', ' -E ')
    r = subprocess.run(cmd, shell=True, cwd=OUT, capture_output=True)
    if r.returncode: sys.exit('pp-units: %s: gcc -E: %s' % (row[1], r.stderr.decode()[-300:]))
    open(p + '.part', 'w', encoding='latin-1').write(tokens(r.stdout.decode('latin-1')))
    os.rename(p + '.part', p)


def line(row):
    """The unit's line for bin/repr-c pp-units: the output, the compiler's directory, the source, the options."""
    t, o, i = shlex.split(row[3])[1:], [], 0
    src = t.pop()
    while i < len(t):
        a = t[i]; i += 1
        if a == '-o': i += 1; continue
        if a == '-c' or a.startswith(('-Wp,', '-Werror')): continue
        o.append(a)
    return '\t'.join([path('out', row), OUT, src] + o) + '\n'


def run(rows):
    env = dict(os.environ, GOMEMLIMIT=os.environ.get('PP_GOMEMLIMIT', '1800MiB'))
    size, tried = int(os.environ.get('PP_PORTION', '50')), set()
    while True:
        todo = [r for r in rows if not os.path.exists(path('out', r)) and r[1] not in tried][:size]
        if not todo: break
        tried |= {r[1] for r in todo}
        open(W + '/list.tsv', 'w').writelines(map(line, todo))
        if os.environ.get('PP_FIRST'): subprocess.run(os.environ['PP_FIRST'], shell=True, check=True)
        cmd = shlex.split(os.environ.get('PP_HEAVY', '')) + ['bin/repr-c', 'pp-units', '--jobs', os.environ.get('PP_JOBS', '1'), W + '/list.tsv']
        r = subprocess.run(cmd, cwd=os.environ['ARBACE'], env=env, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
        with open(W + '/times.tsv', 'a') as f:
            for l in r.stdout.splitlines():
                c = l.split('\t')
                if len(c) < 3 or not c[0].startswith(W + '/out/'): continue
                f.write('%s\t%s\n' % (os.path.basename(c[0]), c[2]))
                if c[1] != 'ok': print('pp-units: %s: %s: %s' % (os.path.basename(c[0]), c[1], c[3][:200]))


def compare(a, b):
    """None when the token texts are one, else the place of the first difference"""
    if a == b: return None
    x, y = a.split('\n'), b.split('\n')
    return next((i for i, (p, q) in enumerate(zip(x, y)) if p != q), min(len(x), len(y)))


def record(rows):
    times = dict(l.rstrip('\n').split('\t') for l in open(W + '/times.tsv')) if os.path.exists(W + '/times.tsv') else {}
    commit = subprocess.run(['git', '-C', os.environ['ARBACE'], 'rev-parse', '--short=10', 'HEAD'], capture_output=True, text=True, check=True).stdout.strip()
    same, total, lines = 0, 0, []
    for r in rows:
        a = open(path('ref', r), encoding='latin-1').read()
        p = path('out', r)
        d = compare(a, open(p, encoding='latin-1').read()) if os.path.exists(p) else 'not-run'
        n = a.count('\n'); total += n; same += d is None
        lines.append('%s\t%d\t%s\t%s\t%s\n' % (r[1], n, hashlib.sha256(a.encode('latin-1')).hexdigest()[:16], 'same' if d is None else 'not-run' if d == 'not-run' else 'differs at token %d' % d,
                                               times.get(os.path.basename(p), '-')))
    head = 'pp-units: %d of %d units have the tokens of gcc -E; %d tokens' % (same, len(rows), total)
    with open(REPO + '/results/k4/pp-units.tsv', 'w') as f:
        f.write('# %s; Arbace %s (bin/pp-units record)\n# unit, tokens, the SHA-256 of gcc\'s (16 digits), result, seconds\n' % (head, commit))
        f.writelines(sorted(lines))
    print(head)
    return 0 if same == len(rows) else 1


def control(rows):
    r = next(r for r in rows if os.path.exists(path('ref', r)))
    a = open(path('ref', r), encoding='latin-1').read(); t = a.split('\n'); m = len(t) // 2
    muts = [('dropped', t[:m] + t[m + 1:]), ('doubled', t[:m] + [t[m]] + t[m:]), ('respelled', t[:m] + [t[m] + '_'] + t[m + 1:])]
    found = sum(compare(a, '\n'.join(x)) is not None for _, x in muts)
    ok = found == 3 and compare(a, a) is None
    print('pp-units control: %d of 3 changes found, the text itself the same' % found)
    return 0 if ok else 1


def main(cmd, rx=''):
    for d in 'ref', 'out': os.makedirs(W + '/' + d, exist_ok=True)
    rows = [r for r in units.units(OUT, SRC) if r[0] == 'C' and re.search(rx, r[1])]
    if cmd == 'ref':
        with cf.ThreadPoolExecutor(2) as p: list(p.map(ref, rows))
        return 0
    if cmd == 'run': return run(rows)
    return {'record': record, 'control': control}[cmd](rows)


if __name__ == '__main__':
    if len(sys.argv) not in (3, 4) or sys.argv[2] not in ('ref', 'run', 'record', 'control'):
        print(__doc__, file=sys.stderr); sys.exit(2)
    sys.exit(main(*sys.argv[2:]))
