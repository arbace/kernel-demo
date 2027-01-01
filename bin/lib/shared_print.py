"""bin/shared-print (its header says what the verbs and the steps are): the run of bin/print-bulk, bin/ladder, bin/hardened-kernel and the boots over Alpine's whole kernel, in tickets, and what is read of each one's end.
Each step is a command of the repository that stands by itself; here are only their order, the disk before each, and the reading of what they leave. NAME's folder is LADDER/shared-NAME:
  run.json    what the run is of: Arbace's commit, its executable, the units, what c2r is told of each (options, switches). Another one is refused
  lots.json   which units each lot has, as they were cut when the run began
  state.tsv   a line a step or lot: what, ok | no | left (out) | stopped | read, when it began, seconds, GiB free before and after, a word
  log/        what each command said; to-read.tsv: what has to be read by hand; judge.txt: the last step's; stop: the file that ends the run"""
import argparse, collections, concurrent.futures as cf, fcntl, glob, hashlib, json, os, re, shlex, shutil, signal, subprocess, sys, threading, time
REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
L, ARBACE, REF, WORK = (os.environ[x] for x in ('LADDER', 'ARBACE', 'K1_REF', 'KERNEL_DEMO_WORK'))
RES, BULK = REPO + '/results/k4', L + '/bulk-alp-crate'
STEPS = 'plan', 'prints', 'crate', 'boot', 'boots', 'hard', 'hardboots', 'modules', 'sessions', 'judge'
SESSIONS = 'run', 'words', 'control', 'module', 'kexec', 'next'          # (of ten; kernel, look and made hold the image to the objects of gcc's own build, serve is refused a kernel from elsewhere)
BIG, MID = 1500, 500                                                     # KB of text: a unit over the first is printed alone, over the second two at a time
FIRST = 'lib__hexdump', 'mm__mempool', 'kernel__module__kmod'            # two that rustc once compiled otherwise over the crate, and the one with an entry of its own for a list of arguments
VAST = {'kernel__events__core': 12, 'drivers__md__md': 12}               # GiB: a third over the 9 that these two needed on the arm64 host (2026-12-31; with 6 GiB the collector took 809 s of the processor); 6 did for every other
# units at once in a ticket of 8 GiB, and the KB of text a thread prints in some 35 minutes, by c2r evaluated and compiled. Compiled (2026-12-31): 0.3 GB alive before a unit, some 0.9 more for one near 1 MB (two at once at most 2.1); three
# are 3.0 of the 6.5 that the collector is told, six under 0.5 MB as much; 84 to 100 s a MB. Three and six at once are reckoned, not measured
AT_ONCE = {False: (dict(read=2, vast=1, big=1, mid=2, small=3), 10500), True: (dict(read=3, vast=1, big=1, mid=3, small=6), 21000)}
TREE_GIB = 6.0                                                           # a trial: the copy of the reference's tree, 2.9 GB, and what the link writes, as much

OBJ = dict(LADDER_OBJ=os.environ.get('LADDER_OBJ') or '8 6 260')      # (a ticket for each 32 units would be 140 of them, and each waits its turn)


class Stop(Exception): pass          # 3
class Fail(Exception): pass          # 1
class Read(Exception): pass          # 5


def rows(f): return [l.rstrip('\n').split('\t') for l in open(f, encoding='utf-8', errors='replace') if l[0] not in ';#'] if os.path.exists(f) else []
def sha(f):
    h = hashlib.sha256()
    with open(f, 'rb') as o:
        for b in iter(lambda: o.read(1 << 20), b''): h.update(b)
    return h.hexdigest()
def free(): return float(open(f).read()) if (f := os.environ.get('SHARED_PRINT_FREE')) else shutil.disk_usage(L).free / 2 ** 30      # (the file: the tests')
def now(): return time.strftime('%Y-%m-%dT%H:%M:%SZ', time.gmtime())
def git(*a): return subprocess.run(['git', '-C', ARBACE] + list(a), capture_output=True, text=True, check=True).stdout
def exe():
    e = os.path.realpath(os.environ.get('ARBACE_HOST_EXE') or ARBACE + '/target/seed/amd64/arbace')
    if not os.path.exists(e): raise Fail('no executable of Arbace: ' + e)
    s = os.stat(e); return [e, s.st_size, s.st_mtime_ns]
def program():
    """[the program that runs c2r compiled ahead of time, its size, its date], or nothing: which it is and that it is this checkout's says Arbace, once (Run.check)"""
    if not (p := os.environ.get('KERNEL_EXE')): return []
    if not os.path.isfile(p): raise Fail('no compiled c2r: ' + p)
    s = os.stat(p); return [p, s.st_size, s.st_mtime_ns]


def unread(state):
    """Whether something of a unit's object is still to be read: STATE (what became of it, how). A check of a size that is fewer than gcc's and stands as read in plan/checks-less.tsv is none (the judge tells it)."""
    return state[0] != 'compiles' or 'in part' in re.sub(r"; in part: a run-time size check fewer than gcc's(?=;|$)", '', state[1])


def crate_maker():
    """crate_by.crate_by: which commit of Arbace makes the shared crate, its checkout and why it isn't ARBACE's own."""
    sys.path.insert(0, REPO + '/bin/lib'); import crate_by; return crate_by.crate_by(REPO, ARBACE)


def fewer(w):
    """The units of W, bin/print-bulk's table, that are whole in Rust and make a run-time size check fewer than gcc's: each is read (plan/checks-less.tsv), or Run.open_of stops the run before a link."""
    return sorted(i for i, x in w.items() if x[2] == 'part' and x[4] == '0' and x[5].startswith('a run-time size check fewer'))


def others(head, w):
    """In words, whose prints they are, W {unit: (c2r's commit, its first ten digits; its Rust's sum)}. Each is HEAD's, but those of plan/prints-by.tsv that stand there for HEAD: these very units, each with that very Rust by that very
    commit, which comes right behind HEAD and touches c2r and its fixtures alone. Any other mixture is refused, and so is a line that no print answers to."""
    by = {x[0]: x[1:] for x in rows(REPO + '/plan/prints-by.tsv') if x[2] == head}; odd = {i: x for i, x in w.items() if x[0] != head[:10]}
    if x := sorted(set(odd) - set(by)): raise Fail('the prints are of several commits: %s by %s, and plan/prints-by.tsv does not name it for %s' % (x[0], odd[x[0]][0], head[:10]))
    if x := sorted(set(by) - set(odd)): raise Fail('plan/prints-by.tsv has %s by %s, and its print is by %s' % (x[0], by[x[0]][0][:10], w[x[0]][0] if x[0] in w else 'nobody'))
    if x := sorted(i for i in odd if tuple(odd[i]) != (by[i][0][:10], by[i][2])): raise Fail("the print of %s is not the one that plan/prints-by.tsv names, by %s, its Rust's sum %s" % (x[0], by[x[0]][0][:10], by[x[0]][2][:10]))
    for c in sorted({x[0] for x in by.values()}):
        if git('rev-parse', c + '^').strip() != head: raise Fail('plan/prints-by.tsv: %s does not come right behind %s' % (c[:10], head[:10]))
        if x := [f for f in git('diff', '--name-only', head, c).split() if f not in ('arbace/kernel/c2r.ae', 'arbace/kernel/c2r/sites.ae') and not f.startswith('test/core/kernel/object-')]: raise Fail('plan/prints-by.tsv: %s has more than cures of c2r and their fixtures: %s' % (c[:10], x[0]))
    k = collections.Counter(x[0] for x in w.values())
    return ', '.join('%d by %s' % (n, c) + ('' if c == head[:10] else ' (%s)' % ' '.join(sorted(i for i in odd if odd[i][0] == c))) for c, n in k.most_common())


class Run:
    def __init__(r, a):
        r.a, r.name = a, a.name
        if not re.fullmatch(r'[A-Za-z][\w-]*', r.name): raise SystemExit('shared-print: NAME is a word')
        r.d = '%s/shared-%s' % (L, r.name); r.live, r.lock, r.ended = {}, threading.Lock(), ''
        r.rung, r.hard = '%s/rungs/%s' % (L, r.name), r.name + 'h'

    # ---- what is said and kept
    def say(r, s):
        with r.lock:
            print('shared-print: %s %s' % (now()[11:19], s), flush=True)
            with open(r.d + '/log/run', 'a') as f: f.write('%s %s\n' % (now(), s))

    def note(r, what, how, t0, before, word):
        with r.lock, open(r.d + '/state.tsv', 'a') as f: f.write('\t'.join((what, how, time.strftime('%Y-%m-%dT%H:%M:%SZ', time.gmtime(t0)), '%d' % (time.time() - t0), '%.1f' % before, '%.1f' % free(), ' '.join(str(word).split())[:600])) + '\n')

    def done(r, what): return next((x[1] == 'ok' for x in reversed(rows(r.d + '/state.tsv')) if x[0] == what), False)

    # ---- a command: its own group of processes, so that a stop reaches what it started and nothing else
    def do(r, log, cmd, env={}, gib=0):
        if gib:
            before = shlex.split(os.environ.get('KERNEL_DEMO_HEAVY_FIRST', ''))
            if before and os.environ.get('KERNEL_DEMO_HEAVY'): r.do(log, before)
            cmd = shlex.split(os.environ.get('KERNEL_DEMO_HEAVY', '')) + cmd
        if r.ended: raise Stop(r.ended)
        f = '%s/log/%s' % (r.d, log); at = os.path.getsize(f) if os.path.exists(f) else 0
        with open(f, 'a') as o:
            o.write('== %s %s\n' % (now(), ' '.join(x if len(x) < 200 else x[:60] + '..' for x in cmd[:24]) + (' .. %d words' % len(cmd) if len(cmd) > 24 else ''))); o.flush()
            p = subprocess.Popen(cmd, cwd=REPO, env=dict(os.environ, **({'HEAVY_MEM_GIB': str(gib)} if gib else {}), **env), stdin=subprocess.DEVNULL, stdout=o, stderr=subprocess.STDOUT, start_new_session=True)
            with r.lock: r.live[p.pid] = p
            if r.ended.startswith('signal'): r.down(p.pid)      # (the signal came while it was started)
            st = p.wait()
            with r.lock: r.live.pop(p.pid)
        with open(f, encoding='utf-8', errors='replace') as o: o.seek(at); said = o.read()
        if r.ended: raise Stop(r.ended)
        return st, said

    def end(r, sig, _):
        r.ended = r.ended or 'signal %d' % sig
        for p in list(r.live): r.down(p)

    def down(r, root):
        """The process ROOT and all it started end, a group of its own among them too (a `timeout` makes one, and what runs in it would go on with its ticket). They are held still first, so that none starts another meanwhile."""
        mine, groups = {root}, set()
        def tell(p, sig):
            try: os.kill(p, sig)
            except ProcessLookupError: pass
        tell(root, signal.SIGSTOP)
        while True:
            up = {}
            for p in filter(str.isdigit, os.listdir('/proc')):
                try: x = open('/proc/%s/stat' % p).read().rsplit(')', 1)[1].split(); up[int(p)] = int(x[1]), int(x[2])
                except (OSError, IndexError): pass
            groups |= {up[p][1] for p in mine if p in up}
            if not (more := {p for p, (q, _) in up.items() if q in mine} - mine): break
            mine |= more
            for p in more: tell(p, signal.SIGSTOP)
        for sig in signal.SIGTERM, signal.SIGCONT:
            for g in groups - {os.getpgrp()}:
                try: os.killpg(g, sig)
                except ProcessLookupError: pass

    # ---- before each ticket
    def room(r, gib, what):
        """GIB, what this step will write, stands above the floor: else it waits, for others write on this disk too and take it away again, and stops after --patience minutes."""
        t0 = said = None
        while True:
            if r.ended: raise Stop(r.ended)
            if os.path.exists(r.d + '/stop'): raise Stop('the file ' + r.d + '/stop')
            if r.a.until and late(r.began, r.a.until): raise Stop('it is past %s UTC' % r.a.until)
            if (x := free()) >= r.a.floor + gib: break
            t0 = t0 or time.time(); why = '%s: %.1f GiB free, and it needs %.1f above the floor of %g' % (what, x, gib, r.a.floor)
            if time.time() - t0 >= r.a.patience * 60: raise Stop(why)
            if not said: said = True; r.say('waits: ' + why)
            time.sleep(min(20, 1 + r.a.patience * 6))
        if said: r.say('%s: goes on, %.1f GiB free' % (what, x))
        if (h := git('rev-parse', 'HEAD').strip()) != r.of['head']: raise Fail('Arbace stands at %s now, the run is of %s' % (h[:10], r.of['head'][:10]))
        if x := git('status', '--porcelain', '--untracked-files=no').strip(): raise Fail('Arbace has changes now, and the run is of a commit: ' + x.splitlines()[0])
        if exe() != r.of['exe']: raise Fail("Arbace's executable is another now: " + r.of['exe'][0])
        if program() != r.of.get('program', []): raise Fail('the compiled c2r is another now: ' + r.of['program'][0])

    def clean(r):
        """What processes of this LADDER left that are gone: their folders of LADDER/run, and prints half moved into the cache."""
        n = 0
        def alive(pid):
            try: return any(x in open('/proc/%s/cmdline' % pid, 'rb').read() for x in (b'ladder.py', b'print_bulk.py', b'smash.py'))
            except OSError: return False
        for p in glob.glob(L + '/run/*') + glob.glob(L + '/cache/print/*.*'):
            pid = os.path.basename(p).split('.')[-1]
            if pid.isdigit() and not alive(pid): shutil.rmtree(p, ignore_errors=True); n += 1
        if n: r.say('taken away: %d folders of processes that are gone' % n)

    # ---- the units and the lots
    def units(r):
        kb = {x[0]: int(x[1]) for x in rows(REPO + '/plan/shared-alp.tsv')}
        if not r.a.units: return kb
        ids = [l.split()[0] for l in open(r.a.units) if l.strip() and l[0] not in ';#']
        if bad := [i for i in ids if i not in kb]: raise SystemExit('shared-print: --units: no unit of plan/shared-alp.tsv: ' + ' '.join(bad[:8]))
        return {i: kb[i] for i in sorted(set(ids))}

    def lots(r):
        """[(its kind, threads, [units])]: a lot is one process under one ticket of some 35 minutes. A run keeps those it began with: a line written into the kept tables moves its unit, and would cut others."""
        if os.path.exists(r.d + '/lots.json'): return json.load(open(r.d + '/lots.json'))
        at, share = AT_ONCE['program' in r.of if hasattr(r, 'of') else bool(os.environ.get('KERNEL_EXE'))]
        kb = r.units(); hand = {x[0] for t in ('copies-kept', 'traps-kept') for x in rows('%s/plan/%s.tsv' % (REPO, t))} | set(FIRST)
        def cut(ids, threads):
            if not ids: return []
            n = -(-sum(kb[i] for i in ids) // (share * threads)); w = [[0, []] for _ in range(max(1, n))]
            for i in sorted(ids, key=lambda i: -kb[i]): x = min(w, key=lambda x: x[0]); x[0] += kb[i]; x[1].append(i)
            return [x[1] for x in w]
        vast = sorted(i for i in kb if i in VAST); big = sorted((i for i in kb if kb[i] >= BIG and i not in VAST), key=lambda i: (i not in hand, -kb[i])); rest = [i for i in kb if kb[i] < BIG and i not in VAST]
        first = [i for i in rest if i in hand]; mid = [i for i in rest if i not in hand and kb[i] >= MID]; small = [i for i in rest if i not in hand and kb[i] < MID]
        return [('read', at['read'], x) for x in cut(first, at['read'])] + [('vast', 1, [i]) for i in vast] + [('big', 1, [i]) for i in big] + [('mid', at['mid'], x) for x in cut(mid, at['mid'])] + [('small', at['small'], x) for x in cut(small, at['small'])]

    # ---- the steps
    def check(r):
        """What the run needs, all of it looked at before one word is printed."""
        bad, word = [], []
        head, e = git('rev-parse', 'HEAD').strip(), exe()
        if want := r.a.program or os.environ.get('KERNEL_EXE'):
            # (Arbace's own word: made of this checkout's very files, else refused by name; never the evaluated one in silence)
            p = subprocess.run([ARBACE + '/bin/core-kernel', 'kernel-exe', 'path', want], cwd=ARBACE, capture_output=True, text=True); at = (p.stdout.strip().splitlines() or [''])[-1]
            if p.returncode or not os.path.isfile(at): raise Fail('--program %s: %s' % (want, ' '.join((p.stderr or p.stdout).split())[:600] or 'no program'))
            os.environ['KERNEL_EXE'] = at; word.append('c2r compiled: ' + at)
        else: word.append('c2r is evaluated by ' + e[0])
        if (h := r.a.head) and (len(h) < 10 or not head.startswith(h)): bad.append('ARBACE stands at %s, not at %s, which --head names' % (head[:10], h[:10]))
        if x := git('status', '--porcelain', '--untracked-files=no').strip(): bad.append('ARBACE has changes: ' + x.splitlines()[0])
        try: by, _, told = crate_maker()
        except ValueError as e: bad.append(str(e))
        else:
            if told: word.append('the crate is made by %s: %s' % (by[:10], told))
        r.of = dict(head=head, exe=e, units=hashlib.sha256('\n'.join(sorted(r.units())).encode()).hexdigest(), n=len(r.units()), **({'program': x} if (x := program()) else {}))
        st, said = r.do('words', [REPO + '/bin/print-bulk', 'words', '--ref', 'alp', '--crate', '--accepted']); w = sorted(set(re.findall(r'(?m)^[\w.-]+\t[0-9a-f]{32}$', said)))
        if st or not set(r.units()) <= {x.split('\t')[0] for x in w}: bad.append('bin/print-bulk words ended %d with %d lines (log/words)' % (st, len(w)))
        r.of['words'] = hashlib.sha256('\n'.join(w).encode()).hexdigest()
        f = r.d + '/run.json'
        if os.path.exists(f) and (was := json.load(open(f))) != r.of: bad.append('the run %s is of another %s; a new one wants a LADDER of its own' % (r.name, ', '.join(k for k in dict(was, **r.of) if was.get(k) != r.of.get(k))))
        # (each option of each unit's command is told to c2r or left out for a reason: else no unit is printed, by its first)
        st, said = r.do('check', [REPO + '/bin/ladder', '--ref', 'alp', 'options'])
        if st: bad.append('bin/ladder options: ' + (said.strip().splitlines() or ['no word'])[-1][:300])
        for x, w in ((REF + '/vmlinux.a', 'the reference alp'), (REF + '/arch/x86/boot/bzImage', "the reference's image"), (os.environ['HARDENED_OBJDUMP'], 'HARDENED_OBJDUMP, the pinned llvm-objdump'),
                     (ARBACE + '/test/core/kernel/share/judge.py', "the shared crate's judge"), (ARBACE + '/bin/core-kernel', "Arbace's bin/core-kernel"), ('/dev/kvm', '/dev/kvm')):
            if not os.path.exists(x): bad.append('missing: %s: %s' % (w, x))
        if '(defn retargeted' not in open(ARBACE + '/arbace/asm/guard.ae').read(): bad.append("ARBACE can't turn a jump (arbace/asm/guard.ae): bin/hardened-kernel needs it")
        if shutil.which('e2fsck') is None: bad.append('no e2fsck: the wider boots end by it')
        sys.path.insert(0, REPO + '/bin/lib'); import boot_batch
        for b, (rec, archive, disk) in boot_batch.BOOTS['alp'].items():
            t = open('%s/%s.edn' % (REPO, rec), encoding='utf-8').read()
            for p, k in (archive, 'archive-sha256'), (disk, 'image-sha256'):
                if not os.path.exists(WORK + '/' + p) or sha(WORK + '/' + p) != boot_batch.field(t, k): bad.append('the boot %s: %s is not what its record names' % (b, p))
        st, said = r.do('check', [REPO + '/bin/rust-sysroot'], dict(RUST_CONFIG=REF + '/.config'))
        if st: bad.append('bin/rust-sysroot: ' + (said.strip().splitlines() or ['no word'])[-1][:300])
        if m := os.environ.get('MODULES'):
            if len(x := glob.glob(m + '/*.ko')) != 25: bad.append('MODULES has %d modules, not 25: %s' % (len(x), m))
        else: word.append('no MODULES: that step is left out')
        if s := os.environ.get('LISPM'):
            if not os.access(s + '/bin/boot-user', os.X_OK): bad.append('LISPM has no bin/boot-user: ' + s)
            if not m: bad.append('the sessions need MODULES, for ext2, mbcache and virtio_blk')
        else: word.append('no LISPM: the sessions are left out')
        need = r.need()
        word.append('%d units, %.0f MB; %.1f GiB free, floor %g; the run writes %.1f GiB that stay and, for a link, %g more for a while: %s' % (r.of['n'], sum(r.units().values()) / 1000, free(), r.a.floor, need, TREE_GIB,
                    'enough' if free() >= r.a.floor + need + TREE_GIB else 'NOT ENOUGH for all of it: it will stop at the floor'))
        for x in word: r.say('check: ' + x)
        for x in bad: r.say('check: NOT AS IT MUST BE: ' + x)
        if bad: raise Fail('%d things are missing, above' % len(bad))
        if not os.path.exists(r.d + '/lots.json'): ls = r.lots(); open(r.d + '/lots.json', 'w').write(json.dumps(ls))
        with open(f, 'w') as o: json.dump(r.of, o)

    def need(r):
        """GiB that a whole run leaves in LADDER: prints with their forms 2.4 times the texts, what the factoring keeps 1.0, the crate and the short texts 0.3 (K0's), and the objects three times 0.25 and their named copies (alp-11's)."""
        mb = sum(r.units().values()) / 1000
        return mb * (2.4 + 1.0 + 0.3) / 1074 + 2.0 * mb / 1111

    def plan(r):
        ls = r.lots()
        with open(r.d + '/order', 'w') as f: f.writelines('%d\t%s\t%s\n' % (k, i, kind) for k, (kind, _, ids) in enumerate(ls, 1) for i in ids)
        # (gcc's text of each unit is made once and its sum held to the reference's: 4.5 MB each, eight at a time)
        r.room(1, 'plan')
        st, said = r.do('plan', [REPO + '/bin/print-bulk', 'plan', '--ref', 'alp', '--crate', '--order', r.d + '/order'], gib=2)
        if st or len(rows(BULK + '/plan.tsv')) != r.of['n']: raise Fail('bin/print-bulk plan ended %d: %s' % (st, said[-400:]))
        return '%d units in %d lots' % (r.of['n'], len(ls))

    def words(r):
        """{unit: its line of bin/print-bulk's table}"""
        return {x[1]: x for x in rows(BULK + '/table.tsv')}

    def shims(r, ids):
        """(how many of IDS have their print looked at, those of them with a C shim). The crate joins the shims' entries of all units, and that no step here compares (Arbace's judge.py shims does): so none may be there."""
        w, seen, bad = r.words(), set(), set(); ids = set(ids)
        for d in glob.glob(L + '/cache/print/*/'):
            for f in glob.glob(d + '*.by'):
                i = os.path.basename(f)[:-3]
                if i not in ids: continue
                by = dict(l.rstrip('\n').split('\t', 1) for l in open(f) if '\t' in l)
                if i in w and by.get('rs') == w[i][9]:
                    seen.add(i)
                    if by.get('shim') != '-' or any(os.path.exists(d + i + x) for x in ('.shim.c', '.shared.c', '.shared.edn')): bad.add(i)
        return len(seen), sorted(bad)

    def lot(r, k, kind, threads, ids):
        gib = max(VAST[i] for i in ids) if kind == 'vast' and not r.a.big_gib else r.a.big_gib or 8; kb = r.units(); mb = sum(kb[i] for i in ids) / 1000; t0, before = time.time(), free(); what = 'lot %d' % k
        if not r.done(what):
            # (what it will write: the prints, and while it prints gcc's texts and objects, 5 MB a unit)
            r.room(mb * 2.4 / 1024 + len(ids) * 0.005 + 0.5 * (r.a.side - 1), what)
            st, said = r.do('lot-%d' % k, [REPO + '/bin/print-bulk', 'run', '--ref', 'alp', '--crate', '--accepted', '--head', r.of['head'], '--lots', str(k), '--chunk', '2000', '--threads', str(threads), '--gib', str(gib),
                                           '--seconds', '4500', '--unit-seconds', '14400' if kind == 'vast' else '7200', '--free', '%g' % r.a.floor],
                             dict(GOMAXPROCS=str(max(4, threads + 2))))
            if st == 3: raise Stop('bin/print-bulk: ' + next((l for l in reversed(said.splitlines()) if 'stopped' in l), 'stopped')[:300])
            w = r.words(); left = [i for i in ids if w[i][2] == '-']
            if st or left: r.note(what, 'no', t0, before, 'ended %d, %d units without a word' % (st, len(left))); raise Fail('lot %d: bin/print-bulk ended %d; %d units without a word: %s (log/lot-%d)' % (k, st, len(left), ' '.join(left[:4]), k))
            r.note(what, 'ok', t0, before, '%s, %d units, %.1f MB' % (kind, len(ids), mb))
            r.say('lot %d (%s): %d units, %.1f MB, printed in %d min: %s' % (k, kind, len(ids), mb, (time.time() - t0) / 60, ', '.join('%d %s' % (n, x) for x, n in collections.Counter(w[i][2] for i in ids).most_common())))
        if (x := r.shims(ids))[1]: r.say('lot %d: a C shim: %s: the run will stop before the crate' % (k, ' '.join(x[1])))
        t0, before = time.time(), free()
        r.room(0.2, 'lot %d, compiled' % k)
        st, said = r.do('lot-%d' % k, [REPO + '/bin/print-bulk', 'compile', '--ref', 'alp', '--crate', '--accepted', '--lots', str(k)], OBJ)
        if st: raise Fail('lot %d: compiled: bin/print-bulk ended %d (log/lot-%d)' % (k, st, k))
        r.note('lot %d compiled' % k, 'ok', t0, before, ' '.join(x for x in said.splitlines() if 'compiled:' in x)[-300:])
        # (whoever reads begins now, while the next lots are printed)
        if x := r.open_of(ids):
            r.say('lot %d: %d units to be read by hand: %s' % (k, len(x), ' '.join(sorted(x))))
            with r.lock: c = r.compiled()
            r.to_read({i: c[i] for i in c if i in kb and unread(c[i])})

    def prints(r):
        ls = r.lots(); todo = [(k, *x) for k, x in enumerate(ls, 1) if not (r.done('lot %d' % k) and r.done('lot %d compiled' % k) and not r.open_of(x[2]))]
        faults, large, q = [], [], threading.Lock()
        def work(n):
            for _ in range(12 * n):       # (one ticket is asked for at a time)
                if todo and not r.ended: time.sleep(1)
            while True:
                with q:
                    if not todo or r.ended or any(isinstance(e, Stop) for e in faults): return
                    # (one of the largest at a time, for their tickets are larger; whoever finds only such ones waits)
                    x = next((x for x in todo if x[1] != 'vast' or not large), None)
                    if x: todo.remove(x); large.extend([x[0]] * (x[1] == 'vast'))
                if not x: time.sleep(5); continue
                try: r.lot(*x)
                except Exception as e:
                    faults.append(e); r.say('lot %d: %s%s' % (x[0], 'stopped: ' if isinstance(e, Stop) else '', e))
                finally:
                    with q: large[:] = [k for k in large if k != x[0]]
        with cf.ThreadPoolExecutor(r.a.side) as p: list(p.map(work, range(r.a.side)))
        for t in Stop, Fail:
            if x := [e for e in faults if isinstance(e, t)]: raise x[0]
        if faults: raise faults[0]
        w = r.words(); less = fewer(w)
        if less: r.say('%d units make a run-time size check fewer than gcc\'s: %s' % (len(less), ' '.join(sorted(less))))
        bad = [i for i in r.units() if w[i][2] != 'whole' and i not in less]
        if bad: raise Read('%d units are not whole in Rust: %s (%s/table.tsv)' % (len(bad), ', '.join('%s: %s, %s' % (i, w[i][2], w[i][5][:60]) for i in bad[:6]), BULK))
        n, x = r.shims(r.units())
        if n != len(w): raise Fail('the prints of %d units of %d are not in the cache, or not those of the table' % (len(w) - n, len(w)))
        if x: raise Read('%d units have a C shim, which the crate would join with others and no step compares: %s' % (len(x), ' '.join(x[:12])))
        said = others(r.of['head'], {i: (x[8], x[9]) for i, x in w.items()})
        if x := r.open_of(r.units()): r.to_read(x); raise Read('%d units must be read by hand before a link: %s' % (len(x), ' '.join(sorted(x)[:8])))
        return '%d units whole, %s functions, none in C, %s; each compiles and links by itself' % (len(w), sum(int(x[3]) for x in w.values()), said)

    def compiled(r):
        """{unit: (what became of it, how, its Rust's sum)}, of every lot that was compiled"""
        return {x[0]: (x[1], x[2], x[4]) for f in glob.glob(BULK + '/lots/*.obj.tsv') for x in rows(f)}

    def open_of(r, ids):
        c = r.compiled(); return {i: c.get(i, ('not compiled', '', '-')) for i in ids if unread(c.get(i, ('', '')))}

    def to_read(r, bad):
        """What stands between these units and the link, beside the line that an earlier text of the unit had: to be read, never to be copied: a line holds for one text."""
        old = {t: collections.defaultdict(list) for t in ('copies-kept', 'traps-kept')}
        for t in old:
            for x in rows('%s/plan/%s.tsv' % (REPO, t)): old[t][x[0]].append(x)
        with open(r.d + '/to-read.tsv', 'w') as f:
            f.write(';; a unit, the sum of its Rust, what stops it; below it the last lines that earlier texts of it have in plan/. Read the new text at these places, then write a line for its sum\n')
            for i, (how, why, s) in sorted(bad.items()):
                f.write('\t'.join((i, s, how, why)) + '\n')
                if m := re.search(r'\(now: (.+?) \| - \| 0\)', why): f.write(';;   trapcheck.py follows every call and none comes there; the line for plan/traps-kept.tsv, once read: %s\t%s\t%s\t-\t0\t-\n' % (i, s, m[1]))
                for t in old:
                    for x in {x[2]: x for x in old[t][i]}.values(): f.write(';;   plan/%s.tsv had: %s\n' % (t, '\t'.join(x)))
        r.say('to be read: %s/to-read.tsv; then the same command' % r.d)

    def batch(r, log, *more):
        """bin/ladder's batch over all units, its prints from the cache or not at all."""
        with open(r.d + '/units', 'w') as f: f.writelines(i + '\n' for i in sorted(r.units()))
        st, said = r.do(log, [REPO + '/bin/ladder', '--ref', 'alp', 'batch', r.name, '--crate', '--accepted', '--cached', '--threads', '3', '--width', '1', *more, '@' + r.d + '/units'], OBJ)
        t = rows('%s/%s.tsv' % (RES, r.name)); return st, said, collections.Counter(x[1] for x in t)

    def crate(r):
        mb = sum(r.units().values()) / 1000
        r.room(mb * (1.3 / 1024 + 2 / 1111) + 0.5, 'crate')       # (the check's objects are 2 GB of alp's units, gone behind it)
        st, said, n = r.batch('crate', '--to', 'obj', '--crate-gib', '12'); want = r.of['n']      # (what 2,229 units hold together is 9 GB)
        x = re.findall(r'units +(\d+) +differ +(\d+)', said)
        if st or not x or x[-1] != (str(want), '0') or n != {'compiles': want}: raise Fail('bin/ladder batch --to obj ended %d; the crate\'s check: %s; the units: %s (log/crate): %s' % (st, x[-1:], dict(n), (said.strip().splitlines() or ['-'])[-1][:300]))
        if not re.search(r'(?m)^ladder: crate: .*; its shims: 0(; made by \w+)?$', said): raise Fail('the crate has C shims, or its line is missing (log/crate)')
        k = [d for d in glob.glob(L + '/cache/crate/*/units.tsv') if len(rows(d)) == want]
        if not k or any(y[-1] != 'same' for y in rows(max(k, key=os.path.getmtime))): raise Fail('a unit is not itself again when what the crate took is put back (units.tsv)')
        return '%d units over the crate, 0 differ from their whole texts; %s' % (want, next((l for l in said.splitlines() if l.startswith('ladder: crate: ')), '')[15:])

    def boot(r):
        r.room(TREE_GIB, 'boot')
        st, said, n = r.batch('boot')
        if st or n != {'boots': r.of['n']}: raise Fail('bin/ladder batch ended %d: %s (log/boot): %s' % (st, dict(n), next((l for l in said.splitlines() if 'culprit' in l or l.startswith('ladder: all ')), '')[:400]))
        said = 'bzImage %s; %s' % (r.image(r.name)[:16], r.judge_boot(r.name)); r.only(); return said

    def only(r):
        """NAME's folder's `objects`: the plain kernel's linked objects with their records and no others, as links: the cache that `bin/run-kh code` is given. In LADDER's own the hardened objects of the same texts stand beside them,
        and of a text with two codes it says `other`."""
        d = r.d + '/objects'; shutil.rmtree(d, ignore_errors=True)
        for x in rows(r.rung + '/objects.tsv'):
            if len(x) < 5: continue
            os.makedirs(d + '/' + x[0])
            for e in '', '.by': os.symlink(os.path.abspath(x[2] + e), '%s/%s/%s.o%s' % (d, x[0], x[0], e))
    def image(r, name):
        s = sha('%s/rungs/%s/bzImage' % (L, name))
        if s not in open('%s/build-%s.edn' % (RES, name)).read(): raise Fail('rungs/%s/bzImage is not the one that build-%s.edn records' % (name, name))
        return s

    def judge_boot(r, name):
        p = subprocess.run([REPO + '/bin/judge-boot', REPO + '/ref/boot-alp.txt', '%s/%s.txt' % (RES, name)], capture_output=True, text=True, cwd=REPO)
        said = (p.stdout.strip().splitlines() or ['no word'])[-1]
        if p.returncode: raise Fail('the boot of %s: %s' % (name, said[:300]))
        return said.split(': ', 3)[-1]

    def wider(r, name, log):
        r.room(0.5, log); said = ''
        for x in [name], ['--controls', name], ['--record', name]:
            st, s = r.do(log, [REPO + '/bin/boot-batch', *x], gib=2); said += s
            if st: raise Fail('bin/boot-batch %s ended %d (log/%s): %s' % (' '.join(x), st, log, (s.strip().splitlines() or ['-'])[-1][:300]))
        return '; '.join([l.split(': ', 1)[-1] for l in said.splitlines() if re.search(r'\d of \d+ boots', l)][:1] + ['%d controls' % len(re.findall(r'(?m)^ok: ', said))])

    def boots(r): return r.wider(r.name, 'boots')
    def hardboots(r): return r.wider(r.hard, 'hardboots')

    def hardened(r):
        r.room(TREE_GIB + 1, 'hard')
        st, said = r.do('hard', [REPO + '/bin/hardened-kernel', '--crate', r.hard, r.rung + '/objects.tsv', '%s/smash-%s' % (L, r.hard)])
        if st: raise Fail('bin/hardened-kernel ended %d (log/hard): %s' % (st, (said.strip().splitlines() or ['-'])[-1][:400]))
        r.image(r.hard); return r.judge_boot(r.hard)

    def modules(r):
        m = os.environ.get('MODULES')
        if not m: return 'LEFT OUT: no MODULES'
        for n in r.name, r.hard:
            r.room(1, 'modules')
            st, said = r.do('modules', [REPO + '/bin/modules-on', '--as', m, '%s/rungs/%s' % (L, n), '%s/modules-%s' % (r.d, n)])
            if st: raise Fail('bin/modules-on ended %d on %s (log/modules): %s' % (st, n, (said.strip().splitlines() or ['-'])[-1][:300]))
        return '25 modules on both kernels, five boots and seven disks each'

    def sessions(r):
        s, m = os.environ.get('LISPM'), os.environ.get('MODULES')
        if not s or not m: return 'LEFT OUT: no LISPM'
        bad = []
        for n in r.name, r.hard:
            for x in SESSIONS:
                k = 'session %s %s' % (n, x)
                if r.done(k): continue
                r.room(2, k); t0, before, d = time.time(), free(), '%s/user-%s' % (r.d, n); os.makedirs(d, exist_ok=True)
                st, said = r.do('session-%s-%s' % (n, x), [s + '/bin/boot-user', x], dict(KERNEL='%s/rungs/%s/bzImage' % (L, n), KO=m, DIR=d, KEPT='0'), gib=3 if x in ('run', 'words', 'control') else 4)
                r.note(k, 'no' if st else 'ok', t0, before, 'ended %d' % st); r.say('%s: %s' % (k, 'NOT as recorded' if st else 'as recorded'))
                if st: bad.append(k)
                # (its disks are made anew by each session)
                for f in glob.glob(d + '/*.img'): os.remove(f)
        if bad: raise Fail('sessions: ' + ', '.join(bad))
        return '%d sessions on each of the two kernels' % len(SESSIONS)

    def judge(r):
        """All of it once more, from the records alone."""
        o, bad, read, n = [], [], [], r.of['n']
        def row(what, ok, word): o.append('%s\t%s\t%s' % ('ok' if ok else 'NO', what, word)); ok or bad.append(what)
        w = r.words(); c = collections.Counter(x[2] for x in w.values())
        less = fewer(w); row('every unit printed whole%s' % (', %d with a run-time size check fewer than gcc\'s' % len(less) if less else ''), c['whole'] + len(less) == n == len(w), dict(c))
        try: row('by one commit, or those that plan/prints-by.tsv names', True, others(r.of['head'], {i: (x[8], x[9]) for i, x in w.items()}))
        except Fail as e: row('by one commit, or those that plan/prints-by.tsv names', False, e)
        row('no function in C', sum(int(x[4]) for x in w.values()) == 0, '%d functions in Rust' % sum(int(x[3]) for x in w.values()))
        s = r.shims(w); row('no unit has a C shim', s == (n, []), '%d prints looked at%s' % (s[0], ''.join(' ' + i for i in s[1][:12])))
        t = rows('%s/%s.tsv' % (RES, r.name)); row('every unit is in the kernel that booted', len(t) == n and all(x[1] == 'boots' for x in t), '%d of %d' % (sum(x[1] == 'boots' for x in t), n))
        row('its Rust is the print of this run', all(w.get(x[0], [''] * 10)[9] == x[4] for x in t) and bool(t), 'by the sums of the texts')
        row('the crate: each unit the same code as its whole text', r.done('crate'), r.word('crate'))
        try: by, _, told = crate_maker(); had = (re.findall(r'; made by (\w+)', r.word('crate') or '') or [r.of['head'][:10]])[-1]; row('the crate by one commit, or the one that plan/crate-by.tsv names', had == by[:10], '%s%s' % (had, ': ' + told if told else ''))
        except ValueError as e: row('the crate by one commit, or the one that plan/crate-by.tsv names', False, e)
        for k in r.name, r.hard:
            for what, f in ('image', r.image), ('boot', r.judge_boot):
                try: row('%s: %s' % (k, what), True, f(k))
                except (Fail, OSError) as e: row('%s: %s' % (k, what), False, e)
            b = sorted(x[:-4] for x in (os.listdir('%s/boots/%s' % (RES, k)) if os.path.isdir('%s/boots/%s' % (RES, k)) else ()) if x.endswith('.txt'))
            row('%s: the wider boots' % k, b == ['acpi', 'modules', 'more', 'units', 'wide'], ' '.join(b) or 'none')
        row('hardened: its six judgements and the smashed stack', r.done('hard'), r.word('hard'))
        for s in 'modules', 'sessions': o.append('told\t%s\t%s' % (s, r.word(s))) if r.word(s).startswith('LEFT OUT') else row(s, r.done(s), r.word(s))
        # what an earlier kernel didn't have is named: a row of its unit and function
        for f, k, what in (('names', 2, "names that gcc's object asks for and the Rust's doesn't"), ('less', 3, 'run-time checks fewer'), ('checks', 4, 'checks of a copy otherwise'), ('lost', 3, 'sizes that c2r cannot answer')):
            a, b = (collections.Counter(tuple(x[:k]) for x in rows('%s/%s.%s.tsv' % (RES, y, f)) if x[0] in w) for y in (r.a.beside, r.name)); new, gone = b - a, a - b
            o.append('told\t%s: %d, in %s %d\t%d new, %d gone' % (what, sum(b.values()), r.a.beside, sum(a.values()), sum(new.values()), sum(gone.values())))
            o += ['new\t%s\t%s' % (f, ' '.join(x)) for x in sorted(new)[:200]]
        for k, old in (r.name, r.a.beside), (r.hard, r.a.beside + 'h'):
            a, b = (sum(x[-1] == 'entered' for x in rows('%s/%s.entered.tsv' % (RES, y)) if x[0] in w) for y in (old, k)); o.append('told\tfunctions that the boot of %s enters\t%d; %s %d' % (k, b, old, a))
        with open(r.d + '/judge.txt', 'w') as f: f.write('\n'.join(o) + '\n')
        for x in o:
            if not x.startswith('new\t'): r.say('judge: ' + x.replace('\t', ': '))
        if bad: raise Fail('%d of the %d rows do not hold: %s (%s/judge.txt)' % (len(bad), sum(x[:2] in ('ok', 'NO') for x in o), '; '.join(bad), r.d))
        return 'every row holds: %s/judge.txt' % r.d

    def word(r, what): return next((x[6] for x in reversed(rows(r.d + '/state.tsv')) if x[0] == what), 'not run')

    # ---- the verbs
    def run(r):
        r.began = time.time(); r.of = {}; os.makedirs(r.d + '/log', exist_ok=True)
        f = open(L + '/shared.lock', 'w')
        try: fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError: print('shared-print: another run is at work in this LADDER', file=sys.stderr); return 2
        if os.path.exists(r.d + '/stop'): os.remove(r.d + '/stop')
        for s in signal.SIGINT, signal.SIGTERM, signal.SIGHUP: signal.signal(s, r.end)
        step = 'check'
        try:
            r.clean(); r.check()
            if r.a.verb == 'check': return 0
            for step in STEPS:
                if r.done(step) and step != 'judge': r.say('%s: done: %s' % (step, r.word(step)[:200]))
                else:
                    t0, before = time.time(), free(); r.say('%s: begins, %.1f GiB free' % (step, before))
                    try: w = dict(hard=r.hardened).get(step, getattr(r, step, None))()
                    except Exception as e: r.note(step, {Stop: 'stopped', Read: 'read'}.get(type(e), 'no'), t0, before, repr(e) if not isinstance(e, (Stop, Fail, Read)) else e); raise
                    r.note(step, 'left' if w.startswith('LEFT OUT') else 'ok', t0, before, w); r.say('%s: %s, %.1f GiB free' % (step, w if w.startswith('LEFT OUT') else 'ok in %d min: %s' % ((time.time() - t0) / 60, w), free()))
                if step == r.a.to: break
        except Stop as e: r.clean(); r.say('%s: STOPPED: %s; the same command goes on' % (step, e)); return 3
        except Read as e: r.say('%s: TO BE READ: %s' % (step, e)); return 5
        except Fail as e: r.say('%s: NO: %s' % (step, e)); return 1
        r.say('all steps to %s hold' % r.a.to); return 0

    def status(r):
        if not os.path.exists(r.d + '/run.json'): print('shared-print: no run %s in this LADDER' % r.name); return 2
        r.of = json.load(open(r.d + '/run.json')); kb = r.units(); w = r.words(); sec = {x[0]: float(x[1]) for x in rows(BULK + '/seconds.tsv')}
        for s in STEPS:
            if x := next((x for x in reversed(rows(r.d + '/state.tsv')) if x[0] == s), None): print('%-10s %-8s %s %6d s  %s' % (s, x[1], x[2], int(x[3]), x[6][:150]))
        ls, left = r.lots(), 0
        for kind, t in AT_ONCE['program' in r.of][0].items():
            ids = [i for k, _, x in ls if k == kind for i in x]; had = [i for i in ids if i in sec and w.get(i, '---')[2] != '-']; mb = lambda x: sum(kb[i] for i in x) / 1000
            rate = sum(sec[i] for i in had) / mb(had) if had and mb(had) else 100.0 if 'program' in r.of else 200.0; todo = [i for i in ids if i not in had]; left += rate * mb(todo) / t
            if ids: print('%-6s %4d of %4d units, %6.1f of %6.1f MB, %s %.0f s a MB and thread; left %.1f h in one ticket' % (kind, len(had), len(ids), mb(had), mb(ids), 'measured' if had else 'reckoned', rate, rate * mb(todo) / t / 3600))
        print('prints left: %.1f h with one ticket, %.1f h with %d; %.1f GiB free' % (left / 3600, left / 3600 / max(1, r.a.side), r.a.side, free())); return 0

    def same(r, other):
        """This LADDER's prints beside those that OTHER, a LADDER whose c2r ran otherwise (evaluated, or compiled), has of the same texts, options and switches: each file of each unit the same bytes. Left out: print.json and the
        line of ID.by that names the commit, so that prints of two commits can be held together; which commits they are is said."""
        def of(d): return {(m['unit'], m['text'], m.get('words')): (os.path.dirname(f), m['c2r'][:10]) for f in glob.glob(d + '/cache/print/*/print.json') for m in [json.load(open(f))]}
        def what(f): return b''.join(l for l in open(f, 'rb') if not f.endswith('.by') or not l.startswith(b'c2r\t')) if os.path.exists(f) else None
        a, b = of(L), of(other); n = bad = 0; both = sorted(set(a) & set(b), key=str)
        for k in both:
            x, y = a[k][0], b[k][0]; fs = (set(os.listdir(x)) | set(os.listdir(y))) - {'print.json'}; n += len(fs)
            no = [f for f in sorted(fs) if what(x + '/' + f) is None or what(x + '/' + f) != what(y + '/' + f)]
            if no: bad += 1; print('shared-print: %s: DIFFERS: %s' % (k[0], ' '.join(no)))
        alone = sorted({k[0] for k in a} - {k[0] for k in both}); at = lambda d: '+'.join(sorted({d[k][1] for k in both})) or '-'
        print('shared-print: same: %d units in both, by c2r of %s and of %s, %d files, %d units differ; %d here alone%s' % (len(both), at(a), at(b), n, bad, len(alone), ': ' + ' '.join(alone[:8]) if alone else '')); return 1 if bad or not both else 0


def late(began, until):
    """Whether the first UNTIL (HH:MM, UTC) behind BEGAN has passed."""
    h, m = map(int, until.split(':')); d = time.gmtime(began); end = began - (d.tm_hour * 3600 + d.tm_min * 60 + d.tm_sec) + h * 3600 + m * 60
    return time.time() >= (end if end > began else end + 86400)


def arm(texts, kit, to):
    """arm64's modules: the plan is the arm64 host's; here rustc with C's four protections, the guard's two instructions, C's names given back."""
    os.makedirs(to + '/work', exist_ok=True); to = os.path.abspath(to); ls, no = [], []
    for i, _, o, *_ in (l.rstrip('\n').split('\t') for l in open(kit + '/lot/list')):
        w, t, g = o.split(), '%s/%s/%s.rs' % (texts, i, i), '%s/lot/o/%s.o' % (kit, i)
        if not (os.path.exists(t) and os.path.exists(g)): no.append(i); continue
        if '-fzero-call-used-regs=used-gpr' not in w or '-fno-PIE' not in w or '-ffixed-x18' in w: raise SystemExit('shared-print: arm: %s: options of its own' % i)
        ls.append((i, os.path.abspath(t), os.path.abspath(g), ' '.join(x for x in w if re.match('-fstack-protector|-fno-stack-protector|-mbranch-protection', x)), '-C target-feature=+strict-align' if '-mstrict-align' in w else ''))
    if no: raise SystemExit('shared-print: arm: %d units without a text or gcc\'s object: %s' % (len(no), ' '.join(no[:8])))
    with open(to + '/list', 'w') as f: f.writelines('\t'.join(x) + '\n' for x in ls)
    H = ['python3', '-IB', REPO + '/bin/lib/harden_arm.py']; heavy = shlex.split(os.environ.get('KERNEL_DEMO_HEAVY', ''))
    while (st := subprocess.run(heavy + H + ['whole', to + '/work', to + '/list', os.environ['ARM64_KERNEL'], '--minutes', '30', '--workers', '2'], env=dict(os.environ, HEAVY_MEM_GIB='8')).returncode) == 3: pass
    if st or (st := subprocess.run(H + ['told', to + '/work', to + '/list']).returncode): return st
    with open(to + '/hard.list', 'w') as f: f.writelines('%s\t%s\t%s/work/%s.hard.o\t%s\n' % (i, g, to, i, t) for i, t, g, _, _ in ls)
    st = subprocess.run(['python3', '-I', REPO + '/bin/lib/named64.py', to + '/hard.list', to + '/o', os.environ['ARM64_MAP']]).returncode
    n = len(glob.glob(to + '/o/*.o')); print('shared-print: arm: %d of %d objects, %s/o' % (n, len(ls), to)); return st or n != len(ls)


def main():
    p = argparse.ArgumentParser(prog='bin/shared-print'); p.add_argument('verb'); p.add_argument('name'); p.add_argument('more', nargs='*')
    p.add_argument('--head', default=''); p.add_argument('--side', type=int, default=3); p.add_argument('--floor', type=float, default=8); p.add_argument('--patience', type=float, default=180); p.add_argument('--until', default=''); p.add_argument('--units', default=''); p.add_argument('--to', choices=STEPS, default='judge')
    p.add_argument('--big-gib', type=int, default=0); p.add_argument('--program', default=''); p.add_argument('--beside', default='alp-11')
    a = p.parse_args()
    if a.verb == 'arm': return arm(a.name, *a.more)
    r = Run(a)
    if a.verb == 'stop': open(r.d + '/stop', 'w').close(); print('shared-print: no new ticket; the run ends behind those at work'); return 0
    if a.verb == 'status': return r.status()
    if a.verb == 'same': return r.same(*a.more)
    if a.verb == 'judge':
        r.of = json.load(open(r.d + '/run.json'))
        try: r.judge(); return 0
        except Fail as e: print('shared-print: NO: %s' % e); return 1
    return r.run()


if __name__ == '__main__': sys.exit(main())
