#!/usr/bin/env python3
"""K1's driver (bin/run-k1; plan/K1.md, KDS12 (a)): the print proof. Every C translation unit of vmlinux read by Arbace's
repr/c from gcc -E's output (the kernel's own flags, from Kbuild's .cmd files), printed back in mode :full (the original byte
for byte) and in mode :lines (the forms' own C), compiled with the TU's own flags as preprocessed C (-x cpp-output), passed
through the TU's own objtool step, and the object compared with the reference build's byte for byte. The objects from the
printed C replace the reference's in a copy of the build tree; `link` relinks vmlinux and the bzImage there with Kbuild,
`boot` boots it in the reference VMM, `record` writes the results, `judge` runs the boot judge.

  prepare                     BUILD, a copy of REF's tree, then WORK/tus.tsv: one TU a line (id, source, object, compile
                              command, objtool command)
  run [--limit N] [--batch B] [--only ID,...] [--again] [--reread] [--max-kb K] [--min-kb K]
                              the pending TUs (no row in WORK/results.tsv; --again: the listed ones again), smallest first
                              (by gcc -E's size), B a repr/c process (default 4), one at a time: WORK/results.tsv gains a
                              row a TU (the last row of an id counts); --reread: the :lines print read again too (level 1,
                              about twice the time)
  summary                     the counts and the classes of the rows
  control                     the print proof's negative controls (a constant changed, a crossed pair): each must fail
  link                        Kbuild's bzImage in BUILD with the printed objects in place; vmlinux, the bzImage and
                              System.map against REF's
  boot [N]                    N boots (default 3) of BUILD's bzImage by bin/kdvmm (console=ttyS0, 128 MiB), as bin/ref-k0's
  record                      results/read-k1.edn (one map a unit, the Arbace commit), results/k1/build-k1.edn and
                              results/k1/boot-k1-N.{txt,edn} in K0's records' shape
  judge                       bin/judge-boot ref/boot-k0.txt results/k1/boot-k1-1.txt

Environment (bin/run-k1 sets the defaults from bin/lib/store.bash): KERNEL_DEMO_STORE; ARBACE (the checkout whose repr/c
reads); K1_SRC (default the pinned tree), K1_REF (default the store's work/VERSION/k0/a/out, K0's reference build), K1
(default the store's work/VERSION/k1: build/, work/); K1_GOMEMLIMIT (default 3500MiB); K1_BASE (a commit of ARBACE whose repr/c is
its stage 0's compiled copy: the checkout's top-level forms changed since it evaluated over it, bin/lib/k1_overlay.py, the
rest compiled: the same code, about twice as fast as evaluating the changed namespaces whole); K1_HEAVY_CMD (each read
process run under it, e.g. Arbace's bin/heavy-lock with HEAVY_MEM_GIB=8); K1_ENV_SH (a file of
`export` lines for the kernel's make, e.g. a host-tools PATH; default none: the host's packages, as bin/ref-k0).
Scratch only under K1/work: the .i and the prints of a batch are removed once its rows are written (results.tsv keeps
their digests); a print whose object is not the reference's is kept in WORK/failed for its class.
"""
import hashlib, json, os, re, shlex, subprocess, sys, time

KD = os.environ['KERNEL_DEMO_STORE']
ARBACE = os.environ['ARBACE']
REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
K1 = os.environ.get('K1', os.environ['KERNEL_DEMO_WORK'] + '/k1')
SRC = os.environ.get('K1_SRC', os.environ['KERNEL_DEMO_TREE'])
REF = os.environ.get('K1_REF', os.environ['KERNEL_DEMO_WORK'] + '/k0/a/out')
CC, MAKEVARS = os.environ['KERNEL_DEMO_CC'], os.environ['KERNEL_DEMO_MAKEVARS'].split()
BUILD = K1 + '/build'
WORK = K1 + '/work'
TUS = WORK + '/tus.tsv'
RES = WORK + '/results.tsv'
COLS = ['id', 'read', 'full', 'lines', 'l1', 'read_s', 'obj', 'obj_i', 'i_sha', 'lines_sha', 'detail']


def sh(cmd, **kw):
    return subprocess.run(cmd, shell=True, **kw)


def sha(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for b in iter(lambda: f.read(1 << 20), b''):
            h.update(b)
    return h.hexdigest()


def prepare():
    """BUILD as a copy of REF's tree (once), then the TU list."""
    if not os.path.exists(BUILD + '/vmlinux'):
        os.makedirs(K1, exist_ok=True)
        subprocess.run(['cp', '-a', REF, BUILD], check=True)
    os.makedirs(WORK, exist_ok=True)
    tus()


def tus():
    """vmlinux's C TUs: the members of REF's vmlinux.a whose Kbuild .cmd compiles a .c, each with that command."""
    rows = []
    # vmlinux's members (a thin archive: their paths), each a TU when its .cmd compiles a .c
    members = subprocess.run(['ar', 't', os.path.join(REF, 'vmlinux.a')], capture_output=True, text=True,
                             check=True).stdout.split()
    for obj in members:
        obj = os.path.relpath(obj, REF) if obj.startswith('/') else obj
        d, b = os.path.split(obj)
        cmdf = os.path.join(BUILD, d, '.' + b + '.cmd')
        saved = None
        for line in open(cmdf):
            if line.startswith('savedcmd_'):
                saved = line.split(':=', 1)[1].strip()
                break
        comp, _, rest = saved.partition(';')
        last = comp.split()[-1]
        if not last.endswith('.c'):
            continue
        # the source as the command names it: a generated one relative to the build tree, the others absolute
        src = last
        comp = re.sub(r'-Wp,-MMD,\S+\s+', '', comp).strip()
        if (' -c -o ' + obj + ' ') not in comp:
            sys.exit('k1 tus: unexpected command for ' + obj + ': ' + comp[-200:])
        comp = comp[:-len(src)].strip()
        objtool = rest.strip()
        if objtool and not objtool.endswith(' ' + obj):
            sys.exit('k1 tus: unexpected post-command for ' + obj + ': ' + objtool)
        objtool = objtool[:-len(obj)].strip() if objtool else ''
        rows.append([obj[:-2].replace('/', '__'), src, obj, comp, objtool])
    with open(TUS, 'w') as f:
        for r in rows:
            f.write('\t'.join(r) + '\n')
    print('k1 tus: %d TUs, %d with an objtool step' % (len(rows), sum(1 for r in rows if r[4])))


def load_tus():
    return [l.rstrip('\n').split('\t') for l in open(TUS)]


def load_res():
    res = {}
    if os.path.exists(RES):
        for l in open(RES):
            if l.startswith('#'):
                continue
            r = l.rstrip('\n').split('\t')
            res[r[0]] = r
    return res


def overlay_setup():
    """K1_BASE=COMMIT: the run-time overlay (bin/mkoverlay.py): ARBACE's repr/c at COMMIT (the stage 0's embedded, compiled
    copy) as the source path, and the top-level forms the checkout changed since COMMIT evaluated over it; the same code as
    the checkout's, about twice as fast as evaluating the changed namespaces whole. Returns (base dir, overlay file)."""
    base = os.environ.get('K1_BASE')
    if not base:
        return None
    d = WORK + '/overlay'
    bdir = d + '/base'
    if os.path.exists(bdir):
        subprocess.run(['rm', '-rf', bdir], check=True)
    os.makedirs(bdir)
    sh('git -C %s archive %s arbace/repr/c.ae arbace/repr/c | tar -x -C %s' % (shlex.quote(ARBACE), shlex.quote(base), shlex.quote(bdir)), check=True)
    ov = d + '/overlay.ae'
    subprocess.run([sys.executable, '-I', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'k1_overlay.py'), ARBACE, base, ov], check=True)
    return bdir, ov


def char_opts(cmd):
    """The TU's options the read models beyond -std: the plain char's signedness (the kernel's -funsigned-char)."""
    return [o for o in shlex.split(cmd) if o in ('-funsigned-char', '-fsigned-char')][-1:]


def reprint_argv(files, pdir, reread, ovl, opts=()):
    if not ovl:
        return [ARBACE + '/bin/repr-c', 'reprint', '--std', 'gnu11'] + list(opts) + (['--reread'] if reread else []) + ['-o', pdir] + files, {}
    bdir, ov = ovl
    q = lambda x: '"' + x + '"'
    call = '(System/exit (arbace.repr.c.rtcheck/reprint %s [%s] [%s] %s %s))' % (
        q(ARBACE + '/test/c/host'), ' '.join(q(o) for o in ['-std=gnu11'] + list(opts)), ' '.join(q(f) for f in files), q(pdir), 'true' if reread else 'false')
    return [ARBACE + '/target/seed/amd64/arbace', '-e', '(load-file %s)' % q(ov), '-e', call], {'ARBACE_PATH': bdir}


def compile_obj(tu, inp, out):
    """The TU's own compile command on the preprocessed input `inp` (-x cpp-output) into `out`, then its objtool step."""
    _, _, obj, comp, objtool = tu
    c = comp.replace(' -c -o ' + obj, ' -c -o ' + shlex.quote(out)) + ' -x cpp-output ' + shlex.quote(inp)
    r = sh(c, cwd=BUILD, capture_output=True, text=True)
    if r.returncode != 0:
        errs = [l for l in r.stderr.splitlines() if ' error: ' in l] or r.stderr.strip().splitlines() or ['']
        return 'cc-error', errs[0][:400]
    if objtool:
        r = sh(objtool + ' ' + shlex.quote(out), cwd=BUILD, capture_output=True, text=True)
        if r.returncode != 0:
            return 'objtool-error', (r.stderr.strip().splitlines() or [''])[-1][:300]
    return 'ok', ''


def census_sizes():
    """TU id -> the bytes of its gcc -E output, from KD/pp-census.tsv (paths relative to SRC, generated ones ../out/)."""
    cen = {}
    if os.path.exists(KD + '/pp-census.tsv'):
        for l in open(KD + '/pp-census.tsv'):
            p = l.rstrip('\n').split('\t')
            if len(p) > 2 and p[1] == 'c':
                cen[p[0]] = int(p[2])
    out = {}
    for t in load_tus():
        k = os.path.relpath(t[1], SRC) if t[1].startswith('/') else '../out/' + t[1]
        if k in cen:
            out[t[0]] = cen[k]
    return out


def same(a, b):
    with open(a, 'rb') as x, open(b, 'rb') as y:
        return x.read() == y.read()


def run(args):
    limit = None; batch = 4; only = None; again = False; reread = False; maxkb = 1 << 30; minkb = 0
    i = 0
    while i < len(args):
        a = args[i]
        if a == '--limit': limit = int(args[i + 1]); i += 2
        elif a == '--batch': batch = int(args[i + 1]); i += 2
        elif a == '--only': only = set(args[i + 1].split(',')); i += 2
        elif a == '--again': again = True; i += 1
        elif a == '--reread': reread = True; i += 1
        elif a == '--max-kb': maxkb = int(args[i + 1]); i += 2
        elif a == '--min-kb': minkb = int(args[i + 1]); i += 2
        else: sys.exit('k1 run: ' + a)
    allt = load_tus()
    # smallest first, by gcc -E's size as the store's pp-census.tsv records it (the survey's census, when there; else the
    # list's order and no size: --max-kb/--min-kb select nothing then)
    size = census_sizes()
    allt = sorted(allt, key=lambda t: size.get(t[0], 1 << 40))
    allt = [t for t in allt if minkb * 1000 <= size.get(t[0], 1 << 40) <= maxkb * 1000]
    res = load_res()
    todo = [t for t in allt if (only is None or t[0] in only) and (again or t[0] not in res)]
    if limit is not None:
        todo = todo[:limit]
    idir, pdir, odir = WORK + '/i', WORK + '/p', WORK + '/o'
    for d in (idir, pdir, odir):
        os.makedirs(d, exist_ok=True)
    if not os.path.exists(RES):
        with open(RES, 'w') as f:
            f.write('#' + '\t'.join(COLS) + '\n')
    env = dict(os.environ, GOMEMLIMIT=os.environ.get('K1_GOMEMLIMIT', '3500MiB'))
    ovl = overlay_setup() if todo else None
    if ovl:
        print('k1 run: the overlay over %s (%s)' % (os.environ['K1_BASE'], ovl[1])); sys.stdout.flush()
    for b0 in range(0, len(todo), batch):
        part = todo[b0:b0 + batch]
        files = []
        pre = {}
        for t in part:
            ipath = idir + '/' + t[0] + '.i'
            c = t[3].replace(' -c -o ' + t[2], ' -E -o ' + shlex.quote(ipath)) + ' ' + shlex.quote(t[1])
            r = sh(c, cwd=BUILD, capture_output=True, text=True)
            pre[t[0]] = 'ok' if r.returncode == 0 else 'cpp-error'
            if r.returncode == 0:
                files.append(ipath)
        t0 = time.time()
        # the batch's TUs share the kernel's flags: the first's char signedness
        argv, extra = reprint_argv(files, pdir, reread, ovl, char_opts(part[0][3]))
        if os.environ.get('K1_HEAVY_CMD'):
            # each read under the host's big-job lock (Arbace's bin/heavy-lock, HEAVY_MEM_GIB its declaration), taken per process
            argv = [os.environ['K1_HEAVY_CMD']] + argv
        r = subprocess.run(argv, cwd=ARBACE, env=dict(env, **extra), capture_output=True, text=True)
        rows = {}
        for l in r.stdout.splitlines():
            f = l.split('\t')
            if len(f) >= 6 and f[0].endswith('.i'):
                rows[f[0][:-2]] = f
        err = [l for l in r.stderr.splitlines() if not re.search(r'Reflection warning|recur arg|Auto-boxing', l)]
        out = []
        for t in part:
            tid = t[0]
            ipath = idir + '/' + tid + '.i'
            lpath = pdir + '/' + tid + '.i.lines.c'
            row = rows.get(tid)
            if pre[tid] != 'ok':
                out.append([tid, 'cpp-error', '-', '-', '-', '-', '-', '-', '-', '-', ''])
                continue
            if row is None:
                out.append([tid, 'no-row', '-', '-', '-', '-', '-', '-', sha(ipath), '-', ' / '.join(err[-2:])[:300]])
                continue
            _, rd, full, lines, l1, secs = row[:6]
            detail = row[6] if len(row) > 6 else ''
            objst, objist = '-', '-'
            lsha = sha(lpath) if os.path.exists(lpath) else '-'
            if lines == 'written':
                po = odir + '/' + tid + '.o'
                st, msg = compile_obj(t, lpath, po)
                if st != 'ok':
                    objst = st; detail = (detail + ' ' + msg).strip()
                else:
                    objst = 'equal' if same(po, os.path.join(REF, t[2])) else 'differ'
                    # the printed object kept by its path (the link's input: `link` puts it in BUILD's place)
                    keep = os.path.join(WORK, 'objs', t[2])
                    os.makedirs(os.path.dirname(keep), exist_ok=True)
                    os.replace(po, keep)
                if objst != 'equal':
                    # the control: gcc -E's own output through the same steps, against the reference's object
                    io = odir + '/' + tid + '.orig.o'
                    st, msg = compile_obj(t, ipath, io)
                    objist = ('equal' if same(io, os.path.join(REF, t[2])) else 'differ') if st == 'ok' else st
                    if os.path.exists(io):
                        os.remove(io)
            if objst != 'equal' and os.path.exists(lpath):
                # a print whose object is not the reference's kept for its class (WORK/failed; .i made again by `run`)
                os.makedirs(WORK + '/failed', exist_ok=True)
                os.replace(lpath, WORK + '/failed/' + tid + '.lines.c')
            out.append([tid, rd, full, lines, l1, secs, objst, objist, sha(ipath), lsha, detail])
        with open(RES, 'a') as f:
            for o in out:
                f.write('\t'.join(x.replace('\t', ' ').replace('\n', ' ') for x in o) + '\n')
        for o in out:
            print('\t'.join(o[:8]) + ('\t' + o[10][:120] if o[10] else ''))
        sys.stdout.flush()
        for t in part:
            for p in (idir + '/' + t[0] + '.i', pdir + '/' + t[0] + '.i.lines.c'):
                if os.path.exists(p):
                    os.remove(p)
        print('k1 run: batch of %d in %.0f s' % (len(part), time.time() - t0)); sys.stdout.flush()


def control():
    """The print proof's negative controls, each must fail: lib/bcd.c's printed C with one constant of _bcd2bin one
    more (its place: mutant.within) must not compile to the reference's object; lib/bcd.c's printed C compiled in place of lib/ctype.c
    (a crossed pair) must not give lib/ctype.o. Both from a fresh read and print."""
    allt = {t[0]: t for t in load_tus()}
    d = WORK + '/control'
    os.makedirs(d, exist_ok=True)
    env = dict(os.environ, GOMEMLIMIT=os.environ.get('K1_GOMEMLIMIT', '3500MiB'))
    bcd, ctype = allt['lib__bcd'], allt['lib__ctype']
    ipath = d + '/lib__bcd.i'
    c = bcd[3].replace(' -c -o ' + bcd[2], ' -E -o ' + shlex.quote(ipath)) + ' ' + shlex.quote(bcd[1])
    sh(c, cwd=BUILD, check=True)
    subprocess.run([ARBACE + '/bin/repr-c', 'reprint', '--std', 'gnu11', '-o', d, ipath], cwd=ARBACE, env=env,
                   capture_output=True, check=True)
    lines = open(d + '/lib__bcd.i.lines.c').read()
    fails = 0
    # 0: the printed C itself gives the reference's object (the controls' base)
    st, msg = compile_obj(bcd, d + '/lib__bcd.i.lines.c', d + '/base.o')
    base = st == 'ok' and same(d + '/base.o', os.path.join(REF, bcd[2]))
    print('control base: the printed lib/bcd.c gives lib/bcd.o: %s' % ('yes' if base else 'NO (%s %s)' % (st, msg)))
    fails += 0 if base else 1
    # 1: one constant changed
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import mutant
    try: mut = mutant.within(lines, '_bcd2bin', 2, '49ad000e8f24ea167d7091b17b405c171bf6d2faa4b5a250d767b48aadc27d59', 37, 2, '11')
    except SystemExit as e:
        print('control %s: FAIL' % e); fails += 1
    else:
        open(d + '/mutant.c', 'w').write(mut)
        st, msg = compile_obj(bcd, d + '/mutant.c', d + '/mutant.o')
        differs = st != 'ok' or not same(d + '/mutant.o', os.path.join(REF, bcd[2]))
        print('control mutant (lib/bcd.c, a constant one more): the object %s' % ('differs, as it must' if differs else 'IS EQUAL: FAIL'))
        fails += 0 if differs else 1
    # 2: crossed
    st, msg = compile_obj(ctype, d + '/lib__bcd.i.lines.c', d + '/crossed.o')
    differs = st != 'ok' or not same(d + '/crossed.o', os.path.join(REF, ctype[2]))
    print('control crossed (lib/bcd.c printed, compiled as lib/ctype.o): the object %s' % ('differs, as it must' if differs else 'IS EQUAL: FAIL'))
    fails += 0 if differs else 1
    return 1 if fails else 0


def record(args):
    """results.tsv as EDN (the demo's results/read-k1.edn): the Arbace commit, the counts, one map a unit."""
    out = args[0] if args else WORK + '/read-k1.edn'
    os.makedirs(os.path.dirname(out), exist_ok=True)
    res = load_res()
    commit = subprocess.run(['git', '-C', ARBACE, 'rev-parse', 'HEAD'], capture_output=True, text=True).stdout.strip()
    rows = [res[t[0]] for t in load_tus() if t[0] in res]
    c = lambda k, v: sum(1 for r in rows if r[COLS.index(k)] == v)
    q = lambda x: '"' + x.replace('\\', '\\\\').replace('"', '\\"') + '"'
    with open(out, 'w') as f:
        f.write(';; K1 (bin/run-k1 record): each vmlinux C unit read by repr/c from gcc -E, printed back (:full, :lines), the :lines\n')
        f.write(';; print compiled by the unit\'s own command and objtool step, its object against the reference\'s.\n')
        f.write('{:arbace %s\n :units %d :read-ok %d :full-equal %d :lines-written %d :object-equal %d\n :rows\n [' % (
            q(commit), len(rows), c('read', 'ok'), c('full', 'equal'), c('lines', 'written'), c('obj', 'equal')))
        for i, r in enumerate(rows):
            d = dict(zip(COLS, r))
            f.write(('' if i == 0 else '\n  ') + '{:id %s :read %s :full %s :lines %s :level1 %s :seconds %s :object %s :object-of-i %s :i-sha256 %s :lines-sha256 %s%s}' % (
                q(d['id']), q(d['read']), q(d['full']), q(d['lines']), q(d['l1']), d['read_s'] if re.match(r'^[0-9.]+$', d['read_s']) else 'nil',
                q(d['obj']), q(d['obj_i']), q(d['i_sha']), q(d['lines_sha']), (' :detail ' + q(d['detail'])) if d['detail'] else ''))
        f.write(']}\n')
    print('k1 record: %d units into %s' % (len(rows), out))


def summary():
    res = load_res()
    n = len(load_tus())
    rows = list(res.values())
    c = lambda k, v: sum(1 for r in rows if r[COLS.index(k)] == v)
    print('TUs %d, rows %d' % (n, len(rows)))
    print('read ok %d; :full equal %d; :lines written %d; level 1 equal %d; object equal %d' % (
        c('read', 'ok'), c('full', 'equal'), c('lines', 'written'), c('l1', 'equal'), c('obj', 'equal')))
    from collections import Counter
    for k in ('read', 'full', 'lines', 'l1', 'obj', 'obj_i'):
        print(k, dict(Counter(r[COLS.index(k)] for r in rows)))


def make_env():
    env = dict(os.environ, KBUILD_BUILD_TIMESTAMP=os.environ['KERNEL_DEMO_STAMP'], KBUILD_BUILD_USER='kd', KBUILD_BUILD_HOST='kd',
               KBUILD_BUILD_VERSION='1', LC_ALL='C')
    if os.environ.get('K1_ENV_SH'):
        for l in open(os.environ['K1_ENV_SH']):
            m = re.match(r"export (.*)", l.strip())
            if not m:
                continue
            for kv in shlex.split(m.group(1)):
                k, _, v = kv.partition('=')
                env[k] = os.path.expandvars(v)
    env['TMPDIR'] = WORK + '/tmp'
    os.makedirs(env['TMPDIR'], exist_ok=True)
    return env


def link():
    env = make_env()
    hf = shlex.split(env.get('KD_HOSTFLAGS', ''))
    kmake = lambda log: subprocess.run(['make', '-C', SRC, 'O=' + BUILD, 'ARCH=x86_64', '-j4'] + MAKEVARS + hf + ['bzImage'], env=env,
                                       stdout=open(log, 'w'), stderr=subprocess.STDOUT)
    # 1: BUILD built by Kbuild at its own path (a copy of REF's tree rebuilds: its commands name their output directory, as
    # K0's tree b), so that the second make's commands are its saved ones
    if kmake(WORK + '/link-1.log').returncode != 0:
        print('k1 link: the first make failed (WORK/link-1.log)'); return 1
    # 2: the printed objects in their places, newer than everything
    objs = []
    for dp, _, fs in os.walk(WORK + '/objs'):
        for f in fs:
            objs.append(os.path.relpath(os.path.join(dp, f), WORK + '/objs'))
    for o in objs:
        subprocess.run(['cp', os.path.join(WORK, 'objs', o), os.path.join(BUILD, o)], check=True)
    time.sleep(1)
    for o in objs:
        os.utime(os.path.join(BUILD, o))
    print('k1 link: %d printed objects in place' % len(objs))
    # 3: Kbuild again: only the archive and the links may run
    if kmake(WORK + '/link.log').returncode != 0:
        print('k1 link: make failed (WORK/link.log)'); return 1
    out = open(WORK + '/link.log').read()
    built = [l for l in out.splitlines() if re.match(r'\s+[A-Z]+\s', l)]
    print('k1 link: Kbuild steps: %d (%s)' % (len(built), ', '.join(sorted(set(l.split()[0] for l in built)))))
    cc = [l.split()[1] for l in built if l.split()[0] in ('CC', 'AS')]
    hit = [c for c in cc if c in set(objs)]
    print('k1 link: %d recompiled, %d of them printed objects%s' % (len(cc), len(hit), (': ' + ' '.join(hit[:10])) if hit else ''))
    for f in ('vmlinux', 'arch/x86/boot/bzImage', 'System.map'):
        a, b = os.path.join(REF, f), os.path.join(BUILD, f)
        print('%-24s %s  %s' % (f, 'equal' if same(a, b) else 'differ', sha(b)))
    return 0


def boot(args):
    """N boots of BUILD's bzImage by bin/kdvmm as bin/ref-k0 boots K0's: WORK/boot/boot-I.txt, its report boot-I.err."""
    n = int(args[0]) if args else 3
    d = WORK + '/boot'
    os.makedirs(d, exist_ok=True)
    for i in range(1, n + 1):
        with open(d + '/boot-%d.txt' % i, 'wb') as o, open(d + '/boot-%d.err' % i, 'wb') as e:
            r = subprocess.run([REPO + '/bin/kdvmm', '-mem', '128', '-cmdline', 'console=ttyS0', BUILD + '/arch/x86/boot/bzImage'],
                               stdout=o, stderr=e)
        t = open(d + '/boot-%d.txt' % i, 'rb').read()
        print('k1 boot %d: %d lines, exit %d; %s' % (i, t.count(b'\n'), r.returncode, open(d + '/boot-%d.err' % i).read().strip()))


def build_record(path):
    """BUILD's build record in K0's shape (bin/ref-k0's build_record), tree "k1"."""
    v, b = BUILD + '/vmlinux', BUILD + '/arch/x86/boot/bzImage'
    sz = subprocess.run(['size', v], capture_output=True, text=True, check=True).stdout.splitlines()[1].split()
    rd = lambda p: open(REPO + '/' + p).read()
    pin = rd('pin/linux.edn')
    edn = lambda t, k: re.search(r':' + k + r' "([^"]*)"', t).group(1)
    vt = lambda c: subprocess.run(c, capture_output=True, text=True).stdout.splitlines()[0]
    banner = [l for l in subprocess.run(['strings', '-a', v], capture_output=True, text=True).stdout.splitlines()
              if l.startswith('Linux version ')][0]
    smap = {}
    for l in open(BUILD + '/System.map'):
        a, _, nm = l.split()
        smap.setdefault(nm, a)
    import checks
    for nm in [n for n in smap if n.startswith('_R')]: smap.setdefault(checks.own(nm), smap[nm])     # a static function of a unit in Rust, by its C name
    syms = ('_text _stext _etext _sinittext _einittext __start_rodata __end_rodata __end_rodata_hpage_align _sdata _edata '
            '__init_begin __init_end __bss_start __bss_stop _brk_end kvm_guest_apic_eoi_write').split()
    q = lambda s: '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'
    objs = len(subprocess.run(['ar', 't', BUILD + '/vmlinux.a'], capture_output=True, text=True).stdout.split())
    with open(path, 'w') as f:
        f.write(";; K1's build record (bin/run-k1 record): K0's reference build with every unit's object from repr/c's printed C\n")
        f.write(";; (results/read-k1.edn), relinked by Kbuild: the facts of the build, none of its products.\n")
        f.write('{:tree "k1"\n')
        f.write(' :kernel {:pin "pin/linux.edn" :version %s :sha256 %s}\n' % (q(edn(pin, 'version')), q(edn(pin, 'sha256'))))
        w = os.path.relpath(K1, KD)      # a scratch elsewhere on this host is no fact of the build: its last name alone
        f.write(' :work %s\n' % (q(os.path.basename(w)) + '  ;; a scratch outside the store' if w.startswith('..') else q(w) + '  ;; in the store (KERNEL_DEMO_STORE)'))
        f.write(' :reference %s :results "results/read-k1.edn"\n' % q(os.path.relpath(REF, KD)))
        f.write(' :config {:fragment "plan/k0.config" :fragment-sha256 %s\n' % q(sha(REPO + '/plan/k0.config')))
        f.write('          :options-y %d :dotconfig-sha256 %s}\n' % (
            sum(1 for l in open(BUILD + '/.config') if l.rstrip().endswith('=y')), q(sha(BUILD + '/.config'))))
        f.write(' :toolchain {:gcc %s :ld %s :make %s\n' % (q(vt([CC, '--version'])), q(vt(['ld', '--version'])), q(vt(['make', '--version']))))
        f.write('             :pin "pin/toolchain.edn" :pin-sha256 %s}\n' % q(sha(REPO + '/pin/toolchain.edn')))
        f.write(' :knobs {:KBUILD_BUILD_TIMESTAMP "%s" :KBUILD_BUILD_USER "kd" :KBUILD_BUILD_HOST "kd" :KBUILD_BUILD_VERSION "1"}\n' % os.environ['KERNEL_DEMO_STAMP'])
        f.write(' :banner %s\n' % q(banner))
        f.write(' :vmlinux {:bytes %d :sha256 %s :text %s :data %s :bss %s\n' % (os.path.getsize(v), q(sha(v)), sz[0], sz[1], sz[2]))
        f.write('           :objects %d}\n' % objs)
        f.write(' :bzImage {:bytes %d :sha256 %s}\n' % (os.path.getsize(b), q(sha(b))))
        f.write(' :system-map-sha256 %s\n' % q(sha(BUILD + '/System.map')))
        f.write(' :symbols {%s}}\n' % ' '.join('%s %s' % (q(s), q(smap[s])) for s in syms))


def record_boots():
    """results/k1/build-k1.edn and results/k1/boot-k1-I.{txt,edn} from WORK/boot, in K0's records' shape."""
    rdir = REPO + '/results/k1'
    os.makedirs(rdir, exist_ok=True)
    build_record(rdir + '/build-k1.edn')
    q = lambda s: '"' + s + '"'
    vmm = subprocess.run([REPO + '/bin/kdvmm', '--build'], capture_output=True, text=True, check=True).stdout.split(' ', 1)[1].strip()
    cpu = [l.split(':', 1)[1].strip() for l in open('/proc/cpuinfo') if l.startswith('model name')][0]
    i = 1
    while os.path.exists(WORK + '/boot/boot-%d.txt' % i):
        txt, err = WORK + '/boot/boot-%d.txt' % i, open(WORK + '/boot/boot-%d.err' % i).read()
        why = re.search(r'^kdvmm: ([^;]*);', err, re.M).group(1)
        el = re.search(r'; elapsed_ns (\d+);', err).group(1)
        ex = re.sub(r'(\d+):(\d+)', r'\1 \2', re.search(r'; exits map\[(.*)\]$', err, re.M).group(1))
        subprocess.run(['cp', txt, rdir + '/boot-k1-%d.txt' % i], check=True)
        t = open(txt, 'rb').read()
        with open(rdir + '/boot-k1-%d.edn' % i, 'w') as f:
            f.write(";; K1's boot record, boot %d (bin/run-k1 record): the VMM's run of the build results/k1/build-k1.edn.\n" % i)
            f.write('{:tree "k1" :boot %d :build "results/k1/build-k1.edn" :transcript "results/k1/boot-k1-%d.txt"\n' % (i, i))
            f.write(' :bzImage-sha256 %s\n' % q(sha(BUILD + '/arch/x86/boot/bzImage')))
            f.write(' :vmm {:source "vmm/" :build %s}\n' % q(vmm))
            f.write(' :cmdline "console=ttyS0" :mem-mib 128\n')
            f.write(' :stop %s :elapsed-ns %s :exits {%s}\n' % (q(why), el, ex))
            f.write(' :lines %d :bytes %d :sha256 %s\n' % (t.count(b'\n'), len(t), q(hashlib.sha256(t).hexdigest())))
            f.write(' :host {:cpu %s :kernel %s}}\n' % (q(cpu), q(os.uname().release)))
        print('k1 record: results/k1/boot-k1-%d.txt, .edn' % i)
        i += 1
    print('k1 record: results/k1/build-k1.edn')


def judge():
    return subprocess.run([REPO + '/bin/judge-boot', 'ref/boot-k0.txt', 'results/k1/boot-k1-1.txt'], cwd=REPO).returncode


if __name__ == '__main__':
    cmd, args = (sys.argv[1], sys.argv[2:]) if len(sys.argv) > 1 else ('', [])
    if cmd == 'prepare': prepare()
    elif cmd == 'run': run(args)
    elif cmd == 'summary': summary()
    elif cmd == 'link': sys.exit(link())
    elif cmd == 'boot': boot(args)
    elif cmd == 'control': sys.exit(control())
    elif cmd == 'record': record([REPO + '/results/read-k1.edn']); record_boots()
    elif cmd == 'judge': sys.exit(judge())
    else: print(__doc__); sys.exit(2)
