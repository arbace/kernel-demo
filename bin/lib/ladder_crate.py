"""The shared crate of a batch (bin/ladder batch --crate; rule 2 of Arbace's doc/core/KERNEL-IDIOM-SURVEY.md, §10 and §11): what the headers gave the units is one crate `kernel`,
made by Arbace from the forms of the units' prints (bin/core-kernel c2r-crate), and a unit is compiled from its short text against it. The machine code is that of the whole texts:
rustc makes the crate's functions in the units, so the crate's own object is empty, and only its C shims are linked, beside the runtime's object. In ladder.py's processes alone; it
imports k3, never ladder, which is __main__ there."""
import os, re, resource, shlex, shutil, subprocess
import k3

FORMS = 'forms.ae', 'top.txt', 'map.txt', 'shared.edn', 'shared.c'        # what a print keeps for the crate (C2R_SHARE=1), the last two where the unit has a shim
SWITCHES = dict(C2R_SHARE='1', C2R_OPAQUE='1')
# (the text has no #[inline]: a hint makes LLVM weigh the functions otherwise; an unstable option, to be asked again of a new rustc)
OPTIONS = ['--crate-type', 'rlib', '--crate-name', 'kernel', '-Dunsafe_op_in_unsafe_fn', '-Awarnings']


def default(which):
    """Whether the units of the reference WHICH go over a shared crate without being asked to: K0's, which booted over it whole (results/k4/c-one.edn, plan/CRATE.md)."""
    return which == 'k0'


class Crate:
    """D, what c2r-crate wrote, and O, what `built` made of it."""
    def __init__(s, d, o):
        s.dir, s.o = d, o
        rows = [l.rstrip('\n').split('\t') for l in open(d + '/keys.tsv')]
        s.sha = next(r[2] for r in rows if r[0] == 'crate')
        s.keys = {r[1]: r[2] for r in rows if r[0] == 'unit'}          # (what a unit's object depends on: its short text and all it reaches in the crate)
        s.units = {r[0]: r[1:] for r in (l.rstrip('\n').split('\t') for l in open(d + '/units.tsv'))}
        s.shims = sorted(o + '/' + f for f in os.listdir(o) if f.endswith('.shim.o'))
        s.names = {n for f in s.shims for n in k3.syms(f)[0]}
    def text(s, i): return '%s/%s.rs' % (s.dir, i)


def missing(i, p): return [x for x in FORMS[:3] if not os.path.exists('%s/%s.%s' % (p, i, x))]


def built(d, o):
    """The crate under D compiled into O: libkernel.rlib, and its shims, each by the command of the unit that gave it, objtool's step run."""
    w = o + '.%d' % os.getpid()
    shutil.rmtree(w, ignore_errors=True); os.makedirs(w)
    exe, fl = k3.rust()
    t0 = spent()
    r = subprocess.run([exe] + fl + ['--remap-path-prefix=%s/=' % d] + OPTIONS + ['--emit', 'link=%s/libkernel.rlib,obj=%s/kernel.o' % (w, w), d + '/kernel.rs'], capture_output=True, text=True,
                       env=dict(os.environ, RUSTC_BOOTSTRAP='1'))
    if r.returncode: raise SystemExit('ladder: rustc refuses the crate %s: %s' % (d, r.stderr[:3000]))
    with open(w + '/seconds', 'w') as f: f.write('%.2f\n' % (spent() - t0))
    held = [n for n in k3.sections(w + '/kernel.o') if re.match(r'\.(text|data|bss|rodata)|__', n)]
    # (its functions would be there a second time, and nothing would call them: rustc took the option otherwise than the one this was made with)
    if held: raise SystemExit('ladder: the crate\'s object holds %s: it must be empty' % ' '.join(held))
    for f in sorted(os.listdir(d)):
        m = re.fullmatch(r'kernel\.([\w-]+)\.shim\.c', f)
        if not m: continue
        # (each unit's own shim is asked the same by the batch, and this one is compiled with -w as those are)
        if x := k3.nameless(m[1], d + '/' + f): raise SystemExit('ladder: the crate\'s shim of %s names a type in a parameter list that nothing before it defines: %s' % (m[1], ', '.join(x)))
        t, to = k3.tus()[m[1]], '%s/kernel.%s.shim.o' % (w, m[1])
        r = k3.sh(t[3].replace(' -c -o ' + t[2], ' -w -c -o ' + shlex.quote(to)) + ' -x cpp-output ' + shlex.quote(d + '/' + f), cwd=k3.REF, capture_output=True, text=True)
        if r.returncode: raise SystemExit('ladder: gcc refuses the crate\'s shim of %s: %s' % (m[1], r.stderr[:2000]))
        if t[4]:
            r = k3.sh(t[4] + ' ' + shlex.quote(to), cwd=k3.REF, capture_output=True, text=True)
            if r.returncode: raise SystemExit('ladder: objtool refuses the crate\'s shim of %s: %s' % (m[1], (r.stdout + r.stderr)[:2000]))
    shutil.rmtree(o, ignore_errors=True); os.rename(w, o)


def within(i, p, d, o):
    """This process compiles unit I of the print P from its short text; that text. What LLVM did to a function's arguments is still read against the whole text, which has every type."""
    short = '%s/%s.short.rs' % (p, i)                                       # (a planted fault's)
    whole, plain, changed = open('%s/%s.rs' % (p, i)).read(), k3.rustc, k3.llvm_args.changed
    k3.rustc = lambda rs, crate, to, more=(), ir=None: plain(rs, crate, to, list(more) + ['--extern', 'kernel=%s/libkernel.rlib' % o], ir)
    k3.llvm_args.changed = lambda _, ir, own: changed(whole, ir, own)
    if os.path.exists(short): return short
    return '%s/%s.rs' % (d, i)


def spent():
    """The user and system time of this process's ended children."""
    r = resource.getrusage(resource.RUSAGE_CHILDREN)
    return r.ru_utime + r.ru_stime


def both(i, p, d, o, to):
    """--crate-check: unit I's two objects as rustc makes them, TO/I.whole.o of its whole text and TO/I.short.o over the crate, and the time of each."""
    pi, t = k3.PI_FLAGS if i in k3.PI else (), []
    for v in 'whole', 'short':
        text, t0 = within(i, p, d, o) if v == 'short' else '%s/%s.rs' % (p, i), spent()
        k3.rustc(text, i, '%s/%s.%s.o' % (to, i, v), pi)
        t.append(spent() - t0)
    with open('%s/%s.seconds' % (to, i), 'w') as f: f.write('%.2f\t%.2f\n' % tuple(t))


def places(o):
    """Whether the object O says a place in the crate's text (a panic's file, line and column): another crate's text has the same function on another line."""
    return b'kernel.rs' in open(o, 'rb').read()


def record(c, ids, to, name):
    with open(to, 'w') as f:
        f.write(";; bin/ladder batch %s --crate: the shared crate's text, its SHA-256; then a unit, its short text's SHA-256, the lines of its whole text and of the short one, the key of what its object depends on\n" % name)
        f.write('kernel\t%s\t%d\n' % (c.sha, open(c.dir + '/kernel.rs').read().count('\n')))
        for i in ids:
            if i in c.keys: f.write('\t'.join((i, k3.sha(c.text(i)), c.units[i][0], c.units[i][1], c.keys[i])) + '\n')
