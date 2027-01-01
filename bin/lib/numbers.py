"""bin/numbers: the moving numbers of README.md and plan/STATUS.md, from the records alone (its header says what each argument does)."""
import collections, glob, json, os, re, subprocess, sys, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import judge_boot as J

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
PAGES = 'README.md', 'plan/STATUS.md'
REFS = 'k0', 'b2', 'b3', 'b4', 'b4c', 'alp'
WHAT = {'k0': 'the minimal kernel, no program', 'b2': 'a first program', 'b3': 'the rest of a small kernel', 'b4': 'a disk', 'b4c': 'sockets, no card', 'alp': "Alpine's whole configuration, OpenRC to the halt"}


def rows(f, mark=';#'):
    return [l.split('\t') for l in open(REPO + '/' + f, encoding='utf-8').read().split('\n') if l and l[0] not in mark]


def n(x): return format(x, ',')


def ident(src): return re.sub(r'^@out/|\.c$', '', src).replace('/', '__')


def of(k, what): return '%s %s%s' % (n(k), what, '' if k == 1 else 's')


def boots(rec):
    """The recorded transcripts of a build: results/K/NAME.txt, NAME-options.txt."""
    d, name = os.path.split(rec)
    return [t for t in ('%s/%s/%s%s.txt' % (REPO, d, name[6:-4], x) for x in ('', '-options')) if os.path.exists(t)]


def ref_of(t):
    """The reference against which the judge passes a transcript, by its command line; none, None. K3's boots have references of their own on K0's kernel."""
    s = J.Side(t)
    for w, f in [(w, w) for w in REFS] + [('k0', 'k3'), ('k0', 'k3-options')]:
        ref = J.Side('%s/ref/boot-%s.txt' % (REPO, f))
        if J.edn_field(ref.boot, 'cmdline') == J.edn_field(s.boot, 'cmdline') and J.judge(ref, s, J.classes_of(ref), out=lambda _: None)[0]: return w
    return None


class Kernel:
    def __init__(self, rec, key):
        s = open(REPO + '/' + rec, encoding='utf-8').read()
        self.rec, self.name = rec, os.path.basename(rec)[6:-4]
        self.path = os.path.dirname(rec) + '/' + self.name
        self.units = re.findall(r'"([^"]+)"', re.search(r':%s \[([^]]*)\]' % key, s)[1])
        self.origin = {k: int(v) for k, v in re.findall(r':([\w-]+) (\d+)', (re.search(r':origin \{([^}]*)\}', s) or ['', ''])[1])}
        self.unit = {u: (d, int(a), int(b)) for u, d, a, b in re.findall(r'"([\w.-]+)" \{:rs "([0-9a-f]{64})"[^}]*?:rustc (\d+) :gcc (\d+)', s)}
        ts = boots(rec)
        got = [ref_of(t) for t in ts]
        self.lines = len(ts)
        self.ref = got[0] if ts and all(got) else None
        e = REPO + '/' + self.path + '.entered.tsv'
        self.entered = [r for r in rows(self.path + '.entered.tsv') if r[2] == 'rust'] if os.path.exists(e) else None


def kernels(key):
    r = []
    for d in 'results/k3', 'results/k4':
        for b in sorted(glob.glob('%s/%s/build-*.edn' % (REPO, d))):
            t = open(b, encoding='utf-8').read()
            if re.search(r':%s \[' % key, t) and ':planted' not in t and 'mutant' not in os.path.basename(b): r.append(Kernel(b[len(REPO) + 1:], key))
    return r


def compared():
    """{a Rust text's digest: (verdict, calls, functions entered)}, and [(kernel, the run's numbers)]."""
    by, runs = {}, []
    for f in sorted(glob.glob(REPO + '/results/compare/*.tsv')):
        L = open(f, encoding='utf-8').read().split('\n')
        if not L[0].startswith('# run: '): continue
        runs.append((os.path.basename(f)[:-4], json.loads(L[0][7:])))
        if 'native' in runs[-1][1]: continue        # Arbace's own compiler against gcc's: no word on a Rust text, which it asks for types alone
        h = L[1].split('\t')
        for l in L[2:]:
            r = dict(zip(h, l.split('\t')))
            if not l: continue
            # of several runs of one text the worst word stands: a difference is not hidden by another kernel's run without one
            rank = {'differs': 2, 'same': 1}.get
            v = r['verdict'] + (' in `%s`' % runs[-1][0] if r['verdict'] == 'differs' else ''), int(r['calls']), int(r['entered']), rank(r['verdict'], 0)
            if r['rust_sha256'] not in by or by[r['rust_sha256']][3] < v[3]: by[r['rust_sha256']] = v
    return by, runs


def plain(runs):
    """The widest comparison of a kernel in Rust with C's by the first judge, on x86-64."""
    return max((r for r in runs if 'native' not in r[1] and 'control_same' not in r[1]), key=lambda r: r[1]['calls'])


def stricter(runs):
    """{kernel: the run's numbers} of the comparisons by the stricter judge, which also holds control instructions and the order of the stores (plan/COMPARE.md)."""
    return {k[:-len('-strict')]: r for k, r in runs if k.endswith('-strict')}


def judged(which):
    """A reference's second boot against its first: (lines, byte for byte, in classes)."""
    ref, res = J.Side('%s/ref/boot-%s.txt' % (REPO, which)), J.Side('%s/ref/%s/boot-a-2.txt' % (REPO, which))
    ok, s, _ = J.judge(ref, res, J.classes_of(ref), out=lambda _: None)
    m = re.search(r': (\d+) of (\d+) lines byte for byte, (\d+) in classes', s)
    if not ok: sys.exit('numbers: ' + s)
    return int(m[2]), int(m[1]), int(m[3])


def controls(which):
    s = subprocess.run([REPO + '/bin/judge-boot', '--controls', *([] if which == 'k0' else [which])], capture_output=True, text=True).stdout
    return '%s of %s' % re.findall(r'(\d+) of (\d+) checks as they must be', s)[-1]


def held(ref, t, d=0):
    """Whether the judge passes the transcript t against ref here. d: how many pages larger its first files are than ref's (modules of ours in them), said in ref as bin/boot-ko does."""
    if not d: ref = J.Side(ref); return J.judge(ref, J.Side(t), J.classes_of(ref), out=lambda _: None)[0]
    with tempfile.TemporaryDirectory(dir=os.environ.get('TMPDIR')) as tmp:
        r = re.search(rb'RAMDISK: \[mem 0x([0-9a-f]+)-0x([0-9a-f]+)\]', open(ref, 'rb').read())
        size = int(r[2], 16) + 1 - int(r[1], 16)
        for f, k in ('a', size), ('b', size + d * 4096):
            with open(tmp + '/' + f, 'wb') as o: o.truncate(k)      # (bin/lib/ko_ref.py asks for their sizes alone)
        subprocess.run([sys.executable, '-IB', REPO + '/bin/lib/ko_ref.py', ref[:-4], tmp + '/ref', tmp + '/a', tmp + '/b', REPO + '/ref/build-alp.edn'], check=True, stdout=subprocess.DEVNULL)
        return held(tmp + '/ref.txt', t)


def six(k):
    """Alpine's six boots of a kernel: [(the reference's transcript, its own)], the ladder's first."""
    b = '%s/results/k4/boots/%s/' % (REPO, k.name)
    return [(REPO + '/ref/boot-alp.txt', '%s/%s.txt' % (REPO, k.path))] + [('%s/ref/%s.txt' % (REPO, 'wide/alp' if x == 'wide' else 'alp/' + x), b + x + '.txt') for x in ('units', 'acpi', 'modules', 'more', 'wide') if os.path.exists(b + x + '.txt')]


def passed(pairs): return '%d of %d' % (sum(held(*p) for p in pairs), len(pairs))


def hardened(k):
    """Whether returns of the kernel's image go by a piece that clears registers (results/k4/NAME.image-rows.txt, bin/lib/image_rows.py)."""
    f = '%s/%s.image-rows.txt' % (REPO, k.path)
    return os.path.exists(f) and bool(re.search(r'^== %s \w+\n(?: .*\n)* +[1-9]\d* returns by a piece$' % re.escape(k.name), open(f).read(), re.M))


def whose():
    """The kernel whose unentered functions results/kh/alp/ends.tsv has, by the record beside it."""
    return re.search(r"(alp-\w+)(?: enters|'s functions)", open(REPO + '/results/kh/alp/code.tsv').readline())[1]


def made(k):
    """The number in a name `alp-N` or `alp-Nh`: of two kernels that are equally wide the later one stands on the pages, whatever rustc made of its functions (over one crate they are fewer). 0 for any other name."""
    return int((re.fullmatch(r'alp-(\d+)h?', k.name) or [0, 0])[1])


def modules(a):
    """The boots of the 25 modules in Rust: (their folder, the kernel they ran on, their table of units). On the kernel A where its folder has the very files of ko-25-own, else ko-25-own itself."""
    at, sums = REPO + '/results/k4/boots/', lambda d: re.findall(r'"([\w-]+)" "([0-9a-f]{64})"', re.search(r':modules \{([^}]*)\}', open(d + '/modules.edn').read())[1])
    on = lambda d: re.search(r':build "results/k4/build-([\w-]+)\.edn"', open(d + '/ko.edn').read())[1]
    own = at + 'ko-25-own'; new = at + 'ko-25-' + a.name
    if os.path.exists(new + '/ko.edn') and on(new) == a.name and len(sums(own)) == 25 and sums(new) == sums(own): return new + '/', a.name, 'm-' + on(own)
    return own + '/', on(own), 'm-' + on(own)


def said(*cmd):
    """The last line that a judge prints; the pages are not written when it fails."""
    r = subprocess.run([REPO + '/' + cmd[0], *cmd[1:]], capture_output=True, text=True)
    if r.returncode: sys.exit('numbers: %s fails: %s' % (' '.join(cmd), (r.stdout + r.stderr)[-300:]))
    return r.stdout.strip().split('\n')[-1]


def front(ks, wide, total, har, H, runs, mu, E, older):
    """README.md's three blocks: the table of the kernels, how each claim is checked, what is not shown. A wider kernel's records change them by themselves. arm64's rows are of the widest kernel
    of ref/arm64/kernels.tsv whose boots in boots.tsv must all pass, and do (of two equally wide the one that stands later), and of the widest hardened one; what stays C in them has its names in ref/arm64/left.tsv."""
    asm = lambda w: sum(r[0] == 'S' for r in rows('ref/units-%s.tsv' % w))
    alp = [k for k in ks if k.ref == 'alp']
    a, h, m = wide['alp'], max((k for k in alp if hardened(k)), key=lambda k: (len(k.units), made(k)), default=None), wide['k0']
    apart = 'the setup code, the unpacker%s and the vDSO, which are C by gcc, and assembler'
    ran = lambda k: '%s of %s' % (n(sum('entered' in r[4:] for r in e)), n(len(e))) if (e := [r for r in rows('results/k4/boots/%s/entered.tsv' % k.name) if r[2] == 'rust']) else '-'
    L = ['| kernel | its C files in Rust | its boots that say what C\'s say | its Rust functions that these boots run | what in it is not Rust |', '|---|---|---|---|---|']
    L.append('| **Alpine\'s, x86-64** (`%s`) | **%s of %s** | %s | %s | its %d assembler files; %s |' % (a.name, n(len(a.units)), n(total['alp']), passed(six(a)), ran(a), asm('alp'), apart % ' with EFI\'s stub, the real-mode trampoline'))
    if h: L.append('| %s, **hardened** as Alpine\'s C is (`%s`) | **%s of %s** | %s | %s | the same |' % ('the same' if h.name == a.name + 'h' else 'the one before it' if made(h) == made(a) - 1 else 'an earlier one', h.name, n(len(h.units)), n(total['alp']), passed(six(h)), ran(h)))
    mods = {ident(r[1]) for r in rows('ref/units-alp-modules.tsv')}
    d, on, table = modules(a); rust = {r[0] for r in rows('results/k4/%s.tsv' % table) if r[1] == 'compiles' and ', 0 in C' in r[2]} & mods
    pairs = []
    low = lambda f: int(re.search(rb'RAMDISK: \[mem 0x([0-9a-f]+)', open(f, 'rb').read())[1], 16)
    for x in 'openrc', 'units', 'modules', 'more', 'ko':
        r = REPO + ('/ref/boot-alp.txt' if x == 'openrc' else '/ref/alp/%s.txt' % x); pairs.append((r, d + x + '.txt', (low(r) - low(d + x + '.txt')) // 4096))
    L.append('| the %d **modules** that these boots load, on `%s` | **%d of %d** | %s | not counted | the glue that the kernel\'s build writes for each module, in C |' %
             (len({r[3].split('/')[-1] for r in rows('ref/units-alp-modules.tsv')}), on, len(rust), len(mods), passed(pairs)))
    T = lambda f: (lambda t: [dict(zip(t[0], r)) for r in t[1:]])(rows('ref/arm64/' + f, '#'))
    B = collections.defaultdict(list)
    for r in T('boots.tsv'): B[r['kernel']].append(r)
    K64 = T('kernels.tsv'); good = [r for r in K64 if B[r['kernel']] and all(b['must'] == 'pass' for b in B[r['kernel']])]
    k, kh = (max((r for r in good if ('hardened' in r['what']) == x), key=lambda r: (int(r['units']), K64.index(r)), default=None) for x in (False, True))
    for b in B[k['kernel']] + (B[kh['kernel']] if kh else []): said('bin/judge-arm64', b['kernel'], b['program'], b['machine'])
    if same := re.match(r"(\w+)'s code and data", k['what']): one = next(r for r in K64 if r['kernel'] == same[1])       # (other names alone: what the first one's records say of its code holds)
    else: one = k
    U = [r for r in T('units.tsv') if r['kernel'] == k['kernel'] and r['all'] != '-']
    more = int((re.search(r"nVHE's (\d+)|(\d+) of nVHE", one['what']) or [0, 0, 0])[1] or 0)       # (KVM's part at EL2, an object of its own, not in the count of `units`)
    left = [r for r in T('left.tsv') if r['kernel'] == one['kernel']]      # (kernel, unit, function: - for a whole file, why)
    if not left: sys.exit('numbers: ref/arm64/left.tsv says nothing of ' + one['kernel'])
    whole, some_ = [r['unit'] for r in left if r['function'] == '-'], [r for r in left if r['function'] != '-']
    inC = ['`%s`, in C' % u for u in whole] + ['one function of `%s`, in C' % r['unit'] for r in some_]
    L.append('| **Alpine\'s, arm64**, in an emulator (`%s`) | **%s of %s** that have code | %d of %d | %s | %s; its assembler files |' %
             (k['kernel'], n(int(k['units']) + more), n(int(k['units']) + more + len(whole)), len(B[k['kernel']]), len(B[k['kernel']]),
              '%s of %s' % (n(sum(int(r['all']) for r in U)), n(sum(int(r['functions']) for r in U))) if U else 'not counted', '; '.join(inC)))
    if kh:
        if kh['units'] != k['units'] or 'as %s, and hardened' % k['kernel'] not in kh['what']: sys.exit('numbers: %s is not %s hardened' % (kh['kernel'], k['kernel']))
        L.append('| the same, **hardened** as its C is (`%s`) | **%s of %s** that have code | %d of %d | not counted | the same |' % (kh['kernel'], n(int(kh['units']) + more), n(int(kh['units']) + more + len(whole)), len(B[kh['kernel']]), len(B[kh['kernel']])))
    M = [r.split('\t') for r in open(REPO + '/ref/arm64-modules/modules.tsv').read().split('\n') if r and r[0] != '#'][1:]
    said('bin/judge-arm64-modules'); g = len(glob.glob(REPO + '/ref/arm64-modules/rust/*.txt'))
    L.append('| %d **modules** for arm64, on C\'s kernel and on `%s` | **%d of %d** | %d of %d | not counted | the glue, as above; %d assembler file |' % (len(M), k['kernel'], sum(int(r[1]) for r in M), sum(int(r[1]) for r in M), g, g, sum(r[2] != '-' for r in M)))
    L.append('| a **minimal** one, x86-64 (`%s`) | **%d of %d** | %d of %d | %s of %s | %sits %d assembler files; %s |' %
             (m.name, len(m.units), total['k0'], m.lines, m.lines, n(sum(r[4] == 'entered' for r in m.entered)), n(len(m.entered)), {'b-one': 'one variable, the first processor\'s interrupt stack, in C (`plan/LADDER.md`); '}.get(m.name, ''), asm('k0'), apart % ', the real-mode trampoline'))
    B = {('README.md', 'kernels'): L}

    c = collections.Counter(r[2] for r in E)
    tot = [0, 0, 0]
    for r, t in six(a):
        r = J.Side(r); x = re.search(r': (\d+) of (\d+) lines byte for byte, (\d+) in classes', J.judge(r, J.Side(t), J.classes_of(r), out=lambda _: None)[1])
        for i in range(3): tot[i] += int(x[i + 1])
    w, s = plain(runs), stricter(runs)
    q = [r.split('/')[-1] for r in glob.glob(REPO + '/ref/q35/alp-*') if os.path.isdir(r)]; q = max(q, key=lambda x: int(x[4:]))       # (these and the starts of ref/smp are judged again by rows of their own of bin/demo check, not here)
    y = max((r.split('/')[-1] for r in glob.glob(REPO + '/ref/smp/alp-*')), key=lambda x: int(re.search(r'\d+', x)[0]))
    I = re.search(r'^== %s .*?(?=^== |\Z)' % re.escape(h.name), open('%s/%s.image-rows.txt' % (REPO, h.path)).read(), re.M | re.S)[0] if h else ''
    wrong = re.search(r'image_rows: (\d+) wrong', I)
    never = whose()
    z = s[w[0]]      # (the same two kernels by the stricter judge)
    if z['control_differences'] or z['differences']: sys.exit('numbers: README.md says the same, and %s-strict has differences' % w[0])
    steer = ' A stricter run of the same two kernels also compares the instructions that steer the processor or order the memory, such as `invlpg`, a write to CR3 or a lock: %s, all the same. It holds the order of the stores at %s points; %s stores are told as moved, each put to a cause.' % (n(z['control_same']), n(z['store_points']), n(z['stores_moved']) if z['stores_moved'] else 'no')
    L = ['- **The console.** Every line that a kernel prints and that its programs print is held to C\'s, byte for byte: in the six boots of `%s` %s of %s lines are the same; the other %d are of recorded kinds, such as an address, a size or a time, and each number in them is checked against its source. `bin/judge-boot`' % (a.name, n(tot[0]), n(tot[1]), tot[2]),
         '- **Call by call.** Both kernels run on a machine in software, and what each function gets, returns and stores is compared: %s calls of %s functions, compared and equal, in `%s`, a smaller kernel with all its %d C files in Rust. %s kinds of things were only told, not judged, and %s of these are not explained.%s `plan/COMPARE.md`' % (n(w[1]['calls']), n(w[1]['functions']), w[0], len(next(k for k in ks if k.name == w[0]).units), n(w[1]['told']), n(w[1]['told_unknown']), steer),
         '- **Function by function.** C\'s function and ours get the same inputs, drawn at random, and what they return, store and call is compared. Of Alpine\'s kernel `%s` %s functions that its boots don\'t run agree%s. Of the minimal kernel %s of %s agree, %s could not be judged, and %s differ by what the test itself sets up; %s of them were tested on an earlier print of the Rust. `plan/KHARNESS.md`' % (never, n(c['held'] + c['held and entered'] + c['held on lent memory']), '' if never == a.name else '; `%s` is a later print of the Rust and has not been tested so' % a.name, n(H[1]), n(H[0]), n(H[2] + H[4] + H[5]), n(H[3]), n(older)),
         '- **Devices and processors.** `%s` on emulated PCs with disks, cards and USB, %d starts, and `%s` with two and with four processors, %d starts, say what C\'s say. `plan/Q35.md`, `plan/SMP.md`' % (q, len(glob.glob('%s/ref/q35/%s/*.txt' % (REPO, q))), y, len(glob.glob('%s/ref/smp/%s/*.txt' % (REPO, y))))]
    if w[1]['differences']: sys.exit('numbers: README.md says equal, and %s has differences' % w[0])
    D = []
    hd = max((x for x in alp if os.path.exists('%s/%s.data.tsv' % (REPO, x.path))), key=made).name
    for x in hd, k['kernel']:      # (bin/lib/data.py's record: its second line counts)
        c2 = dict((y.rsplit(' ', 1)[0], int(y.rsplit(' ', 1)[1])) for y in open('%s/results/k4/%s.data.tsv' % (REPO, x)).read().split('\n')[1].split(': ', 1)[1].split(', '))
        D.append((n(c2['gcc']), x, c2.get('differs', 0), c2['text']))
    said('test/data-test')
    L.append('- **The data.** Each named variable of C\'s files, %s, is held to the Rust\'s: its size, its bytes at the start, where its pointers lead. None has another value, but %d on arm64 with random numbers that each compile draws anew. Where rustc\'s optimizer took one apart, %d and %d times, the object before that step is compared. What has no name isn\'t compared. `plan/data.tsv`' % (' and '.join('%s in `%s`' % x[:2] for x in D), D[1][2], D[0][3], D[1][3]))
    if D[0][2]: sys.exit('numbers: %s has variables that differ' % hd)
    if wrong: L.append('- **The tables.** The kernel patches its own code by tables that its build makes. Each row of four of them is held to the instruction it names, and those instructions to the rows: %s rows of `%s`, %s wrong. `bin/lib/image_rows.py`' % (n(sum(int(x) for x in re.findall(r'^ *(\d+) \.\w+$', I, re.M))), h.name, wrong[1]))
    sm = [r for r in T('sessions.tsv') if kh and r['kernel'] == kh['kernel'] and 'smash' in list(r.values())[1]]
    sm = ' `%s`, on arm64, also signs its return addresses: there a frame written over its end stops the kernel by name, and a changed return address ends the task, as in C\'s.' % kh['kernel'] if sm and all(list(r.values())[6] == '0' for r in sm) else ''
    if h: said('bin/boot-smash', '--controls'); L.append('- **The hardening.** `%s` has the stack protector and the cleared registers in all %s files. On the kernel in C a stack smashed in a module, of C or of Rust, stops the kernel by name, %d of 2, and without the module\'s hardening it is not noticed as such; `%s` did the same (`plan/ALP.md`).%s `plan/HARDENING.md`' % (h.name, n(len(h.units)), len(re.findall(r':(?:c|rust) \{[^}]*:end "the guard,', open(REPO + '/results/smash/smash.edn').read())), h.name, sm))
    L.append('- **The judges themselves.** Each must refuse what is wrong. Of the faults planted in the minimal kernel\'s Rust to try the tests on random inputs, %d were found and %d missed; %d lay where no input came. `results/kh/mutants.tsv`' % (mu['found'], mu['missed'], mu['never run by a drawn input']))
    B['README.md', 'checks'] = L

    e = [r for r in rows('results/k4/boots/%s/entered.tsv' % a.name) if r[2] == 'rust']
    some, lent = c['entered'] + c['held and entered'] + c['entered by a start, same code'], c['held'] + c['held on lent memory']
    v = max((r for r in runs if r[1].get('reference') == 'alp'), key=lambda r: next((len(k.units) for k in ks if k.name == r[0]), 0))
    x = sum('entered' in r[4:] for r in e)
    fewer = {r[0] for r in rows(a.path + '.less.tsv') if r[5] in ('less', 'not read', 'weaker')}
    B['README.md', 'limits'] = [
        '- **Most of the Rust doesn\'t run in the boots that judge it.** The six boots of `%s` run %s of its %s functions, %d %%. A passed boot says nothing of the others.' % (a.name, n(x), n(len(e)), round(100 * x / len(e))),
        '- **Many functions have never run at all.** Of the %s that the boots of `%s` leave out, %s ran in other starts, most with programs of ours on an older kernel with the same machine code there. %s have run in no start: for %s of them there is the test on random inputs alone, for %s no verdict, each with its reason (`plan/KHARNESS.md`). The other %s are the translator\'s own.%s' % (n(len(E)), never, n(some), n(lent + c['neither']), n(lent), n(c['neither']), n(c["c2r's own"]), '' if never == a.name else ' Nobody has counted this for `%s`, a later print of the Rust.' % a.name),
        '- **Alpine\'s kernel is compared call by call only at the start of its boot**, and an older one: `%s`, %s calls of %s functions, with %s differences. Each is put to a cause, none of them wrong code so far; not every cause is proven. `plan/ALP.md`' % (v[0], n(v[1]['calls']), n(v[1]['functions']), n(v[1]['differences'])),
        *(['- **%d files of `%s` make a check of a size fewer than the C**, as the kernel runs. `%s.less.tsv` names them.' % (len(fewer), a.name, a.path)] if fewer else [])]
    return B


def make():
    ks, nat = [k for k in kernels('rust') if k.ref], [k for k in kernels('native') if k.ref]
    src = {ident(r[1]): r[1] for w in ('alp', 'k0') for r in rows('ref/units-%s.tsv' % w) if r[0].startswith('C')}
    total = {w: sum(r[0].startswith('C') for r in rows('ref/units-%s.tsv' % w)) for w in REFS}
    by, runs = compared()
    own = collections.defaultdict(list)      # the 23 units' own texts under the harness (bin/lib/held_by.py): of the functions with a signature
    for x in rows('results/compare/r15.held.tsv')[1:]: own[x[0]].append(x[4] == 'held')
    har = {r[0]: r for r in rows('results/kh/units.tsv')}
    H = [sum(int(r[i]) for r in har.values()) for i in range(1, 9)]
    now = {r[0]: r[2] for r in rows('results/base-k0.tsv')}      # the texts of the widest kernel as it is: a row of another text was judged on the one before it
    before = {u for u, r in har.items() if u in now and now[u] != r[-1]}
    was = '; **%d of the units, with %s of the functions, judged on the previous kernel**: they have another Rust text since' % (len(before), n(sum(int(har[u][1]) for u in before))) if before else ''
    # the widest kernel of a reference, by units, then the later one (made), then the plain one before the same hardened, then by functions, then by the fewest that gcc compiled beside them
    width = lambda k: (len(k.units), made(k), not re.fullmatch(r'alp-\d+h', k.name), k.origin.get('rustc', 0), -k.origin.get('gcc', 0))
    wide = {w: max((k for k in ks if k.ref == w), key=width, default=None) for w in REFS}
    every = {w: sorted({u for k in ks if k.ref == w for u in k.units}) for w in REFS}
    B = {}
    L = ['| | | record |', '|---|---|---|']
    for w in REFS:
        k = wide[w]
        if not k: continue
        what = 'the minimal kernel' if w == 'k0' else 'the reference `%s` (%s)' % (w, WHAT[w])
        f = '%s/%s.left.tsv' % (REPO, k.path)       # a unit with a function c2r left to C is in it in part
        left = [l.split('\t') for l in open(f) if l[0] != ';'] if os.path.exists(f) else []
        g = '%s/%s.less.tsv' % (REPO, k.path)       # and one that makes a run-time size check fewer than gcc's object of it
        less = {x[0] for x in (l.split('\t') for l in open(g) if l[0] != ';') if x[5] in ('less', 'not read', 'weaker')} if os.path.exists(g) else set()
        part = '; %d of them in part, %s functions of theirs left to C%s' % (len({x[0] for x in left} | less), n(len(left)), ', a run-time size check fewer or weaker than gcc\'s in %d' % len(less) if less else '') if left or less else ''
        g = '%s/%s.checks.tsv' % (REPO, k.path)     # and one that checks a copy where gcc's object doesn't is not whole either (plan/copies-kept.tsv)
        more = {x[0] for x in (l.rstrip('\n').split('\t') for l in open(g) if l[0] != ';') if x[2] == '__check_object_size' and x[3] not in ('fewer', 'asked')} if os.path.exists(g) else set()
        if more: part += '; %d make a check of a copy more than gcc\'s' % len(more)
        L.append('| C units in Rust in one kernel that boots, %s | **%d of %d**%s; %s functions (%s bytes) are rustc\'s, %s compiled from C beside them | `%s.*`, `%s` |' %
                 (what, len(k.units), total[w], part, n(k.origin['rustc']), n(k.origin['rustc-bytes']), n(k.origin['gcc']), k.path, k.rec))
        if len(every[w]) > len(k.units): L.append('| the same, counted over all such kernels | %d different units, not all in one kernel | `plan/STATUS.md` |' % len(every[w]))
    e = max((k for k in ks if k.entered), key=width, default=None)
    m = max((k for k in ks if k.ref == 'k0'), key=lambda k: k.origin['rustc'])
    if m is not wide['k0']: L.append('| the kernel with most functions in Rust, on the minimal kernel | %d units, %s functions (%s bytes) rustc\'s, %s in C beside them | `%s.*`, `%s` |' %
                                    (len(m.units), n(m.origin['rustc']), n(m.origin['rustc-bytes']), n(m.origin['gcc']), m.path, m.rec))
    if e: L.append('| Rust functions that the first boot enters in the kernel `%s` | %s of the %s that the count can put to a unit | `%s.entered.tsv` |' % (e.name, n(sum(r[4] == 'entered' for r in e.entered)), n(len(e.entered)), e.path))
    c = plain(runs)
    L.append('| C against Rust, call by call, in the kernel `%s` | %s calls of %s functions judged, **%s**; the order of %s events: **%s** | `results/compare/%s.tsv` |' %
             (c[0], n(c[1]['calls']), n(c[1]['functions']), of(c[1]['differences'], 'difference'), n(c[1]['order_same']), of(c[1]['order_differences'], 'difference') + (', without the bytes of `%s`, which each kernel fills by its own layout' % c[1]['apiece'] if 'apiece' in c[1] else '') + (', the entries of `%s` passed over' % c[1]['inline'] if 'inline' in c[1] else '') + ('; %s writes to ports, devices and model registers: %s' % (n(c[1]['writes_same'] + c[1]['writes_differences']), of(c[1]['writes_differences'], 'difference')) if 'writes_same' in c[1] else '')
             + ('; %s kinds of things are only told, not judged, %s of them not explained' % (n(c[1]['told']), n(c[1]['told_unknown'])) if 'told' in c[1] else '') + '; control instructions (`invlpg`, a write to CR3 and the like) and the interrupt flag are not compared by this judge', c[0]))
    for k, z in sorted(stricter(runs).items(), key=lambda x: (x[1]['reference'] == 'arm64', x[0])):
        L.append('| C against Rust by the stricter judge, in the kernel `%s`%s, one boot | %s calls of %s functions judged, **%s**; control instructions and what orders the memory: %s the same, **%s**; the order of the stores held at %s points: **%s told as moved**; behind %s points the two memories stayed unlike, and a moved store could hide there | `results/compare/%s-strict.tsv`, `plan/%s.md` |' %
                 (k, ' (arm64)' if z['reference'] == 'arm64' else '', n(z['calls']), n(z['functions']), of(z['differences'], 'difference'), n(z['control_same']), of(z['control_differences'], 'difference'), n(z['store_points']), n(z['stores_moved']), n(z['memories_left_unlike']), k, 'ARM64' if z['reference'] == 'arm64' else 'COMPARE'))
    L.append('| C against Rust, function by function, on drawn inputs | %d units, %s functions: %s held, %s not judged, **%s differ**%s | `results/kh/units.tsv` |' % (len(har), n(H[0]), n(H[1]), n(H[2] + H[4] + H[5]), n(H[3]), was))
    t = next((r for r in rows('results/kh/table.tsv') if r[0] == 'all'), None)      # (bin/run-kh table: unit, Rust functions, entered, judged, both, neither, seven causes, blocks, entered, whole, thin)
    if t: L.append('| the same, over all Rust functions of the kernel with every C file of its own in Rust | %s functions: the boot enters %s, the harness holds %s (**%s with every block entered**, %s with less than half), both %s, neither %s%s | `results/kh/table.tsv`, `neither.tsv`, `thin.tsv` |' %
                   (n(int(t[1])), n(int(t[2])), n(int(t[3])), n(int(t[15])), n(int(t[16])), n(int(t[4])), n(int(t[5])), was and '; **counted on the previous kernel**, of which %d units have another text since' % len(before)))
    words = {'found': 'found', 'refused': 'found', 'PASSES': 'missed', 'not reached': 'never run by a drawn input', 'changes nothing': 'change nothing a caller sees',
            'the same code': 'change nothing a caller sees', 'not Rust': 'are no Rust'}
    mu = collections.Counter(words[r[4].split()[0] if r[4].startswith(('found', 'refused')) else r[4]] for r in rows('results/kh/mutants.tsv'))      # (a verdict not named here is a fault)
    L.append('| the same, its controls: faults planted in the Rust | %s | `results/kh/mutants.tsv` |' % ', '.join('%d %s' % (mu[k], k) for k in dict.fromkeys(words.values())))
    E = rows('results/kh/alp/ends.tsv')       # (bin/run-kh ends -r: unit, function, end, how much, by which programs, cause, place)
    if E:
        c = collections.Counter(r[2] for r in E); w = collections.Counter('void' if r[5].startswith('void') else 'in gcc\'s object only in their callers' if 'in its callers' in r[5] else 'differing, read by hand' if r[5].startswith('differs') else r[5].split(':')[-1].split(',')[0].strip() for r in E if r[2] == 'neither')
        L.append('| the same in Alpine\'s kernel (`%s`), the functions that no boot of its own enters | %s functions: held %s, held and entered by a program %s, held on lent memory alone %s, entered by a program %s, entered by a start of an older kernel with the same object code %s, c2r\'s own %s, **neither %s** (%s) | `results/kh/alp/ends.tsv`, `functions.tsv`, `code.tsv` |' %
                 (whose(), n(len(E)), *(n(c[k]) for k in ('held', 'held and entered', 'held on lent memory', 'entered', 'entered by a start, same code', "c2r's own", 'neither')), ', '.join('%s %s' % (k, n(v)) for k, v in w.most_common())))
    m = max(nat, key=lambda k: (len(k.units), k.name), default=None)
    if m: L.append('| C units compiled by Arbace\'s own back end in one kernel that boots | %d units, %s functions, %s bytes | `%s.*`, `%s` |' % (len(m.units), n(m.origin['native']), n(m.origin['native-bytes']), m.path, m.rec))
    size = {k.name: len(k.units) for k in nat}      # (the largest of them that was compared: a larger one may boot before it is)
    c = max((r for r in runs if r[0] in size), key=lambda r: (size[r[0]], r[0]), default=None)
    if c: L.append('| gcc\'s code against that of Arbace\'s own back end, call by call, in the kernel `%s` | %s calls of %s functions judged, **%s**; the order of %s events: **%s** | `results/compare/%s.tsv` |' %
                   (c[0], n(c[1]['calls']), n(c[1]['functions']), of(c[1]['differences'], 'difference'), n(c[1]['order_same']), of(c[1]['order_differences'], 'difference'), c[0]))
    a = [r for r in rows('ref/reach-alp.tsv', '#')]
    h, a = a[0], a[1:]
    has = [r for r in a if int(r[1]) > 0]
    L.append('| Alpine\'s kernel in C: units of which one of the six boots enters a function | %s of %s | `ref/reach-alp.tsv` |' % (n(sum(int(r[h.index('all')]) > 0 for r in has)), n(len(has))))
    B['plan/STATUS.md', 'totals'] = L
    B.update(front(ks, wide, total, har, H, runs, mu, E, sum(int(har[u][1]) for u in before)))
    L = ['| reference | what it adds | C units | lines | byte for byte | in classes | controls |', '|---|---|---|---|---|---|---|']
    for w in REFS: L.append('| `%s` | %s | %s | %d | %d | %d | %s |' % ((w, WHAT[w], n(total[w])) + judged(w) + (controls(w),)))
    B['plan/STATUS.md', 'references'] = L
    L = ['| kernel | reference | units in Rust | of the reference\'s | functions of rustc\'s, of gcc\'s beside them | boots passed | record |', '|---|---|---|---|---|---|---|']
    for k in sorted(ks, key=lambda k: (REFS.index(k.ref), -len(k.units), k.name)):
        L.append('| `%s` | %s | %d | %d | %s, %s | %d | `%s` |' % (k.name, k.ref, len(k.units), total[k.ref], n(k.origin.get('rustc', 0)), n(k.origin.get('gcc', 0)), k.lines, k.rec))
    for k in nat: L.append('| `%s` | %s | 0; %d by Arbace\'s own back end | %d | %s of ours | %d | `%s` |' % (k.name, k.ref, len(k.units), total[k.ref], n(k.origin['native']), k.lines, k.rec))
    B['plan/STATUS.md', 'kernels'] = L
    L = ['| C unit | kernels with it in Rust | functions of rustc\'s, of gcc\'s | entered | call by call | on drawn inputs |', '|---|---|---|---|---|---|']
    order = sorted(ks, key=lambda k: (-len(k.units), k.name))
    for u in sorted({u for k in ks for u in k.units}, key=lambda u: src.get(u, u)):
        mine = [k for k in order if u in k.units]
        k = next((k for k in mine if u in k.unit), None)
        d, r, g = k.unit[u] if k else ('', 0, 0)
        x = next((k for k in mine if k.entered), None)
        ent = [f for f in x.entered if f[0] == u] if x else []
        ent = '%d of %d' % (sum(f[4] == 'entered' for f in ent), len(ent)) if ent else '-'
        v = next((by[k.unit[u][0]] for k in mine if u in k.unit and k.unit[u][0] in by), None)
        cmp = '-' if not v else '%s, %s' % (v[0], of(v[1], 'call')) if v[1] else v[0]
        t = har.get(u)
        kh = '-' if not t else '%s of %s held' % (t[2], t[1]) + (', judged on the previous kernel' if u in before else '' if any(u in k.unit and k.unit[u][0] == t[-1] for k in mine) else ', of another print') + ('; of this one %d of %d with a signature' % (sum(own[u]), len(own[u])) if any(own.get(u, ())) else '')
        L.append('| `%s` | %s | %d, %d | %s | %s | %s |' % (src.get(u, u), ', '.join('`%s`' % x for x in dict.fromkeys(k.name for k in mine)), r, g, ent, cmp, kh))
    B['plan/STATUS.md', 'units'] = L
    return B


def fill(page, text, B, used):
    def one(m):
        used.add((page, m[1]))
        if (page, m[1]) not in B: sys.exit('numbers: %s: no block is named %s' % (page, m[1]))
        return '<!-- numbers:%s -->\n%s\n<!-- /numbers -->' % (m[1], '\n'.join(B[page, m[1]]))
    return re.sub(r'<!-- numbers:(\w+) -->\n.*?<!-- /numbers -->', one, text, flags=re.S)


def stale(texts, B):
    """The blocks that do not say what the records say, and those a page lacks."""
    bad, used = [], set()
    for p, t in texts.items():
        fill(p, t, B, used)
        for m in re.finditer(r'<!-- numbers:(\w+) -->\n(.*?)\n<!-- /numbers -->', t, re.S):
            if m[2].split('\n') != B.get((p, m[1])): bad.append('%s, %s: not what the records say' % (p, m[1]))
    return bad + ['%s has no block %s' % k for k in B if k not in used]


def main(argv):
    if argv not in ([], ['--check'], ['--controls']): sys.exit('usage: numbers [--check | --controls]')
    B, texts = make(), {p: open(REPO + '/' + p, encoding='utf-8').read() for p in PAGES}
    if argv == ['--controls']:
        ok = []
        for p, b in B:
            t = texts[p]
            m = re.search(r'<!-- numbers:%s -->\n(.*?)\n<!-- /numbers -->' % b, t, re.S)
            i = m.start(1) + [x.start() for x in re.finditer(r'\d', m[1])][-1]
            for what, new in ('a digit changed', t[:i] + str((int(t[i]) + 1) % 10) + t[i + 1:]), ('its mark gone', t.replace('<!-- numbers:%s -->' % b, '')):
                good = any(b in x and p in x for x in stale({**texts, p: new}, B))
                ok.append(good); print('%s: %s, %s: %s' % ('ok' if good else 'FAIL', p, b, what))
        print('numbers --controls: %d of %d checks as they must be' % (sum(ok), len(ok)))
        return 0 if all(ok) else 1
    if argv:
        bad = stale(texts, B)
        for x in bad: print('  ' + x)
        print('numbers --check: %d of %d blocks as the records say%s' % (len(B) - len({x.split(':')[0] for x in bad}), len(B), '' if not bad else '; run bin/numbers'))
        return 1 if bad else 0
    used = set()
    for p, t in texts.items(): open(REPO + '/' + p, 'w', encoding='utf-8').write(fill(p, t, B, used))
    lack = [k for k in B if k not in used]
    if lack: sys.exit('numbers: no mark for ' + ', '.join('%s in %s' % (b, p) for p, b in lack))
    print('numbers: %d blocks written' % len(used))


sys.exit(main(sys.argv[1:]))
