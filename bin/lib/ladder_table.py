"""bin/ladder table: the state of every C unit of the kernel, from the records alone. plan/UNITS.md the counts, results/k4/units-k0.tsv
a line a unit; for another reference plan/UNITS-NAME.md and units-NAME.tsv.

A record of a batch (results/k4/NAME.tsv) says what became of its units; the latest one holds, but that a later print or object alone takes
nothing back that a boot showed. `boots` is taken only from a boot this step judges again itself (the transcripts and the build's record beside
the batch's; K3's rungs, results/k3/, the same way). What a boot proves is what it runs: the column of the functions run (ref/executed.tsv,
measured; without it the map's reading, plan/batches.tsv) and the harness's (results/kh/units.tsv, of the very same Rust) stand beside the state.

plan/c2r-needs.tsv lists the cures of wrong code in c2r: a boot of a print made without one of them is a rehearsal, and no unit counts by it."""
import collections, glob, os, re
import cures, judge_boot as J
from k1 import REPO

ORDER = ['boots', 'boots in part', 'rehearsed', 'held, not run', 'linked, not run', 'linked, not run, in part', 'compiles', 'printed', 'differs in the harness', 'fails the boot', 'does not link', 'refused by rustc', 'refused by gcc', 'refused by objtool', 'refused', 'no print', 'boots at 7.3.8', 'not tried']
WEAK = ('printed', 'compiles')


def lacks(c, seen={}):
    """What the c2r of commit C (`+...`: with changes) was made without, or none (bin/lib/cures.py says what a checkout of Arbace can tell)."""
    c = c.split('+')[0]
    if c not in seen:
        k = cures.Cures(REPO, os.environ.get('ARBACE', '.'))
        seen[c] = [w for n, w in k.needs if not k.has(n, c)]
    return seen[c]


def by_boot(batches, src):
    """The table of what each reference's boot enters of each batch (ref/reach.tsv, bin/reach): functions, and the units with one at least."""
    f = REPO + '/ref/reach.tsv'
    if not os.path.exists(f): return []
    at = {p[0]: p for p in (l.rstrip('\n').split('\t') for l in open(f)) if len(p) > 11 and p[0] != 'unit'}
    of = lambda x: at.get(x) or at.get(re.sub('^@out/', '', x))
    n = lambda x: int(x) if x.isdigit() else 0
    L = ['', '## What a boot of the C kernel enters, by batch', '', 'Functions entered, and in how many units; a boot judges nothing else of a unit. The most in bold: that reference says most of the batch.', '',
         '| batch | units | k0 | b2 | b3 | units no boot enters |', '|---|---|---|---|---|---|']
    for b in dict.fromkeys(b for _, b, _ in batches.values()):
        g = [p for p in (of(src[i]) for i, (_, x, _) in batches.items() if x == b) if p]
        c = [(sum(n(p[k]) for p in g), sum(n(p[k]) > 0 for p in g)) for k in (2, 5, 8)]
        L.append('| %s | %d | %s | %d |' % (b, len(g), ' | '.join(('**%d** in %d' if x == max(c) and x[0] else '%d in %d') % x for x in c), sum(n(p[11]) == 0 for p in g)))
    return L


def by_cause(left):
    """[(cause, functions, units, units that hold no other cause)] of {unit: [(function, cause)]}, what holds back most first."""
    fs, us, only = collections.Counter(), collections.Counter(), collections.Counter()
    for l in left.values():
        cs = {c for _, c in l}
        fs.update(c for _, c in l); us.update(cs)
        if len(cs) == 1: only.update(cs)
    return sorted(((c, n, us[c], only[c]) for c, n in fs.items()), key=lambda x: (-x[3], -x[2], -x[1], x[0]))


def rust_of(build):
    """The units in Rust of a build's record, none of them planted."""
    t = open(build).read()
    m = re.search(r':rust \[([^]]*)\]', t)
    at = {u: c for c, us in re.findall(r'"([0-9a-f+]{8,})" \[([^]]*)\]', (re.search(r':c2r \{(.*?)\}', t, re.S) or [0, ''])[1]) for u in re.findall(r'"([\w.-]+)"', us)}
    return ({} if ':planted' in t else {u: at.get(u, '-') for u in re.findall(r'"([\w.-]+)"', m[1])}) if m else {}


def passes(txt, which):
    """The judge's word on a recorded boot, against the reference WHICH's at its own command line; none of that line, none."""
    s = J.Side(txt)
    root = REPO + ('/was/7.3.8' if '/was/7.3.8/' in txt else '')
    for r in [root + '/ref/boot-%s.txt' % x for x in (('k0', 'k3', 'k3-options') if which == 'k0' else (which,))]:
        if not os.path.exists(r): continue     # a version whose records know no such reference
        ref = J.Side(r)
        if J.edn_field(ref.boot, 'cmdline') == J.edn_field(s.boot, 'cmdline'): return J.judge(ref, s, J.classes_of(ref), out=lambda _: None)[0]
    return False


def main(which, src, batches):
    st, booted = {}, collections.defaultdict(list)
    for d, state in ('was/7.3.8/results/k3', 'boots at 7.3.8'), ('results/k3', 'boots'), ('results/k4', 'boots'):
        for b in sorted(glob.glob('%s/%s/build-*.edn' % (REPO, d))):
            n = os.path.basename(b)[6:-4]
            txt = [t for t in ('%s/%s/%s%s.txt' % (REPO, d, n, x) for x in ('', '-options')) if os.path.exists(t)]
            us = rust_of(b)
            if us and txt and all(passes(t, which) for t in txt):
                for u, c in us.items(): booted[u].append((state, d + '/' + n, c))
    for u, l in booted.items(): st[u] = (l[-1][0], '', l[-1][2], l[-1][1])
    recs = []
    for f in glob.glob(REPO + '/results/k4/*.tsv'):
        if f.endswith(('.unhardened.tsv', '.names.tsv', '.checks.tsv', '.args.tsv', '.lost.tsv', '.entered.tsv')): continue
        L = open(f).read().split('\n')
        m = re.match(r';; bin/ladder batch \S+ \(([-\d]+ [\d:]+) UTC\), Linux \S+, reference (\S+): ', L[0])
        if m and m[2] == which: recs.append((m[1], os.path.basename(f)[:-4], [l.split('\t') for l in L[1:] if l]))
    left, digest = {}, {}
    bad = 0
    for _, n, rows in sorted(recs):
        w, f = {}, REPO + '/results/k4/%s.left.tsv' % n
        for l in open(f) if os.path.exists(f) else []:
            if l[0] != ';': u, fn, c = l.rstrip('\n').split('\t'); w.setdefault(u, []).append((fn, c))
        if os.path.exists(f): left.update({r[0]: w.get(r[0], []) for r in rows})
        for u, s, how, c, *rs in rows:
            if s == 'boots' and not any(r == 'results/k4/' + n for _, r, _ in booted[u]): print('table: %s: %s says it boots, and no recorded boot of it passes the judge' % (u, n)); bad += 1; continue
            if s in WEAK and st.get(u, ('',))[0] == 'boots': continue
            st[u] = (s, how, c, 'results/k4/' + n); digest[u] = rs[0] if rs else '-'
    har, run = {}, {}
    # the generated harness's rows (bin/run-kh): functions, held, void, differing, absent, untyped, ..., the C's blocks and those run, ..., the digest of the Rust it judged, which must be the batch's
    for f in glob.glob(REPO + '/results/kh/units.tsv'):
        for l in open(f):
            p = l.rstrip('\n').split('\t')
            if l[0] != ';' and len(p) > 11 and all(x.isdigit() for x in p[1:7]) and re.fullmatch('[0-9a-f]{64}', p[-1]) and p[-1] == digest.get(p[0]): har[p[0]] = [int(x) for x in p[1:7]] + ['%s of %s blocks' % (p[10], p[9])]
    x = REPO + '/ref/executed%s.tsv' % ('' if which == 'k0' else '-' + which)
    if os.path.exists(x):
        for l in open(x):
            p = l.rstrip('\n').split('\t')
            if len(p) > 6 and p[2].isdigit(): run[p[0]] = '%s of %s' % (p[5], p[2])
    out = []
    for i, (_, b, reads) in batches.items():
        s, how, c, rec = st.get(i, ('not tried', '', '-', '-'))
        # what a boot shows is what it runs, and a unit in Rust is one with nothing left in the shim whole
        ran = run.get(src[i])
        if s == 'boots' and ran and ran.startswith('0 of'): s = 'linked, not run'
        if s in ('boots', 'linked, not run') and re.search(r', [1-9]\d* in C$', how): s = {'boots': 'boots in part'}.get(s, s + ', in part')
        if s.split(',')[0] in ('boots', 'boots in part', 'linked') and lacks(c): s = 'rehearsed'
        h, word = har.get(i), '-'
        if h:
            word = 'held %d of %d' % (h[1], h[0]) + ''.join(', %d %s' % (n, w) for n, w in zip(h[2:6], ('void', 'differ', 'absent', 'untyped')) if n) + '; ' + h[6]
            if h[3]: s = 'differs in the harness'
            elif s == 'linked, not run' and h[1] and not h[4] + h[5]: s = 'held, not run'
        out.append((i, src[i], b, s, how, run.get(src[i], reads + ' (read)'), word, c[:12] + ('+' if '+' in c else ''), rec))
    os.makedirs(REPO + '/results/k4', exist_ok=True)
    with open(REPO + '/results/k4/units-%s.tsv' % which, 'w') as f:
        f.write(";; bin/ladder table: every C unit of the reference's vmlinux: its id, source, batch, state, how; the functions a boot of the reference runs (or the map's reading), those\n"
                ";; the harness ran on both sides; c2r's commit (+: with changes), the record that says it\n")
        for r in out: f.write('\t'.join(r) + '\n')
    names = [s for s in ORDER if any(r[3] == s for r in out)] + sorted({r[3] for r in out} - set(ORDER))
    n = collections.Counter((r[2], r[3]) for r in out)
    bs = list(dict.fromkeys(r[2] for r in out))
    pi = sum(x.startswith('arch/x86/boot/startup/') and x.endswith(('/gdt_idt.c', '/map_kernel.c')) for x in src.values())
    L = ['# The units of vmlinux, and where each stands: the reference %s' % which.upper(), '', 'Written by `bin/ladder table` from the records, never by hand; a line a unit: `results/k4/units-%s.tsv`.' % which, '',
         '%d C units (%d and the %d position-independent ones of `arch/x86/boot/startup`): %s.' % (len(out), len(out) - pi, pi, ', '.join('**%d** %s' % (sum(n[b, s] for b in bs), s) for s in names)), '',
         '| batch | units | ' + ' | '.join(names) + ' |', '|---' * (len(names) + 2) + '|']
    L += ['| %s | %d | %s |' % (b, sum(n[b, s] for s in names), ' | '.join(str(n[b, s] or '') for s in names)) for b in bs]
    L += ['', '**rehearsed**: the same as boots or linked, but by a print of a c2r without a cure of wrong code (`plan/c2r-needs.tsv`): it proves nothing of the unit.' if any(s == 'rehearsed' for s in names) else ''] + ['', '**boots**: every function in Rust, in an image whose every boot the judge passes, and a boot runs at least one of them. **in part**: some functions are whole in the C shim (gcc\'s). '
          '**linked, not run**: the same image, but no boot runs a function of the unit: its link is shown and nothing of its code; **held, not run**: the generated harness (`bin/run-kh`) then found each of its functions it could call equal to the C\'s, on the C blocks its cases reached (the table says how many). '
          '**compiles**: rustc and gcc take its Rust and its shim, and the object defines and names what the C object does. **refused**: c2r names what it does not print, and prints nothing of the unit until all its functions print.']
    if any(left.values()):
        L += ['', '## What is not in Rust, by cause', '', '%d functions of %d units, of the %d units tried on this version.' % (sum(map(len, left.values())), sum(map(bool, left.values())), len(left)), '',
              '| cause (c2r\'s class) | functions | units | units it alone holds back |', '|---|---|---|---|'] + ['| %s | %d | %d | %d |' % x for x in by_cause(left)]
    L += by_boot(batches, src)
    f = [r for r in out if r[3] in ('fails the boot', 'does not link') or r[3].startswith('refused by')]
    if f: L += ['', '| unit | state | what |', '|---|---|---|'] + ['| %s | %s | %s |' % (r[1], r[3], r[4].replace('|', '/')) for r in f]
    open(REPO + '/plan/UNITS%s.md' % ('' if which == 'k0' else '-' + which.upper()), 'w').write('\n'.join(L) + '\n')
    print('\n'.join(L[4:]))
    return 1 if bad else 0
