"""bin/boot-oops: a planted unit's faults in B4c's kernel, by gcc, by c2r, and by c2r with the handler that called panic() (its header says what is held)."""
import hashlib, json, os, re, shutil, subprocess, sys
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
RES = REPO + '/results/oops'
KINDS = {'c': ('c', ''), 'c-bug': ('c', ' -- bug'), 'rust': ('rust', ''), 'rust-bug': ('rust', ' -- bug'), 'panic': ('panic', '')}     # a transcript: its kernel, its words for init
CMDLINE = 'console=ttyS0 rdinit=/init initramfs_async=0'
END = [r'^neither: child ok waited for yes exit 9$', r'^arbace init: the end sync 0$', r'reboot: Power off not available: System halted instead$']
NULL, DIV, BUG = (r'^%s: child ok waited for yes signal %%d$' % x for x in ('a null function pointer called', 'a division by zero', r"the kernel's BUG\(\)"))
ITS = [r'kernel BUG at init/oops-unit\.c:\d+!$', r'Oops: invalid opcode: ', BUG % 11]
RUST = [r'c2r: a Rust panic at oops_unit\.rs:\d+$', r'kernel BUG at rust/rt\.rs:\d+!$', r'Oops: invalid opcode: ']
START = [r'^arbace init: a fault of the kernel in a process the planted call 99$']
# what each transcript holds, in this order, and what it does not
WANT = {'c': (START + [r'BUG: kernel NULL pointer dereference, address: 0+$', NULL % 9, r'Oops: divide error: ', DIV % 11] + END, r'Kernel panic|Rust panic'),
        'rust': (START + RUST + [NULL % 11] + RUST + [DIV % 11] + END, r'Kernel panic'),
        'c-bug': (START + ITS + [r'Oops: divide error: ', DIV % 11] + END, r'Kernel panic|Rust panic'),
        'rust-bug': (START + ITS + RUST + [DIV % 11] + END, r'Kernel panic'),
        'panic': (START + [r'Kernel panic - not syncing: c2r: a Rust panic at oops_unit\.rs:\d+$', r'---\[ end Kernel panic'], r'^a null function pointer|^a division|the end')}


def held(kind, text):
    """What is wrong with KIND's transcript: [] when it holds each line in its order and none it must not."""
    ls, at, bad = text.replace('\r', '').split('\n'), 0, []
    for w in WANT[kind][0]:
        k = next((k for k in range(at, len(ls)) if re.search(w, ls[k])), None)
        if k is None: bad.append('no line (in its place) of ' + w); break
        at = k + 1
    return bad + ['a line it must not have: ' + l for l in ls if re.search(WANT[kind][1], l)][:3]


def said(text):
    """What the kernel says of each child, [(CHILD, lines)]: without the times, the registers, the stack's names and the handler's own line of the place; numbers of processes and
    of faults, addresses and the place of a BUG() masked. The taint stays."""
    r, now = [], []
    for l in text.replace('\r', '').split('\n'):
        if m := re.match(r'arbace init: a fault', l): now = []; continue
        if m := re.match(r'([^\[].*?): child ok ', l): r.append((m[1], now)); now = []; continue
        l = re.sub(r'^\[ *\d+\.\d+\] ', '', l)
        if re.match(r' |c2r: a Rust panic at |(R[A-Z0-9]{2}|FS|CS|CR2|DR\d|Code|Call Trace|EFLAGS)\b', l) or not l: continue
        now.append(re.sub(r'(?<=PID: )\d+|(?<=init\[)\d+|(?<=\[#)\d+|(?<=BUG at )\S+|\b[0-9a-f]{16}\b', '_', l))
    return r


def alike(ts):
    """What the handler leaves is what BUG() leaves: [] or where not. (C's null call and division are other kinds of oops, and are not compared.)"""
    s, bad = {k: said(ts[k]) for k in KINDS if k != 'panic'}, []
    def same(what, a, b):
        if a != b: bad.append('%s: %s' % (what, next(('%r, %r' % x for x in zip(a + [None], b + [None]) if x[0] != x[1]), '')))
    if [len(x) for x in s.values()] != [3] * 4: return ['a transcript without its three children']
    if not s['c-bug'][0][1]: return ["BUG() said nothing in C's kernel"]
    taint = lambda x: [m[0] for l in x[1] if (m := re.search(r'(Not tainted|Tainted: [A-Z ]*[A-Z])', l))]
    same("BUG() in the Rust's kernel and in C's", s['rust-bug'][0][1], s['c-bug'][0][1])
    same("the Rust's null call and C's BUG()", s['rust'][0][1], s['c-bug'][0][1])
    same("the Rust's division after a null call and after a BUG()", s['rust'][1][1], s['rust-bug'][1][1])
    same("the Rust's division and C's BUG(), the taint apart", *([re.sub(r'(Not tainted|Tainted: [A-Z ]*[A-Z]) +', '_ ', l) for l in x if not l.startswith('Tainted: [')] for x in (s['rust'][1][1], s['c-bug'][0][1])))
    same("the taint that a null call in Rust leaves and that C's BUG() leaves", taint(s['rust'][1]), taint(s['c-bug'][1]))
    same("what comes after the division, in Rust and in C", s['rust'][2][1], s['c-bug'][2][1])
    return bad


def controls():
    wrong = 0
    def row(what, got, want):
        nonlocal wrong
        ok = bool(got) == want; wrong += not ok
        print('%s: %s: %s' % ('ok' if ok else 'WRONG', what, got[0] if got else 'passes'))
    ts = {k: open('%s/%s.txt' % (RES, k), encoding='latin-1').read() for k in KINDS}
    for k, t in ts.items():
        row(k, held(k, t), False)
        for w in dict.fromkeys(WANT[k][0]):
            ls = t.split('\n'); n = next(n for n, l in enumerate(ls) if re.search(w, l.rstrip('\r')))
            row('%s without its line %d' % (k, n + 1), held(k, '\n'.join(ls[:n] + ls[n + 1:]) if len([l for l in ls if re.search(w, l.rstrip('\r'))]) == 1 else '\n'.join(l for l in ls if not re.search(w, l.rstrip('\r')))), True)
        row(k + ', a panic besides', held(k, t + '\n[    9.0] Kernel panic - not syncing: x\na division by zero: the end'), True)
        for o in KINDS:
            if o != k: row('%s\'s transcript as %s\'s' % (o, k), held(k, ts[o]), True)
    row("the handler's reports beside BUG()'s", alike(ts), False)
    n = ts['rust'].index("a null function pointer called: child ok")
    for what, x in ('a warning besides', '[    9.0] WARNING: CPU: 0 PID: 1 at x\n'), ('a note besides', '[    9.0] note: init[1] exited with preempt_count 1\n'):
        row("the handler's reports, " + what, alike(dict(ts, rust=ts['rust'][:n] + x + ts['rust'][n:])), True)
    for what, a, b in ('another taint', 'Tainted: G      D ', 'Tainted: G      D W '), ('a line lost', '---[ end trace ', ' ('):
        row("the handler's reports, " + what, alike(dict(ts, rust=ts['rust'].replace(a, b, 1))), True)
    row("C's null call beside its BUG(), another kind of oops", alike(dict(ts, rust=ts['c'])), True)
    return 1 if wrong else 0


def objects(w):
    """{kind: (the unit's object, the runtime's or None)}, objtool's step run on the unit's; what c2r's print is."""
    import ladder as L
    k3, src = L.k3, REPO + '/init/oops-unit.c'
    t = L.tus()['lib__string']                       # an ordinary unit's own commands
    comp, tool = t[3].replace(' -c -o ', ' -fmacro-prefix-map=%s/= -c -o ' % REPO, 1), t[4]       # (BUG() names its file)
    i, c, rs = w + '/oops_unit.i', w + '/c.o', w + '/rs'
    q = L.shlex.quote
    for cmd in comp.replace(' -c -o ' + t[2], ' -E -o ' + q(i)) + ' ' + q(src), comp.replace(' -c -o ' + t[2], ' -c -o ' + q(c)) + ' ' + q(src), tool + ' ' + q(c): k3.sh(cmd, cwd=L.REF, check=True)
    os.makedirs(rs, exist_ok=True)
    open(w + '/list', 'w').write('oops_unit\t%s\t%s\n' % (i, L.print_opts('lib__string')))
    at = k3.c2r_at()
    p = subprocess.run([L.ARBACE + '/bin/core-kernel', 'c2r-objects', w + '/list', rs], cwd=L.ARBACE, capture_output=True, text=True)
    if p.returncode or os.path.exists(rs + '/oops_unit.shim.c'): raise SystemExit('oops: c2r does not print the unit whole in Rust: ' + (p.stdout + p.stderr)[-1500:])
    o = w + '/rust.o'
    k3.rustc(rs + '/oops_unit.rs', 'oops_unit', o, ['--remap-path-prefix=' + rs + '/='])      # (the place it prints is of no host)
    k3.sh(tool + ' ' + q(o), cwd=L.REF, check=True)
    for kind, kernel in ('rust', True), ('panic', False): k3.rt([o], '%s/%s.rt.o' % (w, kind), kernel)
    print('oops: the unit by c2r of %s: %s' % (at, L.sha(rs + '/oops_unit.rs')))
    return {'c': (c, None), 'rust': (o, w + '/rust.rt.o'), 'panic': (o, w + '/panic.rt.o')}, at


def kernel(d):
    """In a plain copy of the reference's tree, D/out: lib/string.o joined with the objects of D/spec, Kbuild's bzImage of that, booted."""
    import ladder as L
    s = json.load(open(d + '/spec'))
    t = L.tus()['lib__string']
    from tree_copy import copy, listing
    low, was = L.REF, listing(L.REF)
    out = copy(low, d + '/out')
    subprocess.run(['ld', '-m', 'elf_x86_64', '-r', '-z', 'noexecstack', '-o', out + '/' + t[2], low + '/' + t[2]] + s['objs'], check=True)
    L.k1.WORK = d
    var, env, _ = L.build_env()
    with open(d + '/log', 'w') as log:
        st = subprocess.run(['make', '-C', L.k3.SRC, 'O=' + out, 'ARCH=x86_64', '-j2'] + var + L.shlex.split(env.get('KD_HOSTFLAGS', '')) + ['bzImage'], env=env, stdout=log, stderr=subprocess.STDOUT).returncode
    said = open(d + '/log').read()
    if st or re.search(r'(?m)^\s+CC\s+lib/string\.o', said): raise SystemExit('oops: the link failed: ' + said[-1500:])
    img = out + '/arch/x86/boot/bzImage'
    shutil.copyfile(out + '/System.map', d + '/System.map')
    ends = {}
    for k, more in s['boots'].items():
        with open('%s/%s.txt' % (d, k), 'wb') as o:
            ends[k] = subprocess.run([s['kdvmm'], '-mem', '128', '-timeout', '60s', '-cmdline', CMDLINE + more, '-irq', '-initrd', s['initrd'], img], stdout=o, stderr=subprocess.PIPE, text=True).stderr
    json.dump({'image': L.sha(img), 'said': ends}, open(d + '/result.json', 'w'))
    shutil.rmtree(out)
    if listing(low) != was: raise SystemExit('oops: %s is not as it was before' % low)
    return 0


def boot():
    import ladder as L
    w = L.L + '/work'
    shutil.rmtree(w, ignore_errors=True); os.makedirs(w); os.makedirs(L.RUN, exist_ok=True)
    objs, at = objects(w)
    vmm = L.kdvmm()
    cmds = []
    for kind, (o, rt) in objs.items():
        d = '%s/%s' % (w, kind); os.makedirs(d)
        json.dump({'objs': [o] + ([rt] if rt else []), 'kdvmm': vmm[0], 'initrd': L.L + '/init/initramfs.cpio', 'boots': {k: more for k, (of, more) in KINDS.items() if of == kind}}, open(d + '/spec', 'w'))
        cmds.append([sys.executable, '-I', os.path.abspath(__file__), 'kernel', d])
    ran = L.together(cmds, 1, 3, len(cmds))
    for kind, (st, out) in zip(objs, ran):
        if st: raise SystemExit('oops: %s: %s' % (kind, out[-2000:]))
    sh = lambda p: '"%s"' % L.sha(p)
    json.dump({'unit': sh(REPO + '/init/oops-unit.c'), 'init': sh(L.L + '/init/init'), 'rt': sh(REPO + '/rust/rt.rs'), 'at': at, 'rs': sh(w + '/rs/oops_unit.rs'), 'vmm': ' '.join(vmm[1:])}, open(w + '/made.json', 'w'))
    shutil.rmtree(L.RUN, ignore_errors=True)
    return judge()


def judge():
    """The last boots, judged, and recorded when asked."""
    w = os.environ['LADDER'] + '/work'
    wrong, rec, ts = 0, [], {}
    for kind, (of, _) in KINDS.items():
        file = '%s/%s/%s.txt' % (w, of, kind)
        r, t = json.load(open('%s/%s/result.json' % (w, of))), open(file, encoding='latin-1').read()
        ts[kind], end = t, r['said'][kind]
        stop = (re.search(r'^kdvmm: ([^;]*);', end, re.M) or [0, end.strip()[-200:]])[1]
        bad = held(kind, t); wrong += bool(bad)
        print('oops: %s: stopped at: %s; %s' % (kind, stop, bad or 'as it must be'))
        rec.append(' :%s {:image-sha256 "%s" :stop "%s" :transcript-sha256 "%s"}' % (kind, r['image'], stop, hashlib.sha256(open(file, 'rb').read()).hexdigest()))
    if not wrong:
        bad = alike(ts); wrong += bool(bad)
        print('oops: what the handler leaves beside what BUG() leaves: %s' % (bad or 'the same'))
    if os.environ['OOPS_REC'] == '1' and not wrong:
        os.makedirs(RES, exist_ok=True)
        for k, (of, _) in KINDS.items(): shutil.copyfile('%s/%s/%s.txt' % (w, of, k), '%s/%s.txt' % (RES, k))
        m = json.load(open(w + '/made.json'))
        open(RES + '/oops.edn', 'w').write(';; bin/boot-oops --record: B4c\'s kernel with init/oops-unit.c in it, by gcc (c), by c2r (rust), by c2r with the handler that called panic() (panic);\n'
            ';; -bug: a BUG() in the null call\'s place. :of-bug: the lines that C\'s own BUG() leaves in a process (registers, the stack\'s names and times left out): the handler\'s reports\n'
            ';; hold the same ones, and one more before them, the place in the Rust. :of-null: C\'s null call, another kind of oops, not compared.\n'
            '{:reference "ref/build-b4c.edn" :unit-sha256 %s :init-sha256 %s :rt-sha256 %s\n :c2r "%s" :rs-sha256 %s :vmm "%s"\n :cmdline "%s" :mem-mib 128\n%s\n :of-bug [%s]\n :of-null [%s]}\n' % (
            m['unit'], m['init'], m['rt'], m['at'], m['rs'], m['vmm'], CMDLINE, '\n'.join(rec), *('\n  '.join(json.dumps(l) for l in said(ts[k])[0][1]) for k in ('c-bug', 'c'))))
    return 1 if wrong else 0


if __name__ == '__main__': sys.exit({'boot': boot, 'judge': judge, 'controls': controls, 'kernel': lambda: kernel(sys.argv[2])}[sys.argv[1]]())
