"""bin/boot-smash: a stack smashed in a guest and the registers behind a function, by gcc and by c2r and rustc, each with the two hardenings and without (its header says what is held)."""
import hashlib, json, os, re, shutil, subprocess, sys
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
RES, HERE = REPO + '/results/smash', REPO + '/init/smash'
KINDS = 'c', 'c-off', 'rust', 'rust-off'
CMDLINE = 'console=ttyS0 nokaslr rdinit=/init initramfs_async=0 smash.guest'
ARGS, REGS = ('rcx', 'rdx', 'rsi', 'rdi', 'r8', 'r9'), ('rcx', 'rdx', 'rsi', 'rdi', 'r8', 'r9', 'r10', 'r11')
GUARD = r'Kernel panic - not syncing: stack-protector: Kernel stack is corrupted in: (\S+)'
STOP = r'Kernel panic - not syncing|Oops: |BUG: |general protection fault'


def registers(text):
    """{function: {register: 0, kept or left}}"""
    r = {}
    for f, l in re.findall(r'smash: behind (\w+):((?: \w+ \w+){8})\s*$', text, re.M):
        w = l.split(); r[f] = dict(zip(w[::2], w[1::2]))
    return r


def held(kind, text):
    """What is wrong with KIND's transcript, [] when nothing is."""
    text, bad, on = text.replace('\r', ''), [], not kind.endswith('-off')
    t = registers(text)
    if sorted(t) != ['plain', 'said', 'tail'] or any(tuple(x) != REGS or set(x.values()) - {'0', 'kept', 'left'} for x in t.values()): return ['the registers behind the three functions are not told']
    not0 = {f: [r for r in REGS if t[f][r] != '0'] for f in t}
    if on:
        # what no function names may still be the caller's own word: r10 and r11, and behind `said`, which has one argument, the others
        for f, named in ('plain', ARGS), ('said', ('rdi', 'r10')), ('tail', ARGS):
            if x := [r for r in named if t[f][r] != '0']: bad.append('behind %s: %s not cleared' % (f, ' '.join(x)))
            if x := [r for r in REGS if r not in named and t[f][r] == 'left']: bad.append('behind %s: a value of its own left in %s' % (f, ' '.join(x)))
    elif not [r for r in ARGS if t['plain'][r] != '0']: bad.append('behind plain: all cleared, without the option: this module is not what its name says')
    at = [m.start() if (m := re.search(w, text)) else -1 for w in (r'smash: 16 bytes into 16\n', r'smash: back from 16, 195\n', r'smash: 40 bytes into 16\n')]
    if -1 in at or at != sorted(at): return bad + ['the 16 bytes did not go through, or the 40 were not written']
    before, behind = text[:at[2]], text[at[2]:]
    if re.search(STOP, before): bad.append('a stop before the 40 bytes: ' + re.search('.*(?:%s).*' % STOP, before)[0])
    g = re.search(GUARD, behind)
    if on:
        if not g: bad.append('40 bytes into 16, and no word of a corrupted stack')
        elif re.search(STOP, behind[:g.start()]) or 'smash: back from 40' in behind[:g.start()]: bad.append('something else came before the guard')
        elif '---[ end Kernel panic' not in behind: bad.append('the machine did not stop there')
        if 'smash: back from 40' in behind or 'arbace init: the end' in behind: bad.append('the machine went on')
    else:
        if g or 'stack-protector' in text: bad.append('told as stopped by the guard, which this module has not')
        if not re.search(STOP + '|smash: back from 40', behind): bad.append('neither a stop nor a return behind the 40 bytes')
    return bad


def how(kind, text):
    """One line of what KIND's machine did, for the record."""
    t = registers(text); g = re.search(GUARD, text)
    m = re.search(r'^(?:\[[^]]*\] )?(.*(?:%s).*)$' % STOP, text.replace('\r', '')[text.replace('\r', '').find('smash: 40'):], re.M)
    return '%s; behind tail not 0: %s' % ('the guard, in ' + g[1] if g else m[1] if m else 'went on', ' '.join(r for r in ARGS if t.get('tail', {}).get(r) != '0') or 'none')


def controls():
    wrong = 0
    ts = {k: open('%s/%s.txt' % (RES, k), encoding='latin-1').read().replace('\r', '') for k in KINDS}
    def row(what, got, want):
        nonlocal wrong
        ok = bool(got) == want; wrong += not ok
        print('%s: %s: %s' % ('ok' if ok else 'WRONG', what, got[0] if got else 'passes'))
    for k in KINDS: row(k, held(k, ts[k]), False)
    def but(k, a, b, n=1):
        s = re.sub(a, b, ts[k], count=n, flags=re.M)
        if s == ts[k]: raise SystemExit('smash: the control %r changes nothing in %s' % (a, k))
        return s
    for k in 'c', 'rust':
        row(k + '\'s lines as those of ' + k + '-off', held(k + '-off', ts[k]), True)
        row('the lines of %s-off as %s\'s' % (k, k), held(k, ts[k + '-off']), True)
        row(k + ': the smash of the one without', held(k, ts[k][:ts[k].index('smash: 40')] + ts[k + '-off'][ts[k + '-off'].index('smash: 40'):]), True)
        row(k + ': the machine went on', held(k, ts[k] + 'smash: back from 40, 195\n'), True)
        row(k + ': no end of the panic', held(k, but(k, r'^.*---\[ end Kernel panic.*\n', '')), True)
        row(k + ': the 16 bytes stopped too', held(k, but(k, r'^.*smash: back from 16.*\n', '')), True)
        row(k + ': another fault before the guard', held(k, but(k, r'(?=^.*Kernel panic - not)', '[    1.0] Oops: divide error: \n')), True)
        row(k + ': an argument left behind plain', held(k, but(k, r'(behind plain:.* rsi) 0', r'\1 left')), True)
        row(k + ': r10 left behind said', held(k, but(k, r'(behind said:.* r10) 0', r'\1 left')), True)
    for k in 'c', 'rust': row(k + ': an argument left behind tail', held(k, but(k, r'(behind tail:.* rdi) 0', r'\1 kept')), True)
    row('rust: r11 left behind tail', held('rust', but('rust', r'(behind tail:.* r11) \w+', r'\1 left')), True)
    row('c-off: the guard\'s word in it', held('c-off', ts['c-off'] + ts['c'][ts['c'].index('smash: 40'):]), True)
    row('c-off: nothing behind the 40 bytes', held('c-off', ts['c-off'][:ts['c-off'].index('smash: 40')] + 'smash: 40 bytes into 16\n'), True)
    print('smash: controls %s, on the recorded boots' % ('FAILED' if wrong else 'ok'))
    return bool(wrong)


def rust(w, to):
    """unit.c by c2r (once, W/rs) and rustc, with RUST_HARDEN as this process has it: TO."""
    import hardened, ladder as L
    k3, rs, t = L.k3, w + '/rs', L.tus()['lib__hexdump']                # an ordinary unit's own commands
    if not os.path.exists(rs + '/smash_unit.rs'):
        os.makedirs(rs, exist_ok=True)
        k3.sh(t[3].replace(' -c -o ' + t[2], ' -E -o ' + L.shlex.quote(w + '/smash_unit.i')) + ' ' + L.shlex.quote(HERE + '/unit.c'), cwd=L.REF, check=True)
        open(w + '/list', 'w').write('smash_unit\t%s\t%s\n' % (w + '/smash_unit.i', L.print_opts('lib__hexdump')))
        p = subprocess.run([L.ARBACE + '/bin/core-kernel', 'c2r-objects', w + '/list', rs], cwd=L.ARBACE, capture_output=True, text=True)
        if p.returncode or os.path.exists(rs + '/smash_unit.shim.c'): raise SystemExit('smash: c2r does not print the unit whole in Rust: ' + (p.stdout + p.stderr)[-1500:])
        open(w + '/c2r', 'w').write(k3.c2r_at())
    k3.rustc(rs + '/smash_unit.rs', 'smash_unit', to, ['--remap-path-prefix=' + rs + '/='])
    un = [x for x in k3.syms(to)[1] if x.startswith('_R')]
    if un: raise SystemExit('smash: the unit names functions of core: ' + ' '.join(un))
    if p := hardened.lay([to], to + '.pieces.o'):          # (the module's own: it doesn't see the kernel's)
        os.rename(to, to + '.alone'); subprocess.run(['ld', '-m', 'elf_x86_64', '-r', '-z', 'noexecstack', '-o', to, to + '.alone', p], check=True)
    return 0


def make(w):
    """The four modules and their boots; all of it under the caller's ticket."""
    import harden, hardened
    import ladder as L
    from tree_copy import listing
    low, was = L.REF, listing(L.REF)
    img, vmm, rec = os.environ['SMASH_IMAGE'] or low + '/arch/x86/boot/bzImage', L.kdvmm(), {}
    var, env, _ = L.build_env()
    for k in KINDS:
        d = '%s/%s' % (w, k); os.makedirs(d); on = not k.endswith('-off')
        for f in 'Makefile', 'main.c', 'look.S', 'told.h': shutil.copyfile(HERE + '/' + f, d + '/' + f)
        if k[0] == 'c': shutil.copyfile(HERE + '/unit.c', d + '/unit.c')
        else:
            p = subprocess.run([sys.executable, '-IB', os.path.abspath(__file__), '_rust', w, d + '/unit.o_shipped'], env=dict(os.environ, RUST_HARDEN='1' if on else ''), capture_output=True, text=True)
            if p.returncode: raise SystemExit('smash: %s: %s' % (k, (p.stdout + p.stderr)[-2000:]))
        with open(d + '/log', 'w') as log:
            st = subprocess.run(['make', '-C', low, 'M=' + d, 'ARCH=x86_64', '-j2'] + var + ([] if on else ['SMASH_OFF=1']) + ['modules'], env=env, stdout=log, stderr=subprocess.STDOUT).returncode
        if st: raise SystemExit('smash: %s: no module: %s' % (k, open(d + '/log').read()[-2000:]))
        # first the object: a module without what its name says is not started
        g = hardened.table(d + '/unit.o')[1]['smash_it']['fail'] > 0
        if g != on: raise SystemExit('smash: %s: smash_it %s a guard' % (k, 'has' if g else 'has no'))
        subprocess.run(['strip', '-g', d + '/smash.ko'], check=True)
        subprocess.run([sys.executable, '-IB', REPO + '/init/deep/mkcpio.py', d + '/cpio', 'init=%s/init/init' % L.L, 'smash.ko=%s/smash.ko' % d], check=True)
        with open(d + '/boot.txt', 'wb') as o:
            end = subprocess.run([vmm[0], '-mem', '1024', '-timeout', '60s', '-cmdline', CMDLINE, '-rtc', '-irq', '-initrd', d + '/cpio', img], stdout=o, stderr=subprocess.PIPE, text=True).stderr
        rec[k] = {'module': L.sha(d + '/smash.ko'), 'stop': (re.search(r'^kdvmm: ([^;]*);', end, re.M) or [0, end.strip()[-200:]])[1]}
    for x in harden.beside(w + '/c/unit.o', w + '/rust/unit.o'): print('smash: the Rust beside gcc\'s: %s: %s' % x)
    json.dump({'kinds': rec, 'image': L.sha(img), 'c2r': open(w + '/c2r').read(), 'rs': L.sha(w + '/rs/smash_unit.rs'), 'init': L.sha(L.L + '/init/init'), 'vmm': ' '.join(vmm[1:])}, open(w + '/made.json', 'w'))
    if listing(low) != was: raise SystemExit('smash: %s is not as it was before' % low)
    return 0


def boot():
    import ladder as L
    w = L.L + '/work'
    shutil.rmtree(w, ignore_errors=True); os.makedirs(w); os.makedirs(L.RUN, exist_ok=True)
    (st, out), = L.together([[sys.executable, '-IB', os.path.abspath(__file__), '_make', w]], 1, 4, 1)
    print(out, end='')
    if st: return 1
    shutil.rmtree(L.RUN, ignore_errors=True)
    return judge()


def judge():
    """The last boots, judged, and recorded when asked."""
    w = os.environ['LADDER'] + '/work'; m, wrong, rec = json.load(open(w + '/made.json')), 0, []
    for k in KINDS:
        f = '%s/%s/boot.txt' % (w, k); t = open(f, encoding='latin-1').read(); bad = held(k, t); wrong += bool(bad); x = m['kinds'][k]
        print('smash: %s: %s; stopped at: %s; %s' % (k, how(k, t), x['stop'], bad or 'as it must be'))
        rec.append(' :%s {:module-sha256 "%s" :stop "%s" :end %s :transcript-sha256 "%s"}' % (k, x['module'], x['stop'], json.dumps(how(k, t)), hashlib.sha256(open(f, 'rb').read()).hexdigest()))
    if os.environ['SMASH_REC'] == '1' and not wrong:
        os.makedirs(RES, exist_ok=True)
        for k in KINDS: shutil.copyfile('%s/%s/boot.txt' % (w, k), '%s/%s.txt' % (RES, k))
        at = lambda f: hashlib.sha256(open(HERE + '/' + f, 'rb').read()).hexdigest()
        open(RES + '/smash.edn', 'w').write(';; bin/boot-smash --record: init/smash in a guest, its unit by gcc (c) and by c2r and rustc (rust), with the stack guard and the cleared registers and without (-off).\n'
            '{:bzImage-sha256 "%s" :init-sha256 "%s" :vmm "%s" :c2r "%s" :rs-sha256 "%s"\n :cmdline "%s" :mem-mib 1024\n :sources {%s}\n%s}\n' % (
            m['image'], m['init'], m['vmm'], m['c2r'], m['rs'], CMDLINE, ' '.join('"%s" "%s"' % (f, at(f)) for f in ('unit.c', 'main.c', 'look.S', 'told.h', 'init.c')), '\n'.join(rec)))
    return 1 if wrong else 0


if __name__ == '__main__':
    a = sys.argv[1:]
    sys.exit({'boot': boot, 'judge': judge, 'controls': controls, '_make': lambda: make(a[1]), '_rust': lambda: rust(a[1], a[2])}[a[0]]())
