"""bin/board: every C unit of the kernel, how far it is and by what evidence (plan/BOARD.md). It reads records and the scratch of this host and writes
results/board/board.tsv and board.md; a cell without a record is empty. Standard library alone; run with -I.

A record is what this checkout holds; the same file of another demo worktree that differs, a print, a harness or a compare run that stands in a
scratch is marked `scratch`; --paths adds where it lies, for work at hand and never for a commit. A committed record that is wrong is refused (status 1, nothing written)."""
import argparse, collections, glob, json, os, re, subprocess, sys, time
sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import cures, judge_boot as J

STATES = ('boots', 'compiles', 'printed', 'refused', 'no print', 'does not link', 'fails the boot', 'refused by rustc', 'refused by gcc', 'refused by objtool')
ASM_CURE = '51a2804eaec196033dd605f5b2f8773b695be4c2'      # the cures of the asm printer, a commit of Arbace's (plan/RUN.md)
PRUNE = {'repr-go-host', 'c-target', 'ci-musl', 'ci-runtime', 'repr-asm', 'kgo', 'ksrc', 'forms', '__pycache__', 'gocache', 'pp', 'i', 'i3', 'i4', '.git',
         'linux-7.3.11', 'src', 'src-7.3.11', 'alpine-7.3.11', 'plant'}


def rd(f): return open(f, encoding='utf-8', errors='replace').read()
def rows(f): return [l.split('\t') for l in rd(f).split('\n') if l and l[0] not in ';#']
def uid(path): return re.sub(r'^@out/|\.c$', '', path).replace('/', '__')
def mtime(f): return os.path.getmtime(f)


def subsystem(path):
    p = re.sub(r'^@out/', '', path).split('/')
    return 'arch/' + p[1] if p[0] == 'arch' else p[0]


def causes(d, i, other):
    """The classes of what a print of unit I in D refused: by its functions' table, else by OTHER."""
    f = '%s/%s.fns.tsv' % (d, i)
    got = [classes(r[3] + ': ' + (r[4] if len(r) > 4 else '')) for r in rows(f) if len(r) > 3 and r[3] != '-'] if os.path.exists(f) else []
    return ', '.join(sorted({c for x in got for c in x.split(', ') if c})) or classes(other)


class Board:
    def __init__(s, a):
        s.a, s.refusals, s.disagree, s.differ, s.per_config = a, [], [], [], []
        s.repo = a.repo
        J.REPO = s.repo
        s.times, s.anc = {}, {}

    def short(s, f):
        for p in (s.repo, s.a.arbace):
            if f.startswith(p + '/'): return f[len(p) + 1:]
        return f

    def at(s, f):
        """Where a cell's evidence stands, as the board says it: a file of this checkout by its name, any other as `scratch`, its path with --paths."""
        rel = s.short(f)
        inside = f.startswith(s.repo + '/') and not rel.startswith('.tmp/')
        return rel if inside else 'scratch' + (': ' + rel if s.a.paths else '')

    def commit_time(s, c):
        if c not in s.times: s.times[c] = s.known.time(c)
        return s.times[c]

    def cures(s):
        """The commit of Arbace's that has the cures of the asm printer, when the checkout knows it, and plan/c2r-needs.tsv's own."""
        s.known = cures.Cures(s.repo, s.a.arbace)
        s.asm_cure = ASM_CURE if s.known.held(ASM_CURE) or s.known.table(ASM_CURE) else None
        s.other_cures = [n for n, _ in s.known.needs if n != 'pending']

    def has(s, cure, c):
        k = (cure, c)
        if k not in s.anc: s.anc[k] = s.known.has(cure, c)
        return s.anc[k]

    def rehearsal(s, c, asm):
        if any(not s.has(n, c) for n in s.other_cures): return True
        return asm and not (s.asm_cure and s.has(s.asm_cure, c))

    # ---- the units and what is known of their C
    def units(s):
        q = s.a.queue + '/data/kernel-1225'
        s.u = {}
        for r in rows(s.repo + '/ref/units-k0.tsv'):
            if r[0].startswith('C'):
                pi = r[0] != 'C'
                i = uid(r[1])
                s.u[i] = dict(id=i, path=r[1], pi=pi, sub=subsystem(r[1]), batch='-', fns='', asmmap=None, img='', entered='')
        # units of the other configurations (Alpine's, its modules, B4's): the records name them, the board has no line for them
        s.other = {uid(r[1]) for f in glob.glob(s.repo + '/ref/units-*.tsv') for r in rows(f) if r[0].startswith('C')} - set(s.u)
        for r in rows(s.repo + '/plan/batches.tsv'):
            if r[0] in s.u: s.u[r[0]]['batch'] = r[1]
            else: s.refusals.append('plan/batches.tsv: unknown unit %s' % r[0])
        f = q + '/map/map.tsv'
        if os.path.exists(f):
            L = [l.split('\t') for l in rd(f).split('\n') if l]
            h = {n: k for k, n in enumerate(L[0])}
            for r in L[1:]:
                i = uid(r[h['unit']])
                if i in s.u:
                    s.u[i]['fns'] = r[h['functions']]
                    s.u[i]['asmmap'] = any(r[h[x]] not in ('', '0') for x in ('asm_own', 'asm_file_scope', 'asm_headers'))
                    if s.u[i]['batch'] == '-': s.u[i]['batch'] = r[h['batch']]
        ex = {}
        for f in (s.repo + '/ref/executed.tsv', q + '/map/executed.tsv'):
            if os.path.exists(f):
                ex[f] = {uid(r[0]): (r[2], r[5]) for r in rows(f) if len(r) > 6 and r[2].isdigit() and r[1] in ('C', 'C .pi', 'pi')}
        if len(ex) == 2:
            a, b = ex.values()
            for i in sorted(set(a) & set(b)):
                if a[i] != b[i]: s.disagree.append('%s: functions in the image and run, ref/executed.tsv %s, the queue\'s executed.tsv %s' % (i, '/'.join(a[i]), '/'.join(b[i])))
        for d in reversed(list(ex.values())):
            for i, (n, run) in d.items():
                if i in s.u: s.u[i]['img'], s.u[i]['entered'] = n, run

    # ---- files of the records, this checkout's and the other worktrees' that differ
    def recorded(s, pattern):
        """[(file, path in its checkout, is a record)]."""
        out = [(f, f[len(s.repo) + 1:], True) for f in sorted(glob.glob(s.repo + '/' + pattern))]
        mine = {rel: rd(f) for f, rel, _ in out}
        seen = set()
        for w in sorted(glob.glob(s.a.worktrees + '/kd-*')):
            if os.path.realpath(w) == os.path.realpath(s.repo): continue
            for f in sorted(glob.glob(w + '/' + pattern)):
                rel = f[len(w) + 1:]
                t = rd(f)
                if mine.get(rel) == t or (rel, t) in seen: continue
                # an older checkout's copy of a file that changed since is not news
                if rel in mine and subprocess.run(['git', '-C', w, 'diff', '--quiet', 'HEAD', '--', rel], capture_output=True).returncode == 0 \
                   and subprocess.run(['git', '-C', w, 'ls-files', '--error-unmatch', rel], capture_output=True).returncode == 0: continue
                seen.add((rel, t)); out.append((f, rel, False))
        return out

    # ---- prints
    def add_print(s, i, **p):
        if i not in s.u:
            return False
        if p.get('commit') == 'unknown': p['commit'] = ''
        p.setdefault('rust', None); p.setdefault('c', None); p.setdefault('sha', ''); p.setdefault('why', ''); p.setdefault('asm', None)
        s.prints[i].append(p)
        return True

    def scan(s):
        s.prints = collections.defaultdict(list)
        s.compiled = collections.defaultdict(list)    # (ok, what, commit, file)
        s.compares = []
        roots = sorted(glob.glob(s.a.worktrees + '/*/.tmp')) + [s.a.store + '/work']
        found = collections.defaultdict(list)
        for root in roots:
            base = root.rstrip('/').count('/')
            for d, ds, fs in os.walk(root):
                if d.count('/') - base >= 8 or 'vmlinux.a' in fs or ('Kbuild' in fs and 'Makefile' in fs): ds[:] = []
                else: ds[:] = [x for x in ds if x not in PRUNE and not re.search('mutant|^neg$|^fx', x)]
                for f in fs:
                    if f.endswith('.by') and not f.endswith('.o.by'): found['by'].append((d, f[:-3]))
                    elif f.endswith('.o.by'): found['obj'].append((d, f[:-5]))
                    elif f == 'print.json': found['json'].append((d, ''))
                    elif f == 'objects.tsv': found['objects'].append((d, ''))
                    elif f.endswith('.sig') and f[:-4] + '.txt' in fs: found['cmp'].append((d, f[:-4]))
        for d, _ in found['json']:
            try: m = json.load(open(d + '/print.json'))
            except (ValueError, OSError): continue
            i = m.get('unit')
            if m.get('foreign') or m.get('ref') == 'alp': continue      # (Alpine's configuration has other texts of the same units: no print of K0's)
            rs = '%s/%s.rs' % (d, i)
            p = dict(c=m.get('c'), rust=m.get('rust'), commit=m.get('c2r', ''), where='scratch', file=d, t=m.get('at', 0), why='' if m.get('status') == 'ok' else causes(d, i, str(m.get('status'))))
            p['state'] = ('part' if m.get('c') else 'whole') if m.get('status') == 'ok' else 'refused'
            if os.path.exists(rs): p['asm'] = 'asm!(' in rd(rs); p['sha'] = s.sha_of(d, i)
            s.add_print(i, **p)
        jsons = {d for d, _ in found['json']}
        for d, i in found['by']:
            rs = '%s/%s.rs' % (d, i)
            if d in jsons or i not in s.u or not os.path.exists(rs): continue
            by = dict(l.split('\t', 1) for l in rd('%s/%s.by' % (d, i)).split('\n') if '\t' in l)
            f = '%s/%s.fns.tsv' % (d, i)
            fns = rows(f) if os.path.exists(f) else None
            c = sum(r[1] == 'C' for r in fns) if fns is not None else len(by.get('gcc', '').split())
            rust = sum(r[1] in 'SVU' for r in fns) if fns is not None else None
            s.add_print(i, state='part' if c else 'whole', rust=rust, c=c, commit=by.get('c2r', ''), where='scratch', file=d, t=mtime(rs), asm='asm!(' in rd(rs), sha=by.get('rs', ''))
        for d, _ in found['objects']:
            if re.search(r'/run/\d+/print-', d): continue      # (bin/ladder's own scratch: its cache holds the same prints, each with its reference)
            m = re.search(r'-([0-9a-f]{10})(?:-\d+)?$', d)
            try: got = rows(d + '/objects.tsv')
            except FileNotFoundError: continue      # (a run of another worktree clears its directory while this one reads)
            for r in got:
                if r[0] not in s.u or len(r) < 13: continue
                rs = '%s/%s.rs' % (d, r[0])
                p = dict(commit=m[1] if m else '', where='scratch', file=d, t=mtime(d + '/objects.tsv'))
                if r[1] == 'ok' and all(x.isdigit() for x in r[3:8]):
                    c = int(r[7]); p.update(state='part' if c else 'whole', rust=int(r[3]) + int(r[4]) + int(r[5]), c=c)
                elif r[1] == 'ok': continue
                else: p.update(state='refused', why=causes(d, r[0], (r[13] if len(r) > 13 else r[-1]) if r[1] == 'partial' else r[1]))
                if os.path.exists(rs): p['asm'] = 'asm!(' in rd(rs)
                s.add_print(r[0], **p)
        for d, i in found['obj']:
            o, done = '%s/%s.o.rust' % (d, i), d + '/done'
            if i not in s.u or not os.path.exists(done): continue
            by = dict(l.split('\t', 1) for l in rd('%s/%s.o.by' % (d, i)).split('\n') if '\t' in l)
            why = rd(done).strip()
            if why or os.path.exists(o):
                s.compiled[i].append((not why, why.split(':')[0][:40], by.get('c2r', ''), by.get('rs', ''), d))
        for d, n in found['cmp']:
            s.compare_run(d, n)
        s.survey()

    def sha_of(s, d, i):
        f = '%s/%s.by' % (d, i)
        m = re.search(r'^rs\t(\w+)', rd(f), re.M) if os.path.exists(f) else None
        return m[1] if m else ''

    def survey(s):
        f = s.a.queue + '/data/kernel-1225/survey/units.tsv'
        if not os.path.exists(f): return
        t = re.search(r'\*\*Tree:\*\* (\w+)', rd(os.path.dirname(f) + '/report.md')) if os.path.exists(os.path.dirname(f) + '/report.md') else None
        L = [l.split('\t') for l in rd(f).split('\n') if l]
        h = {n: k for k, n in enumerate(L[0])}
        for r in L[1:]:
            g = lambda n: r[h[n]] if h[n] < len(r) else ''
            i = uid(g('unit'))
            if g('status') != 'ended' or g('printed') not in ('whole', 'part'): continue
            shim = int(g('in_C_shim') or 0) if g('in_C_shim').isdigit() else 0
            done = int(g('printed_fns')) if g('printed_fns').isdigit() else None
            state = 'refused' if g('printed') == 'part' else 'part' if shim else 'whole'
            s.add_print(i, state=state, rust=done, c=shim or None, commit=t[1] if t else '', where='survey', file=f, t=mtime(f), why=classes(g('causes')) if state == 'refused' else '')

    def records(s):
        """results/k4/NAME.tsv: what a batch says became of its units; and the builds with their transcripts."""
        s.boot = collections.defaultdict(list)     # (ref, verdict, name, commit, rs sha, record?)
        s.native = collections.defaultdict(list)
        s.links = collections.defaultdict(set)
        claims = []
        for f, rel, rec in s.recorded('results/k4/*.tsv'):
            if '.' in os.path.basename(rel)[:-4] or os.path.basename(rel).startswith(('units', 'pp-units', 'print-')): continue      # NAME.KIND.tsv stands beside the batch's record NAME.tsv
            L = rd(f).split('\n')
            m = re.match(r';; bin/ladder batch \S+ \([-\d]+ [\d:]+ UTC\), Linux (\S+), reference (\S+): ', L[0])
            if not m:
                if rec: s.refusals.append('%s: no header of a batch\'s record' % rel)
                continue
            left = {}
            lf = f[:-4] + '.left.tsv'
            if os.path.exists(lf):
                for r in rows(lf): left.setdefault(r[0], set()).add(r[2])
            for l in L[1:]:
                if not l: continue
                p = l.split('\t')
                if p[0] in s.other and len(p) > 3 and p[1] in STATES: continue
                bad = len(p) < 4 or p[0] not in s.u or p[1] not in STATES
                if bad:
                    if rec: s.refusals.append('%s: an unknown unit or state in "%s"' % (rel, ' '.join(p[:2])))
                    continue
                u, st, how, c = p[:4]
                sha = p[4] if len(p) > 4 and p[4] != '-' else ''
                if st == 'boots': claims.append((u, rel, rec))
                if st == 'no print' or m[2] == 'alp': continue      # (Alpine's configuration has other texts of the same units: no print, object or names of K0's; its boot is told by its build record)
                n = re.match(r'(\d+) functions in Rust, (\d+) in C', how)
                if st == 'refused': state, why = 'refused', ', '.join(sorted(left.get(u, []))) or classes(how)
                elif n: state, why = ('part' if int(n[2]) else 'whole'), ''
                else: state, why = ('part' if left.get(u) else 'whole'), ', '.join(sorted(left.get(u, [])))
                asm = None
                s.add_print(u, state=state, rust=int(n[1]) if n else None, c=int(n[2]) if n else None, commit=c.split('+')[0] + ('+' if '+' in c else ''),
                            sha=sha, why=why, where='record' if rec else 'scratch', file=f, t=0, asm=asm)
                if st in ('compiles', 'boots', 'does not link', 'fails the boot'):
                    s.compiled[u].append((True, '', c, sha, f))
                    if st in ('compiles', 'boots', 'fails the boot'): s.links[u].add('equal')
                    if st == 'does not link': s.links[u].add('differ: ' + ('a name of another object' if 'another' in how else 'names'))
                if st == 'refused by rustc': s.compiled[u].append((False, 'refused by rustc', c, sha, f))
        booted = set()
        for d in ('was/7.3.8/results/k3', 'results/k3', 'results/k4'):
            for f, rel, rec in s.recorded(d + '/build-*.edn'):
                t = rd(f)
                name = os.path.basename(f)[6:-4]
                if 'mutant' in name or ':planted' in t: continue
                old = d.startswith('was/')
                ref = '7.3.8' if old else (re.search(r':reference "work/[\d.]+/(\w+)/', t) or [0, 'k0'])[1]
                m = re.search(r':(rust|native) \[([^]]*)\]', t)
                if not m: continue
                units = re.findall(r'"([\w.-]+)"', m[2])
                at = {u: c for c, us in re.findall(r'"([0-9a-f+]{8,})" \[([^]]*)\]', (re.search(r':c2r \{(.*?)\}', t, re.S) or [0, ''])[1]) for u in re.findall(r'"([\w.-]+)"', us)}
                sh = dict(re.findall(r'"([\w.-]+)" \{:rs "(\w+)"', t))
                txt = [x for x in ('%s/%s%s.txt' % (os.path.dirname(f), name, y) for y in ('', '-options')) if os.path.exists(x)]
                verdict = None
                if txt: verdict = 'pass' if all(s.judge(x, 'k0' if ref == '7.3.8' else ref) for x in txt) else 'fail'
                for u in units:
                    if u not in s.u:
                        if rec and u not in s.other: s.refusals.append('%s: unknown unit %s' % (rel, u))
                        continue
                    if m[1] == 'native':
                        if verdict: s.native[u].append((verdict, name, rec, f))
                        continue
                    s.boot[u].append(dict(ref=ref, verdict=verdict, name=name, commit=at.get(u, ''), sha=sh.get(u, ''), record=rec, file=f))
                    if verdict == 'pass' and not old:
                        s.links[u].add('equal'); s.compiled[u].append((True, '', at.get(u, ''), sh.get(u, ''), f))
                    if verdict == 'pass': booted.add((u, rel.split('/build-')[0] + '/' + name))
        for u, rel, rec in claims:
            if rec and (u, rel[:-4]) not in booted: s.refusals.append('%s: says %s boots, and no recorded boot of it there passes the judge' % (rel, u))

    def judge(s, txt, which):
        if not hasattr(s, 'judged'): s.judged = {}
        if (txt, which) not in s.judged:
            v = False
            try:
                side = J.Side(txt)
                root = s.repo + ('/was/7.3.8' if '/was/7.3.8/' in txt else '')
                for r in [root + '/ref/boot-%s.txt' % x for x in (('k0', 'k3', 'k3-options') if which == 'k0' else (which,))]:
                    if not os.path.exists(r): continue
                    ref = J.Side(r)
                    if J.edn_field(ref.boot, 'cmdline') == J.edn_field(side.boot, 'cmdline'):
                        v = J.judge(ref, side, J.classes_of(ref), out=lambda _: None)[0]
                        break
            except (OSError, ValueError, SystemExit, AttributeError, TypeError) as e:
                v = False
            s.judged[txt, which] = v
        return s.judged[txt, which]

    def harness(s):
        s.har = collections.defaultdict(list)
        for f, rel, rec in s.recorded('results/kh/units.tsv'):
            for p in rows(f):
                if len(p) < 12 or not all(x.isdigit() for x in p[1:7]):
                    if rec: s.refusals.append('%s: a row without its numbers: %s' % (rel, p[0]))
                    continue
                n = [int(x) for x in p[1:7]]
                if p[0] not in s.u or n[0] != sum(n[1:]):
                    if rec: s.refusals.append('%s: %s: %s' % (rel, p[0], 'unknown unit' if p[0] not in s.u else 'held, void, differing, absent and untyped are not the functions'))
                    continue
                s.har[p[0]].append(dict(n=n, sha=p[-1], record=rec, file=f, t=mtime(f)))

    def compare_run(s, d, n):
        base = '%s/%s' % (d, n)
        rel = s.short(base)
        if any(x in rel for x in s.controls): return
        t = rd(base + '.txt')
        m = None
        for m in re.finditer(r'^judged: (\d+) calls of (\d+) functions.*?(\d+) differences', t, re.M): pass
        if not m: return
        never = re.search(r'^not judged, never entered in both: \d+ functions: (.*)$', t, re.M)
        old = 'k3-boot-1222' in t[:2000]
        s.compares.append(dict(base=base, calls=int(m[1]), fns=int(m[2]), diff=int(m[3]), sig={l.split()[0] for l in rd(base + '.sig').split('\n') if l},
                               never={x.strip() for x in never[1].split(',')} if never else set(), old=old, t=mtime(base + '.txt')))

    def unit_compare(s):
        names = {}
        for i, l in s.prints.items():
            for p in l:
                d = p['file'] if os.path.isdir(p['file']) else ''
                f = '%s/%s.fns.tsv' % (d, i)
                if d and os.path.exists(f):
                    names.setdefault(i, set()).update(r[0] for r in rows(f) if len(r) > 1 and r[1] in 'SVU')
        s.cmp = collections.defaultdict(list)
        for run in s.compares:
            us = [i for i, ns in names.items() if len(ns) >= 3 and len(ns & run['sig']) >= 0.8 * len(ns)]
            for i in us:
                s.cmp[i].append(dict(run, units=len(us), mine=len(names[i] & run['sig']), entered=len((names[i] & run['sig']) - run['never'])))

    def compare_records(s):
        """results/compare/NAME.tsv (bin/lib/compare_record.py): a run of bin/compare, a line a unit by its Rust's digest. And ref/reach.tsv: which boot enters most of a unit."""
        s.crec, s.most = collections.defaultdict(list), {}
        words = ('same', 'differs', 'not entered', 'not compared', 'no function', 'no Rust seen')
        for f, rel, rec in s.recorded('results/compare/*.tsv'):
            L = [l.split('\t') for l in rd(f).split('\n') if l]
            if rel.endswith('-faults.tsv') and L[1:] and L[1][:2] == ['no', 'unit']: continue      # planted faults, a table of its own
            if rel.endswith('.held.tsv') and L and L[0][:3] == ['unit', 'function', 'by']: continue  # bin/lib/held_by.py's: which judge held each function, no run
            try: run = json.loads(L[0][0][len('# run: '):])
            except (ValueError, IndexError): run = None
            if not run or L[1][:2] != ['unit', 'rust_sha256']:
                if rec: s.refusals.append('%s: no record of bin/compare' % rel)
                continue
            if not run.get('version', '7.3.11').startswith('7.3.11') or '/' in run.get('reference', 'k0'): continue
            for l in L[2:]:
                g = dict(zip(L[1], l))
                if g['unit'] in s.other and g['verdict'] in words and (g['verdict'] == 'differs') == (g['differences'] != '0'): continue
                if g['unit'] not in s.u or g['verdict'] not in words or (g['verdict'] == 'differs') != (g['differences'] != '0'):
                    if rec: s.refusals.append('%s: %s: an unknown unit or verdict, or one its numbers do not bear' % (rel, g['unit']))
                    continue
                s.crec[g['unit']].append(dict(g, ref=run.get('reference', 'k0'), name=os.path.basename(rel)[:-4], held=run.get('rust_held_to_build', run.get('build_is_of_this_image')),
                                              date=run.get('date', ''), record=rec, file=f))
        f = s.repo + '/ref/reach.tsv'
        if os.path.exists(f):
            for l in rows(f):
                if l[0] == 'unit' or len(l) < 12: continue
                k = {'k0': 2, 'b2': 5, 'b3': 8}.get(l[10])
                if uid(l[0]) in s.u and k: s.most[uid(l[0])] = '%s: %s of %s' % (l[10], l[k], l[k - 1])

    def config(s, f):
        """The configuration whose reference a print's record was built against: its build record's `:reference`, else unknown (None)."""
        d, n = os.path.split(f)
        if not n.startswith('build-'): n = 'build-' + n.rsplit('.', 1)[0] + '.edn'
        if not os.path.isfile(d + '/' + n): return None
        m = re.search(r':reference "work/[\d.]+/(\w+)/', rd(d + '/' + n))
        return m[1] if m else None

    # ---- one row
    def row(s, i):
        u, P = s.u[i], s.prints.get(i, [])
        known = {p['sha']: p['asm'] for p in P if p['sha'] and p['asm'] is not None}
        mapasm = u['asmmap'] is not False
        anyasm = [p['asm'] for p in P if p['asm'] is not None]
        for p in P:
            a = p['asm'] if p['asm'] is not None else known.get(p['sha'])
            p['asmv'] = a if a is not None else any(anyasm) if anyasm else mapasm
            p['reh'] = s.rehearsal(p['commit'], p['asmv'])
        rank = lambda p: (not p['reh'], p['state'] != 'refused' if not p['commit'] else True, s.commit_time(p['commit']), p['where'] == 'record', p['t'])
        best = max(P, key=rank) if P else None
        # two prints of one commit that say different things (COMMIT+DIGEST is a c2r with something changed: another translator)
        by = collections.defaultdict(list)
        for p in P:
            if p['commit'] and '+' not in p['commit']: by[p['commit'][:10]].append(p)
        for c, l in sorted(by.items()):
            said = {}
            for p in l: said.setdefault((p['state'], p['c'] if p['state'] != 'refused' else None), p)
            if len({k[0] for k in said}) < 2 and len({k[1] for k in said if k[1] is not None}) < 2: said = {}
            if len(said) > 1:
                s.disagree.append('%s: c2r %s: %s' % (i, c, ' / '.join('%s%s (%s)' % (k[0], '' if k[1] is None else ', %d in C' % k[1], s.at(p['file'])) for k, p in said.items())))
            # the configurations give different C (ref/units-*.tsv), so a text for each is no disagreement; with a print of no known configuration, one group
            of = [(s.config(p['file']), p) for p in l if p['sha']]
            placed = all(k for k, p in of)
            texts = collections.defaultdict(dict)
            for k, p in of: texts[k if placed else ''][p['sha']] = p
            for k, shas in sorted(texts.items()):
                if len(shas) > 1:
                    s.disagree.append('%s: c2r %s printed %d different Rust texts%s: %s' % (i, c, len(shas), ' in ' + k if k else '', ' / '.join(sorted({s.at(p['file']) for p in shas.values()}))))
            if len(texts) > 1 and len({x for v in texts.values() for x in v}) > 1:
                s.per_config.append('%s: c2r %s: %s' % (i, c, '; '.join('%s: %s (%s)' % (k, ', '.join(x[:12] for x in sorted(v)), ', '.join(sorted({s.at(p['file']) for p in v.values()}))) for k, v in sorted(texts.items()))))
        r = dict(unit=u['path'] + (' (.pi)' if u['pi'] else ''), subsystem=u['sub'], batch=u['batch'], functions=u['fns'], in_image=u['img'], entered=u['entered'])
        r['print'] = r['refusal'] = r['rust_fns'] = r['c_fns'] = r['c2r'] = r['asm'] = r['rehearsal'] = r['print_at'] = ''
        if best:
            r.update(print=best['state'], refusal=best['why'] if best['state'] != 'whole' else '', rust_fns='' if best['rust'] is None else str(best['rust']),
                     c_fns='' if best['c'] is None else str(best['c']), c2r=best['commit'][:10] + ('+' if best['commit'].endswith('+') else ''),
                     asm='yes' if best['asmv'] else 'no', rehearsal='rehearsal' if best['reh'] and best['state'] != 'refused' else '',
                     print_at=s.at(best['file']))
        C = s.compiled.get(i, [])
        r['rustc'] = ''
        if C:
            ok, what, c, sha, f = max(C, key=lambda x: (not s.rehearsal(x[2], known.get(x[3], mapasm)), s.commit_time(x[2]), x[0]))
            r['rustc'] = ('yes' if ok else what) + (' (rehearsal)' if s.rehearsal(c, known.get(sha, mapasm)) else '') + ('' if f.startswith(s.repo) else ' (scratch)')
        L = s.links.get(i, set())
        r['symbols'] = 'equal' if 'equal' in L else '; '.join(sorted(L))
        B = s.boot.get(i, [])
        r['rung'] = ' '.join(sorted({b['name'] for b in B if b['ref'] != '7.3.8'}))
        for ref in ('k0', 'b2', 'b3', '7.3.8'):
            l = [b for b in B if b['ref'] == ref and b['verdict']]
            cell = ''
            if l:
                for b in l: b['reh'] = ref != '7.3.8' and s.rehearsal(b['commit'], known.get(b['sha'], mapasm))
                b = max(l, key=lambda b: (b['verdict'] == 'pass' and not b['reh'], b['verdict'] == 'pass', s.commit_time(b['commit'])))
                cell = '%s %s' % (b['verdict'], b['name']) + (' (rehearsal)' if b['reh'] else '') + ('' if b['record'] else ' (scratch)')
                if b['sha'] and {x['verdict'] for x in l if x['commit'] == b['commit'] and x['sha'] == b['sha']} == {'pass', 'fail'}:
                    s.disagree.append('%s: the same Rust passes and fails on %s: %s' % (i, ref, ' / '.join(x['name'] for x in l)))
            r['boot_' + ref] = cell
        N = s.native.get(i, [])
        r['own_objects_boot'] = ' '.join('%s %s' % (v, n) for v, n, _, _ in N)
        H = s.har.get(i, [])
        r['harness'] = r['harness_at'] = ''
        if H:
            h = max(H, key=lambda h: (h['record'], h['t']))
            n = h['n']
            match = [p for p in P if p['sha'] == h['sha']]
            c = match[0]['commit'] if match else ''
            r['harness'] = 'held %d of %d' % (n[1], n[0]) + ''.join(', %d %s' % (v, w) for v, w in zip(n[2:], ('void', 'differ', 'absent', 'untyped')) if v) \
                           + (' (rehearsal)' if s.rehearsal(c, known.get(h['sha'], mapasm)) else '') + ('' if match else ' (Rust not found)')
            r['harness_at'] = s.at(h['file'])
        if H and h['n'][3]:
            b = [r['boot_' + x] for x in ('k0', 'b2', 'b3') if r['boot_' + x].startswith('pass')]
            if b: s.disagree.append('%s: the harness finds %d of %d functions different (%s), and a boot with the unit passes (%s)' % (i, h['n'][3], h['n'][0], r['harness_at'], b[0]))
        K = [k for k in s.cmp.get(i, []) if not k['old']]
        if len({bool(k['diff']) for k in K}) == 2:
            s.differ.append('%s: compare runs that differ in verdict (not the same kernel or text): %s' % (i, ' / '.join('%d runs with %d differences%s' % (v, d, ' (%s)' % ', '.join(s.short(k['base']) + '.txt' for k in K if k['diff'] == d) if s.a.paths else '') for d, v in sorted(collections.Counter(k['diff'] for k in K).items()))))
        r['compare'] = r['compare_at'] = ''
        if K:
            k = max(K, key=lambda k: k['t'])
            k['reh'] = (s.asm_cure is None or k['t'] < s.commit_time(s.asm_cure)) and (known and any(known.values()) or not known and mapasm)
            r['compare'] = '%d of %d functions entered; run of %d units: %d calls of %d functions, %d differences' % (k['entered'], k['mine'], k['units'], k['calls'], k['fns'], k['diff']) \
                           + (' (rehearsal)' if k['reh'] else '')
            r['compare_at'] = s.at(k['base'] + '.txt')
        # a record names the unit and its Rust; it stands before any run found in a scratch
        R = s.crec.get(i, [])
        same = differs = reh = False
        if R:
            at = {p['sha']: p['commit'] for p in P if p['sha']}
            for x in R: x['reh'] = s.rehearsal(at.get(x['rust_sha256'], ''), known.get(x['rust_sha256'], mapasm))
            new = best['sha'] if best and best['sha'] else None
            rank2 = lambda x: (x['rust_sha256'] == new, not x['reh'], x['record'], x['date'])
            top = max(R, key=rank2)
            R = [x for x in R if x['rust_sha256'] == top['rust_sha256']]
            last = {x['ref']: x for x in sorted(R, key=lambda x: (x['record'], x['date']))}
            r['compare'] = '; '.join('%s %s: %s of %s functions entered, %s calls%s' % (k, x['verdict'], x['entered'], x['functions'], x['calls'], '' if x['differences'] == '0' else ', %s differences' % x['differences'])
                                     for k, x in sorted(last.items())) + ('' if all(x['held'] for x in last.values()) else ' (the Rust on the giver\'s word)') + (' (rehearsal)' if top['reh'] else '')
            r['compare_at'] = ' '.join(dict.fromkeys(s.at(x['file']) for _, x in sorted(last.items())))
            same, differs, reh = any(x['verdict'] == 'same' for x in last.values()), any(x['verdict'] == 'differs' for x in last.values()), top['reh']
        elif K:
            same, differs, reh = not max(K, key=lambda k: k['t'])['diff'], bool(max(K, key=lambda k: k['t'])['diff']), 'rehearsal' in r['compare']
        r['best_boot'] = s.most.get(i, '')
        s.flags[i] = dict(
            whole=bool(best) and best['state'] == 'whole' and not best['reh'], whole_reh=bool(best) and best['state'] == 'whole' and best['reh'],
            part=bool(best) and best['state'] == 'part', refused=bool(best) and best['state'] == 'refused', none=not best,
            compiled=r['rustc'].startswith('yes') and 'rehearsal' not in r['rustc'], booted=any(r['boot_' + x].startswith('pass') and 'rehearsal' not in r['boot_' + x] for x in ('k0', 'b2', 'b3')),
            booted_reh=any(r['boot_' + x].startswith('pass') and 'rehearsal' in r['boot_' + x] for x in ('k0', 'b2', 'b3')),
            compared=same and not differs and not reh, compared_reh=same and not differs and reh, differs=differs,
            held=bool(H), rungC=best['c'] if best and best['c'] else 0)
        return r


def classes(why):
    """c2r's classes of a refusal's text, no names of the unit's."""
    out = set()
    if why.startswith('{'):
        return ', '.join(sorted({k.split(',')[1].strip() if k[:2] in ('S,', 'V,', 'U,', 'C,') else k for k in re.findall(r'"([^"]+)"', why)}))
    for part in why.split('|'):
        t = re.sub(r'^\s*\d+[×x]?\s*', '', part.strip())
        u = re.sub(r'^[SVUC], not yet:\s*', '', t)
        m = re.match(r'(c2r-[\w-]+)', u) or re.match(r'([a-z][\w-]*(?: [a-z]+)?):', u)
        if re.match(r'the static \w+\'s initializer not constant', u): out.add('static initializer not constant')
        elif re.match(r'the alias ', u): out.add('alias')
        elif re.match(r'an array of no size', u): out.add('array of no size')
        elif m: out.add(m[1])
        elif t and t != '-': out.add('not yet, other' if u != t else 'other')
    return ', '.join(sorted(out))


COLS = ('unit', 'subsystem', 'batch', 'functions', 'in_image', 'entered', 'print', 'refusal', 'rust_fns', 'c_fns', 'c2r', 'asm', 'rehearsal', 'rustc', 'symbols', 'rung',
        'best_boot', 'boot_k0', 'boot_b2', 'boot_b3', 'boot_7.3.8', 'own_objects_boot', 'harness', 'compare', 'print_at', 'harness_at', 'compare_at')
SUMS = (('whole', 'printed whole'), ('whole_reh', 'whole, rehearsal'), ('part', 'in part'), ('refused', 'refused'), ('none', 'no print'), ('compiled', 'rustc'),
        ('booted', 'booted'), ('booted_reh', 'booted, rehearsal'), ('held', 'harness'), ('compared', 'compared'), ('compared_reh', 'compared, rehearsal'), ('differs', 'compare differs'))


def main():
    repo = os.path.dirname(os.path.dirname(HERE))
    ap = argparse.ArgumentParser()
    arb = os.environ.get('ARBACE') or os.path.dirname(os.path.dirname(os.path.dirname(repo)))      # as bin/lib/store.bash: a clone below Arbace's checkout
    ap.add_argument('--repo', default=repo); ap.add_argument('--arbace', default=arb)
    ap.add_argument('--worktrees'); ap.add_argument('--store'); ap.add_argument('--queue'); ap.add_argument('--out'); ap.add_argument('--paths', action='store_true')
    a = ap.parse_args()
    a.repo = os.path.abspath(a.repo)
    a.worktrees = a.worktrees if a.worktrees is not None else a.arbace + '/.tmp/worktrees'
    a.store = a.store if a.store is not None else a.arbace + '/.tmp/kernel-demo'
    a.queue = a.queue if a.queue is not None else a.arbace + '/.tmp/mac-queue'
    a.out = a.out or a.repo + '/results/board'
    t0 = time.time()
    s = Board(a)
    s.flags = {}
    f = a.repo + '/plan/board-controls.tsv'
    s.controls = [r[0] for r in rows(f)] if os.path.exists(f) else []
    s.cures(); s.units(); s.scan(); s.records(); s.harness(); s.unit_compare(); s.compare_records()
    out = [s.row(i) for i in s.u]
    if s.refusals:
        for x in s.refusals: print('board: refused: ' + x, file=sys.stderr)
        return 1
    main_ids = [i for i in s.u if not s.u[i]['pi']]
    os.makedirs(a.out, exist_ok=True)
    now = time.strftime('%Y-%m-%d %H:%M', time.gmtime())
    with open(a.out + '/board.tsv', 'w') as f:
        f.write(';; bin/board (%s UTC): every C unit of the kernel; an empty cell has no record; see plan/BOARD.md\n' % now)
        f.write('\t'.join(COLS) + '\n')
        for r in out: f.write('\t'.join(str(r[c]).replace('\t', ' ') for c in COLS) + '\n')

    def table(key, title):
        groups = list(dict.fromkeys(s.u[i][key] for i in main_ids))
        if key == 'sub': groups.sort()
        L = ['| %s | units | %s |' % (title, ' | '.join(n for _, n in SUMS)), '|---' * (len(SUMS) + 2) + '|']
        for g in groups + [None]:
            ids = [i for i in main_ids if g is None or s.u[i][key] == g]
            L.append('| %s | %d | %s |' % (g or '**all**', len(ids), ' | '.join(str(sum(s.flags[i][k] for i in ids) or '') for k, _ in SUMS)))
        return L

    tot = {k: sum(s.flags[i][k] for i in main_ids) for k, _ in SUMS}
    pi = [i for i in s.u if s.u[i]['pi']]
    head = '**%d of %d printed whole, %d compiled, %d booted, %d compared** (rehearsals apart: %d whole, %d booted, %d compared; %d in part, %d refused, %d with no print).' % (
        tot['whole'], len(main_ids), tot['compiled'], tot['booted'], tot['compared'], tot['whole_reh'], tot['booted_reh'], tot['compared_reh'], tot['part'], tot['refused'], tot['none'])
    L = ['# The kernel\'s C units: how far each is', '', 'Written by `bin/board` at %s UTC from records%s (`plan/BOARD.md`); a line a unit: `board.tsv`.' % (now, ' and this host\'s scratch' if any('scratch' in str(v) for r in out for v in r.values()) else ' alone'), '',
         head, '',
         'The asm printer\'s cures: %s.' % ('joined in Arbace at %s' % s.asm_cure[:10] if s.asm_cure else '**not joined yet**, so every print with an asm statement is a rehearsal'),
         'Booted means: on a 7.3.11 reference, K0, B2 or B3, every recorded transcript passed by the judge. At 7.3.8, apart: %d units. With Arbace\'s own objects instead of Rust: %d units.' % (
             sum(1 for r in out if r['boot_7.3.8'].startswith('pass')), sum(1 for r in out if r['own_objects_boot'].startswith('pass'))),
         'Besides the %d: %d position-independent units of arch/x86/boot/startup.' % (len(main_ids), len(pi)),
         'Functions: %d in the C of the %d (the map\'s count); %d of %d in the image run by a boot of the C kernel.' % (
             sum(int(s.u[i]['fns'] or 0) for i in main_ids), len(main_ids), sum(int(s.u[i]['entered'] or 0) for i in main_ids), sum(int(s.u[i]['img'] or 0) for i in main_ids)),
         '', '## By subsystem', ''] + table('sub', 'subsystem') + ['', '## By batch', ''] + table('batch', 'batch')
    why = collections.Counter(c for r in out if r['print'] in ('refused', 'part') for c in r['refusal'].split(', ') if c)
    L += ['', '## Compare runs that differ', '', 'A run with differences may be an experiment in a scratch; `bin/board --paths` names the runs.', ''] + (['- ' + x for x in s.differ] or ['none'])
    L += ['', '## What refuses (units, by the newest print)', '', '; '.join('%s %d' % x for x in why.most_common()) or 'nothing', '',
          '## Records that disagree', ''] + (['- ' + x for x in s.disagree] or ['none']) + [
          '', '## One c2r commit, a Rust text for each configuration', '',
          'The configurations give these units different preprocessed C (`ref/units-*.tsv`); each text is named by the first digits of its SHA-256.', ''] + (['- ' + x for x in s.per_config] or ['none'])
    open(a.out + '/board.md', 'w').write('\n'.join(L) + '\n')
    print(head)
    print('board: %d units, %d disagreements, %.1f s; %s/board.{tsv,md}' % (len(out), len(s.disagree), time.time() - t0, a.out))
    return 0


if __name__ == '__main__':
    sys.exit(main())
