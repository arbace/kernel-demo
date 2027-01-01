"""The reference build's units (bin/ref-k0 units, handoff): what vmlinux is made of, read from Kbuild's own .cmd files.

  units OUT SRC FILE       FILE: a line a unit, C or S, its source (@out/ for one the build made), and for a C unit the SHA-256 of its
                           gcc -E text, made by its own command (the text itself is counted and removed). Prints the counts
  handoff OUT SRC DIR      DIR/units.tsv (the C units, each with its own flags), common-flags.txt (the flags all have), config, and
                           generated.tar.xz (the build's generated headers and every other made file a unit reads): what another
                           host needs beside the pinned tree to read the units. Of the kernel: not to be published
  same OUT SRC DIR         the lists handoff would write are DIR's, or the first line that differs (its control: 7.3.8's, made by hand)

Python's standard library alone; run with -I."""
import concurrent.futures as cf
import hashlib
import io
import os
import re
import shlex
import subprocess
import sys
import tarfile


def units(out, src):
    """[(kind, source as @src-relative or @out/, object, command)] of vmlinux.a's members, in its order."""
    rows = []
    for o in subprocess.run(['ar', 't', out + '/vmlinux.a'], capture_output=True, text=True, check=True).stdout.split():
        o = os.path.relpath(o, out) if o.startswith('/') else o
        d, b = os.path.split(o)
        saved = [l for l in open(os.path.join(out, d, '.%s.cmd' % b)) if l.startswith('savedcmd_')]
        cmd = saved[0].split(':=', 1)[1].strip().partition(' ;')[0].strip()
        last = cmd.split()[-1]
        if not last.endswith(('.c', '.S')):           # NAME.pi.o, made of NAME.o by objcopy: its source is NAME's
            p = o.replace('.pi.o', '.o')
            if p == o: sys.exit('units: %s: neither C nor assembler: %s' % (o, cmd[-120:]))
            d, b = os.path.split(p)
            saved = [l for l in open(os.path.join(out, d, '.%s.cmd' % b)) if l.startswith('savedcmd_')]
            cmd = saved[0].split(':=', 1)[1].strip().partition(' ;')[0].strip()
            last, o = cmd.split()[-1], p
            rows.append((last[-1].upper() + ' .pi', name(last, src), o, cmd))
            continue
        rows.append((last[-1].upper(), name(last, src), o, cmd))
    return rows


def name(path, src):
    return os.path.relpath(path, src) if path.startswith(src + '/') else '@out/' + path


def flags(row, src):
    """The unit's flags that say how its text reads and what its code may be: not warnings, the optimization level, the names Kbuild
    defines for the unit, the output."""
    t = shlex.split(row[3])[1:-1]
    r, i = [], 0
    while i < len(t):
        a = t[i]; i += 1
        if a == '-o': i += 1; continue
        if a == '-include': a += ' ' + t[i]; i += 1
        if a in ('-c', '-nostdinc') or re.match(r'-(W|O|D(__)?KBUILD_)', a): continue
        r.append(a.replace(src + '/', '@src/'))
    return r


def lists(rows, src):
    """(common-flags.txt's text, units.tsv's)"""
    c = [(u, flags(row, src)) for row in rows for u in [row[1]] if row[0] == 'C']
    common = [f for f in c[0][1] if all(f in x for _, x in c)]
    own = lambda x: ' '.join(f for f in x if f not in common)
    return ('\n'.join(common) + '\n',
            '# the %d C units of the reference vmlinux: path (@out/: made by the build), its own flags beyond common-flags.txt\n' % len(c) +
            ''.join('%s\t%s\n' % (u, own(x)) for u, x in sorted(c)))


def text(out, row):
    """gcc -E of the unit by its own command: (bytes, SHA-256, the made files its line markers name)"""
    cmd = re.sub(r' -Wp,-MMD,\S+', '', row[3]).replace(' -c -o ' + row[2] + ' ', ' -E ')
    r = subprocess.run(cmd, shell=True, cwd=out, capture_output=True)
    if r.returncode: sys.exit('units: %s: gcc -E: %s' % (row[1], r.stderr.decode()[-400:]))
    t = r.stdout.decode('latin-1')
    made = {os.path.normpath(p) for p in re.findall(r'(?m)^# \d+ "([^"/<][^"]*)"', t) if os.path.isfile(os.path.join(out, p))}
    return len(r.stdout), hashlib.sha256(r.stdout).hexdigest(), made


def texts(out, rows, jobs=8):
    with cf.ThreadPoolExecutor(jobs) as p: return list(p.map(lambda r: text(out, r), rows))


def main(cmd, out, src, to):
    rows = units(out, src)
    cs = [r for r in rows if r[0].startswith('C')]
    if cmd == 'same':
        bad = 0
        for f, t in zip(('common-flags.txt', 'units.tsv'), lists(rows, src)):
            a, b = (list(dict.fromkeys(x.splitlines())) for x in (open(os.path.join(to, f)).read(), t))    # a flag said twice says no more
            d = next(((x, y) for x, y in zip(a + [''] * len(b), b + [''] * len(a)) if x != y), None)
            bad += d is not None
            print('units same: %s: %d lines: %s' % (f, len(b), 'equal' if d is None else 'differs: %r, here %r' % d))
        return 1 if bad else 0
    ts = dict(zip([r[1] for r in cs], texts(out, cs)))
    if cmd == 'units':
        with open(to, 'w') as f:
            f.write(";; vmlinux's units of the reference build (bin/ref-k0 units), in the archive's order: C or S (.pi: position-independent, its names\n"
                    ";; prefixed), the source (@out/: the build made it), and for C the SHA-256 of its gcc -E text by its own command\n")
            for r in rows: f.write('%s\t%s\t%s\n' % (r[0], r[1], ts[r[1]][1] if r[1] in ts else '-'))
    else:
        os.makedirs(to, exist_ok=True)
        for f, t in zip(('common-flags.txt', 'units.tsv'), lists(rows, src)): open(os.path.join(to, f), 'w').write(t)
        open(os.path.join(to, 'config'), 'wb').write(open(out + '/.config', 'rb').read())
        made = set().union(*(t[2] for t in ts.values())) | {r[1][5:] for r in rows if r[1].startswith('@out/')}
        for top in 'include/generated', 'arch/x86/include/generated':
            for d, _, fs in os.walk(os.path.join(out, top)):
                made |= {os.path.relpath(os.path.join(d, f), out) for f in fs if not f.endswith('.cmd')}
        with tarfile.open(os.path.join(to, 'generated.tar.xz'), 'w:xz', format=tarfile.USTAR_FORMAT) as tar:
            for f in sorted(made):
                b = open(os.path.join(out, f), 'rb').read()
                i = tarfile.TarInfo(f); i.size, i.mode = len(b), 0o644
                tar.addfile(i, io.BytesIO(b))
        print('units handoff: %d made files' % len(made))
    n = lambda k: sum(1 for r in rows if r[0] == k)
    print('units: %d: %d C and %d .pi, %d S and %d .pi; the C units\' text %d MB, a median of %.1f MB' % (
        len(rows), n('C'), n('C .pi'), n('S'), n('S .pi'), sum(t[0] for t in ts.values()) // 10**6, sorted(t[0] for t in ts.values())[len(ts) // 2] / 1e6))
    return 0


if __name__ == '__main__':
    if len(sys.argv) != 5 or sys.argv[1] not in ('units', 'handoff', 'same'):
        print(__doc__, file=sys.stderr); sys.exit(2)
    sys.exit(main(*sys.argv[1:]))
