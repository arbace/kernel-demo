#!/usr/bin/env python3
"""bin/ladder: a batch of the kernel's units printed as Rust, compiled, linked, booted and judged by one command (plan/LADDER.md). What did not
change is taken from the caches; on a failure the culprit is found, by unit, then by function. K3's driver (bin/lib/k3.py) gives the steps of
one unit, bin/lib/ladder_fn.py the unit taken apart.

  [--ref k0|b2|...]           the reference build the units stand in, whose boots judge them (default K0's; bin/ladder)
  batch NAME [OPTIONS] ID...   the whole: print, objects, link, boot as the reference was (K0: K3's two command lines), judge; the record results/k4/NAME.*
      an ID is a unit's (lib__string), @FILE a list of them, or +BATCH, a batch of plan/batches.tsv
      --to text|print|obj|ko|link|boot    stop after that step (ko: the modules that the units are of, joined as Kbuild joins them, LADDER/ko/NAME/MODULE.ko;
                               link: the kernel built and not started; what doesn't link is found as what doesn't boot is)
      --text source|own|gcc (source)   what c2r reads: the source itself, by Arbace's own preprocessor, whose tokens were once held to gcc -E's; that
                               preprocessor's text; or gcc -E's
      --any-print              a unit's print by whatever c2r, the newest of its very text, before a print by today's
      --cached                 a unit without a print in the cache ends the batch: nothing is printed (bin/shared-print's steps behind its prints)
      --accepted               c2r is given gcc's object of each unit's very text (gcc -E's), and leaves out the assertions that gcc's taking the unit settles (Arbace's SPEC §15.55)
      --base                   the units of results/base-REF.tsv too, each with the very print that file names; a unit also listed as an ID is taken as that ID's
      --plant ID[:N]           a control (several: one each): a fault in the unit's Rust, bin/lib/k3.py's MUTANTS' or the N-th drawn edit of a
                               function; the search must name each and nothing else. Nothing is recorded
                              with --compare a fault that the boots don't show is held against C by bin/compare, a line of results/faults.tsv whichever way it goes; one
                              that they do show has its line too
      --boots NAME,...        with --plant and --compare: a planted kernel that passes the reference's own boot has these of its wider ones, too (bin/boot-batch's);
                              one that refuses it finds the fault (`found by NAME`), and said is whether that boot enters the function at all
      --no-search              a failure stands as it is
      --width N (8)            trials at once; each takes 2 processes and under half a GiB (Alpine's kernel: one, 8 processes and 6 GiB)
      --compare                bin/compare for Alpine's kernel too, 8 GiB and minutes; the others' runs anyway
      --crate, --no-crate      the units over one shared crate: what their headers gave them once, a short text a unit (bin/lib/ladder_crate.py); without a word so for the reference
                               k0 (not with --text own), --no-crate compiles the whole texts. Their prints are made with
                               the forms it is made of (C2R_SHARE, C2R_OPAQUE), so they are prints of their own. --crate-gib N (8): the memory its ticket declares, --crate-seconds N (4500): how long it begins
                               another unit in one ticket, before the next goes on (what it read is kept under LADDER/cache/crate-read);
                               --threads units are read at once there, too
      --crate-check            with --crate: each unit compiled from its whole text too, the two objects compared, and rustc's time for both
      --crate-plant WHAT       a control of --crate-check (Arbace's test/core/kernel/share/plant.py), nothing linked or recorded: field, two members of a structure of the crate's change places, rustc
                               must refuse the crate; told, its assertion says so too, the check must see it in the code; helper, a header's function changed in the first unit's forms
                               alone, the check must name that unit and no other
      --prints N (1), --chunk N (3), --threads N (1), --print-gib N (8)   print processes at once, units a process, units at once in it, the memory its ticket declares
      --unit-seconds N         a unit printed alone is stopped after so long and has no print then (0: never)
      --print-rounds N         at most N processes a lot, what they did not reach has no print (0: until all is printed)
  adopt DIR [ID...]            the prints of a K3 scratch (DIR/i, DIR/rs with their ID.by) into the cache, each held to its text's digest; the text gcc -E's or gcc -E -P's
  adopt-reduced LIST REDUCE    the prints another driver made of reduced texts (LIST: a line a unit), each only where REDUCE gives this one's tokens that text
  base BUILD.edn...            results/base-REF.tsv, the kernel every later lot is added to: the units and prints, by digest, that these build records name, each record's boots
                               judged again here; a unit two of them have is the later one's
  laid NAME DIR                the objects of the kernel that the batch NAME's record names, from the cache, at their places over the reference's tree: a new directory DIR of links, for bin/compare UNITS=DIR
  swap NAME OBJECTS [--crate] ID...  the kernel whose objects OBJECTS lists (LADDER/rungs/KERNEL/objects.tsv of a batch that booted or of another swap, a line a unit: its id, C's object, ours, ours
                               with C's names, its print), linked, booted and judged again with these units' objects made anew from the same prints by this call's environment
                               (RUST_HARDEN=1): LADDER/rungs/NAME, RESULTS/build-NAME.edn, NAME.txt and .edn (that boot), NAME.entered.tsv. --crate: over the one crate of their prints, all the units
  names OBJECT...              the names gcc's object of each unit (UNIT.o) asks the kernel for and this object of it does not, with the cause where it is known
                               and how often each can panic (bin/lib/panics.py): 1 for a unit with more places than plan/panics.tsv has, or a kind nobody has read
  checks OBJECT...             the checks of a copy that each unit's object (UNIT.o) makes and gcc's does not, and the other way round, by function; and its part of each
                               table the kernel walks, where size or alignment is not gcc's (bin/lib/checks.py)
  control                      the relink of the reference with nothing in it is the reference's image; a culprit search over made-up faults
  ko-control [MODULE...]       --to ko's join with nothing in Rust gives the very bytes of each of C's modules
  table                        plan/UNITS.md and results/k4/units.tsv from the records: the state of every unit
  executed TSV                 ref/executed.tsv, which the table reads, from K3's (bin/run-k3 executed TSV): its counts by unit, no names
  prints ID...                 the directory of each unit's newest print (ID.rs, ID.shim.c, ID.fns.tsv, ID.by), - for none
  options [--controls]         each option of the kernel's own commands: whether c2r reads it, and whether it is told it or why not (bin/lib/c2ropts.py); --controls: what it must refuse
  units [+BATCH...]            the ids

A trial is a kernel tree of its own: a plain copy of the reference's build tree, nothing mounted (`copy_tree`). Kbuild compiles nothing again there but what
depends on the objects put in their places; a unit that it does compile again refuses the trial.

Prints, compiles and trials run under tickets of the heavy lock, one for each short lot (a print's lot is cut at --print-seconds, 570, its rest printed unit by
unit), so a batch gives way between them and an interrupted one goes on from its caches.
"""
import argparse, collections, concurrent.futures as cf, contextlib, glob, hashlib, inspect, io, json, os, re, shlex, shutil, subprocess, sys, time
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import c2ropts, hardened, k1, k3, checks, ladder_mod, panics, tables_in_order, judge_boot as J, ladder_crate as SC, crate_by as CB, ladder_pp as PP, ladder_table as LT
from k1 import sha

REPO, REF, ARBACE = k3.REPO, k3.REF, k3.ARBACE
L, WHICH = os.environ['LADDER'], os.environ['LADDER_REF']
CACHE, RUN, RES = L + '/cache', L + '/run/%d' % os.getpid(), REPO + '/results/k4'


HIDDEN = 'lib__vsprintf', 'arch__x86__kernel__e820'      # two units whose static functions are not named in a record, only counted


def hx(*a): return hashlib.sha256('\0'.join(map(str, a)).encode()).hexdigest()
def say(s): print('ladder: ' + s, flush=True)
def q(s): return '"' + str(s).replace('\\', '\\\\').replace('"', '\\"') + '"'


def once(f):
    r = []
    def g():
        if not r: r.append(f())
        return r[0]
    return g


def ticketed(gib, cmd, **kw):
    """CMD under a ticket of the host's heavy lock that declares GIB, after any large build that waits for one (bin/ladder: KERNEL_DEMO_HEAVY and
    KERNEL_DEMO_HEAVY_FIRST); the ticket is asked for anew each time, so a batch gives way between its steps. What it waited is counted apart (took)."""
    global WAITED
    heavy, before = (shlex.split(os.environ.get(x, '')) for x in ('KERNEL_DEMO_HEAVY', 'KERNEL_DEMO_HEAVY_FIRST'))
    env, t0, at = dict(os.environ, HEAVY_MEM_GIB=str(gib), **kw.pop('env', {})), time.time(), '%s/ticket-%d' % (RUN, time.time_ns())
    if heavy and before: subprocess.run(before, check=True)
    # the command's first act under its ticket: the time
    p = subprocess.run(heavy + ['sh', '-c', 'date +%s.%N > "$0"; exec "$@"', at] + cmd, env=env, **kw)
    if os.path.exists(at): WAITED += max(0, float(open(at).read()) - t0); os.unlink(at)
    return p


WAITED = 0.0


def clock(): return time.time(), WAITED


def took(c):
    """The seconds since CLOCK, those spent waiting for a ticket told apart."""
    w = WAITED - c[1]
    return '%d s' % (time.time() - c[0] - w) + (' and %d s waiting for a ticket' % w if w >= 1 else '')


def together(cmds, width, gib, each, side=1):
    """[(status, output)] of CMDS, WIDTH at once, EACH of them a ticket: short ones; SIDE tickets at once."""
    def lot(k):
        f = '%s/group-%s.json' % (RUN, hx(time.time_ns(), os.getpid(), k)[:12])
        json.dump([width, cmds[k:k + each]], open(f, 'w'))
        p = ticketed(gib, [sys.executable, '-I', __file__, '_group', f], capture_output=True, text=True)
        if p.returncode: raise SystemExit('ladder: a step under a ticket ended %d: %s' % (p.returncode, (p.stdout + p.stderr)[-2000:]))
        r = json.load(open(f + '.out')); os.unlink(f); os.unlink(f + '.out')
        return r
    with cf.ThreadPoolExecutor(side) as p: return [x for r in p.map(lot, range(0, len(cmds), each)) for x in r]


def _group(f):
    width, cmds = json.load(open(f))
    def one(c):
        p = subprocess.run(c, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors='replace')
        return p.returncode, p.stdout
    with k3.for_a_lot() if any('_obj' in c for c in cmds) else contextlib.nullcontext(), cf.ThreadPoolExecutor(width) as p: r = list(p.map(one, cmds))
    json.dump(r, open(f + '.out', 'w'))
    return 0


@once
def ref_id(): return sha(REF + '/arch/x86/boot/bzImage')


@once
def tus(): return k3.tus()


@once
def big():
    """Whether the reference is a kernel whose link takes minutes and gigabytes: with IBT the whole of it is joined, read by objtool and linked again (Alpine's: 134 s, 4.1 GiB,
    2.9 GB written; 2026-12-26)."""
    return bool(re.search(r'(?m)^CONFIG_X86_KERNEL_IBT=y$', open(REF + '/.config').read()))


def build_env():
    """(make's variables, the environment, the record's words) as the reference's own build had them: with others Kbuild compiles the C again. The types' table (BTF) is the C
    reference's, handed back by bin/lib/pahole-ref in pahole's place: the modules name types by their number in it, and the Rust has no types pahole takes."""
    knobs = re.search(r':knobs \{(.*?)\}', open('%s/ref/build-%s.edn' % (REPO, WHICH)).read())
    env, var = dict(k1.make_env(), **dict(re.findall(r':(KBUILD_BUILD_\w+) "([^"]*)"', knobs[1]))), list(k1.MAKEVARS)
    if re.search(r'(?m)^CONFIG_DEBUG_INFO_BTF=y$', open(REF + '/.config').read()):
        env['PAHOLE_REF'] = '%s/%s/btf.raw' % (os.environ['KERNEL_DEMO_WORK'], WHICH)
        if not os.path.exists(env['PAHOLE_REF']): raise SystemExit('ladder: no %s, the types of the C reference (bin/ref-%s btf)' % (env['PAHOLE_REF'], WHICH))
        var = [x for x in var if not x.startswith('PAHOLE=')] + ['PAHOLE=%s/bin/lib/pahole-ref' % REPO, 'AWK=awk']
    return var, env, knobs[0]


LINK_ONLY = False      # (batch --to link: a trial is a kernel built and not started; it has a key of its own, whose boots are none)


@once
def lines():
    """The boots a kernel of this reference is judged by, {name: (command line, reference transcript, the VMM's other arguments, what the record
    says of them)}: K3's two for K0's build, for another reference the one its own record tells."""
    if LINK_ONLY: return {}
    if WHICH == 'k0':
        return {n: (c, r, list(m), ' :typed %s :after %s' % (q(m[1]), q(m[3])) if m else '') for n, (c, r, m) in k3.LINES.items()}
    t = open('%s/ref/boot-%s.edn' % (REPO, WHICH)).read()
    more, rec = ['-irq'] if ':irq true' in t else [], ' :irq true' if ':irq true' in t else ''
    m = re.search(r':initrd \{[^}]*:archive-sha256 "(\w+)"[^}]*\}', t)
    if m:
        a = '%s/%s/init/initramfs.cpio' % (os.environ['KERNEL_DEMO_WORK'], WHICH)
        if not os.path.exists(a) or sha(a) != m[1]: raise SystemExit('ladder: %s is not the archive ref/boot-%s.edn records' % (a, WHICH))
        more, rec = more + ['-initrd', a], rec + ' ' + m[0]
    if ':rtc true' in t: more, rec = more + ['-rtc'], rec + ' :rtc true'
    m = re.search(r':disk \{:image-sha256 "(\w+)" :after "clean, by e2fsck -fn"\}', t)
    if m:
        a = '%s/%s/init/disk.img' % (os.environ['KERNEL_DEMO_WORK'], WHICH)
        if not os.path.exists(a) or sha(a) != m[1]: raise SystemExit('ladder: %s is not the disk ref/boot-%s.edn records' % (a, WHICH))
        more, rec = more + ['-disk', a], rec + '\n ' + m[0]
    elif ':disk ' in t: raise SystemExit('ladder: ref/boot-%s.edn has a disk in a form this driver does not know' % WHICH)
    return {'': (J.edn_field(t, 'cmdline'), 'ref/boot-%s' % WHICH, more, rec)}


@once
def memory():
    """The MiB the reference booted with."""
    return re.search(r':mem-mib (\d+)', open('%s/ref/boot-%s.edn' % (REPO, WHICH)).read())[1]


@once
def recorded():
    """{source: the SHA-256 of its text}, the reference's own list."""
    fs = [f for f in ('%s/ref/units-%s.tsv' % (REPO, WHICH), '%s/ref/units-%s-modules.tsv' % (REPO, WHICH)) if os.path.exists(f)]
    return {p[1]: p[2] for f in fs for p in (l.rstrip('\n').split('\t') for l in open(f) if l[0] != ';')}


def source(i):
    s = tus()[i][1]
    return os.path.relpath(s, k3.SRC) if s[0] == '/' else '@out/' + s


@once
def kdvmm():
    p = subprocess.run([REPO + '/bin/kdvmm', '--build'], capture_output=True, text=True)
    if p.returncode: raise SystemExit('ladder: no kdvmm: ' + p.stderr.strip())
    return p.stdout.split()


# ------------------------------------------------------------------------------------------------------------- the texts and their prints

def text(i, to, more=''):
    """The unit's gcc -E text into TO (MORE: ` -P`, the same without gcc's line markers)."""
    t = tus()[i]
    k3.sh(t[3].replace(' -c -o ' + t[2], ' -E' + more + ' -o ' + shlex.quote(to)) + ' ' + t[1], cwd=REF, check=True)
    return sha(to)


def texts(ids):
    """{unit: its text's SHA-256}, of this reference's build; the text itself is made again where it is read."""
    f, d = CACHE + '/text-%s.json' % ref_id()[:16], {}
    if os.path.exists(f): d = json.load(open(f))
    todo = [i for i in ids if i not in d]
    def one(i):
        p = '%s/%s.i' % (RUN, i)
        s = text(i, p); os.remove(p)
        return s
    with cf.ThreadPoolExecutor(8) as p: d.update(zip(todo, p.map(one, todo)))
    bad = [i for i in todo if d[i] != recorded().get(source(i))]
    if bad: raise SystemExit('ladder: the text of %s is not the one ref/units-%s.tsv records: another build than the reference' % (' '.join(bad[:5]), WHICH))
    if todo: put(f, json.dumps(d, indent=0))
    return d


def put(path, s):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path + '.%d' % os.getpid(), 'w').write(s); os.rename(path + '.%d' % os.getpid(), path)


def reached(ns, files=(), but=(), program=''):
    """The digest of a tool of Arbace's: the files of the namespaces NS reaches in ARBACE's checkout, by name, FILES, the host's executable, or PROGRAM, the digest of the one that runs it compiled. BUT: namespaces that a comment there names and
    nothing requires, which is held to."""
    seen, todo = {}, [ns]
    while todo:
        n = todo.pop()
        p = '%s/%s.ae' % (ARBACE, n.replace('.', '/').replace('-', '_'))
        if n in seen or n in but: continue
        if not os.path.exists(p): seen[n] = None; continue
        t = open(p, 'rb').read()
        seen[n] = hashlib.sha256(t).hexdigest()
        if any(b'[' + b.encode() in t or b"'" + b.encode() in t for b in but): raise SystemExit('ladder: %s requires %s, which its digest leaves out' % (n, ' '.join(but)))
        # any name of a namespace in the text (a require, a requiring-resolve, a string): more than it loads, never less
        todo += {m for m in re.findall(r'\barbace(?:\.[a-z0-9*-]+)+', t.decode('latin-1'))}
    exe = program or os.path.realpath(os.environ.get('ARBACE_HOST_EXE', ARBACE + '/target/seed/amd64/arbace'))
    st = os.stat(exe) if os.path.exists(exe) else None
    more = [sha(p) for p in (ARBACE + '/' + f for f in files) if os.path.exists(p)]
    return hx(sorted(x for x in seen.items() if x[1]), more, exe, st and (st.st_size, int(st.st_mtime)))


@once
def program():
    """With KERNEL_EXE (compiled, or a path) c2r-objects runs c2r compiled ahead of time; the digest of that program, which Arbace itself holds to the checkout's files (bin/lib/core/kernel-exe): another one is refused by
    name, and no print is asked for by it. Without KERNEL_EXE nothing: the host's executable evaluates c2r."""
    if not (want := os.environ.get('KERNEL_EXE')): return ''
    p = subprocess.run([ARBACE + '/bin/core-kernel', 'kernel-exe', 'path', want], cwd=ARBACE, capture_output=True, text=True); at = (p.stdout.strip().splitlines() or [''])[-1]
    if p.returncode or not os.path.isfile(at): raise SystemExit('ladder: KERNEL_EXE=%s: %s' % (want, ' '.join((p.stderr or p.stdout).split())[:600] or 'no program'))
    os.environ['KERNEL_EXE'] = at
    return 'compiled ' + open(os.path.dirname(at) + '/exe.sha256').read().split()[0]


@once
def translator():
    """c2r's; the shared crate's factoring reads prints and makes none, so a change of it asks for no print again."""
    return reached('arbace.kernel.c2r', ('asm/amd64/table.edn', 'bin/lib/core/c2r-objects'), ('arbace.kernel.c2r.crate',), program())


@once
def preprocessor(): return reached('arbace.repr.c.ppcheck', ('bin/repr-c',))


def own_texts(ids, s, a):
    """{unit: the file of its text by Arbace's preprocessor, or None and why there is none}: each held to gcc -E's tokens as it is made."""
    # a text with gcc's tokens is the unit's, whatever version made it; one that failed is tried again by another
    held, tried = ({i: '%s/pp/%s' % (CACHE, hx('pp', s[i], source(i), *v)[:32]) for i in ids} for v in ((), (preprocessor(),)))
    at = {i: held[i] if os.path.exists(held[i] + '/said') else tried[i] for i in ids}
    todo = [i for i in ids if not os.path.exists(at[i] + '/said')]
    for k in range(0, len(todo), 25):
        lot, t0 = todo[k:k + 25], clock()
        d = '%s/pp-%d' % (RUN, k); os.makedirs(d)
        with open(d + '/list', 'w') as f:
            for i in lot: f.write(PP.line('%s/%s.i' % (d, i), REF, tus()[i][1], tus()[i][3]))
        p = ticketed(3, [ARBACE + '/bin/repr-c', 'pp-units', '--jobs', '1', d + '/list'], cwd=ARBACE, env={'GOMEMLIMIT': '1800MiB'}, capture_output=True, text=True)
        rows = {os.path.basename(l.split('\t')[0])[:-2]: l.split('\t') for l in p.stdout.splitlines() if l.startswith(d + '/')}
        bad = []
        for i in lot:
            if i not in rows: say('text: %s: no row (the process ended %d): %s' % (i, p.returncode, p.stderr[-300:])); bad.append(i); continue
            f, why = '%s/%s.i' % (d, i), '' if rows[i][1] == 'ok' else '%s: %s' % (rows[i][1], rows[i][3][:200])
            if not why:
                text(i, f + '.gcc')
                why = PP.differs(open(f, encoding='latin-1').read(), open(f + '.gcc', encoding='latin-1').read()) or ''
                os.remove(f + '.gcc')
            at[i] = (tried if why else held)[i]
            shutil.rmtree(at[i], ignore_errors=True); os.makedirs(at[i])
            if os.path.exists(f): shutil.move(f, at[i] + '/text.i')
            open(at[i] + '/said', 'w').write(why); bad += [i] if why else []
        say('text: %d units by Arbace\'s preprocessor in %s, the tokens gcc\'s%s' % (len(lot), took(t0), ' but for ' + ' '.join(bad) if bad else ''))
    said = lambda i: open(at[i] + '/said').read() if os.path.exists(at[i] + '/said') else 'no text'
    return {i: (None if said(i) else at[i] + '/text.i', said(i)) for i in ids}


# a function c2r refuses is left to the C's shim, and costs its unit no more than itself (Arbace's doc/core/SPEC.md §15.36); C2R_LEAVE=0: the unit refused
os.environ.setdefault('C2R_LEAVE', '1')


def switches(): return {k: v for k, v in sorted(os.environ.items()) if k.startswith('C2R_')}


@once
def c2r_reads(): return c2ropts.read_by_c2r(c2ropts.c2r_text())


def print_opts(i):
    """What c2r is told of a unit's command: K3's options, and the unit's own level where it is -O2 or -O3 (gcc inlines from there on what only passes a call on, and
    a return address is its caller's: Arbace's doc/core/SPEC.md §15.36). At -Os c2r's answers are those without a level."""
    c = tus()[i][3]; c = c.split() if isinstance(c, str) else list(c)
    l = [x for x in c if re.fullmatch(r'-O\S*', x)][-1:]
    l = [x for x in l if x in ('-O2', '-O3')]
    # what c2r reads of the unit's own command (bin/lib/c2ropts.py: which, and each other option's reason); `none` and `keep` are gcc's defaults said
    l += [x for x in c2ropts.told(c, k3.READ_OPTS.split(), c2r_reads()) if x not in ('-fcf-protection=none', '-mfunction-return=keep', '-fomit-frame-pointer')]
    return ' '.join([k3.READ_OPTS] + l + ['-fPIC'] * (i in k3.PI))


NO_ENTROPY = "none from the build: without gcc's plugin latent_entropy, as its reference; the random numbers' seed at the start is weaker than that of a kernel shipped with it, Alpine's"


@once
def entropy():
    """The bytes the objects marked latent_entropy begin with (Arbace's doc/core/SPEC.md §15.89), where the reference's build runs the plugin that draws them: a file of
    64 drawn once for the reference and kept, so that every print of this kernel has the same; [its path, its SHA-256], None without the plugin."""
    if not any('-DLATENT_ENTROPY_PLUGIN' in t[3] for t in tus().values()): return None
    f = '%s/entropy-%s' % (CACHE, ref_id()[:16])
    if not os.path.exists(f):
        t = f + '.%d' % os.getpid()
        with open(os.open(t, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600), 'wb') as o: o.write(os.urandom(64))
        try: os.link(t, f)      # (of two at once the first one's stands)
        except FileExistsError: pass
        os.unlink(t)
    return [f, sha(f)]


def gcc_opts(i):
    """print_opts with the unit's own level said whatever it is, for a print that gcc's object of the same text and the same words stands beside (without a level gcc compiles at -O0, where no assertion holds)."""
    o = print_opts(i)
    o = o if ' -O' in o else o + ' ' + re.findall(r'(?<=\s)-O\S*', tus()[i][3])[-1]
    return o + ' -fno-PIE' * (i in NO_PIE)


NO_PIE = 'arch__x86__mm__fault',      # its asm asks a global function's address as an immediate: gcc, which makes PIE of itself here, refuses the text without the kernel's own word


def print_words(i, a):
    """All that c2r is told of a unit beside its text, as one digest: the unit's options, whether gcc's object stands beside it, c2r's switches, the bytes of the reference's build. It doesn't name
    the host, so another one's prints can be held to it (bin/print-bulk adopt)."""
    said = [gcc_opts(i), 'accepted'] if getattr(a, 'accepted', False) else [print_opts(i)]
    return hx('words', i, a.text, *said, switches(), *(entropy() or [])[1:])[:32]


def print_key(s, i, a):
    said = [gcc_opts(i), 'accepted'] if getattr(a, 'accepted', False) else [print_opts(i)]
    return hx('print', s + ('' if a.text == 'gcc' else ' ' + a.text), *said, switches(), translator(), *(entropy() or [])[1:])[:32]


def pdir(k): return CACHE + '/print/' + k


BASE = '%s/results/base-%s.tsv' % (REPO, WHICH)


def base_rows():
    """{unit: (c2r's commit, the Rust's SHA-256, the build record that booted it)} of the kernel later lots are added to."""
    if not os.path.exists(BASE): raise SystemExit('ladder: no %s: bin/ladder base makes it' % os.path.relpath(BASE, REPO))
    return {p[0]: p[1:] for p in (l.rstrip('\n').split('\t') for l in open(BASE) if l[0] != ';')}


def prints_by():
    """{unit: (c2r's commit, its Rust's SHA-256)} of plan/prints-by.tsv: the units that the Arbace at work refuses by a fault of its own, printed by the commit right behind it; none for any other Arbace."""
    f, at = REPO + '/plan/prints-by.tsv', k3.c2r_at()
    return {p[0]: (p[1], p[3]) for p in (l.rstrip('\n').split('\t') for l in open(f) if l[0] != ';') if p[2] == at} if os.path.exists(f) else {}


def base_print(i, text, at, rs, of=None):
    """The key of the cached print of this unit's own text with that very Rust, by that c2r (two can print the same Rust)."""
    for k in sorted(os.listdir(CACHE + '/print')) if os.path.isdir(CACHE + '/print') else []:
        f = '%s/%s.rs' % (pdir(k), i)
        if os.path.exists(f) and sha(f) == rs:
            m = json.load(open(pdir(k) + '/print.json'))
            if m['status'] == 'ok' and m['text'] == text and m['c2r'] == at and not m['foreign']: return k
    raise SystemExit('ladder: %s: the print %s by %s of %s is not in the cache: bin/ladder adopt takes it from the scratch that made it' % (i, rs[:12], at[:10], of or os.path.relpath(BASE, REPO)))


def rust_of(t):
    """{unit: (c2r's commit, its Rust's SHA-256)} of the build record whose text is T."""
    units = re.findall(r'"([\w.-]+)"', re.search(r':rust \[([^]]*)\]', t)[1])
    at = {u: c for c, us in re.findall(r'"([0-9a-f+]{8,})" \[([^]]*)\]', re.search(r':c2r \{(.*?)\}', t, re.S)[1]) for u in re.findall(r'"([\w.-]+)"', us)}
    rs = dict(re.findall(r'"([\w.-]+)" \{:rs "(\w+)"', t))
    return {u: (at[u], rs[u]) for u in units}


def laid(name, to):
    """The objects of the batch NAME's kernel, by its build record, at their places in a new directory TO: links to the cache's, over links to the reference's tree (bin/compare UNITS=TO)."""
    if not re.fullmatch(r'[\w-]+', name): raise SystemExit('ladder: a batch\'s name is a word')
    if os.path.lexists(to): raise SystemExit('ladder: laid: %s stands already' % to)
    t = open('%s/build-%s.edn' % (RES, name)).read()
    if ':planted' in t: raise SystemExit('ladder: laid: %s has a planted fault, whose object is not kept' % name)
    if (re.search(r':reference "work/[\d.]+/(\w+)/', t) or [0, 'k0'])[1] != WHICH: raise SystemExit('ladder: laid: %s is not of the reference %s' % (name, WHICH))
    was = rust_of(t); ids = list(was); s = texts(ids)
    pr = {i: pdir(base_print(i, s[i], *was[i])) for i in ids}
    global CRATE
    if os.path.exists(f := '%s/%s.crate.tsv' % (RES, name)): CRATE = crate_of(f)
    os_, up = objects(ids, pr), RUN + '/up'
    if bad := [i for i in ids if os_[i][1]]: raise SystemExit('ladder: laid: no object of %s' % ' '.join(bad[:8]))
    for i in ids:
        f = '%s/%s' % (up, tus()[i][2])
        os.makedirs(os.path.dirname(f), exist_ok=True); os.symlink(os.path.abspath(with_c_names(i, os_[i][0])), f)
    subprocess.run([sys.executable, '-I', REPO + '/bin/lib/laid_over.py', os.path.abspath(to), up, REF], check=True)
    for i in ids:                   # (what Kbuild makes of a position-independent unit, a file and no link)
        pi = tus()[i][2][:-2] + '.pi.o'
        if os.path.exists(REF + '/' + pi): os.remove(to + '/' + pi); subprocess.run(['objcopy', '--prefix-symbols=__pi_', '%s/%s' % (to, tus()[i][2]), to + '/' + pi], check=True)
    say('laid: %d units\' objects over the reference\'s tree' % len(ids))
    return 0


def base(records):
    if not records: raise SystemExit('ladder: base: which build records?')
    rows = {}
    for f in map(os.path.abspath, records):
        rel, m = os.path.relpath(f, REPO), re.fullmatch(r'(.*)/build-([\w-]+)\.edn', f)
        if not m or rel.startswith('..'): raise SystemExit('ladder: base: %s is no build record of this checkout' % f)
        t = open(f).read()
        if ':planted' in t or 'mutant' in m[2]: raise SystemExit('ladder: base: %s has a planted fault' % rel)
        if (re.search(r':reference "work/[\d.]+/(\w+)/', t) or [0, 'k0'])[1] != WHICH: raise SystemExit('ladder: base: %s is not of the reference %s' % (rel, WHICH))
        for x, l in lines().items():
            want, side = J.Side('%s/%s.txt' % (REPO, l[1])), J.Side('%s/%s%s.txt' % (m[1], m[2], x and '-' + x))
            if not J.judge(want, side, J.classes_of(want), out=lambda _: None)[0]: raise SystemExit('ladder: base: %s: the judge refuses its boot%s' % (rel, x and ' ' + x))
        for u, x in rust_of(t).items(): rows.pop(u, None); rows[u] = (*x, rel)
    with open(BASE, 'w') as o:
        o.write(';; bin/ladder base: the kernel later lots are added to (batch --base), reference %s: a unit, c2r\'s commit, its Rust\'s SHA-256, the build record it booted in\n' % WHICH)
        for u in sorted(rows): o.write('\t'.join((u,) + rows[u]) + '\n')
    say('base: %d units from %s' % (len(rows), ', '.join(collections.Counter(x[2] for x in rows.values()))))
    return 0


def prints(ids, a):
    """{unit: its print's directory}; what the cache lacks is printed by Arbace's c2r, a chunk of units a process."""
    s, r, todo = texts(ids), {}, []
    old = collections.defaultdict(list)
    if a.any_print and os.path.isdir(CACHE + '/print'):
        for k in os.listdir(CACHE + '/print'):
            m = json.load(open(pdir(k) + '/print.json'))
            if m['status'] == 'ok' and not (a.crate and SC.missing(m['unit'], pdir(k))): old[m['unit'], m['text']].append((m['at'], k))
    given = base_rows() if getattr(a, 'from_base', ()) else {}
    by = prints_by() if a.crate else {}
    for i in ids:
        if i in by: r[i] = pdir(base_print(i, s[i], *by[i], 'plan/prints-by.tsv')); continue
        if i in getattr(a, 'from_base', ()): r[i] = pdir(base_print(i, s[i], *given[i][:2])); continue
        ks = [k for _, k in sorted(old[i, s[i]])] if a.any_print else []
        k = ks[-1] if ks else None
        if not k:
            k = print_key(s[i], i, a)
            if not os.path.exists(pdir(k) + '/print.json'): todo.append(i)
        r[i] = pdir(k)
    if todo:
        own, cached = own_texts(todo, s, a) if a.text != 'gcc' else {}, len(ids) - len(todo)
        for i in [i for i in todo if i in own and not own[i][0]]:
            keep(i, s[i], k3.c2r_at(), RUN, print_key(s[i], i, a), [i, 'text-differs', own[i][1]]); todo.remove(i)
        a.texts = own
    if todo and getattr(a, 'cached', False): raise SystemExit('ladder: --cached: %d of %d units have no print by this Arbace, its executable and these options: %s' % (len(todo), len(ids), ' '.join(todo[:8])))
    if todo:
        say('print: %d of %d units from the cache, %d to print by %s' % (cached, len(ids), len(todo), k3.c2r_at()[:12]))
        # spread over the chunks: the large ones first where threads share them, else last, so that a lot cut short has done the most units
        todo.sort(key=lambda i: os.path.getsize(os.path.join(REF, tus()[i][2])), reverse=a.threads > 1)
        n = -(-len(todo) // a.chunk)
        with cf.ThreadPoolExecutor(a.prints) as p:
            list(p.map(lambda c: print_lot(c, s, a), [todo[x::n] for x in range(n)]))
    return r


def print_lot(ids, s, a):
    """IDS printed, a ticket after another: what a lot's time did not reach is the next lot; a lot that did none has its first unit printed alone, to its end.
    --print-rounds N: the lot ends after N processes, what they did not reach has no print."""
    n = getattr(a, 'print_rounds', 0)
    while ids:
        late = print_chunk(ids, s, a)
        n -= 1
        if n == 0: return
        if len(ids) > 1 and len(late) == len(ids): late = print_chunk(ids[:1], s, a) + ids[1:]
        ids = late


def print_chunk(ids, s, a):
    """IDS printed by one process under one ticket of at most ten minutes, a unit alone excepted; those it did not reach."""
    d = '%s/print-%s' % (RUN, hx(*ids)[:8])
    os.makedirs(d + '/rs', exist_ok=True)
    with open(d + '/list', 'w') as f:
        for i in ids:
            # (the source itself, by the same preprocessor in c2r's own process, its headers shared by the lot: Arbace's doc/core/SPEC.md §15.40)
            if a.text == 'source': f.write('\t'.join((i, tus()[i][1], print_opts(i) + ' ' + ' '.join(PP.read_opts(tus()[i][3])), REF)) + '\n'); continue
            if a.text == 'own': shutil.copyfile(a.texts[i][0], '%s/%s.i' % (d, i))
            elif text(i, '%s/%s.i' % (d, i)) != s[i]: raise SystemExit('ladder: the text of %s is not the one recorded: another reference tree?' % i)
            f.write('%s\t%s/%s.i\t%s\n' % (i, d, i, gcc_opts(i) if a.accepted else print_opts(i)))
    at, t0 = k3.c2r_at(), clock()
    log = open(d + '/log', 'w')
    # gcc's objects of these very texts first, where the units are printed beside them (--accepted): the list that names them is c2r's
    made = ['sh', '-c', '"$0" "$1" "$2" && shift 2 && exec "$@"', ARBACE + '/bin/lib/kernel-gcc-objects', d + '/list', d + '/gcc'] if a.accepted else []
    st = ticketed(a.print_gib, (['timeout', str(a.print_seconds)] if len(ids) > 1 else ['timeout', str(a.unit_seconds)] if getattr(a, 'unit_seconds', 0) else []) + made + [ARBACE + '/bin/core-kernel', 'c2r-objects'] + (['--entropy', entropy()[0]] if entropy() else []) + [d + ('/gcc/list.tsv' if made else '/list'), d + '/rs', str(a.threads)], cwd=ARBACE, stdout=log,
                  stderr=subprocess.STDOUT, env={'GOMEMLIMIT': '%dMiB' % (a.print_gib * 819)}).returncode
    if k3.c2r_at() != at: say('print: Arbace changed under the print of %s: nothing kept' % ' '.join(ids)); return []
    rows = {}
    if os.path.exists(d + '/rs/objects.tsv'):
        for l in open(d + '/rs/objects.tsv'): rows[l.split('\t')[0]] = l.rstrip('\n').split('\t')
    late = [i for i in ids if i not in rows] if st == 124 and len(ids) > 1 else []
    gone = [i for i in ids if i not in rows and i not in late]
    if len(gone) > 3: say('print: %d units have no row (the process ended %d; %s/log)' % (len(gone), st, d))
    for i in ids:
        if i in late: continue
        if i in gone:
            if len(gone) <= 3: say('print: %s: no row (the process ended %d; %s/log)' % (i, st, d))
            continue
        keep(i, s[i], at, d + '/rs', print_key(s[i], i, a), rows[i], road={'gcc': 'gcc -E'}.get(a.text, a.text), words=print_words(i, a))
    say('print: %d units in %s: %s' % (len(ids) - len(late) - len(gone), took(t0), ', '.join('%s %s' % (i, rows[i][1]) for i in ids if i in rows)) + ('; %d not reached, cut in %s' % (len(late), late[0]) if late else ''))
    if os.path.exists(d + '/rs/objects.mem.tsv'):
        m = [l.split('\t') for l in open(d + '/rs/objects.mem.tsv')]
        say('print: %d threads; seconds a unit: %s; the process at most %d MiB' % (a.threads, ' '.join('%s %d' % (x[0], int(x[1]) // 1000) for x in m), max(int(x[2]) for x in m)))
    shutil.rmtree(d, ignore_errors=True)
    return late


def keep(i, s, at, rs, key, row, foreign=False, road='gcc -E', words=None):
    """A print into the cache: RS/ID.{rs,shim.c,fns.tsv,sizes.tsv,proofs.tsv,...}, the record ID.by k3.obj1 reads, and print.json, with c2r's own word on what the Rust lacks: `lost`, how
    many sizes a FORTIFY check goes by that gcc may know and c2r does not, and `unkept`, the options that are not in it (objects.tsv's 16th and 15th columns)."""
    d = pdir(key)
    t = d + '.%d' % os.getpid()
    shutil.rmtree(t, ignore_errors=True); os.makedirs(t)
    for x in ('rs', 'shim.c', 'fns.tsv', 'sizes.tsv', 'accepted.tsv', 'proofs.tsv', 'asm.tsv', 'traps.tsv', 'entropy.tsv', 'by') + SC.FORMS:
        if os.path.exists('%s/%s.%s' % (rs, i, x)): shutil.copy('%s/%s.%s' % (rs, i, x), '%s/%s.%s' % (t, i, x))
    ok = os.path.exists('%s/%s.rs' % (t, i))                  # (ROW: c2r's objects.tsv, whose 14th column is what it says; a row of the driver's own ends with that)
    fns = [l.rstrip('\n').split('\t') for l in open('%s/%s.fns.tsv' % (t, i))] if os.path.exists('%s/%s.fns.tsv' % (t, i)) else []
    if ok and not os.path.exists('%s/%s.by' % (t, i)):
        sw = sorted({r[-1] for r in fns if re.match(r'C2R_[A-Z_]+$', r[-1])})
        shim = '%s/%s.shim.c' % (t, i)
        open('%s/%s.by' % (t, i), 'w').write('c2r\t%s\nswitches\t%s\nrs\t%s\nshim\t%s\ngcc\t%s\n' % (
            at, ' '.join(sw), sha('%s/%s.rs' % (t, i)), sha(shim) if os.path.exists(shim) else '-', ' '.join(sorted(r[0] for r in fns if r[1] == 'C'))))
    why = collections.Counter(r[3] for r in fns if len(r) > 3 and r[3] != '-')
    m = dict(unit=i, text=s, c2r=at, status='ok' if ok else (row[1] if row else 'no row'), why=dict(why), message='' if ok or fns else (row[13] if row and len(row) > 13 else row[-1] if row else '')[:300], functions=len(fns),
             rust=sum(r[1] in ('S', 'V', 'U') for r in fns if len(r) > 1), c=sum(r[1] == 'C' for r in fns if len(r) > 1), foreign=foreign, road=road, ref=WHICH, words=words, at=int(time.time()),
             unkept=row[14] if ok and row and len(row) > 15 else None,                                # (the options that are not in the Rust, `-` for none; both None: printed before c2r told them, or adopted)
             lost=int(row[15]) if ok and row and len(row) > 15 and row[15].isdigit() else None)      # (sizes that gcc may know and c2r doesn't)
    # (what c2r says of assertions left out: by gcc's own acceptance, its object's SHA-256, by c2r's reading alone, by both, and the traps that stand in their places: columns 17 to 21)
    if ok and row and len(row) > 20: m.update(zip(('accepted', 'gcc', 'read', 'agreed', 'traps'), row[16:21]))
    json.dump(m, open(t + '/print.json', 'w'))
    shutil.rmtree(d, ignore_errors=True); os.makedirs(os.path.dirname(d), exist_ok=True); os.rename(t, d)


def adopt(d, ids, foreign=False):
    n, bad = 0, 0
    ids = ids or sorted(f[:-3] for f in os.listdir(d + '/rs') if f.endswith('.rs'))
    s = texts(ids)
    for i in ids:
        f = '%s/i/%s.i' % (d, i)
        given = sha(f) if os.path.exists(f) else None
        same, road = given == s[i], 'gcc -E'
        # (printed from gcc -E -P: held to that text, made here by the unit's own command, whose gcc -E is the recorded one)
        if given and not same: same, road = given == text(i, RUN + '/p.i', ' -P'), 'gcc -E -P ' + given
        by = '%s/rs/%s.by' % (d, i)
        if not (same and os.path.exists(by)) and not foreign:
            say('adopt: %s: %s' % (i, 'no record of its print' if same else 'another text')); bad += 1; continue
        b = k3.by(by) if os.path.exists(by) else {'c2r': 'unknown'}
        if 'rs' in b and b['rs'] != sha('%s/rs/%s.rs' % (d, i)): say('adopt: %s: the Rust is not the one its record names' % i); bad += 1; continue
        keep(i, s[i], b['c2r'], d + '/rs', hx('adopted', s[i], sha('%s/rs/%s.rs' % (d, i)))[:32], None, foreign and not same, road if same else 'foreign')
        n += 1
    say('adopt: %d prints of %s, %d refused' % (n, d, bad))
    return 1 if bad else 0


def adopt_reduced(lst, reduce, a):
    """The prints another driver made of reduced texts, each held to this one's: LST has a line a unit (configuration, unit, whole or in part, the functions left to C, rustc's
    word, the reduced text's digest, the Rust's, the directory). The unit's own tokens, held to gcc -E's, are reduced here by REDUCE IN OUT (c2r's rule of what a unit
    reaches), and the print is taken only where that text has the digest it was printed from; the cache files it under the unit's own text, its road said."""
    rows = [l.rstrip('\n').split('\t') for l in open(lst)]
    rows = {r[1]: r for r in rows if len(r) > 7 and r[0].lower().startswith({'alp': 'alpine', 'k0': 'demo'}.get(WHICH, WHICH)) and r[2] == 'whole'}
    ids, s = sorted(rows), texts(sorted(rows))
    own, i_, o_ = own_texts(ids, s, a), RUN + '/tok', RUN + '/red'
    os.makedirs(i_); os.makedirs(o_)
    for i in ids:
        if own[i][0]: shutil.copyfile(own[i][0], '%s/%s.c.tok' % (i_, i))
    p = ticketed(2, [reduce, i_, o_], capture_output=True, text=True)
    n = 0
    for i in ids:
        r, f = rows[i], '%s/%s.i' % (o_, i)
        why = (own[i][1] if not own[i][0] else 'printed by another c2r than %s: %s' % (k3.c2r_at()[:10], r[7]) if k3.c2r_at()[:10] not in r[7] else 'no reduced text: %s' % p.stderr[-200:] if not os.path.exists(f) else 'another reduced text, %s here, %s there' % (sha(f)[:12], r[5][:12]) if sha(f) != r[5]
               else 'no Rust there' if not os.path.exists('%s/%s.rs' % (r[7], i)) else 'not the Rust its line names' if sha('%s/%s.rs' % (r[7], i)) != r[6] else '')
        if why: say('adopt-reduced: %s: %s' % (i, why)); continue
        keep(i, s[i], k3.c2r_at(), r[7], hx('reduced', s[i], r[5], r[6])[:32], None, road='reduced ' + r[5]); n += 1
    say('adopt-reduced: %d prints of %d' % (n, len(ids)))
    return 0 if n == len(ids) else 1


# ------------------------------------------------------------------------------------------------------------- the objects

@once
def rust_flags(): return k3.rust()[1]          # the sysroot's path names its own options


CRATE = None          # the batch's shared crate (--crate): a ladder_crate.Crate


def crate(ids, pr, a):
    """The crate of the prints of IDS, in the order in which the units came (of two texts of a name the first unit's is the crate's), made by Arbace, compiled and kept."""
    if bad := [i for i in ids if SC.missing(i, pr[i])]: raise SystemExit('ladder: --crate: printed without the forms the crate is made of: ' + ' '.join(bad[:8]))
    if a.crate_plant == 'helper': a.planted_in, pr[a.planted_in] = plant_helper(ids, pr, a)
    try: by, at, told = CB.crate_by(REPO, ARBACE)
    except ValueError as e: raise SystemExit('ladder: --crate: %s' % e)
    d = CACHE + '/crate/' + hx('crate', reached('arbace.kernel.c2r.crate', ('bin/lib/core/c2r-crate',)), *([by] if told else []), [(i, [sha(f) if os.path.exists(f) else '-' for f in ('%s/%s.%s' % (pr[i], i, x) for x in ('rs',) + SC.FORMS)]) for i in ids])[:32]
    t0 = clock()
    if not os.path.exists(d + '/keys.tsv'):
        w = RUN + '/crate'; os.makedirs(w + '/out')
        with open(w + '/list', 'w') as f: f.writelines('%s\t%s\n' % (i, pr[i]) for i in ids)
        with open(w + '/log', 'w') as f:
            # (what it read of a unit is kept, so a ticket ends after a time of its own, status 3, and the next goes on)
            while (st := ticketed(a.crate_gib, [at + '/bin/core-kernel', 'c2r-crate', w + '/list', w + '/out', str(a.threads), CACHE + '/crate-read', str(a.crate_seconds)], cwd=at, stdout=f, stderr=subprocess.STDOUT,
                                  env={'GOMEMLIMIT': '%dMiB' % (a.crate_gib * 819), 'ARBACE': at}).returncode) == 3: pass
        if st: raise SystemExit('ladder: --crate: Arbace\'s c2r-crate ended %d: %s' % (st, open(w + '/log').read()[-2000:]))
        shutil.rmtree(d, ignore_errors=True); os.makedirs(os.path.dirname(d), exist_ok=True); os.rename(w + '/out', d)
    if a.crate_plant in ('field', 'told'): d = plant_crate(d, a.crate_plant)
    o = '%s/o-%s' % (d, hx(rust_flags(), SC.OPTIONS, inspect.getsource(SC.built), ref_id())[:16])
    if not os.path.exists(o):
        # (a large one's rustc needs gigabytes: under a ticket)
        if os.path.getsize(d + '/kernel.rs') < 8 << 20: SC.built(d, o)
        elif (p := ticketed(4, [sys.executable, '-I', __file__, '_crate', d, o], stderr=subprocess.PIPE, text=True)).returncode: raise SystemExit(p.stderr[-3200:])
    c = SC.Crate(d, o)
    n = lambda k: sum(int(x[k]) for x in c.units.values())
    say('crate: %d lines of %d units are %d in the crate and %d in theirs (%s); its shims: %d%s' % (n(0), len(c.units), open(d + '/kernel.rs').read().count('\n'), n(1), took(t0), len(c.shims), '; made by ' + by[:10] if told else ''))
    return c


def crate_of(f):
    """The crate that a batch's record F (NAME.crate.tsv) names, from the cache: by its text's SHA-256."""
    want = next(l.split('\t')[1] for l in open(f) if l.startswith('kernel\t'))
    for t in sorted(glob.glob(CACHE + '/crate/*/kernel.rs')):
        o = '%s/o-%s' % (os.path.dirname(t), hx(rust_flags(), SC.OPTIONS, inspect.getsource(SC.built), ref_id())[:16])
        if sha(t) == want and os.path.exists(o): return SC.Crate(os.path.dirname(t), o)
    raise SystemExit('ladder: the crate of %s is not kept' % os.path.relpath(f, REPO))


def plant_crate(d, how):
    """--crate-plant field | told: a copy of the crate D, two members of one of its structures in the other order, and with `told` its assertion saying so (Arbace's test/core/kernel/share/plant.py)."""
    to = RUN + '/crate-planted'; shutil.copytree(d, to, ignore=shutil.ignore_patterns('o-*'))
    say('planted in the crate: ' + k3.out([sys.executable, '-I', ARBACE + '/test/core/kernel/share/plant.py', how, to + '/kernel.rs']).strip())
    return to


def code_bytes(o):
    """The bytes of the object O's sections of code, by name, as they stand in the file: no reader of instructions, and not the check's judge."""
    b, ls, out = open(o, 'rb').read(), k3.out(['objdump', '-h', o]).splitlines(), []
    for l, flags in zip(ls, ls[1:]):
        x = l.split()
        if x and x[0].isdigit() and 'CODE' in flags and int(x[2], 16): out.append((x[1], b[int(x[5], 16):int(x[5], 16) + int(x[2], 16)]))
    return sorted(out)


def plant_helper(ids, pr, a):
    """--crate-plant helper: (a unit, its print), the print's forms alone with one operator changed in a header's function that another unit has too; its whole text is as it was.
    The unit is the first in which the change makes other code: a function that a unit has and never calls, or of which rustc keeps nothing, leaves no fault to be seen (arch/x86/boot/startup/map_kernel's
    constant_test_bit, 2026-12-31). Where no unit has one the control ends here and doesn't pass."""
    a.crate_plant = ''; c = crate(ids, pr, a)         # (which functions are shared the crate without the fault says)
    try:
        for u in ids:
            to = '%s/plant-%s' % (RUN, u); shutil.copytree(pr[u], to)
            r = subprocess.run([sys.executable, '-I', ARBACE + '/test/core/kernel/share/plant.py', 'helper', '%s/%s.forms.ae' % (to, u), c.dir + '/items.tsv', u], capture_output=True, text=True)
            if r.returncode:
                if not r.stderr.startswith('plant: no function that '): raise SystemExit('ladder: the plant ended %d: %s' % (r.returncode, r.stderr[-600:]))
                say('not planted in %s: %s' % (u, r.stderr.strip())); continue
            x = crate(ids, dict(pr, **{u: to}), a); ds = []
            for n, k, p in ('plain', c, pr[u]), ('planted', x, to):
                d = '%s/%s-%s' % (RUN, n, u); os.makedirs(d); ds.append('%s/%s.short.o' % (d, u))
                if bad := [said[-600:] for st, said in together([[sys.executable, '-I', __file__, '_both', u, p, k.dir, k.o, d]], 1, 1, 32) if st]: raise SystemExit('ladder: --crate-plant helper: %s' % bad[0])
            if code_bytes(ds[0]) == code_bytes(ds[1]): say('not planted in %s: its code is the same with the fault (%s)' % (u, r.stdout.strip())); continue
            say('planted in the forms: ' + r.stdout.strip()); return u, to
    finally: a.crate_plant = 'helper'
    raise SystemExit('control: planted helper: in none of the %d units is there a function to change that makes code: NOT THE SAME, nothing was asked' % len(ids))


def obj_how(): return [inspect.getsource(f).replace(' if not word_of_address(l)', '') for f in (k3.obj1, k3.fails_told, k3.protected, k3.rustc, k3.used_shim, k3.rust, k3.own_name, k3.llvm_args, k3.llvm_args.S)] + [str(k3.PI_FLAGS), rust_flags()]


def obj_options(i):
    """What a unit's object is made with beside its texts, as one digest: the unit's own options, the reference's configuration, rustc's options and the text of what compiles. Its record names
    it (ID.o.by, and the build's own record): the same text with other options is another object (kh_code.py)."""
    t = tus()[i]
    return hx('options', i, t[3], t[4], ref_id(), obj_how(), SC.OPTIONS if CRATE else '-')[:32]


def obj_key(i, p):
    t = tus()[i]
    fs = [sha('%s/%s.%s' % (p, i, x)) if os.path.exists('%s/%s.%s' % (p, i, x)) else '-' for x in ('rs', 'shim.c')]
    # over the crate: the short text and what it reaches there, never the whole crate, so a header's change compiles only the units that reach it
    if CRATE: fs = ['crate', CRATE.keys[i], fs[1], sha('%s/%s.short.rs' % (p, i)) if os.path.exists('%s/%s.short.rs' % (p, i)) else '-', SC.OPTIONS, inspect.getsource(SC.within)]
    return hx('obj', i, fs, t[3], t[4], ref_id(), obj_how())[:32]


def named(d, i, p):
    """An object is kept by its texts, and two c2r can print the same text: its record names the print of this batch, not the one that made it first."""
    o, r = '%s/%s.o.by' % (d, i), '%s/%s.by' % (p, i)
    if not (os.path.exists(o) and os.path.exists(r)) or os.path.exists(p + '/planted'): return      # (a planted text is not the print's: its object's record says so itself)
    a, b, opts = k3.by(o), k3.by(r), obj_options(i)      # (the object stands under the key of its texts and these options, so they are its own)
    if a['c2r'] == b['c2r'] and a['rs'] == b['rs'] and a.get('options') == opts: return
    if a['rs'] != b['rs'] and not CRATE or a['shim'] != b['shim']: raise SystemExit('ladder: %s: the object kept is not of this print' % i)
    with open(o + '.new', 'w') as f: f.write(''.join('%s\t%s\n' % x for x in dict(a, c2r=b['c2r'], rs=b['rs'], options=opts).items()))
    os.rename(o + '.new', o)


def objects(ids, pr, plant=None):
    """{unit: (its object's directory, None or why there is none)}"""
    at = {i: CACHE + '/obj/' + obj_key(i, pr[i]) for i in ids}
    work = lambda i: '%s/obj-%s' % (RUN, os.path.basename(at[i]))
    todo = [i for i in ids if not os.path.exists(at[i] + '/done')]
    if CRATE:
        # (an object that says a place in the crate's text is of that text: a stop would name another line)
        old = [i for i in ids if i not in todo and os.path.exists(at[i] + '/crate') and open(at[i] + '/crate').read() != CRATE.sha]
        say('objects: %d of %d kept by what they reach in the crate%s' % (len(ids) - len(todo) - len(old), len(ids), '; %d more are only compiled again for the lines they name in it' % len(old) if old else ''))
        todo += old
    ran = dict(zip(todo, together([[sys.executable, '-I', __file__, '_obj', i, pr[i], work(i)] + ([CRATE.dir, CRATE.o] if CRATE else []) for i in todo], *map(int, os.environ.get('LADDER_OBJ', '8 6 32').split()))))
    def one(i):
        d = at[i]
        if i in ran:
            w, (st, said) = work(i), ran[i]
            os.makedirs(w + '/o', exist_ok=True)
            open(w + '/o/log', 'w').write(said)
            why = ''
            if st:
                e = [l for l in said.splitlines() if re.search(r'\berror\b|refuses|^k3: ', l)]
                why = '%s: %s' % (re.sub(r'^k3: (\w+) .*', r'\1 refuses it', next((l for l in reversed(e) if l.startswith('k3: ')), 'the driver fails')), re.sub(r'/\S*/', '', (e or ['?'])[0])[:200])
                # (no word of the driver's own on the unit: it was stopped, or failed itself; that says nothing of the unit and is not kept)
                if not any(l.startswith('k3: ') for l in said.splitlines()): return w + '/o', why
            open(w + '/o/done', 'w').write(why)
            if CRATE and not why and SC.places('%s/o/%s.o' % (w, i)): open(w + '/o/crate', 'w').write(CRATE.sha)
            shutil.rmtree(d, ignore_errors=True); os.makedirs(os.path.dirname(d), exist_ok=True); os.rename(w + '/o', d); shutil.rmtree(w, ignore_errors=True)
        named(d, i, pr[i])
        return d, open(d + '/done').read() or unlinkable(i, '%s/%s.o' % (d, i)) or None
    with cf.ThreadPoolExecutor(8) as p: return dict(zip(ids, p.map(one, ids)))


@once
def code_names():
    """How often each function's name stands in the reference's image."""
    return collections.Counter(p[2] for p in (l.split() for l in open(REF + '/System.map')) if p[1] in 'tTwW')


def args(o):
    """({function: what LLVM changed in its arguments}, {function: calls that give nothing for an argument it doesn't read}) of an object the compile made (O.args)."""
    r = {}, {}
    for l in open(o + '.args'):
        k, n, w = l.rstrip('\n').split('\t'); r[k == 'unread'][n] = w
    return r


def c_sizes(i):
    """{a variable of the unit's in C's object, without gcc's number: its sizes}"""
    r = {}
    for p in (l.split() for l in k3.out(['readelf', '-sW', os.path.join(REF, tus()[i][2])]).splitlines()):
        if len(p) == 8 and p[3] == 'OBJECT': r.setdefault(re.sub(r'\.\d+$', '', p[7]), set()).add(int(p[2], 0))
    return r


def with_c_names(i, d):
    """The unit's object under D as a kernel gets it: a copy with C's names for what is static in it (k3.plain_names), its parts and its record beside it, and ID.o.names, a line a name
    that is changed. The object the compile made stays as it is, so that no unit is compiled again for its names. A function whose arguments LLVM changed, and one that C's image has once and in
    another unit, get a suffix (k3.plain_names)."""
    mine = {l.split()[-1] for l in k3.out(['nm', '--defined-only', os.path.join(REF, tus()[i][2])]).splitlines()}
    changed, twice = sorted(args('%s/%s.o' % (d, i))[0]), sorted(n for n, k in code_names().items() if k == 1 and n not in mine)
    fs = [x for x in ('.o', '.o.rust', '.o.shim') if os.path.exists('%s/%s%s' % (d, i, x))]
    to = '%s/named/%s' % (CACHE, hx('named', i, [sha('%s/%s%s' % (d, i, x)) for x in fs], changed, twice, inspect.getsource(k3.plain_names) + inspect.getsource(k3.own_name) + inspect.getsource(k3.two_names) + inspect.getsource(k3.one_name) + inspect.getsource(k3.helper_names) + open(tables_in_order.__file__).read())[:32])
    if not os.path.exists(to + '/%s.o.names' % i):
        w = '%s/named-%s' % (RUN, os.path.basename(to)); os.makedirs(w)
        for x in fs: shutil.copyfile('%s/%s%s' % (d, i, x), '%s/%s%s' % (w, i, x))
        for x in fs:
            if x != '.o.shim': put('%s/%s%s.tables' % (w, i, x), ''.join('\t'.join(map(str, t)) + '\n' for t in tables_in_order.order(os.path.join(REF, tus()[i][2]), '%s/%s%s' % (w, i, x), '%s/%s%s' % (w, i, x))))
        k3.one_name('%s/%s.o' % (w, i), *('%s/%s%s' % (w, i, x) for x in fs if x != '.o'))
        new = k3.plain_names('%s/%s.o' % (w, i), *('%s/%s.o.rust' % (w, i),) if '.o.rust' in fs else (), changed=changed, twice=twice, sizes=c_sizes(i))
        with open('%s/%s.o.names' % (w, i), 'w') as f: f.write(''.join('%s\t%s\n' % (n, r) for r, n in sorted(new.items(), key=lambda x: x[1])))
        shutil.rmtree(to, ignore_errors=True); os.makedirs(os.path.dirname(to), exist_ok=True); os.rename(w, to)
    o = '%s/%s.o' % (to, i)
    put(o + '.by', ''.join('%s\t%s\n' % x for x in dict(k3.by('%s/%s.o.by' % (d, i)), object=sha(o)).items()))
    return o


def tables_off_of(ref, objs):
    """`tables_off` against one object of C's, for the control."""
    return {i: r for i, o in objs.items() if (r := [x for x in tables_in_order.order(ref, o) if x[3] != 'same'])}


def shape_kept(i, table, c, rust):
    """Does plan/tables-kept.tsv say of the unit I that its part of TABLE may be RUST where gcc's is C? Its reason begins with these very two, `56 by 8, 112 by 8: ..`: another shape is refused as ever."""
    f = REPO + '/plan/tables-kept.tsv'
    return os.path.exists(f) and any(l[:2] == [i, table] and l[2].startswith('%s, %s: ' % (c, rust)) for l in (l.rstrip('\n').split('\t') for l in open(f)) if len(l) > 2)


def tables_off(objs):
    """{unit: why} of the objects OBJS, as the kernel gets them, of which a part of a table that the linker gathers is not in the order of C's object (tables_in_order.py). A table of plan/tables-kept.tsv (unit, table, reason) may stay as it is."""
    f = REPO + '/plan/tables-kept.tsv'; kept = {tuple(l.split('\t')[:2]) for l in open(f)} if os.path.exists(f) else set()
    def one(i):
        try: r = tables_in_order.order(os.path.join(REF, tus()[i][2]), objs[i])
        except tables_in_order.Refused as e: return str(e)
        return '; '.join('%s: %s' % (n, w if v != 'moved' else '%d of %d entries elsewhere than in C' % (d, k)) for n, k, d, v, w in r if v != 'same' and (i, n) not in kept)
    with cf.ThreadPoolExecutor(8) as p: return {i: w for i, w in zip(objs, p.map(one, objs)) if w}


def names_once(objs):
    """{unit: why} of the objects OBJS, as the kernel gets them, in which a weak function or variable still has c2r's helper for a second name (k3.two_names): refused, for the kernel would call its place by that."""
    with cf.ThreadPoolExecutor(8) as p: r = dict(zip(objs, p.map(k3.two_names, objs.values())))
    return {i: '%d weak names with a second one: %s' % (len(x), '; '.join('%s%s' % (w or 'nobody took it out', '' if i in HIDDEN else ': ' + ' '.join(sorted(n for n in x if x[n] == w)[:5])) for w in sorted(set(x.values())))) for i, x in r.items() if x}


def own_names(objs, pr):
    """The check of `with_c_names`: each function the unit's print lists that stands in its object stands there under its C name; those that don't, by unit (two units' are only counted).
    With a suffix where its arguments are not C's, or another unit has the name. And nothing of the unit's is global under rustc's name."""
    n, bad, suf = 0, {}, collections.Counter()
    for i, o in objs.items():
        f = '%s/%s.fns.tsv' % (pr[i], i)
        fns = {l.split('\t')[0] for l in open(f)} if os.path.exists(f) else set()
        all_ = [p for p in (l.split() for l in k3.out(['readelf', '-sW', o]).splitlines()) if len(p) == 8 and p[6] != 'UND']
        have = {p[7] for p in all_ if p[3] == 'FUNC'}
        for x in [x for x in have if x.endswith(('.isra.0', '.rust.0')) and x[:-7] in fns and x[:-7] not in have]: suf[x[-7:]] += 1; have.add(x[:-7])
        n += len(fns & have)
        b = sorted(fns & {checks.own(x) for x in have if x.startswith('_R')} - have) + sorted('%s (global)' % p[7] for p in all_ if p[4] == 'GLOBAL' and p[7].startswith('_R'))
        if b: bad[i] = ['%d names' % len(b)] if i in HIDDEN else b
    say('own names: %d functions stand under their C names%s' % (n, '; under rustc\'s alone: ' + '; '.join('%s %s' % (i, ' '.join(b)) for i, b in sorted(bad.items())) if bad else ', none under rustc\'s alone'))
    say('own names: %d of them as NAME.isra.0 (LLVM changed their arguments or result), %d as NAME.rust.0 (C\'s kernel has the name once, in another unit)' % (suf['.isra.0'], suf['.rust.0']))
    return bad


@once
def names():
    """The global names of the reference's image."""
    return {p[2] for p in (l.split() for l in open(REF + '/System.map')) if p[1].isupper() or p[1] in 'vw'}


TRAP = 'core::arch::asm!("ud2", options(noreturn))'
MARK = 'core::arch::asm!("2: ud2", ".pushsection .c2r.trap.%d, \\"\\", @progbits", ".quad 2b", ".popsection", options(noreturn))'


def trapped(i, p, w):
    """[function:line] of each trap that the unit's object keeps where an assertion's call was left out (Arbace's SPEC §15.55): gcc proved the place dead and rustc has not. The function is the object's, the line the trap's in the
    Rust text, a helper's often. Read from an object of the same text made in W, where each such trap says its own place in a section named by its line; the object to be linked has none of that. (A -fPIC unit's panics are the same instruction in the text, so they are among them.)"""
    t = open('%s/%s.rs' % (p, i)).read()
    if TRAP not in t: return []
    os.makedirs(w, exist_ok=True); rs, o = '%s/%s.rs' % (w, i), '%s/%s.trap.o' % (w, i)
    put(rs, re.sub(re.escape(TRAP), lambda m: MARK % (t.count('\n', 0, m.start()) + 1), t)); k3.rustc(rs, i, o, k3.PI_FLAGS if i in k3.PI else ())
    x = lambda *a: subprocess.run(['objdump', *a, o], capture_output=True, text=True, check=True).stdout.splitlines()
    if not any(re.match(r'\s*\d+ \.c2r\.trap\.', l) for l in x('-h')): return []
    fns = []
    for l in x('-t'):
        if m := re.match(r'([0-9a-f]+) .{7} (\S+)\t([0-9a-f]+) (.*)$', l):
            if ' F ' in l[:26]: fns.append((m[2], int(m[1], 16), int(m[3], 16), m[4].split()[-1]))
    sec, at = {}, []
    line = None
    for l in x('-r'):
        if m := re.match(r'RELOCATION RECORDS FOR \[(.*)\]:$', l): line = m[1][10:] if m[1].startswith('.c2r.trap.') else None
        elif line and (m := re.match(r'[0-9a-f]+ R_X86_64_64\s+(\S+?)(?:\+0x([0-9a-f]+))?$', l)):
            s, off = m[1], int(m[2] or '0', 16)
            base = next(((f[0], f[1]) for f in fns if f[3] == s), (s, 0))          # (a relocation against the section, or against a function)
            f = next((f[3] for f in fns if f[0] == base[0] and f[1] <= base[1] + off < f[1] + f[2]), '%s+%#x' % (s, off)); at.append('%s:%s' % (k3.own_name(f) or f, line))
    return sorted(at)


def traps(ids, pr):
    """{unit: trapped's word}, kept by the text and by how it is compiled: a kernel of a thousand units asks rustc for each unit's second object once, many at a time and under tickets, not one after another in each batch."""
    how = [inspect.getsource(f) for f in (trapped, k3.rustc, k3.rust, k3.own_name)] + [TRAP, MARK, str(k3.PI_FLAGS), rust_flags()]
    at = {i: '%s/traps/%s' % (CACHE, hx('traps', i, sha('%s/%s.rs' % (pr[i], i)), how)[:32]) for i in ids}; os.makedirs(CACHE + '/traps', exist_ok=True)
    todo = [i for i in ids if not os.path.exists(at[i])]
    ran = together([[sys.executable, '-I', __file__, '_trapped', i, pr[i], '%s/trap-%s' % (RUN, i), at[i]] for i in todo], *map(int, os.environ.get('LADDER_OBJ', '8 6 32').split()))
    if bad := [(i, said[-600:]) for i, (st, said) in zip(todo, ran) if st]: raise SystemExit('ladder: traps left in an object: %d units not asked: %s' % (len(bad), bad[:3]))
    return {i: json.load(open(at[i])) for i in ids}


def allowed(i, p, f, table=None):
    """'' when the traps F (trapped) that rustc keeps in unit I's object may be linked, else why not. A trap that is never reached does no harm, but neither compiler's word is there for these: gcc's is for its own text and rustc
    has not proved it. So bin/lib/trapcheck.py (written on the arm64 side; none of c2r's rules in it) must judge every trap of this very text and find no call that comes to one, and plan/traps-kept.tsv must have the
    unit's line: the text's sum, the traps kept, the lines of those the tool can't tell, the number of functions of the unit in C, from which it follows no call, and what was read where one of the two isn't empty. One trap
    more or less is refused, and one that stays though the tool finds no call of its function: the two contradict each other. (rustc's own panics are the same instruction, but only c2r's traps are marked and counted here.)"""
    rs = '%s/%s.rs' % (p, i); rows = [l.rstrip('\n').split('\t') for l in open(table or REPO + '/plan/traps-kept.tsv') if l[0] != ';']
    at = ', '.join('%s %d' % x for x in sorted(collections.Counter(f).items())); r = subprocess.run([sys.executable, '-I', REPO + '/bin/lib/trapcheck.py', rs], capture_output=True, text=True)
    if r.returncode not in (0, 1) or not re.search(r'^texts 1 gone 0 traps [1-9]', r.stdout, re.M): return 'trapcheck.py has not judged each trap of the text: ' + (r.stdout + r.stderr)[-300:]
    of = lambda w: sorted({int(m[1]) for m in re.finditer(r'^%s \S+ \S+ line (\d+) ' % w, r.stdout, re.M)}); mine = sorted({int(x.rsplit(':', 1)[1]) for x in f})
    if x := of('COMES'): return 'A CALL COMES TO A TRAP, line %s of the Rust' % x
    if x := [n for n in mine if n in of('UNCALLED')]: return 'a trap stays whose function nothing calls by the text, line %s' % x
    now = [at, ' '.join(map(str, of('UNSAID'))) or '-', str(len(left_in_c(i, p)))]; have = [x for x in rows if x[0] == i and x[1] == hashlib.sha256(open(rs, 'rb').read()).hexdigest()]
    if not have: return 'no line of plan/traps-kept.tsv has this text (now: %s)' % ' | '.join(now)
    if have[-1][2:5] != now: return 'plan/traps-kept.tsv says %s, now it is %s' % (' | '.join(have[-1][2:5]), ' | '.join(now))
    return '' if now[1:] == ['-', '0'] or have[-1][5] not in ('', '-') else 'its line of plan/traps-kept.tsv says nothing of what was read'


def copies_kept(i, rs, names, table=None):
    """'' when unit I, whose Rust is the file RS, may be linked though its functions NAMES ask __check_object_size where gcc doesn't, else why not: each has a line of plan/copies-kept.tsv for this very text, which says where
    the kernel's side of the copy lies and, where that is a cache of its own or anything but a variable, a kmalloc'ed object or static data, what was read of it. A line of a function that doesn't ask is refused, too."""
    s = sha(rs); rows = {r[2]: r for r in (l.rstrip('\n').split('\t') for l in open(table or REPO + '/plan/copies-kept.tsv') if l[0] != ';') if r[0] == i and r[1] == s}
    if x := [f for f in names if f not in rows]: return 'no line of plan/copies-kept.tsv has this text and %s' % ', '.join(x)
    if x := [f for f in rows if f not in names]: return 'plan/copies-kept.tsv has %s, which asks nothing more than gcc\'s' % ', '.join(x)
    for f, r in rows.items():
        w = r[3].split('+') if len(r) == 5 else ['']
        if not set(w) <= {'stack', 'kmalloc', 'static', 'cache', 'read'}: return 'plan/copies-kept.tsv: %s: where the object lies is not said' % f
        if len(r[4]) < 12 or 'cache' in w and not re.search(r'\S+\.[ch]:\d+', r[4]): return 'plan/copies-kept.tsv: %s: what was read is not said' % f
    return ''


def _trapped(i, p, w, to):
    f = trapped(i, p, w); shutil.rmtree(w, ignore_errors=True); put(to, json.dumps(f)); return 0


def unlinkable(i, o):
    """What the link would say of the unit's object alone: a name nowhere, one of the C object's it lacks, one that another object defines."""
    de, un = k3.syms(o)
    ref, run = k3.syms(os.path.join(REF, tus()[i][2]))
    more = sorted(u for u in un if u not in names() and not (CRATE and u in CRATE.names) and u not in run and not u.startswith('_R') and not hardened.is_piece(u))
    # (a module of one unit: objtool has read C's object as the whole module and named the space before each function; ours is read when the module is joined)
    less = sorted(x for x in set(ref) - set(de) if not (x.startswith('__pfx_') and i in ladder_mod.tus(REPO, WHICH, REF)))
    twice = sorted(x for x in set(de) - set(ref) if x in names() and de[x] not in 'WV')
    return ('does not link: ' + '; '.join(filter(None, ['names %s, which nothing defines' % ' '.join(more[:4]) if more else '', 'lacks %s' % ' '.join(less[:4]) if less else '',
                                                        'defines %s, which is another object\'s' % ' '.join(twice[:4]) if twice else '']))) if more or less or twice else ''


def crate_check(ids, pr, a):
    """--crate-check: each unit compiled from its whole text and over the crate, the two objects judged by Arbace's judge of the shared crate, and rustc's time for both. Whether they are the same."""
    # (kept beside the crate by the whole texts and by what compares them, so that a batch that was stopped behind it goes on from there)
    judge, jc, told = CB.judge_by(REPO, ARBACE)
    kept = CRATE.o + '/checked-' + hx([(i, sha('%s/%s.rs' % (pr[i], i))) for i in ids], sha(judge), rust_flags(), inspect.getsource(SC.both))[:16]
    if os.path.exists(kept): say('crate-check: kept: ' + open(kept).read()); return True
    # (the pairs too, until they are judged: a unit's time is written last, so one that has it isn't compiled again; a unit that rustc refuses is told and ends the check behind the last one)
    d = kept.replace('/checked-', '/pairs-'); os.makedirs(d, exist_ok=True); todo = [i for i in ids if not os.path.exists('%s/%s.seconds' % (d, i))]; t0 = clock()
    ran = together([[sys.executable, '-I', __file__, '_both', i, pr[i], CRATE.dir, CRATE.o, d] for i in todo], *map(int, os.environ.get('LADDER_OBJ', '8 6 32').split()))
    say('crate-check: %d units compiled twice, %d were kept (%s)' % (len(todo), len(ids) - len(todo), took(t0)))
    if bad := [(i, said) for i, (st, said) in zip(todo, ran) if st]: raise SystemExit('ladder: --crate-check: %d units do not compile:\n%s' % (len(bad), '\n'.join('%s: %s' % (i, (next((l for l in said.splitlines() if l.startswith('error')), '') or said[-300:]).strip()) for i, said in bad)))
    shutil.copyfile(CRATE.o + '/kernel.o', d + '/kernel.o')
    p = ticketed(2, [sys.executable, '-I', judge, 'code', '--dead', '-j4', d, 'whole', 'short'], capture_output=True, text=True)
    t = [[float(x) for x in open('%s/%s.seconds' % (d, i)).read().split()] for i in ids]
    say('crate-check: ' + ' | '.join(l.strip() for l in p.stdout.splitlines() if 'DIFFERS' in l or l.startswith('   units') or 'holds' in l)[:3000] + (p.stderr[-600:] if p.returncode and not p.stdout else ''))
    say('crate-check: rustc, user and system: %.1f s for the whole texts; %.1f s for the short ones and %s for the crate' % (sum(x[0] for x in t), sum(x[1] for x in t), open(CRATE.o + '/seconds').read().strip()))
    if p.returncode == 0: put(kept, ' | '.join(l.strip() for l in p.stdout.splitlines() if l.startswith('   units')) + ('; judged by ' + jc[:10] if told else '')); shutil.rmtree(d)
    a.differ = re.findall(r'(?m)^ +(\S+) DIFFERS', p.stdout)
    return p.returncode == 0


def _obj(i, p, w, crate=None, o=None):
    os.makedirs(w + '/rs'); k3.WORK = w
    os.symlink(k3.K3 + '/work/tus.tsv', w + '/tus.tsv')
    for x in os.listdir(p):
        if x.startswith(i + '.') and not x.endswith(SC.FORMS): shutil.copy(p + '/' + x, w + '/rs/')
    k3.obj1(i, rs=SC.within(i, p, crate, o) if crate else None, planted=os.path.exists(p + '/planted'))
    return 0


# ------------------------------------------------------------------------------------------------------------- a trial: link, boot, judge

def runtime(objs, o):
    """The runtime's object for all of OBJS, one for every trial of a batch."""
    with contextlib.redirect_stdout(io.StringIO()): k3.rt(sorted(objs), o)
    # the pieces by which returns of the hardened units go (harden.turns), once in the kernel
    if p := hardened.lay(objs, o + '.pieces.o'):
        os.rename(o, o + '.alone'); subprocess.run(['ld', '-m', 'elf_x86_64', '-r', '-z', 'noexecstack', '-o', o, o + '.alone', p], check=True)
    if CRATE and CRATE.shims:       # the crate's shims, one of each, stand beside it
        os.rename(o, o + '.alone')
        subprocess.run(['ld', '-m', 'elf_x86_64', '-r', '-z', 'noexecstack', '-o', o, o + '.alone'] + CRATE.shims, check=True)
    return o


def trial_key(objs, rt):
    j = [sha(p) for p in [REPO + '/bin/lib/judge_boot.py'] + sorted(glob.glob(REPO + '/test/classes-*.edn')) + ['%s/%s.txt' % (REPO, l[1]) for l in lines().values()]]
    return hx('trial', sorted((i, sha(o)) for i, o in objs.items()), sha(rt) if rt else '-', ref_id(), kdvmm()[1], str([(l[0], l[3]) for l in lines().values()]), j, *(['objtool_said 1'] if big() else []))[:32]


def trials(sets, rt, a, final=None, trace=False):
    """For each of SETS ({unit: object}) the kernel with it in place, its verdict: {'ok', 'how', 'why': [...]}. What is not known already runs
    a.width at once, a ticket for each such lot."""
    ks, know, todo = [trial_key(o, rt) for o in sets], {}, {}
    for k, objs in zip(ks, sets):
        f = CACHE + '/trial/%s.json' % k
        if not final and os.path.exists(f):
            v = json.load(open(f))
            if not trace or v['how'] != 'silent' or v.get('traced'): know[k] = v; continue
        d = todo[k] = '%s/t-%s' % (RUN, k)
        shutil.rmtree(d, ignore_errors=True); os.makedirs(d)
        json.dump(dict(objs=objs, rt=rt, final=final, kdvmm=kdvmm(), lines=lines(), trace=trace, at=k3.c2r_at() if final else '', entropy=(entropy() or [None])[-1]), open(d + '/spec', 'w'))
    w = 1 if big() else a.width if a else 1
    ran = together([[sys.executable, '-I', __file__, '_trial', d] for d in todo.values()], w, 6 if big() else 2 + -(-min(w, len(todo)) // 4), w)
    for (k, d), (st, said) in zip(todo.items(), ran):
        if st or not os.path.exists(d + '/result.json'): raise SystemExit('ladder: a trial did not end (%s): %s' % (d, said[-2000:]))
        v = know[k] = json.load(open(d + '/result.json'))
        put(CACHE + '/trial/%s.json' % k, json.dumps(v))
        if v['how'] in ('boot', 'silent'):                     # what a refused boot printed, and what the VMM and the judge said of it, stay beside its verdict
            for x in glob.glob(d + '/boot*.txt') + glob.glob(d + '/boot*.said') + glob.glob(d + '/boot*.edn'): put('%s/refused/%s/%s' % (CACHE, k, os.path.basename(x)), open(x, encoding='latin-1').read())
            say('trial: what the refused boot printed: cache/refused/%s' % k)
        if not final: shutil.rmtree(d, ignore_errors=True)
        elif big(): shutil.rmtree(d + '/out', ignore_errors=True)
    return [know[k] for k in ks]


def trial(objs, rt, a, final=None, trace=False): return trials([objs], rt, a, final, trace)[0]


def objtool_said(said):
    """Of the lines SAID in a link, objtool's warnings that a processor or an attacker would feel: a function reached by a pointer without its ENDBR (a fault under IBT), a
    return or an indirect branch beside the thunk that the configuration asks for. An object of a kernel with IBT is first read by objtool here, in vmlinux.o, and none of
    our references' own builds has a warning. The others are left in the log."""
    w = [re.sub(r'^.*?warning: objtool: ', '', l) for l in said if 'warning: objtool: ' in l]
    return [x[:240] for x in dict.fromkeys(w) if re.search(r'!ENDBR|without ENDBR|MITIGATION_\w+ build', x)]


def copy_tree(to):
    """TO: a copy of the reference's build tree that Kbuild takes for its own. The kernel's own commands name nothing of where they run; objtool's (tools/) do, and Kbuild
    builds a tool again whose command has changed, and with it every unit: there the copy's path stands for the reference's, the files' times kept."""
    subprocess.run(['cp', '-a', '--reflink=auto', REF + '/.', to], check=True)
    for w, _, fs in os.walk(to + '/tools'):
        for f in (w + '/' + x for x in fs if re.fullmatch(r'\..*\.(cmd|d)', x)):
            b, s = open(f, 'rb').read(), os.stat(f)
            if REF.encode() in b:
                open(f, 'wb').write(b.replace(REF.encode(), to.encode())); os.utime(f, ns=(s.st_atime_ns, s.st_mtime_ns))
    return to


def _trial(d):
    """In a process of its own: a copy of the reference's tree, D/out, takes the objects and what the link writes."""
    global REF
    s = json.load(open(d + '/spec'))
    res = lambda **kw: json.dump(kw, open(d + '/result.json', 'w'))
    tus()                                                      # read before the tree changes under it
    low, REF = REF, copy_tree(d + '/out')
    place = {}
    host = next((i for i in sorted(s['objs']) if i not in k3.PI), None)
    for i, o in s['objs'].items():
        to = place[tus()[i][2]] = os.path.join(REF, tus()[i][2])
        if i == host and s['rt']:
            subprocess.run(['ld', '-m', 'elf_x86_64', '-r', '-z', 'noexecstack', '-o', to, o, s['rt']], check=True)
            with open(os.path.join(REF, '.joined'), 'w') as f: f.write('%s\t%s\n' % (tus()[i][2], os.path.abspath(o)))      # (bin/lib/units_of.py: the runtime is of no unit)
        else: shutil.copyfile(o, to)
    if s['final'] and s['final'].get('anew'): os.utime(os.path.join(REF, tus()[s['final']['anew']][2]))
    k1.WORK = d
    var, env, knobs = build_env()
    with open(d + '/log', 'w') as log:
        st = subprocess.run(['make', '-C', k3.SRC, 'O=' + REF, 'ARCH=x86_64', '-j8' if big() else '-j2'] + var + shlex.split(env.get('KD_HOSTFLAGS', '')) + ['bzImage'], env=env, stdout=log,
                            stderr=subprocess.STDOUT).returncode
    said, units = open(d + '/log').read().splitlines(), {t[2] for t in tus().values()} - {'init/version.o', 'init/version-timestamp.o'}
    again = [w[1] for w in (l.split() for l in said if re.match(r'\s+(CC|AS)\s', l)) if w[1] in units]
    if st or again:
        e = [l for l in said if re.search(r'undefined reference|multiple definition|rror:', l)] or said[-5:]
        res(ok=False, how='link', why=['Kbuild compiled the C again for ' + ' '.join(again)] if again else [re.sub(r'^\S*?ld: ', '', x)[:240] for x in dict.fromkeys(e)][:6]); return 0
    if o := objtool_said(said):
        res(ok=False, how='link', why=['objtool warns of what the C has not: %d: %s' % (len(o), x) if x == o[0] else x for x in o[:6]]); return 0
    img = REF + '/arch/x86/boot/bzImage'
    k1.BUILD, k1.REF, build = REF, REF, d + '/build.edn'
    if s['final']: final_record(s, d, low, build)
    else: k1.build_record(build)
    # the build's record as k1 writes it names K0's fragment: this reference's own
    b, own = open(build).read().replace(json.dumps(os.path.relpath(REF, k1.KD)), json.dumps(os.path.relpath(low, k1.KD)), 1), re.search(r':fragment "[^"]*" :fragment-sha256 "\w+"', open('%s/ref/build-%s.edn' % (REPO, WHICH)).read())[0]
    open(build, 'w').write(re.sub(r':fragment "[^"]*" :fragment-sha256 "\w+"', lambda _: own, re.sub(r':knobs \{.*?\}', lambda _: knobs + (' :entropy-sha256 "%s"' % s['entropy'] if s.get('entropy') else ' :entropy "%s"' % NO_ENTROPY), b, count=1), count=1))
    v, why = {}, None
    for line in s['lines']:
        n = '%s/boot%s' % (d, line and '-' + line)
        # three times what the reference's own boot took, 5 s at least; one that fails is booted once more, with the time a crowded host may need
        slow = max(1, os.getloadavg()[0] / os.cpu_count())
        base = max(5, 3 * int(re.search(r':elapsed-ns (\d+)', open('%s/ref/boot-%s.edn' % (REPO, WHICH)).read())[1]) / 1e9)
        for t in base * slow, 2.4 * base * slow:
            why = boot(s, img, n, line, build, t)
            if not why: break
            v.setdefault('fails', []).append((line, why))
        if why: break
        if v.get('fails'): v['unstable'] = True
    if not why: res(ok=True, how='pass', why=['unstable: one boot of two failed: ' + v['fails'][0][1][0]] if v.get('unstable') else [], image=sha(img), final=bool(s['final']))
    else:
        t = open(n + '.txt', 'rb').read()
        silent = J.edn_field(open(n + '.edn').read(), 'stop') not in J.STOPS
        res(ok=False, how='silent' if silent else 'boot', line=line, traced=s['trace'], why=why[:4] + (last(s, d, img, line) if silent and s['trace'] else []) + [x[:160] for x in re.findall(
            r'(?m)^(?:BUG: |Oops|RIP: |Kernel panic|WARNING: ).*', t.decode('latin-1')) if 'No working init' not in x][:4])
    if s['final'] and not why: entered(s, d)
    if s['final']:
        for f in 'arch/x86/boot/bzImage', 'System.map', 'vmlinux': shutil.copyfile(os.path.join(REF, f), d + '/' + os.path.basename(f))
        # with IBT objtool has run over vmlinux.o, so bin/compare links from there: what that link takes
        os.makedirs(d + '/link')
        if re.search(r'(?m)^CONFIG_X86_KERNEL_IBT=y$', open(REF + '/.config').read()):
            for f in [REF + '/' + x for x in ('vmlinux.o', '.vmlinux.export.o', 'init/version-timestamp.o')] + glob.glob(REF + '/.tmp_vmlinux*.btf.o'):
                os.link(f, d + '/link/' + os.path.basename(f))      # (a second name, and not a second gigabyte)
    return 0


def entered(s, d):
    """One more boot of the recorded kernel, at the reference's first command line, that stops at the first entry of each function (bin/lib/entries.py): D/entered.tsv, a line for each
    function of the Rust units' objects in the image, rust, c (the shim's) or core (Rust's own library), by the name the C gives it, and whether this boot enters it (unwatched: it cannot be told). The boot is
    judged as the others are."""
    import k3_exec
    cmd, ref, more, _ = s['lines']['']
    for n in 1, 2:
        for x in glob.glob(d + '/entered*'): os.remove(x)
        p = subprocess.run([sys.executable, '-IB', REPO + '/bin/lib/entries.py', REF, d + '/entered', '%s/%s' % (REPO, ref), cmd, *([] if memory() == '128' else ['-mem', memory()]), *more],
                           capture_output=True, text=True, env=dict(os.environ, ENTRIES_BUILD=os.path.abspath(d + '/build.edn')))
        open(d + '/entered.said', 'w').write(p.stdout + p.stderr)
        if not p.returncode: break
        # a refused count: what it printed, its record and the judge's words stay, as a refused trial's do, and it is counted once more
        to = '%s/refused/%s' % (CACHE, os.path.basename(d)[2:]); os.makedirs(to, exist_ok=True)
        for x in 'txt', 'edn', 'said':
            if os.path.exists('%s/entered.%s' % (d, x)): shutil.copyfile('%s/entered.%s' % (d, x), '%s/entered-%d.%s' % (to, n, x))
        with open(d + '/count-refused', 'a') as f: f.write('count %d (cache/refused/%s): %s\n' % (n, os.path.basename(to), ' | '.join(l for l in (p.stdout + p.stderr).splitlines() if not re.match(r'entries: \d+ of', l))[:900]))
    else: return
    ran, blind = ({int(l, 16) for l in open(d + x)} for x in ('/entered', '/entered.unwatched'))
    unit = {tus()[i][2]: i for i in s['objs']}
    rust = {i: {l.split()[-1] for l in subprocess.run(['nm', '--defined-only', o + '.rust'], capture_output=True, text=True, check=True).stdout.splitlines()} for i, o in s['objs'].items()}
    own = {i: {l.split('\t')[0] for l in open(o + '.names')} if os.path.exists(o + '.names') else set() for i, o in s['objs'].items()}     # the static ones under C's names (with_c_names)
    with open(d + '/entered.tsv', 'w') as f:
        for a, (name, size, m) in sorted(k3_exec.Image(REF).funcs.items()):
            if m in unit:
                kind = 'rust' if re.sub('^__pi_', '', name) in rust[unit[m]] else 'core' if name.startswith('_R') else 'c'
                # (two units' static functions are not named in a record, only counted)
                hide = unit[m] in HIDDEN and (kind == 'c' or name.startswith('_R') or name in own[unit[m]])
                f.write('\t'.join((unit[m], '-' if hide else checks.own(name), kind, str(size), 'entered' if a in ran else 'unwatched' if a in blind else '-')) + '\n')


def boot(s, img, n, line, build, limit):
    """One boot at the command line named: N.txt, N.edn (K0's records' shape) and the judge's word: what is wrong, [] when nothing is."""
    cmd, ref, more, said_of = s['lines'][line]
    f = s['final']
    rec = lambda x: 'results/k4/%s' % x if f else x
    after = n + '.after.img' if '-disk' in more else None      # the disk as the boot left it
    if after: more = [*more, '-disk-out', after]
    # (a boot with a clock prints the time of day: the judge asks when it began)
    if '-rtc' in more: said_of += '\n :started "%d.%09d"' % divmod(time.time_ns(), 10**9)
    with open(n + '.txt', 'wb') as o:
        r = subprocess.run([s['kdvmm'][0], '-mem', memory(), '-timeout', '%dms' % (1000 * limit), '-cmdline', cmd, *more, img], stdout=o, stderr=subprocess.PIPE, text=True)
    e, t = r.stderr, open(n + '.txt', 'rb').read()
    unclean = None
    if after:
        k = subprocess.run(['e2fsck', '-fn', after], capture_output=True, text=True) if os.path.exists(after) else None
        if k is None or k.returncode: unclean, said_of = 'the disk is not clean after the boot: %s' % ((k.stdout.strip().split('\n') or [''])[0][:160] if k else 'none was left'), said_of.replace('clean, by', 'NOT clean, by')
        if k: os.unlink(after)
    m = lambda p, dflt: (re.search(p, e, re.M) or [None, dflt])[1]
    cpu = [l.split(':', 1)[1].strip() for l in open('/proc/cpuinfo') if l.startswith('model name')][0]
    name = f and f['name'] + (line and '-' + line)
    with open(n + '.edn', 'w') as o:
        if f: o.write(";; K4's boot record (bin/ladder batch): the VMM's run of the build results/k4/build-%s.edn.\n" % f['name'])
        o.write('{:tree %s :boot 1 :build %s :transcript %s\n' % (q('k4/%s' % (f['name'] if f else 'trial')), q(rec('build-%s.edn' % f['name']) if f else build), q(rec(name + '.txt') if f else n + '.txt')))
        o.write(' :bzImage-sha256 %s\n :vmm {:source "vmm/" :build %s}\n :cmdline %s :mem-mib %s\n' % (q(sha(img)), q(' '.join(s['kdvmm'][1:])), q(cmd) + said_of, memory()))
        o.write(' :stop %s :elapsed-ns %s :exits {%s}\n' % (q(m(r'^kdvmm: ([^;]*);', 'none')), m(r'; elapsed_ns (\d+);', '0'), re.sub(r'(\d+):(\d+)', r'\1 \2', m(r'; exits map\[(.*)\]$', ''))))
        o.write(' :lines %d :bytes %d :sha256 %s\n :host {:cpu %s :kernel %s}}\n' % (t.count(b'\n'), len(t), q(hashlib.sha256(t).hexdigest()), q(cpu), q(os.uname().release)))
    # the judge's own reading, with the build record beside the transcript (a trial's is no file of the repository)
    J_open = lambda: J.Side(n + '.txt', boot_edn=n + '.judge.edn', label='the trial')
    open(n + '.judge.edn', 'w').write(re.sub(r':build "[^"]*" :transcript', lambda _: ':build %s :transcript' % q(build), open(n + '.edn').read(), count=1))
    root = os.path.dirname(n) + '/pin'
    if not os.path.exists(root): os.symlink(REPO + '/pin', root)
    said = []
    want = J.Side(REPO + '/%s.txt' % ref)
    ok, summary, first = J.judge(want, J_open(), J.classes_of(want), out=said.append)
    os.remove(n + '.judge.edn')
    open(n + '.said', 'w').write(summary)
    if ok: return [unclean] if unclean else []
    stop = m(r'^kdvmm: ([^;]*);', 'none')
    r = [summary.split(': ', 1)[1]] + [x.strip()[:240] for x in said if 'the boot stopped at' not in x and 'the last line is not' not in x]
    if stop not in J.STOPS:
        near = lambda x: '+'.join([plain(y) for y in k3.where(REF, int(x, 16)).split(' = ')[-1].split('+')])
        rip = m(r' at rip 0x([0-9a-f]+)', '')
        st = [near(x) for x in re.findall(r'0x([0-9a-f]+)', m(r'stack \[([^\]]*)\]', ''))]
        txt = lambda x: re.match(r'\w+\+0x[1-9a-f]', x)
        r.insert(1, 'stopped: %s%s%s' % (re.sub(r' at rip.*', '', stop), ' in ' + near(rip) if len(rip) > 8 else '', '; the stack names ' + ', '.join([x for x in dict.fromkeys(st) if txt(x)][:8]) if st else ''))
    return r


def plain(n):
    """A Rust symbol's own name, the last part of its mangled one."""
    m = re.match(r'_R.*?(\d+)_?([A-Za-z_]\w*)$', n)
    while m and int(m[1]) != len(m[2]):
        m = re.match(r'.*?(\d+)_?([A-Za-z_]\w*)$', m[2])
    return m[2] if m else n


def last(s, d, img, line):
    """For a kernel that died silent: its functions in the order of their first runs, the last ones named (kdvmm -trace)."""
    import k3_exec
    try:
        im = k3_exec.Image(REF)
        pat = im.patched()
        hit = lambda a: any(x <= a < y for x, y in pat)
        with open(d + '/trace', 'w') as f:
            f.write('%x\n' % im.sym['startup_64'])
            for a in sorted(im.funcs):
                if a != im.sym['startup_64'] and not hit(a): f.write('%x %s\n' % (a, im.at(a, 1).hex()))
        cmd, _, more, _ = s['lines'][line]
        subprocess.run([s['kdvmm'][0], '-mem', memory(), '-timeout', '8s', '-cmdline', cmd, '-trace', d + '/trace', '-hits', d + '/hits', *more, img], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        h = [im.funcs[int(x, 16)][0] for x in open(d + '/hits').read().split('\n') if re.fullmatch(r'[0-9a-f]{16}', x)]
        # what a kernel does of itself once it has given up says nothing
        end = next((k for k, x in enumerate(h) if x in ('vpanic', 'panic', 'die', 'exc_page_fault', 'exc_general_protection', 'exc_invalid_op', 'early_fixup_exception')), None)
        w = [plain(x) for x in (h if end is None else h[:end + 1])]
        return ['the last functions first entered%s: %s' % (', up to its panic or fault' if end is not None else '', ', '.join(w[-7:]))] if h else ['no function of the kernel proper was entered']
    except (SystemExit, Exception) as e: return ['no trace of it: %s' % str(e)[:120]]


def final_record(s, d, low, build):
    """The batch's build record: k1's facts, and whose code each unit's functions are (k3.record), read from the lower tree."""
    f = s['final']
    os.makedirs(d + '/k3'); os.symlink(REF, d + '/k3/' + f['name'])
    ids = [i for i in f['units'] if i in s['objs']]
    k3.K3, k3.REF = d + '/k3', low
    k3.build_facts(REF, f['name'], ids, s['objs'], {i: k3.by(s['objs'][i] + '.by') for i in ids})
    if k3.record(f['name'], build, f['name']) is None: raise SystemExit('ladder: no record of the build')
    t = open(build).read()
    t = t[t.index('{:tree'):].replace(':tree "k3/', ':tree "k4/', 1)
    open(build, 'w').write(";; K4's build record (bin/ladder batch): the reference build with the units of :rust replaced by their Rust (c2r, rustc), relinked\n;; by Kbuild: the facts of the build, none of its products.\n" + t)


# ------------------------------------------------------------------------------------------------------------- the search

def search(all_, fails, width):
    """The sets of ALL_ that fail by themselves, each with nothing in it to leave out. ALL_ fails; FAILS takes a list of sets and says of each.
    Every failing set is cut in WIDTH parts at once, all of a level together; where no part fails alone, the set is reduced as a whole."""
    found, level = [], [list(all_)]
    while level:
        cut = [(F, split(F, max(2, width // len(level)))) for F in level if len(F) > 1]
        found += [F for F in level if len(F) == 1]
        flat = [c for _, cs in cut for c in cs]
        v = dict(zip(map(tuple, flat), fails(flat))) if flat else {}
        level = []
        for F, cs in cut:
            bad = [c for c in cs if v[tuple(c)]]
            if bad: level += bad
            else: found.append(reduce_(F, fails, width))
    return found


def split(F, n):
    n = min(n, len(F))
    return [F[len(F) * k // n:len(F) * (k + 1) // n] for k in range(n)]


def reduce_(F, fails, width):
    """One set that fails though its parts do not: each part left out in turn, finer and finer, until none can be."""
    n = 2
    while len(F) > 1:
        cs = split(F, n)
        less = [[x for x in F if x not in c] for c in map(set, cs)]
        v = fails(less)
        bad = next((l for l, x in zip(less, v) if x), None)
        if bad is not None: F, n = bad, max(2, n - 1)
        elif n >= len(F): return F
        else: n = min(len(F), max(2 * n, width))
    return F


def by_unit(objs, rt, a):
    def fails(sets):
        say('search: %d trials of %s units' % (len(sets), '/'.join(map(str, sorted({len(s) for s in sets})))))
        return [not v['ok'] for v in trials([{i: objs[i] for i in s} for s in sets], rt, a)]
    return search(sorted(objs), fails, a.width)


def by_function(i, pr, others, a):
    """The unit I's functions and objects that fail, with OTHERS ({unit: object}) as they are: (a list of sets, what is to say)."""
    import ladder_fn as F
    d, p = '%s/fn-%s' % (RUN, i), pr[i]
    os.makedirs(d)
    text(i, d + '/unit.i')
    try: u = F.Unit(i, '%s/%s.rs' % (p, i), '%s/%s.shim.c' % (p, i), '%s/%s.fns.tsv' % (p, i), d + '/unit.i', d + '/u')
    except F.No as e: return [], 'not by function: %s' % e
    try: rt = runtime(u.parts + list(others.values()), d + '/rt')
    except subprocess.CalledProcessError as e: return [], 'not by function: the runtime\'s object: %s' % e
    n = [0]
    def fails(sets):
        say('search: %s: %d trials of %s of its %d functions and %d objects' % (i, len(sets), '/'.join(map(str, sorted({len(s) for s in sets}))), len(u.fns), len(u.objs)))
        os_ = []
        for s in sets: n[0] += 1; os_.append(u.link(s, '%s/%d.o' % (d, n[0])))
        u.said = trials([dict(others, **{i: o}) for o in os_], rt, a)
        return [not v['ok'] for v in u.said]
    note = 'state kept twice, not judged: %s; ' % ' '.join(u.apart[:6]) if u.apart else ''
    whole, none = fails([u.items, []])
    if none: return [], note + 'every function and object from the C, it still fails (%s): the fault is in what the Rust alone holds, a table entry, a string, file-scope assembler, or in the shim' % '; '.join(u.said[1]['why'][:2])
    if not whole: return [], note + 'with its functions opaque to each other it boots: the fault shows only where rustc inlines or folds one into another'
    r = search(u.items, fails, a.width)
    return r, note + '%d functions and %d objects apart; only with their callers: what gcc or c2r inlines always' % (len(u.fns), len(u.objs))


# ------------------------------------------------------------------------------------------------------------- the batch

def batches():
    r = collections.OrderedDict()
    for l in open(REPO + '/plan/batches.tsv'):
        p = l.rstrip('\n').split('\t')
        if l[0] != '#' and p[0] in tus(): r[p[0]] = p
    for i in tus(): r.setdefault(i, [i, 'more in ' + WHICH, '?'])      # a unit K0 does not have
    return r


def ids_of(args):
    r = []
    for x in args:
        if x[0] == '@': r += open(x[1:]).read().split()
        elif x[0] == '+':
            b = [i for i, p in batches().items() if p[1] == x[1:]]
            if not b: raise SystemExit('ladder: no batch %s in plan/batches.tsv' % x[1:])
            r += b
        else: r.append(x)
    r = list(dict.fromkeys(r))
    for i in r:
        if i not in tus(): raise SystemExit('ladder: no unit %s' % i)
    return r


def planted(spec, pr):
    """The print of a unit with a fault in it: ({unit: a directory}, the function or object, what)."""
    i, _, n = spec.partition(':')
    p, d = pr[i], '%s/plant-%s' % (RUN, i)
    shutil.copytree(p, d)
    t = open(CRATE.text(i) if CRATE else '%s/%s.rs' % (p, i)).read()
    if n:
        import k3_harness as h
        fns = [r[0] for r in (l.split('\t') for l in open('%s/%s.fns.tsv' % (p, i))) if r[1] in 'SVU' and re.search(r'(?m)^[^#\n]*\bfn (?:r#)?%s\(' % r[0], t)]
        own = {x for x in k3.syms(os.path.join(REF, tus()[i][2]))[0]}
        L_, _ = h.edits(t, [f for f in fns if f in own], int(n), 1)
        f, line, what, new = L_[int(n) - 1]
        what = '%s, line %d: %s' % (f, line, what)
    else:
        new, f = k3.mutated(i, t)
        what = '%s: the boot\'s mutant' % f
    if CRATE:                       # (the fault is in the short text; the whole one says that it is another than the printed)
        open('%s/%s.short.rs' % (d, i), 'w').write(new); new = open('%s/%s.rs' % (p, i)).read() + '// planted\n'
    open('%s/%s.rs' % (d, i), 'w').write(new)
    open(d + '/planted', 'w').write(what)
    return {i: d}, f, what


def modules_of(objs, a):
    """--to ko: the modules that the units OBJS are of, each joined of these and, where the batch lacks a unit, of C's object, which is told (ladder_mod.build): LADDER/ko/BATCH/MODULE.ko."""
    of = ladder_mod.tus(REPO, WHICH, REF)
    if x := [i for i in objs if i not in of]: raise SystemExit('ladder: --to ko: no unit of a module: ' + ' '.join(x))
    if os.path.exists(f := '%s/ko/%s/objects.tsv' % (L, a.name)): os.remove(f)
    for m in dict.fromkeys(of[i][5] for i in objs):
        mine, name = {i: o for i, o in objs.items() if of[i][5] == m}, os.path.basename(m)
        d, to = '%s/ko-%s' % (RUN, name), '%s/ko/%s' % (L, a.name); os.makedirs(d); os.makedirs(to, exist_ok=True)
        at = {i.replace('__', '/') + '.o': o for i, o in mine.items()}
        # (the runtime, a copy a module, holds what of core the units ask for; units that ask for nothing go without it)
        got = [k3.syms(o) for o in mine.values()]
        asks = {u for _, un in got for u in un if u.startswith('_R')} - {n for de, _ in got for n in de}
        said, post = ladder_mod.build(REPO, WHICH, REF, m, d, at, runtime(list(mine.values()), RUN + '/rt-' + name) if asks else hardened.lay(mine.values(), RUN + '/pieces-' + name + '.o'))
        for x in '.ko', '.log', '.o', '.mod.c':
            f = '%s/%s%s' % (os.path.join(d, os.path.dirname(m)) if x in ('.o', '.mod.c') else d, name, x); shutil.copyfile(f, '%s/%s%s' % (to, name, x))
        with open(to + '/objects.tsv', 'a') as f: f.writelines('\t'.join((i, of[i][2], '-', o, '-', name)) + '\n' for i, o in mine.items())          # (as `swap` lists a kernel's, and the module)
        c = [i for i in of if of[i][5] == m and i not in mine]
        say('ko: %s: %d units in Rust, %d in C%s; %d bytes, %s' % (m, len(mine), len(c), ': ' + ' '.join(c) if c else '', os.path.getsize('%s/%s.ko' % (to, name)), sha('%s/%s.ko' % (to, name))[:16]))
        for w, t in ('objtool', said), ('modpost', post):
            if t.strip(): say('ko: %s: %s says %d lines: %s' % (m, w, t.count('\n'), ' | '.join(t.splitlines()[:12])[:2500]))


def ko_control(only):
    """The join's own control: from C's objects alone ladder_mod.build gives each module's very bytes, stripped of debugging; ONLY: these modules' names, all without."""
    bad = 0
    for m, tree in ladder_mod.modules(REPO, WHICH, REF):
        name = os.path.basename(m); d = '%s/koc-%s' % (RUN, name)
        if only and name not in only: continue
        os.makedirs(d); ladder_mod.build(REPO, WHICH, REF, m, d, {})
        subprocess.run(['strip', '-g', '-o', d + '/c', '%s/%s.ko' % (tree, m)], check=True)
        same = sha(d + '/c') == sha('%s/%s.ko' % (d, name)); bad += not same
        say('ko-control: %s: %s' % (m, 'the bytes of C\'s' if same else 'NOT the bytes of C\'s')); shutil.rmtree(d)
    return int(bool(bad))


def batch(a):
    global CRATE, LINK_ONLY
    LINK_ONLY = a.to == 'link'
    if a.crate: os.environ.update(SC.SWITCHES)          # (they are in a print's key)
    ids, state, t0 = ids_of(a.ids), {}, clock()
    a.from_base = [i for i in base_rows() if i not in ids] if a.base else []
    ids = a.from_base + ids
    if not ids: raise SystemExit('ladder: batch: no unit')
    os.makedirs(RUN, exist_ok=True)
    if a.to == 'text':
        no = {i: w for i, (_, w) in own_texts(ids, texts(ids), a).items() if w}
        say('text: %d of %d units%s' % (len(ids) - len(no), len(ids), ''.join('; %s: %s' % x for x in no.items())))
        return 1 if no else 0
    pr = prints(ids, a)
    foreign = False
    for i in ids:
        f = pr[i] + '/print.json'
        if not os.path.exists(f): state[i] = ('no print', 'the process ended before it', '-'); continue
        m = json.load(open(f))
        foreign |= m['foreign']
        if m['status'] != 'ok':
            state[i] = ('refused', ', '.join('%s %d' % x for x in sorted(m['why'].items(), key=lambda x: -x[1])) or '%s: %s' % (m['status'], m['message']), m['c2r'])
        else: state[i] = ('printed', '%d functions in Rust, %d in C' % (m['rust'], m['c']), m['c2r'])
    ok = [i for i in ids if state[i][0] == 'printed']
    say('print: %d of %d units printed%s' % (len(ok), len(ids), ''.join('; %s: %s' % (i, state[i][1]) for i in ids if i not in ok)[:1500]))
    if a.crate and a.to != 'print' and ok:
        try: CRATE = crate(ok, pr, a)
        except SystemExit as e:
            if a.crate_plant != 'field' or 'rustc refuses the crate' not in str(e): raise
            say('control: planted field; rustc refuses the crate by an assertion: ' + ('as it must be' if (good := 'assertion failed' in str(e)) else 'NOT THE SAME: ' + str(e)[:600])); return 0 if good else 1
    faults, whats = {}, {}
    for x in a.plant:
        d, f, what = planted(x, pr); pr = dict(pr, **d); faults[x.partition(':')[0]] = f; whats[x.partition(':')[0]] = what if x.partition(':')[0] not in HIDDEN else '-'
        say('planted in %s: %s' % (x.partition(':')[0], what))
    if a.to != 'print':
        # (a trap left is looked for in the whole text's object, which speaks for the linked one only where the two are the same code)
        if CRATE and not a.crate_check and any(int(json.load(open(pr[i] + '/print.json')).get('traps') or 0) for i in ok): say('crate-check: made, for c2r left traps in these texts'); a.crate_check = True
        same = not (a.crate_check and CRATE) or crate_check(ok, pr, a)
        if a.crate_plant:
            good = not same and (a.crate_plant == 'told' or a.differ == [a.planted_in])
            say('control: planted %s; the check %s: %s' % (a.crate_plant, 'names ' + ' '.join(a.differ) if not same else 'sees nothing', 'as it must be' if good else 'NOT THE SAME'))
            return 0 if good else 1
        if not same: raise SystemExit('ladder: the crate\'s objects are not the whole texts\'')
        os_ = objects(ok, pr)
        shim = [i for i, (d, why) in os_.items() if not why and os.path.exists('%s/%s.o.shim.c' % (d, i))]
        with cf.ThreadPoolExecutor(4) as p:
            for i, x in zip(shim, p.map(lambda i: k3.nameless(i, '%s/%s.o.shim.c' % (os_[i][0], i)), shim)):
                if x: os_[i] = (os_[i][0], 'does not link: a type that the shim names in a parameter list and nothing before it defines: ' + ', '.join(x))
        if shim: say('shims: %d, their types looked at' % len(shim))
        copy = {i: checks.compared(os.path.join(REF, tus()[i][2]), '%s/%s.o' % (d, i)) for i, (d, why) in os_.items() if not why}
        for i in [i for i, x in copy.items() if checks.too_many(x)]:
            if no := copies_kept(i, '%s/%s.rs' % (pr[i], i), checks.too_many(copy[i])):
                os_[i] = (os_[i][0], 'does not link: __check_object_size asked where gcc does not ask it, and a good copy can stop the kernel: %s; %s' % (', '.join(checks.too_many(copy[i])), no))
        for i in [i for i, (d, why) in os_.items() if not why]:
            if t := [x for x in checks.tables(os.path.join(REF, tus()[i][2]), '%s/%s.o' % (os_[i][0], i)) if not shape_kept(i, *x)]:
                os_[i] = (os_[i][0], 'does not link: a table the kernel walks is of another shape (size by alignment, C and Rust): ' + ', '.join('%s %s, %s' % x for x in t))
            elif t := checks.higher(os.path.join(REF, tus()[i][2]), '%s/%s.o' % (os_[i][0], i)):
                os_[i] = (os_[i][0], 'does not link: a variable is aligned higher than in C, whose own attribute goes below its type\'s: ' + ', '.join('%s by %d, %d' % x for x in t))
            elif t := checks.outside('%s/%s.o' % (os_[i][0], i)):
                os_[i] = (os_[i][0], 'does not link: code of a section that nothing may leave calls what the translation added and put elsewhere: ' + ', '.join('%s calls %s, in %s' % x for x in t))
        # (only where c2r says that it left one: the panics of a -fPIC unit are the same words)
        trap = traps([i for i, (d, why) in os_.items() if not why and int(json.load(open(pr[i] + '/print.json')).get('traps') or 0)], pr)
        for i in [i for i, (d, why) in os_.items() if not why]:
            if f := trap.get(i):
                at = '%d in %s' % (len(f), ', '.join('%s %d' % x for x in sorted(collections.Counter(f).items())))
                if no := allowed(i, pr[i], f): os_[i] = (os_[i][0], 'does not link: traps in the object where an assertion\'s call was left out, which gcc proved dead and rustc did not: %s; %s' % (at, no))
                else: say('traps that stay in %s, which no call comes to (plan/traps-kept.tsv): %s' % (i, at))
        n = collections.Counter(w for x in copy.values() for _, _, w in x)
        if n: say('checks of a copy, by function: ' + ', '.join('%d %s' % (n[w], {'constant': 'of a constant size, which C exempts', 'asked': 'of a constant size, which gcc asks too', 'more': 'in the Rust alone', 'fewer': 'in C alone'}[w]) for w in n))
        for i, (d, why) in os_.items():
            state[i] = (('does not link' if why.startswith('does not link') else 'refused by ' + why.split()[0]) if why else 'compiles', re.sub(r'^does not link: ', '', why or state[i][1]), state[i][2])
        ok = [i for i in ok if state[i][0] == 'compiles']
        say('objects: %d of %d compile and name nothing the kernel lacks (%s)%s' % (len(ok), len(os_), took(t0), ''.join('; %s: %s: %s' % ((i,) + state[i][:2]) for i in os_ if i not in ok)[:1500]))
        gone = names_of({i: '%s/%s.o' % (os_[i][0], i) for i in ok})
        for i, x, c in gone:                                                            # (a cause that was read and found to change what the unit does)
            if c.startswith('WRONG'): state[i] = ('does not link', 'its Rust does another thing than the C, by %s: %s' % (x, c), state[i][2])
        if x := [i for i in ok if state[i][0] != 'compiles']: say('REFUSED, for the names say that they do another thing than the C: ' + ' '.join(x)); ok = [i for i in ok if i not in x]
        less = less_of({i: '%s/%s.o' % (os_[i][0], i) for i in ok})
        for i, w in {x[0]: x[5] for x in sorted(less, key=lambda x: x[5] == 'less') if x[5] in ('less', 'not read')}.items():
            state[i] = (state[i][0], state[i][1] + '; in part: a run-time size check fewer than gcc\'s' + (', not read' if w != 'less' else ''), state[i][2])
        for i in dict.fromkeys(x[0] for x in gone if x[2].startswith('not explained')): state[i] = (state[i][0], state[i][1] + '; in part: names of gcc\'s object and of the Rust\'s not read', state[i][2])
        more = [i for i in ok if checks.too_many(copy.get(i) or [])]
        for i in more: state[i] = (state[i][0], state[i][1] + '; a check of a copy more than gcc\'s: ' + ', '.join(checks.too_many(copy[i])), state[i][2])
        ends = {i: e for i in ok if (e := checks.panics('%s/%s.o' % (os_[i][0], i)))}
        for i, e in ends.items(): state[i] = (state[i][0], state[i][1] + '; panics of core\'s called from a section that nothing may leave, at %d places: %s' % (sum(e.values()), ', '.join('%s %s %d' % (*x, n) for x, n in sorted(e.items()))), state[i][2])
        if ends: say('panics of core\'s called from .noinstr.text and its like, at %d places in %d units: %s' % (sum(sum(e.values()) for e in ends.values()), len(ends), ' '.join('%s %d' % (i, sum(e.values())) for i, e in sorted(ends.items()))))
        if more: say('a check of a copy more than gcc\'s, each read (plan/copies-kept.tsv), in %d units: %s' % (len(more), ' '.join(more)))
    good = found = None
    if a.to in ('ko', 'link', 'boot') and ok:
        with cf.ThreadPoolExecutor(8) as p: objs = dict(zip(ok, p.map(lambda i: with_c_names(i, os_[i][0]), ok)))
        if two := names_once(objs):
            for i, w in two.items(): state[i] = ('does not link', w, state[i][2]); del objs[i]
            say('REFUSED, for a place has two names: ' + '; '.join('%s: %s' % x for x in sorted(two.items()))[:1500])
        if off := tables_off(objs):
            for i, w in off.items(): state[i] = ('does not link', 'a table in another order than C\'s: ' + w[:300], state[i][2]); del objs[i]
            say('REFUSED, for a table is not as in C: ' + '; '.join('%s: %s' % (i, 'yes' if i in HIDDEN else w[:200]) for i, w in sorted(off.items()))[:1500])
        own_names(objs, pr)
        if a.to == 'ko': modules_of(objs, a)
        else: good, found = judged(ids, objs, pr, state, a)
    if a.plant and a.to == 'ko': return 0          # (the modules with the fault stand in LADDER/ko/NAME; whether a boot shows it is bin/boot-ko's to say)
    if a.plant:
        show = lambda d: '; '.join('%s %s' % (u, '+'.join(x)) for u, xs in sorted(d.items()) for x in xs) or 'nothing'
        want = {u: [[f]] for u, f in faults.items()}
        say('control: planted %s; found %s: %s (%s)' % (show(want), show(found or {}), 'as it must be' if found == want else 'NOT THE SAME', took(t0)))
        v = trial(objs, runtime(objs.values(), RUN + '/rt'), a) if a.compare and a.to == 'boot' and len(ok) == len(ids) else None
        if v and not v['ok'] and v['how'] != 'link' and len(whats) == 1:
            fault_lines([[WHICH, str(len(objs)), i, w, 'found', '-', '-', '-', '-', k3.c2r_at()[:10], time.strftime('%Y-%m-%dT%H:%MZ', time.gmtime())] for i, w in whats.items()])
        if v and v['ok'] and not found: return 0 if fault_compared(a, objs, pr, os_, whats) else 1
        return 0 if found == want else 1
    left = {i: left_in_c(i, pr[i]) for i in ids}
    if any(left.values()): say('not in Rust, by cause (functions, units, units it alone holds back):\n' + '\n'.join('  %-40s %4d %4d %4d' % x for x in LT.by_cause(left)))
    old = sorted({w for x in state.values() if re.match('[0-9a-f]{7}', x[2]) for w in LT.lacks(x[2])})      # (a unit with no print has no c2r's commit)
    if old: say('a rehearsal, no unit counts by it: the c2r of these prints lacks ' + '; '.join(old))
    if foreign: say('a print of another version\'s text among them: nothing recorded')
    else: write(a, ids, state, good, left, {i: sha('%s/%s.rs' % (pr[i], i)) if os.path.exists('%s/%s.rs' % (pr[i], i)) else '-' for i in ids}, pr, gone if a.to != 'print' else [], less if a.to != 'print' else [], copy if a.to != 'print' else {}, os_ if a.to != 'print' else {})
    if good and not foreign: listed_objects(a.name, [(i, os.path.join(REF, tus()[i][2]), '%s/%s.o' % (os_[i][0], i), objs[i], '%s/%s.rs' % (pr[i], i)) for i in ids if state[i][0] == 'boots'])
    differs = compared(a.name, ['%s/%s.rs' % (pr[i], i) for i in ids if state[i][0] == 'boots'], good + '/out') if good and not foreign and (a.compare or not big()) else False
    if good and big() and not a.compare: say('compare: not run: of this kernel it takes a ticket of 8 GiB and minutes (--compare, or bin/compare by itself)')
    c = collections.Counter(s[0] for s in state.values())
    say('batch %s: %s (%s)' % (a.name, ', '.join('%d %s' % (n, s) for s, n in c.most_common()), took(t0)))
    return 1 if differs else 0 if c['boots'] == len(ids) or a.to != 'boot' and set(c) <= {'printed', 'compiles', 'links'} else 1


PASSES = 'the judge passes', 'one kernel links, not started'


def judged(ids, objs, pr, state, a):
    """The boots: all of OBJS, or what is left when the culprits are out. (the final trial's directory, {unit: its culprit functions})"""
    rt = runtime(objs.values(), RUN + '/rt')
    left, found = dict(objs), {}
    v = trial(left, rt, a, trace=True)
    say('all %d units: %s' % (len(left), PASSES[LINK_ONLY] if v['ok'] else '%s: %s' % (v['how'], ' | '.join(v['why'])[:1200])))
    while not v['ok'] and not a.no_search:
        sets = by_unit(left, rt, a)
        for s in sets:
            w = trial({i: left[i] for i in s}, rt, a, trace=True)
            say('culprit: %s: %s: %s' % (' with '.join(s), w['how'], ' | '.join(w['why'])[:1200]))
            for i in s if w['how'] != 'link' else []:
                fs, note = by_function(i, pr, {x: objs[x] for x in s if x != i}, a)
                found[i] = fs
                say('culprit: in %s: %s (%s)' % (i, '; '.join(' with '.join(x) for x in fs) or 'none by function', note))
            for i in s:
                fs = found.get(i)
                state[i] = ('does not link' if w['how'] == 'link' else 'fails the boot', '%s%s%s' % ('with %s; ' % ' '.join(x for x in s if x != i) if len(s) > 1 else '',
                            'by ' + '; '.join(' with '.join(x) for x in fs) + '; ' if fs else '', w['why'][0][:160]), state[i][2])
                left.pop(i, None)
        if not left: return None, found
        v = trial(left, rt, a)
        say('the %d others: %s' % (len(left), PASSES[LINK_ONLY] if v['ok'] else 'still %s: %s' % (v['how'], ' | '.join(v['why'])[:600])))
    if not v['ok']: return None, found
    if a.plant: return None, found
    if LINK_ONLY:
        for i in left: state[i] = ('links', state[i][1], state[i][2])
        return None, found
    v = trial(left, rt, a, final=dict(name=a.name, units=[i for i in ids if i in left]))
    if not v['ok']: say('the recorded boot fails: %s' % ' | '.join(v['why'])); return None, found
    for i in left: state[i] = ('boots', state[i][1], state[i][2])
    return '%s/t-%s' % (RUN, trial_key(left, rt)), found


def sizes_lost(ids, pr):
    """(how many of the units were printed by a c2r that tells it, [(unit, function, question, type)] of the sizes it lost in Rust); the numbers held to c2r's own."""
    n, r = 0, []
    for i in ids:
        try: k = json.load(open(pr[i] + '/print.json')).get('lost')
        except FileNotFoundError: k = None
        if k is None: continue
        n += 1
        f, g = '%s/%s.sizes.tsv' % (pr[i], i), '%s/%s.fns.tsv' % (pr[i], i)
        c = {l.split('\t')[0] for l in open(g) if l.split('\t')[1] == 'C'}
        L_ = [p for p in (l.rstrip('\n').split('\t') for l in open(f)) if p[-1] == 'lost' and p[0] not in c] if os.path.exists(f) else []
        if len(L_) != k: say('sizes lost: %s: c2r says %d, its list has %d: NOT THE SAME' % (i, k, len(L_)))
        r += [(i, '-' if i in HIDDEN else p[0], p[1], p[2]) for p in L_]
    return n, r


ORDERED = ('strcpy', 'strcat', 'strncpy', 'strncat', 'memmove')                       # (what these do where their two places overlap memcpy doesn't do)


def lost(ref, o):
    """[(name, cause or `not explained`)]: what gcc's object REF of a unit asks the kernel for and O, the unit's Rust with its shim, does not; a global gcc's defines and O does
    not is one too. And two that are no loss of a name, but may be one of meaning (a strcpy within one string that became a memcpy): `more:NAME`, what O alone asks for, and
    `fewer:NAME`, one of ORDERED that both ask for, at fewer calls in O. The causes known are plan/names-known.tsv's."""
    nm = lambda p, *a: {l.split()[-1] for l in subprocess.run(['nm', *a, p], capture_output=True, text=True, check=True).stdout.splitlines()}
    def calls(p):
        r = subprocess.run(['objdump', '-r', p], capture_output=True, text=True, check=True).stdout
        return collections.Counter(m[1] for m in re.finditer(r'(?m)^[0-9a-f]+ R_X86_64_PLT32\s+([\w.]+)', r))
    known = [l.rstrip('\n').split('\t') for l in open(REPO + '/plan/names-known.tsv') if l[0] != ';']
    ours, theirs, asked = nm(o), nm(ref), nm(o, '-u')
    why = lambda x: next((c for a, b, c, *u in known if re.fullmatch(a, x) and (not u or os.path.basename(o)[:-2] in u[0].split()) and (b == '-' or any(re.fullmatch(b, y) for y in ours))), 'not explained')
    a, b = calls(ref), calls(o); few = [x for x in ORDERED if x in ours and a[x] > b[x]]
    return ([(x, why(x)) for x in sorted(nm(ref, '-u') - ours)] + [(x, 'not explained: a global of the unit') for x in sorted(nm(ref, '-g', '-U') - ours)]
            + [('more:' + x, why('more:' + x)) for x in sorted(asked - theirs)] + [('fewer:' + x, why('fewer:' + x)) for x in few])


def names_of(objs):
    """The lines (unit, name, cause) of these objects, without the `more:` of a cause that holds for every unit, and a word on those nobody has explained."""
    of = ladder_mod.tus(REPO, WHICH, REF)          # (objtool's __pfx_NAME in C's object of a module of one unit: `unlinkable`)
    r = [(i, x, c) for i, o in objs.items() for x, c in lost(os.path.join(REF, tus()[i][2]), o) if not (i in of and x.startswith('__pfx_'))]
    every = {c for a, b, c, *u in (l.rstrip('\n').split('\t') for l in open(REPO + '/plan/names-known.tsv') if l[0] != ';') if not u}
    bad = [x for x in r if x[2].startswith(('not explained', 'WRONG'))]; gone = [x for x in r if ':' not in x[1]]; more = [x for x in r if x[1].startswith('more:')]
    say('names: gcc\'s objects ask for %d that the Rust of %d units does not%s; the Rust of %d for %d that gcc\'s do not; a call fewer that may overlap in %d' % (
        len(gone), len({x[0] for x in gone}), ', each of a known cause' if gone and not any(x in bad for x in gone) else '', len({x[0] for x in more}), len(more), len(r) - len(gone) - len(more)))
    if bad: say('names NOT EXPLAINED or WRONG, a call may be lost or another in its place: ' + '; '.join('%s %s' % x[:2] for x in bad))
    return [x for x in r if ':' not in x[1] or x[2] not in every]


def bare(x):
    """A record's row (unit, function, ..) without the function's name where the unit is one of HIDDEN; the count of all of a unit's functions stays."""
    return (x[0], '-') + tuple(x[2:]) if x[0] in HIDDEN and not x[1].startswith('all ') else tuple(x)


def less_of(objs):
    """[(unit, gcc's functions, check, places in gcc's object, in the Rust's, less | narrower | same | not read, the size that is missing or the cause)] of the run-time size checks
    these objects make at fewer places than gcc's; what they are is plan/checks-less.tsv's. A unit with a `less` is in part, whatever its functions."""
    known = {(p[0], p[2], p[3]): (p[4], p[5]) for p in (l.rstrip('\n').split('\t') for l in open(REPO + '/plan/checks-less.tsv') if l[0] != ';')}
    r = [(i,) + tuple(map(str, x)) + (known.get((i, x[1], '%d %d' % x[2:])) or ('not read', 'by branches %d and %d' % tuple(checks.ways(f)[x[1]] for f in (os.path.join(REF, tus()[i][2]), o)) if x[0] != '-' else '-')) for i, o in objs.items() for x in checks.fewer(os.path.join(REF, tus()[i][2]), o)]
    who = lambda w: list(dict.fromkeys(x[0] for x in r if x[5] == w))
    say('size checks at run time: %d of %d units make all that gcc\'s make' % (len(objs) - len(set(who('less') + who('not read'))), len(objs)) + ''.join(
        '; %d %s: %s' % (len(who(w)), s, ' '.join(who(w))) for w, s in (('less', 'IN PART, a check fewer'), ('narrower', 'with a wider bound'), ('not read', 'NOT READ, a check may be lost')) if who(w)))
    return r


def left_in_c(i, d):
    """[(function, cause)] of the unit's print D: what c2r refuses, by its class, and `whole in the shim`, what gcc compiles in a unit that is printed."""
    f, r = '%s/%s.fns.tsv' % (d, i), []
    for p in (l.rstrip('\n').split('\t') for l in open(f)) if os.path.exists(f) else []:
        if p[3] != '-': r.append((p[0], p[3]))
        elif p[1] == 'C': r.append((p[0], 'whole in the shim'))
    return r


def unhardened(ids, pr, os_=None):
    """[(unit, function, what)]: the hardening gcc gave the C of these units that rustc has no option for (bin/rust-sysroot --lacks), where the function is Rust now. The
    stack protector's functions are read from the C object (what calls __stack_chk_fail); a zeroing at each return is every function's, one line a unit."""
    if k3.hardened_rows:           # (RUST_HARDEN=1: each object beside gcc's; the reason stands where no guard is needed)
        ids = [i for i in ids if i in (os_ or {})]
        with cf.ThreadPoolExecutor(8) as p: r = list(p.map(lambda i: k3.hardened_rows(os.path.join(REF, tus()[i][2]), '%s/%s.o.rust' % (os_[i][0], i), '%s/%s.rs' % (pr[i], i)), ids))
        if bad := [(i, x) for i, xs in zip(ids, r) for x in xs if not x[1].startswith(('leaves ', 'unguarded'))]: say('HARDENED, BUT: ' + '; '.join('%s %s: %s' % (i, '-' if i in HIDDEN else x[0], x[1]) for i, x in bad)[:3000])
        return [(i,) + x for i, xs in zip(ids, r) for x in xs]
    lacks = k3.rust_lacks()
    r = []
    for i in ids if lacks else []:
        f = '%s/%s.fns.tsv' % (pr[i], i)
        rust = [l.split('\t')[0] for l in open(f) if l.split('\t')[1] in 'SVU']
        if 'stack protector' in lacks:
            at, has = None, set()
            for l in subprocess.run(['objdump', '-dr', '--no-show-raw-insn', os.path.join(REF, tus()[i][2])], capture_output=True, text=True, check=True).stdout.splitlines():
                m = re.match(r'[0-9a-f]+ <([^>]+)>:$', l)
                if m: at = m[1].split('.')[0]
                elif '__stack_chk_fail' in l: has.add(at)
            r += [(i, x, 'stack protector') for x in sorted(has & set(rust))]
            # (one gcc inlined another into: the C's function that has the guard is not one of the print's names)
            r += [(i, x, 'stack protector, a function that is not in Rust') for x in sorted(has - set(rust))]
        r += [(i, 'all %d' % len(rust), w) for w in lacks if w != 'stack protector']
    return r


def compared(name, rs, tree):
    """The second judge (bin/compare, plan/LADDER.md): the batch's kernel and the reference run by Arbace's x86-64 machine, the functions entered and the bytes
    sent in order, and what each extern "C" function of the units RS is given, returns and stores. Its record results/compare/NAME.tsv, a line a unit; whether it found a difference.
    TREE, the trial's tree, lets bin/compare link this kernel again where a section of it is smaller than C's: else what lies behind stands on another page; and says of which unit a function is that
    one compiler made part of its caller."""
    k, to = L + '/rungs/' + name, '%s/results/compare/%s.tsv' % (REPO, name)
    p = ticketed(8 if big() else 1, [REPO + '/bin/compare', WHICH, k + '/vmlinux', k + '/compare.txt'] + rs, env={'BUILD': '%s/build-%s.edn' % (RES, name), 'TREE': tree, 'PARTS': tree, **({'SIZES': CRATE.dir + '/kernel.rs'} if CRATE else {})}, capture_output=True, text=True)
    word = {0: 'the same', 1: 'NOT the same', 3: 'the same, but something is only told that plan/compare-told.tsv has not', 4: 'lost on the way'}.get(p.returncode, 'not compared')
    if os.path.exists(to): os.remove(to)
    if os.path.exists(k + '/compare.tsv'):
        os.makedirs(os.path.dirname(to), exist_ok=True); shutil.copyfile(k + '/compare.tsv', to)
        c = collections.Counter(l.rstrip('\n').split('\t')[-1] for l in open(to) if l[0] != '#' and not l.startswith('unit\t'))
        say('compare: %s: units: %s' % (word, ', '.join('%d %s' % (n, w) for w, n in c.most_common())))
    else: say('compare: %s: %s' % (word, (p.stderr.splitlines() or ['no word'])[-1][:300]))
    if p.returncode == 1: say('compare: ' + ' | '.join(l for l in p.stdout.splitlines() if not l.startswith('compare: '))[:2500])
    for f in glob.glob(k + '/compare.c*'): os.remove(f)
    return p.returncode == 1


def write_args(f, name, ids, os_):
    """NAME.args.tsv, a file F: what LLVM did to the arguments of the units' functions (bin/lib/llvm_args.py); its rows, [] and no file where it did nothing."""
    if os.path.exists(f): os.remove(f)
    A = [(i, *args('%s/%s.o' % (os_[i][0], i))) for i in ids if i in os_ and os.path.exists('%s/%s.o.args' % (os_[i][0], i))]
    if not any(ch or un for _, ch, un in A): return []
    with open(f, 'w') as o:
        o.write(";; bin/ladder batch %s: a unit; changed (a static function whose arguments or result LLVM or Rust's convention has otherwise than C's prototype: NAME.isra.0 in the image) or unread (a function whose unread arguments a call of its unit gives nothing for); the function; what (bin/lib/llvm_args.py)\n" % name)
        for i, *w in A:      # (two units' functions are only counted)
            for k, x in zip(('changed', 'unread'), w): o.writelines([('%s\t%s\t-\t%d functions\n' % (i, k, len(x)))] if i in HIDDEN and x else ['%s\t%s\t%s\t%s\n' % (i, k, n, v) for n, v in sorted(x.items())])
    return A


FAULTS = REPO + '/results/faults.tsv'


def fault_compared(a, objs, pr, os_, whats):
    """A planted fault that the boot doesn't show, held against C call by call (bin/compare): whether that finds it, where, and a line of results/faults.tsv, whichever it is."""
    rt = runtime(objs.values(), RUN + '/rt')
    v, good = trial(objs, rt, a, final=dict(name=a.name, units=list(objs))), '%s/t-%s' % (RUN, trial_key(objs, rt))
    if not v['ok']: raise SystemExit('ladder: the planted kernel passed and now does not: ' + ' | '.join(v['why'])[:600])
    if a.boots:
        for i in whats:
            by, ran = wider(a, i, objs[i], whats[i], good)
            if by:
                fault_lines([[WHICH, str(len(objs)), i, whats[i], 'found by ' + by, '-', '-', '-', '-', k3.c2r_at()[:10], time.strftime('%Y-%m-%dT%H:%MZ', time.gmtime())]])
                return True
    d = RUN + '/fault'; shutil.rmtree(d, ignore_errors=True); os.makedirs(d)
    shutil.copyfile(good + '/build.edn', '%s/build-%s.edn' % (d, a.name)); write_args('%s/%s.args.tsv' % (d, a.name), a.name, list(objs), os_)
    p = ticketed(8 if big() else 1, [REPO + '/bin/compare', WHICH, good + '/vmlinux', d + '/compare.txt'] + ['%s/%s.rs' % (pr[i], i) for i in objs],
                 env={'BUILD': '%s/build-%s.edn' % (d, a.name), 'TREE': good + '/out'}, capture_output=True, text=True)
    if p.returncode > 1 or not os.path.exists(d + '/compare.tsv'): raise SystemExit('ladder: the planted kernel was not compared: ' + (p.stderr.splitlines() or ['no word'])[-1][:300])
    run = json.loads(open(d + '/compare.tsv').readline().split('run: ', 1)[1])
    at = [m[1] for m in re.finditer(r'(?m)^of (\S+): .* ([1-9]\d*) differences, ', open(d + '/compare.txt').read())]
    new = [[WHICH, str(len(objs)), i, w, 'NOT FOUND', 'found' if p.returncode else 'NOT FOUND', '-', '%d in order, %d in calls' % (run['order_differences'], run['differences']),
            ' '.join(at[:12]) + (' and %d more' % (len(at) - 12) if len(at) > 12 else '') or '-', run['arbace'][:10], run['date']] for i, w in whats.items()]
    fault_lines(new)
    for x in new: say('compare: planted in %s: %s: %s: %s: %s' % (x[2], x[3], x[5], x[7], x[8]))
    return p.returncode == 1


def wider(a, i, obj, what, good):
    """The planted kernel of GOOD in the reference's wider boots that --boots names (bin/boot-batch's): (the first that is not the C kernel's, or None; those that enter the planted function)."""
    import boot_batch as bb
    f, d = re.match(r'[\w.]+', what)[0], RUN + '/wider'
    shutil.rmtree(d, ignore_errors=True); os.makedirs(d)
    for b in a.boots.split(','):
        if b not in bb.BOOTS.get(WHICH, {}): raise SystemExit('ladder: --boots: %s has no boot %s' % (WHICH, b))
    size = [int(l.split()[1], 16) for l in k3_out(['nm', '-S', obj]).splitlines() if len(l.split()) == 4 and l.split()[3] == f and l.split()[2] in 'tTwW']
    im = bb.Linked(good + '/vmlinux', [(i, f, size[0])] if size else [])
    at = im.place(im.at_of[i, f, size[0]], size[0]) if size else None
    with open(d + '/list', 'w') as o: o.write('%x\n' % im.sym['startup_64'] + ('%x %s\n' % (at, im.at(at, 1).hex()) if at else ''))
    by, ran = None, []
    for b in a.boots.split(','):
        bad, hits = bb.run(a.name, b, good, good + '/build.edn', WHICH, d + '/list', d)
        said = 'entered' if at in hits else 'not entered' if at else 'no function of its own there'
        if at in hits: ran.append(b)
        say('boot %s: planted in %s: %s (%s: %s)' % (b, i, 'found: ' + ' | '.join(bad)[:600] if bad else 'NOT FOUND', f if i not in HIDDEN else '-', said))
        if bad and not by: by = b
    return by, ran


def k3_out(cmd): return subprocess.run(cmd, capture_output=True, text=True, check=True).stdout


def faults_kept(): return [l.rstrip('\n').split('\t') for l in open(FAULTS) if l[0] != ';'] if os.path.exists(FAULTS) else []


def fault_lines(new):
    """Lines of results/faults.tsv written anew, each in its fault's place; what the harness said of a fault stays (the text is the same: its place and its edit are the key)."""
    key = lambda x: (x[0], x[2], x[3])
    at = {key(x): x for x in faults_kept()}
    for x in new:
        if x[6] == '-' and key(x) in at: x[6] = at[key(x)][6]
        at[key(x)] = x
    with open(FAULTS, 'w') as f:
        f.write(";; one-token faults planted in the Rust, and which means finds each: the reference, the units in Rust, the unit, the fault, the boot, the comparison call by call (bin/compare), the harness that calls the function on drawn inputs (bin/run-kh); then "
                "the comparison's differences, the functions with any, Arbace's commit, the date. By bin/ladder batch NAME --plant UNIT:N --compare, and bin/ladder harness FILE; -: not run\n")
        f.writelines('\t'.join(x) + '\n' for x in at.values())


def harness(file):
    """FILE, the harness's answers (a line each: unit, fault, answer), into results/faults.tsv; a fault that the table doesn't have is refused."""
    rows = {(x[2], x[3]): x for x in faults_kept() if x[0] == WHICH}
    said = [l.rstrip('\n').split('\t') for l in open(file) if l.strip() and l[0] != ';']
    if bad := [x for x in said if len(x) != 3 or tuple(x[:2]) not in rows]: raise SystemExit('ladder: no such fault in results/faults.tsv: %s' % ' '.join(bad[0]))
    for u, w, a in said: rows[u, w][6] = a
    fault_lines([rows[tuple(x[:2])] for x in said]); return 0


def listed_objects(name, rows):
    """LADDER/rungs/NAME/objects.tsv, what `swap` and bin/hardened-kernel take: a unit, C's object, ours, ours with C's names, its print."""
    with open('%s/rungs/%s/objects.tsv' % (L, name), 'w') as f: f.writelines('\t'.join(r) + '\n' for r in rows)


def kept_boots(good, res, name):
    """The records of a final trial's boots, the very ones the judge passed, and of its build."""
    for x in ('' if not l else '-' + l for l in lines()):
        for y in '.txt', '.edn': shutil.copyfile('%s/boot%s%s' % (good, x, y), '%s/%s%s%s' % (res, name, x, y))
    shutil.copyfile(good + '/build.edn', '%s/build-%s.edn' % (res, name))


def write(a, ids, state, good, left, rs, pr, gone, less, copy, os_):
    """results/k4/NAME.tsv, the batch's record, and its boots' and its build's (a batch that booted)."""
    os.makedirs(RES, exist_ok=True)
    if good:
        kept_boots(good, RES, a.name)
        k = L + '/rungs/' + a.name
        shutil.rmtree(k, ignore_errors=True); os.makedirs(k)
        for x in 'bzImage', 'System.map', 'vmlinux', 'link': shutil.move(good + '/' + x, k)
        e, to = good + '/entered.tsv', '%s/%s.entered.tsv' % (RES, a.name)
        if os.path.exists(to): os.remove(to)
        if os.path.exists(e):
            L_ = [l.rstrip('\n').split('\t') for l in open(e)]
            with open(to, 'w') as f:
                f.write(";; bin/ladder batch %s: a unit, a function of its object in the image, rust, c (the shim's) or core (Rust's library), its bytes, whether the boot enters it; unwatched: it cannot be told (bin/lib/entries.py)\n" % a.name)
                for x in L_: f.write('\t'.join(x) + '\n')
            ran = [x for x in L_ if x[2] == 'rust' and x[4] == 'entered']
            say('entered: %d of %d functions in Rust, in %d of %d units' % (len(ran), sum(x[2] == 'rust' for x in L_), len({x[0] for x in ran}), len({x[0] for x in L_})))
        else: say('entered: not counted')
        if os.path.exists(good + '/count-refused'):
            for l in open(good + '/count-refused'): say('entered: the judge refuses ' + l.rstrip('\n'))
        say('the judge: ' + '; '.join(open('%s/%s.said' % (good, x)).read().split(': ', 1)[1] for x in ('boot' + (l and '-' + l) for l in lines())))
    with open('%s/%s.tsv' % (RES, a.name), 'w') as f:
        f.write(";; bin/ladder batch %s (%s UTC), Linux %s, reference %s: a unit, what became of it, how, c2r's commit (+ the digest of what differed from it), its Rust's SHA-256\n" % (
            a.name, time.strftime('%Y-%m-%d %H:%M', time.gmtime()), os.environ['KERNEL_DEMO_VERSION'], WHICH))
        for i in ids: f.write('\t'.join((i,) + state[i] + (rs[i],)) + '\n')
    f = '%s/%s.names.tsv' % (RES, a.name)
    if os.path.exists(f): os.remove(f)
    if gone:
        with open(f, 'w') as o:
            o.write(";; bin/ladder batch %s: a unit, a name gcc's object of it asks the kernel for and its Rust does not, the cause (plan/names-known.tsv)\n" % a.name)
            for x in gone: o.write('\t'.join(x) + '\n')
    f = '%s/%s.less.tsv' % (RES, a.name)
    if os.path.exists(f): os.remove(f)
    if less:
        with open(f, 'w') as o:
            o.write(";; bin/ladder batch %s: a unit, functions of gcc's object of it, a run-time check of a size they make, at how many places there and in the Rust's object, and: less (the unit is in part: a run-time size check fewer than gcc's), narrower, same, not read; the size that is missing or the cause (plan/checks-less.tsv)\n" % a.name)
            for x in less: o.write('\t'.join(bare(x)) + '\n')
    f = '%s/%s.checks.tsv' % (RES, a.name)
    if os.path.exists(f): os.remove(f)
    if any(copy.values()):
        with open(f, 'w') as o:
            o.write(";; bin/ladder batch %s: a unit, a function, a check of a copy, and: constant (asked of a size that is a number, which C exempts), asked (that too, but gcc's object asks it at as many places, of an argument), more (the Rust's object makes it, gcc's does not), fewer (the other way round); bin/lib/checks.py\n" % a.name)
            for i in ids: o.writelines('\t'.join(bare((i,) + x)) + '\n' for x in copy.get(i, ()))
    if A := write_args('%s/%s.args.tsv' % (RES, a.name), a.name, [i for i in ids if state[i][0] in ('boots', 'compiles')], os_):
        say('arguments: %d static functions of %d units have others than C (NAME.isra.0); %d functions of %d units are given nothing for one they don\'t read' % (
            sum(len(x[1]) for x in A), sum(bool(x[1]) for x in A), sum(len(x[2]) for x in A), sum(bool(x[2]) for x in A)))
    f = '%s/%s.crate.tsv' % (RES, a.name)
    if os.path.exists(f): os.remove(f)
    if CRATE: SC.record(CRATE, [i for i in ids if state[i][0] in ('boots', 'compiles')], f, a.name)
    soft = '%s/%s.unhardened.tsv' % (RES, a.name)
    if os.path.exists(soft): os.remove(soft)
    if u := unhardened([i for i in ids if state[i][0] in ('boots', 'compiles')], pr, os_):
        with open(soft, 'w') as f:
            f.write(';; bin/ladder batch %s: what gcc gives the C of a unit against attacks and rustc has no option for: a unit, a function of it that is Rust, what it lacks\n' % a.name)
            for x in u: f.write('\t'.join(bare(x)) + '\n')
        say('less hardened than the C: %s' % ', '.join('%d %s' % (n, w) for w, n in collections.Counter(re.sub(r'^leaves \w+ \((\w+)\)$', r'registers left (\1)', re.sub(r'^unguarded.*', 'unguarded, with a reason', x[2])) for x in u).items()))
    f = '%s/%s.lost.tsv' % (RES, a.name)
    if os.path.exists(f): os.remove(f)
    n, L_ = sizes_lost([i for i in ids if state[i][0] in ('boots', 'compiles')], pr)
    if n:
        with open(f, 'w') as o:
            o.write(";; bin/ladder batch %s: a unit, a function of it in Rust, a question for an object's size (or the function called that asks it) that c2r can't answer though gcc may, its type: a check may be missing there (c2r's `lost`, Arbace's doc/core/SPEC.md 15.83)\n" % a.name)
            for x in L_: o.write('\t'.join(x) + '\n')
        say('sizes lost: %d in %d units, which are whole but for these; %d units are told of, the others were printed before c2r said it' % (len(L_), len({x[0] for x in L_}), n))
    with open('%s/%s.left.tsv' % (RES, a.name), 'w') as f:
        f.write(";; bin/ladder batch %s: a unit, a function of it that is not in Rust, why (the class of c2r's refusal)\n" % a.name)
        # two units' functions are not named here, only counted
        for i in ids: f.writelines('%s\t%s\t%s\n' % (i, '-' if i in ('lib__vsprintf', 'arch__x86__kernel__e820') else n, c) for n, c in left[i])


def control():
    """The machinery's own controls: no unit in Rust, the relinked image is the reference's; the search over made-up faults."""
    import random
    bad = 0
    def row(what, ok):
        nonlocal bad
        bad += not ok; say('%s: %s' % ('ok' if ok else 'WRONG', what))
    os.makedirs(RUN, exist_ok=True)
    # (an object of its own made to look new: without that Kbuild finds nothing to do, and the copy would be held against itself)
    v = trial({}, None, None, final=dict(name='none', units=[], anew='lib__string')); d = '%s/t-%s' % (RUN, trial_key({}, None))
    linked = bool(re.search(r'(?m)^\s+LD\s+vmlinux\.unstripped$', open(d + '/log').read())); same = v['ok'] and all(sha(d + '/' + x) == sha(REF + '/' + x) for x in ('vmlinux', 'System.map'))
    row('the reference linked again (%s) with none of its units replaced boots, its image the reference\'s (%s), its vmlinux and System.map, too: %s' % (linked, v.get('image', v['why'])[:16], same),
        linked and same and v['image'] == ref_id())
    rnd, n, most = random.Random(1), 0, 0
    for k in range(400):
        N = rnd.randint(1, 540); all_ = list(range(N))
        # faults: one to four, some of two or three units that fail only together
        want = {frozenset(rnd.sample(all_, min(N, rnd.choice((1, 1, 1, 2, 3))))) for _ in range(rnd.choice((1, 1, 2, 4)))}
        want = {w for w in want if not any(o < w for o in want)}
        c = [0]
        def fails(sets): c[0] += len(sets); return [any(w <= set(s) for w in want) for s in sets]
        got, left, rounds = set(), all_, 0
        while fails([left])[0]:
            for s in search(left, fails, 8):
                if frozenset(s) not in want: n += 1
                got.add(frozenset(s)); left = [x for x in left if x not in s]
        # a set that shares a unit with one found leaves with it
        n += any(not w & set().union(*got) for w in want); most = max(most, c[0])
    row('the search over 400 made-up sets of faults: %d wrong, %d trials at most' % (n, most), n == 0)
    # a call lost is named, one that went elsewhere for a known cause has its cause
    d = RUN + '/names'; os.makedirs(d, exist_ok=True)
    def obj(n, c): open('%s/%s.c' % (d, n), 'w').write(c); subprocess.run(['gcc', '-O2', '-c', '-fno-stack-protector', '-o', '%s/%s.o' % (d, n), '%s/%s.c' % (d, n)], check=True); return '%s/%s.o' % (d, n)
    c = 'void away(int); void __udelay(long); void __const_udelay(long); int f(int x) { %s return x; } int g(int x) { return x + 1; }'
    want = obj('c', c % 'away(x); __const_udelay(3);')
    got = [[(x, w[:13]) for x, w in lost(want, o)] for o in (want, obj('good', c % 'away(x); __udelay(3);'), obj('bad', c % '__const_udelay(3);'), obj('less', 'void away(int); void __const_udelay(long); int f(int x) { away(x); __const_udelay(3); return x; }'))]
    row('names: %s' % got, got == [[], [('__const_udelay', 'a delay gcc k'), ('more:__udelay', 'a delay gcc k')], [('away', 'not explained')], [('g', 'not explained')]])
    # a copy within one string that is another function's, by a name of its own or beside a call that keeps the name, and a name that the Rust alone asks for
    c = 'char *strcpy(char *, const char *); void *memcpy(void *, const void *, unsigned long); unsigned long strlen(const char *); void other(void); void f(char *p) { %s } void g(char *p, char *q) { %s }'
    want = obj('c2', c % ('strcpy(p, p + 3);', 'strcpy(p, q);')); swap = 'memcpy(p, p + 3, strlen(p + 3) + 1);'
    got = [[(x, w[:13]) for x, w in lost(want, o)] for o in (want, obj('swap', c % (swap, 'strcpy(p, q);')), obj('swap2', c % (swap, 'memcpy(p, q, strlen(q) + 1);')), obj('else', c % ('strcpy(p, p + 3);', 'strcpy(p, q); other();')))]
    row('names in the place of others: %s' % got, [[x for x in y if x[1] == 'not explained'] for y in got] == [[], [('fewer:strcpy', 'not explained')], [('strcpy', 'not explained')], [('more:other', 'not explained')]])
    # a shim's structure whose definition was left out: gcc only warns, and the compile is told to be silent
    got = []
    for n, s in enumerate(('void f(struct slot *p) { asm volatile("" : : "r" (p)); }', 'struct slot { int a; }; void f(struct slot *p) { asm volatile("" : "+m" (*p)); }', 'struct slot; void f(struct slot *p) { asm volatile("" : : "r" (p)); }')):
        put('%s/shim%d.c' % (d, n), s + '\n'); got.append(k3.nameless('lib__string', '%s/shim%d.c' % (d, n)))
    row('a type that a shim does not define: %s' % got, got == [['struct slot'], [], []])
    # C's names for what is static, rustc's kept where c2r made it, where another has the name or another crate's part is in it
    o = obj('own', 'int stub(int) __asm__("_RNvCsAb1_3own4stub"); int stub(int x) { return x; } int (*t)(int) = stub; __attribute__((used)) static int one(int) __asm__("_RNvCsAb1_3own3one"); static int one(int x) { return x + 1; } '
            'int one_(void) __asm__("one"); int one_(void) { return 7; } __attribute__((used)) static int far(void) __asm__("_RNvNtCsAb1_3own2rt3far"); static int far(void) { return 9; } int var __asm__("_RNvCsAb1_3own3var") = 5; int shown(int) __asm__("c2r_rs_0123abcd_shown"); int shown(int x) { return x + 3; } int two_(void) __asm__("c2r_rs_0123abcd_one"); int two_(void) { return 8; } int str_ __asm__("_RNvCsAb1_3own9c2r_str_1") = 6; int lit_ __asm__("_RNvCsAb1_3own13c2r_literal_a") = 7;')
    n = len(k3.plain_names(o))
    got = sorted((p[4], p[7]) for p in (l.split() for l in k3.out(['readelf', '-sW', o]).splitlines()) if len(p) == 8 and p[3] in ('FUNC', 'OBJECT') and p[7] != 't')
    row('own names: %d of %s' % (n, got), n == 3 and got == [('GLOBAL', 'c2r_rs_0123abcd_one'), ('GLOBAL', 'one'), ('LOCAL', '.Lc2r_str_1'), ('LOCAL', '_RNvCsAb1_3own13c2r_literal_a'), ('LOCAL', '_RNvCsAb1_3own3one'), ('LOCAL', '_RNvNtCsAb1_3own2rt3far'), ('LOCAL', 'shown'), ('LOCAL', 'stub'), ('LOCAL', 'var')])
    # a weak function's helper name goes, and a call within the unit still asks for the weak name; it stays where a relocation asks for it, where the weak name stands elsewhere, and where there is none: refused
    c = '%s __asm__(".globl hook.c2r_weak\\n.type hook.c2r_weak, @function\\nhook.c2r_weak: lea 1(%%rdi), %%eax\\nret\\n.size hook.c2r_weak, .-hook.c2r_weak\\n%s"); int hook(int); int f(int x) { return hook(x) + 1; }'
    w, got = '.weak hook\\n.set hook, hook.c2r_weak', []
    for n, x in (('weak1', c % ('', w)), ('weak2', c % ('int g(int) __asm__("hook.c2r_weak"); int (*t)(int) = g;', w)), ('weak3', c % ('', '.weak hook\\n.type hook, @function\\nhook: ret')), ('weak4', c % ('', ''))):
        o = obj(n, x); asks = lambda: sorted(l.split()[-1].split('-')[0] for l in k3.out(['objdump', '-r', o]).splitlines() if 'hook' in l and 'RELOC' not in l)
        q, before = asks(), names_once({'x': o}); got.append((bool(before), k3.one_name(o), names_once({'x': o}).get('x', ' : ').split(': ', 1)[1], 'hook' in q and asks() == q))
    row('weak names: %s' % got, got == [(True, 1, '', True)] + [(True, 0, w + ': hook.c2r_weak', True) for w in ('a relocation asks for it', 'the weak name stands for something else', 'the object has no other name for its place')])
    # a table's entries in C's order: rustc's own object with a section for each and `ld -r`'s with one for all, their relocations, symbols and a reference to one of them moving along; two turned are seen, one changed is refused
    c = 'struct s { const char *n; int (*f)(char *); int e; }; int fa(char *), fb(char *), fc(char *); %s int use(void) { return *(const volatile int *)&b.e; }'      # (volatile: gcc reads it, through the section's symbol)
    e = lambda x, k: '__attribute__((used, section(".init.setup"), aligned(8))) static const struct s %s = { "%s=", f%s, %d };' % (x, x, x, k)
    want = obj('tab', c % (e('c', 1) + e('a', 0) + e('b', 7))); turned = obj('turned', c % (e('c', 1) + e('b', 7) + e('a', 0))); other = obj('other', c % (e('b', 6) + e('a', 0) + e('c', 1)))
    t = '#![no_std]\n#[panic_handler] fn panic(_: &core::panic::PanicInfo) -> ! { loop {} }\n#[repr(C)] pub struct S { n: *const u8, f: unsafe extern "C" fn(*mut u8) -> i32, e: i32 }\nunsafe impl Sync for S {}\nunsafe extern "C" { fn fa(p: *mut u8) -> i32; fn fb(p: *mut u8) -> i32; fn fc(p: *mut u8) -> i32; }\n%s#[unsafe(no_mangle)] pub extern "C" fn use_() -> i32 { unsafe { core::ptr::read_volatile(&raw const b.e) } }\n'
    put(d + '/tab.rs', t % ''.join('#[used] #[unsafe(link_section = ".init.setup")] static %s: S = S { n: c"%s=".as_ptr() as *const u8, f: f%s, e: %d };\n' % (x, x, x, k) for x, k in (('a', 0), ('b', 7), ('c', 1))))
    k3.rustc(d + '/tab.rs', 'tab', d + '/tabr.o'); subprocess.run(['ld', '-r', '-o', d + '/tabj.o', d + '/tabr.o'], check=True); got = []
    for x in (d + '/tabr.o', d + '/tabj.o', turned, other):
        r = tables_in_order.order(want, x, d + '/moved.o'); o_ = tables_in_order.Obj(d + '/moved.o')
        at = [(k3.own_name(o_.yn[i]) or o_.yn[i], o_.table('.init.setup').index(next(z for z in o_.table('.init.setup') if z[:2] == (o_.sec(i), y[4])))) for i, y in enumerate(o_.Y) if y[1] & 15 == 1 and o_.N[o_.sec(i)] == '.init.setup']
        # (what the code reads: b's number, 16 bytes into its entry)
        to = [bytes(o_.b[o_.S[q][4] + v:o_.S[q][4] + v + 4]) for z, h in enumerate(o_.S) if h[2] & 4 for _, w, a in o_.rel(z) if o_.N[q := o_.sec(w >> 32)] == '.init.setup' for v in [o_.Y[w >> 32][4] + a + 4]]
        got.append((r[0][3], r[0][2], [z[0] for z in to], sum(n == '.init.setup' for n in o_.N), sorted(at), any(h[2] & tables_in_order.RETAIN for h in o_.S), tables_in_order.order(want, d + '/moved.o')[0][3]))
    row('tables: %s' % got, got == [('moved', 2, [7], n, [('a', 1), ('b', 0), ('c', 2)], False, 'same') for n in (3, 1, 1)] + [('not alike', 2, [6], 1, [('a', 1), ('b', 2), ('c', 0)], False, 'not alike')])
    # (a table whose entries are as large as the configuration says: by C's own, here 24 bytes and not 56)
    dyn = [obj('dyn' + n, x.replace('.init.setup', '__dyndbg')) for n, x in (('c', c % (e('c', 1) + e('a', 0) + e('b', 7))), ('t', c % (e('c', 1) + e('b', 7) + e('a', 0))))]
    got = [tables_in_order.order(dyn[0], x)[0][1:4] for x in dyn]; row('a table of a size that the configuration chooses: %s' % got, got == [(3, 0, 'same'), (3, 2, 'moved')])
    row('tables, the word about them: %s' % sorted(tables_off_of(want, {'turned': turned, 'other': other, 'same': d + '/tabj.o'}).items()), sorted(tables_off_of(want, {'turned': turned, 'other': other, 'want': want})) == ['other', 'turned'])
    # names for c2r's constants and a function's statics: gcc's kind, and none twice
    y = lambda n, z: ['1:', '0', str(z), 'OBJECT', 'LOCAL', 'DEFAULT', '3', '_RNvCsAb1_3own%d%s%s%s' % (len(n), '_' if n[0] in '_0123456789' else '', n, '')]
    p = lambda n, z, k: y(n, z)[:7] + [y(n, z)[7] + k]
    got = k3.helper_names([y('c2r_str_12', 4), y('c2r_static_f__5q___msg', 4), y('c2r_static_g__5q___msg', 4), y('c2r_static_g__5q___msg__2x', 4), y('c2r_static_h__next', 4), p('late', 8, '.0'), p('two', 4, '.0'), p('two', 4, '.1'), p('less', 4, '.0'), y('other', 8)], {'__msg.1', 'next.3'}, {'late': {8}, 'two': {8}, 'less': {8}})
    row('names of c2r\'s and LLVM\'s: %s' % sorted(got.values()), sorted(got.values()) == sorted(['.Lc2r_str_12', '__msg.0', '__msg.2', '__msg.3', 'next.4', 'late', 'two.0', 'two.1', 'less.0']))
    # what LLVM does to a static function's arguments: one unread, a result unread, one read as it is; each gets its name, and the second name of one that another unit's C has gets one of its own
    t = """#![no_std]
#[panic_handler] fn panic(_: &core::panic::PanicInfo) -> ! { loop {} }
#[inline(never)] unsafe fn less(p: *mut u32, unread: i32, v: u32) { unsafe { core::ptr::write_volatile(p, v) } }
#[inline(never)] unsafe fn none(p: *mut u32, r#type: u32) -> u32 { unsafe { core::ptr::write_volatile(p, r#type ^ 5) } r#type * 3 }
#[inline(never)] unsafe fn kept(p: *mut u32, v: u32) { unsafe { core::ptr::write_volatile(p, v + 1) } }
#[inline(never)] unsafe fn gated(p: *mut u32, v: u32) { unsafe { core::arch::asm!("jmp {l}", l = label { unsafe { core::ptr::write_volatile(p, v + 4) } }) } }
#[repr(C)] #[derive(Clone, Copy)] pub struct Two { a: u32, b: u64 }
#[repr(C)] #[derive(Clone, Copy)] pub struct One { a: u32, b: u32 }
#[repr(C)] #[derive(Clone, Copy)] pub struct Four { a: u64, b: u64, c: u64, d: u64 }
#[inline(never)] unsafe fn two(p: *mut u32, s: Two) -> Two { unsafe { core::ptr::write_volatile(p, s.a) } Two { a: s.b as u32, b: s.a as u64 } }
#[inline(never)] unsafe fn one(p: *mut u32, s: One) { unsafe { core::ptr::write_volatile(p, s.a ^ s.b) } }
#[inline(never)] unsafe fn part(p: *mut u32, s: Two) { unsafe { core::ptr::write_volatile(p, s.b as u32) } }
#[inline(never)] unsafe fn four(p: *mut u32, s: Four) { unsafe { core::ptr::write_volatile(p, (s.a ^ s.b ^ s.c ^ s.d) as u32) } }
#[inline(never)] unsafe fn also(p: *mut u32, v: u32) { unsafe { core::ptr::write_volatile(p, v + 2) } }
#[unsafe(no_mangle)] pub unsafe extern "C" fn f(p: *mut u32, v: u32) { unsafe { less(p, v as i32, v); less(p, 2, 7); none(p, v); none(p, 9); kept(p, v); kept(p, 9); also(p, v); also(p, 9); gated(p, v); gated(p, 9);
    let t = two(p, Two { a: v, b: 7 }); two(p, t); one(p, One { a: v, b: 1 }); one(p, One { a: 3, b: v }); four(p, Four { a: 1, b: v as u64, c: 3, d: 4 }); four(p, Four { a: v as u64, b: 1, c: 3, d: 9 }); part(p, Two { a: v, b: 1 }); part(p, Two { a: 1, b: v as u64 }) } }
"""
    put(d + '/args.rs', t); k3.rustc(d + '/args.rs', 'args', d + '/args.o', (), d + '/args.ll')
    ch, un = k3.llvm_args.changed(t, open(d + '/args.ll').read(), k3.own_name)
    k3.plain_names(d + '/args.o', changed=ch, twice={'also', 'less'})
    have = sorted(x for x in (l.split()[-1] for l in k3.out(['nm', d + '/args.o']).splitlines()) if re.match('less|none|kept|also|gated|two|one|part|four', x))
    row('arguments: %s %s' % (sorted(ch.items()), have), ch == {'less': 'unread gone', 'none': 'result gone', 'one': 's in 2 parts', 'four': 's, 32 bytes, by its place', 'part': 'a part of s gone'} and
        have == ['also.rust.0', 'four.isra.0', 'gated', 'kept', 'less.isra.0', 'none.isra.0', 'one.isra.0', 'part.isra.0', 'two'])
    # on arm64 C, too, hands one of more than 16 bytes over by its place
    ch = k3.llvm_args.changed(t, open(d + '/args.ll').read(), k3.own_name, True)[0]; row('arguments, arm64: %s' % sorted(ch), sorted(ch) == ['less', 'none', 'one', 'part'])
    # the same text in two folders gives the same bytes: a panic's place names the file, not its folder
    t, made = t.split('#[inline(never)]')[0] + '#[unsafe(no_mangle)] pub extern "C" fn f(a: &[u32; 4], i: usize) -> u32 { a[i] }\n', []
    for x in ('here', 'there/below'):
        put('%s/%s/place.rs' % (d, x), t); k3.rustc('%s/%s/place.rs' % (d, x), 'place', '%s/%s/place.o' % (d, x)); made.append(open('%s/%s/place.o' % (d, x), 'rb').read())
    row('place: %d and %d bytes' % tuple(map(len, made)), made[0] == made[1] and b'place.rs' in made[0] and d.encode() not in made[0])
    # rustc's stack protector is told from a text that defines the guard itself, or sets the one of another unit
    t, got = '#![no_std]\n%s\nunsafe extern "C" { fn away(p: *mut u8); }\n#[unsafe(no_mangle)] pub unsafe extern "C" fn f() { unsafe { __stack_chk_guard = 7; let mut b = [0u8; 64]; away(&raw mut b as *mut u8) } }\n', []
    for x, g in ('own', '#[unsafe(no_mangle)] pub static mut __stack_chk_guard: u64 = 0;'), ('other', 'unsafe extern "C" { static mut __stack_chk_guard: u64; }'):
        for y in (), ('-Zstack-protector=all',):
            put(d + '/guard.rs', t % g); k3.rustc(d + '/guard.rs', 'guard', d + '/guard.o', y); got.append(k3.protected(d + '/guard.o'))
    row('stack protector, a guard of its own and another\'s, without and with: %s' % got, got == [False, True, False, True])
    # an entry of c2r's own that calls __stack_chk_fail is told from rustc's, beside it and alone
    got = []; put(d + '/guard.rs', t % 'unsafe extern "C" { static mut __stack_chk_guard: u64; }' + 'core::arch::global_asm!(".globl entry", "entry:", "jne 4f", "ret", "4:", "call __stack_chk_fail");\n')
    for y in (), ('-Zstack-protector=all',): k3.rustc(d + '/guard.rs', 'guard', d + '/guard.o', y); got += [k3.protected(d + '/guard.o', k3.fails_told(d + '/guard.rs')), k3.protected(d + '/guard.o')]
    row('stack protector beside an entry that has its own: %s' % got, got == [False, True, True, True])
    # a unit that defines __stack_chk_fail and hands its address on calls nothing by that; rustc's protector in it is told still
    got = []; put(d + '/guard.rs', t % '#[unsafe(no_mangle)] pub static mut __stack_chk_guard: u64 = 0; #[unsafe(no_mangle)] pub extern "C" fn __stack_chk_fail() { } #[used] static AT: extern "C" fn() = __stack_chk_fail; core::arch::global_asm!(".pushsection .export_symbol,\\"a\\"", ".quad __stack_chk_fail", ".popsection");')
    for y in (), ('-Zstack-protector=all',): k3.rustc(d + '/guard.rs', 'guard', d + '/guard.o', y); got.append(k3.protected(d + '/guard.o'))
    row('stack protector of a unit that defines what it calls: %s' % got, got == [False, True])
    c = 'void __check_object_size(const void *, unsigned long, int); void away(void *, unsigned long); void f(void *p, unsigned long n) { %s away(p, n); } void g(void *p) { %s away(p, 64); }'
    ask = '__check_object_size(p, %s, 0);'
    want = obj('k', c % (ask % 'n', ''))
    asked = [checks.compared(want, o) for o in (want, obj('k1', c % (ask % 'n', ask % '64')), obj('k2', c % ('', '')), obj('k3', c.replace('void f', 'static __attribute__((noinline)) void h(void *p, unsigned long n) { __check_object_size(p, n, 0); } void f') % ('h(p, n);', '')))]
    got = [bare((u, f, 'stack protector')) for u, f in ((HIDDEN[0], 'g'), (HIDDEN[1], 'all 58'), ('kernel__fork', 'g'))]
    row('a function not named in a record: %s' % got, got == [(HIDDEN[0], '-', 'stack protector'), (HIDDEN[1], 'all 58', 'stack protector'), ('kernel__fork', 'g', 'stack protector')])
    got = rust_of('{:rust ["a-b" "c.asn1"] :c2r {"0123456789" ["a-b" "c.asn1"]}\n "a-b" {:rs "11"}\n "c.asn1" {:rs "22"}}')
    row('the units of a build record, one with a dot in its name: %s' % got, got == {'a-b': ('0123456789', '11'), 'c.asn1': ('0123456789', '22')})
    x = '__check_object_size'
    # (gcc asks in a function of its own of the size it is given, ours has that one inlined, so the number: at as many places, and at one more than gcc's)
    h = 'void __check_object_size(const void *, unsigned long, int); void away(void *, unsigned long); static __attribute__((%s)) void h(void *p, unsigned long n) { __check_object_size(p, n, 0); away(p, n); } void g(void *p, long n) { h(p, 64); h(p, n); %s }'
    apart = obj('k9', h % ('noipa', ''))
    held = [(y := checks.compared(apart, obj('k10' + str(k), h % ('always_inline', more))), checks.too_many(y)) for k, more in enumerate(('', 'h(p, 8);'))]
    row('checks of a copy, asked in a function apart: %s' % held, held == [([('g', x, 'asked')], []), ([('g', x, 'constant')], ['g'])])
    # (a trap that rustc proves dead is not in the object, one that it can't is, once a function that holds it)
    put(d + '/trapped/t.rs', '#![no_std]\n#[inline(always)] fn a(n: u32) -> u32 { if n > 9 { unsafe { %s } } n }\n#[unsafe(no_mangle)] pub extern "C" fn dead() -> u32 { a(3) }\n#[unsafe(no_mangle)] pub extern "C" fn live(n: u32) -> u32 { a(n) }\n' % TRAP)
    got_t = [trapped('t', d + '/trapped', d + '/trapped/w')]; put(d + '/trapped/t.rs', open(d + '/trapped/t.rs').read().split('#[unsafe(no_mangle)] pub extern "C" fn live')[0])
    got_t.append(trapped('t', d + '/trapped', d + '/trapped/w')); row('traps left in an object: %s' % got_t, got_t == [['live:2'], []])
    # (asked for by the batch, in processes of their own: the same words; and from what is kept, for the same text alone)
    put(d + '/trapped/t.rs', open(d + '/trapped/t.rs').read() + '#[unsafe(no_mangle)] pub extern "C" fn live%d(n: u32) -> u32 { a(n) }\n' % os.getpid()); q = {'t': d + '/trapped'}; t1 = traps(['t'], q); t2 = traps(['t'], q)
    put(d + '/trapped/t.rs', open(d + '/trapped/t.rs').read().replace('n > 9', 'n > 8')); f3 = open(d + '/trapped/t.rs').read().split('#[unsafe(no_mangle)] pub extern "C" fn live')[0]; put(d + '/trapped/t.rs', f3); t3 = traps(['t'], q)
    row('traps left in an object, kept: %s %s %s' % (t1, t2, t3), t1 == t2 == {'t': ['live%d:2' % os.getpid()]} and t3 == {'t': []})
    # (and which may stay: as its line says; not one more, a line for another text, a call that comes to one, a function in C or a trap that can't be told and nothing said of it, a trap whose function nothing calls)
    k, tb = d + '/stays', d + '/stays.tsv'; os.makedirs(k, exist_ok=True); trap = lambda c: '    if %s {\n        unsafe {\n            %s\n        }\n    }\n}\n' % (c, TRAP)
    src = lambda n, more='': 'unsafe fn a(size: u64, room: u64) {\n' + trap('room < size') + '#[unsafe(no_mangle)]\npub unsafe extern "C" fn f(p: *mut u8) {\n    unsafe { a(%d, 8) }\n}\n%s' % (n, more)
    def kept(f=('f:4',), n=8, says=('f:4 1', '-', '0', '-'), more='', fns=''):
        put(k + '/t.rs', src(n, more)); put(k + '/t.fns.tsv', fns); put(tb, '\t'.join(('t', hashlib.sha256(src(8, more).encode()).hexdigest()) + says) + '\n'); return ' '.join(allowed('t', k, list(f), tb).split()[:4])
    known, alone = '#[unsafe(no_mangle)]\npub unsafe extern "C" fn g(n: u64) {\n' + trap('n > 9'), 'unsafe fn b(n: u64) {\n' + trap('n > 9')
    got_k = [kept(), kept(f=('f:4', 'f:4')), kept(n=7), kept(n=9), kept(fns='h\tC\tM\t-\t-\n'), kept(fns='h\tC\tM\t-\t-\n', says=('f:4 1', '-', '1', 'read')), kept(more=known), kept(more=known, says=('f:4 1', '16', '0', '-')),
             kept(more=known, says=('f:4 1', '16', '0', 'read')), kept(f=('f:15',), more=alone), kept(more=alone)]
    row('traps that stay, by their line: %s' % got_k, [bool(x) for x in got_k] == [False, True, True, True, True, False, True, True, False, True, False] and [x.split()[0] for x in got_k if x] == ['plan/traps-kept.tsv', 'no', 'A', 'plan/traps-kept.tsv', 'plan/traps-kept.tsv', 'its', 'a'])
    # (two neighbours, each ending in a call that never returns: the first's last bytes show the second's start)
    c = 'void __fortify_panic(void) __attribute__((noreturn)); void away(void); __attribute__((cold)) void a(void) { away(); %s } __attribute__((cold)) void b(void) { away(); away(); %s }'
    asked.append(checks.compared(obj('k4', c % (('__fortify_panic();',) * 2)), obj('k5', c % ('', ''))))
    row('checks of a copy: %s' % asked, asked == [[], [('g', x, 'constant'), ('g', x, 'more')], [('f', x, 'fewer')], [], [('a', '__fortify_panic', 'fewer'), ('b', '__fortify_panic', 'fewer')]])
    # (a compile whose program failed itself says nothing of the unit and is not kept; rustc's refusal is)
    i, p, was = 'lib__string', d + '/kept', globals()['__file__']; os.makedirs(p); put('%s/%s.rs' % (p, i), 'fn (\n// %s\n' % d)
    put('%s/%s.by' % (p, i), 'c2r\t-\nswitches\t\nrs\t%s\nshim\t-\ngcc\t\n' % sha('%s/%s.rs' % (p, i))); at, held = CACHE + '/obj/' + obj_key(i, p), []
    put(d + '/broken.py', 'import runpy, sys\nif sys.argv[1] == "_obj": raise RuntimeError\nrunpy.run_path(%r, run_name="__main__")\n' % was)
    for exe in d + '/broken.py', was:
        globals()['__file__'] = exe
        try: held.append((objects([i], {i: p})[i][1].split(':')[0], os.path.exists(at)))
        finally: globals()['__file__'] = was
    shutil.rmtree(at, ignore_errors=True)
    row('a compile that did not end by itself: %s' % held, held == [('the driver fails', False), ('rustc refuses it', True)])
    c = 'void __fortify_panic(unsigned char, unsigned long, unsigned long) __attribute__((noreturn)); void f(unsigned long n) { %s } void g(unsigned long n) { if (n > 9) __fortify_panic(0, 9, n); }'
    ask = 'if (n > %d) __fortify_panic(15, 8, n);'
    want = obj('k11', c % (ask % 8))
    got = [checks.fewer(want, o) for o in (want, obj('k12', c % (ask % 7)), obj('k13', c % ''))]
    c = 'void __copy_overflow(int, unsigned long); void f(unsigned long n) { %s } void g(unsigned long n) { if (n > 9) __copy_overflow(9, n); }'
    want = obj('k19', c % 'if (n > 8) __copy_overflow(8, n);')
    got += [checks.fewer(want, o) for o in (want, obj('k20', c % ''))]
    row('size checks at run time: %s' % got, got == [[], [], [('f', 'memcpy write', 1, 0)], [], [('f', '__copy_overflow', 1, 0)]])
    # (and several checks that share one call are told from one that is gone, for the reader)
    h = 'void __fortify_panic(unsigned char, unsigned long, unsigned long) __attribute__((noreturn)); void f(unsigned long n, unsigned long m) { %s }'
    got = [(checks.fortified(o).get(('memcpy', 'write'), []), dict(checks.ways(o))) for o in (obj('k14', h % 'if (n > 8) __fortify_panic(15, 8, n); if (m > 8) __fortify_panic(15, 8, m);'), obj('k15', h % 'if (n > 8) goto x; if (m > 8) goto x; return; x: __fortify_panic(15, 8, 9);'), obj('k16', h % 'if (n > 8) __fortify_panic(15, 8, n);'))]
    row('size checks that share a call: %s' % got, [(len(a), b) for a, b in got] == [(2, {'memcpy write': 2}), (1, {'memcpy write': 2}), (1, {'memcpy write': 1})])
    c = 'void __copy_overflow(int, unsigned long); void f(unsigned long n, unsigned long m) { %s }'
    want, two = obj('k17', c % 'if (n > 8) __copy_overflow(8, n); if (m > 8) __copy_overflow(8, m); __asm__("");'), obj('k18', c % 'if (n > 8) __copy_overflow(8, n);')
    got = [checks.fewer(want, o) for o in (want, two)] + [dict(checks.ways(two))]
    row('a copy of more than its object: %s' % got, got == [[], [('f', 'user copy size', 2, 1)], {'user copy size': 1}])
    # (a check more than gcc's: the table's line holds for one text, each function has one, and it says where the object lies)
    f, t = d + '/kept.rs', d + '/kept.tsv'; open(f, 'w').write('one text\n'); s = sha(f); held = []
    for l in ([], [('u', s, 'f', 'stack', 'a variable of four bytes')], [('u', '0' * 64, 'f', 'stack', 'a variable of four bytes')], [('u', s, 'f', 'page', 'a variable of four bytes')], [('u', s, 'f', 'cache', 'its region has the field')],
              [('u', s, 'f', 'cache', 'mm/x.c:12: from 8 for 16 bytes, the field at 8 of 4')], [('u', s, 'f', 'stack', 'a variable of four bytes'), ('u', s, 'g', 'stack', 'a variable of four bytes')], [('v', s, 'f', 'stack', 'a variable of four bytes')]):
        open(t, 'w').write(''.join('\t'.join(x) + '\n' for x in l)); held.append(copies_kept('u', f, ['f'], t) == '')
    row('a check of a copy more, by its line: %s' % held, held == [False, True, False, False, False, True, False, False])
    c = 'struct e { void *a, *b; long c; }; ' + ''.join('static struct e e%d __attribute__((used, section(".init.setup"), aligned(%%d))) = { 0, 0, %d };' % (k, k) for k in (1, 2))
    want = obj('k6', c % (8, 8))
    got = [checks.tables(want, o) for o in (want, obj('k7', c % (16, 16)), obj('k8', c.split('static')[0] + 'static' + c.split('static')[1] % 8))]
    x = 'static const char s[] __attribute__((used, section("%s"), aligned(%d))) = "abc";'       # (what the link throws away has no shape in the kernel)
    got += [checks.tables(obj('k17', x % (n, 16)), obj('k18', x % (n, 1))) for n in ('.no_trim_symbol', '.modinfo')]
    row('tables: %s' % got, got == [[], [('.init.setup', '48 by 8', '56 by 16')], [('.init.setup', '48 by 8', '24 by 8')], [], [('.modinfo', '4 by 16', '4 by 1')]])
    c = 'struct s { char a[8192]; } __attribute__((aligned(8192))); struct s v __attribute__((aligned(%d), section(".data..percpu..page_aligned"))) = { { 1 } }; long f(void) { return (long) &v; }'
    want = obj('k14', c % 4096); got = [checks.higher(want, o) for o in (want, obj('k15', c % 8192), obj('k16', c % 64))]
    row('a variable aligned below its type: %s' % got, got == [[], [('.data..percpu..page_aligned', 4096, 8192)], []])
    # a function's rest, by rustc's name of a closure, in the section and out of it; one of C's own out of it; a panic of core's
    c = '%s __attribute__((noinline)) int rest(int) __asm__("%s"); %s int rest(int x) { __asm__(""); return x * 3; } __attribute__((section(".noinstr.text"))) int in(int x) { return rest(x) + 1; }'
    at, clo = '__attribute__((section(".noinstr.text")))', '_RNCNvCsa_1u2in0B3_'
    got = [checks.outside(obj('k%d' % (19 + k), c % x)) for k, x in enumerate(((at, clo, ''), ('', clo, ''), ('', '_RNvCsa_1u4rest', ''), ('', '_RNvCsa_1u8c2r_rest', ''), ('', '_RNvNtCsa_4core9panicking5panic', '')))]
    ends = [dict(checks.panics('%s/k%d.o' % (d, 19 + k))) for k in (1, 4)]; row('a panic of core\'s there, told: %s' % ends, ends == [{}, {('in', 'panic'): 1}])
    c = '%s const unsigned short ds __asm__("_RNvCsa_1u15c2r_static_f__ds")%s; __attribute__((section(".noinstr.text"))) void in(void) { __asm__ volatile("verw %%0" : : "m"(ds)); }'
    data = [checks.outside(obj('k%d' % (24 + k), c % x)) for k, x in enumerate((('', ' = 24'), ('extern', '')))]
    row('a datum of the object that such a section reads, and a name that is nowhere in it: %s' % data, data == [[], [('.noinstr.text', '_RNvCsa_1u15c2r_static_f__ds', 'another object')]])
    row('a section that nothing may leave: %s' % got, got == [[], [('.noinstr.text', clo, '.text')], [], [('.noinstr.text', '_RNvCsa_1u8c2r_rest', '.text')], []])
    return 1 if bad else 0


def executed(f):
    L = [l.rstrip('\n').split('\t') for l in open(f) if l[0] != '#']
    head, rows = L[0], [p for p in L[1:] if len(p) > 1]
    if head[:7] != 'unit kind functions run first run_either unwatched'.split(): raise SystemExit('ladder: %s is not what bin/run-k3 executed writes' % f)
    lost = sorted(set(map(source, tus())) - {p[0] for p in rows})
    if lost: raise SystemExit('ladder: %s has no row for %d units of the reference: %s' % (f, len(lost), ' '.join(lost[:4])))
    with open(REPO + '/ref/executed%s.tsv' % ('' if WHICH == 'k0' else '-' + WHICH), 'w') as o:
        o.write('# bin/ladder executed, from bin/run-k3 executed: a unit, C or S (.pi), its functions in the image, those the first command line\'s boot runs, the place of its first among\n'
                '# that boot\'s first runs, those run at either command line, functions no watch could be set in (Linux %s, bzImage %s)\n' % (os.environ['KERNEL_DEMO_VERSION'], ref_id()[:16]))
        for p in [head] + rows: o.write('\t'.join(p[:7]) + '\n')
    print('ladder: %d units, %d of them run a function' % (len(rows), sum(p[5] != '0' for p in rows)))
    return 0


def swap(name, listed, ids, over=False):
    """`swap`: only what differs is made: the other units' objects are taken as they stand, each held to its record. Alpine's kernel: a ticket of 6 GiB for the link. OVER: by the short texts,
    over the crate of the prints of all that LISTED names, in its order."""
    global CRATE
    rows = {r[0]: r for r in (l.rstrip('\n').split('\t') for l in open(listed))}
    if bad := [i for i in ids if i not in rows]: raise SystemExit('ladder: swap: %s lists no %s' % (listed, ' '.join(bad)))
    pr = {i: os.path.dirname(rows[i][4]) for i in ids}
    if over:
        # (a crate of some of the units is another text than the kernel's, and the shims beside the runtime would be of both)
        if set(ids) != set(rows): raise SystemExit('ladder: swap --crate makes all of the listed units anew, or none over a crate: %d of %d named' % (len(set(ids)), len(rows)))
        CRATE = crate(ids := list(rows), pr, argparse.Namespace(crate_plant='', crate_gib=8, crate_seconds=4500, threads=1))
    made = objects(ids, pr)
    if bad := {i: why for i, (_, why) in made.items() if why}: raise SystemExit('ladder: swap: ' + '; '.join('%s: %s' % x for x in bad.items()))
    with cf.ThreadPoolExecutor(8) as p: new = dict(zip(ids, p.map(lambda i: with_c_names(i, made[i][0]), ids)))
    if bad := names_once(new) or tables_off(new) or own_names(new, pr): raise SystemExit('ladder: swap: the names or the tables are not C\'s: %s' % str(bad)[:2000])
    objs = {i: new.get(i, r[3]) for i, r in rows.items()}
    if bad := [i for i, o in objs.items() if k3.by(o + '.by')['object'] != sha(o)]: raise SystemExit('ladder: swap: not the object its record names: ' + ' '.join(bad[:8]))
    if same := [i for i in ids if sha(objs[i]) == sha(rows[i][3])]:          # (hardened, that is right only where its object says that nothing was to be done)
        no = {i for i, _, w in unhardened(same, pr, made) if not w.endswith('(tail)') and not w.startswith('unguarded')} if k3.hardened_rows else same
        if no: raise SystemExit('ladder: swap: made anew and the same as before: ' + ' '.join(sorted(no)))
        say('swap: %d units are the same as before, and nothing in them was to be hardened: %s' % (len(same), ' '.join(same)))
    rt = runtime(objs.values(), RUN + '/rt')
    v = trial(objs, rt, None, final=dict(name=name, units=list(objs)), trace=True)
    say('swap %s: %d units, %d made anew: %s' % (name, len(objs), len(ids), 'the judge passes' if v['ok'] else '%s: %s' % (v['how'], ' | '.join(v['why'])[:2000])))
    if not v['ok']: return 1
    if k3.hardened_rows: say('left: ' + '; '.join('%s %s' % x for x in collections.Counter(re.sub(r'^leaves \w+ |, .*$', '', x[2]) for x in unhardened(ids, pr, made)).most_common()))
    good, res, k = '%s/t-%s' % (RUN, trial_key(objs, rt)), os.environ.get('RESULTS') or RES, L + '/rungs/' + name
    shutil.rmtree(k, ignore_errors=True); os.makedirs(k); os.makedirs(res, exist_ok=True)
    for x in 'bzImage', 'System.map', 'vmlinux', 'log': shutil.move(good + '/' + x, k)
    kept_boots(good, res, name)
    if CRATE: SC.record(CRATE, ids, '%s/%s.crate.tsv' % (res, name), name)
    with open('%s/%s.entered.tsv' % (res, name), 'w') as f: f.write(';; bin/ladder swap %s: as bin/ladder batch writes it\n' % name + open(good + '/entered.tsv').read())
    listed_objects(name, [(i, r[1], made[i][0] + '/%s.o' % i if i in made else r[2], objs[i], r[4]) for i, r in rows.items()])
    return 0


def main(argv):
    if argv[:1] == ['_obj']: return _obj(*argv[1:])
    if argv[:1] == ['_trapped']: return _trapped(*argv[1:])
    if argv[:1] == ['_crate']: SC.built(*argv[1:]); return 0
    if argv[:1] == ['_both']: SC.both(*argv[1:]); return 0
    if argv[:1] == ['_trial']: return _trial(argv[1])
    if argv[:1] == ['_group']: return _group(argv[1])
    if not argv or argv[0] in ('-h', '--help'): print(__doc__); return 2
    c, r = argv[0], argv[1:]
    try:
        if c == 'batch':
            p = argparse.ArgumentParser(prog='bin/ladder batch')
            p.add_argument('name'); p.add_argument('ids', nargs='*'); p.add_argument('--to', choices=('text', 'print', 'obj', 'ko', 'link', 'boot'), default='boot')
            for x in '--any-print', '--no-search', '--compare', '--base', '--accepted', '--crate-check', '--cached': p.add_argument(x, action='store_true')
            p.add_argument('--crate', action=argparse.BooleanOptionalAction, default=None)
            p.add_argument('--crate-plant', choices=('field', 'told', 'helper'), default=''); p.add_argument('--plant', action='append', default=[]); p.add_argument('--boots', default=''); p.add_argument('--width', type=int, default=8); p.add_argument('--prints', type=int, default=1); p.add_argument('--chunk', type=int, default=3); p.add_argument('--print-gib', type=int, default=8); p.add_argument('--crate-gib', type=int, default=8); p.add_argument('--crate-seconds', type=int, default=4500); p.add_argument('--print-seconds', type=int, default=570); p.add_argument('--print-rounds', type=int, default=0); p.add_argument('--unit-seconds', type=int, default=0); p.add_argument('--threads', type=int, default=1); p.add_argument('--text', choices=('source', 'own', 'gcc'), default='source')
            a = p.parse_intermixed_args(r)
            if a.accepted: a.text = 'gcc'
            if a.crate is None: a.crate = SC.default(WHICH) and a.text != 'own'
            if a.crate and a.accepted: a.crate_check = True      # (`trapped` reads the whole text's object: it speaks for the linked one where the two are the same code)
            if a.crate_plant:
                if not a.crate or a.plant: raise SystemExit('ladder: --crate-plant is of --crate, and one fault at a time')
                a.crate_check = True; a.to = 'obj'
            if a.crate and a.text == 'own': raise SystemExit('ladder: --crate goes by the file that declares a name, which the text of --text own does not say')
            if big(): a.width = min(a.width, 2)      # (one trial at a time: halves ask the fewest)
            if not re.fullmatch(r'[\w-]+', a.name): raise SystemExit('ladder: a batch\'s name is a word')
            return batch(a)
        os.makedirs(RUN, exist_ok=True)
        if c == 'adopt-reduced': return adopt_reduced(r[0], r[1], argparse.Namespace(text='own'))
        if c == 'adopt': return adopt(r[0], [x for x in r[1:] if x != '--foreign'], '--foreign' in r)
        if c == 'base': return base(r)
        if c == 'swap' and len([x for x in r if x != '--crate']) > 2: return swap(*(w := [x for x in r if x != '--crate'])[:2], w[2:], '--crate' in r)
        if c == 'laid': return laid(*r)
        if c == 'harness': return harness(r[0])
        if c == 'control': return control()
        if c == 'ko-control': return ko_control(r)
        if c == 'names':
            at = {os.path.basename(o)[:-2]: o for o in r}
            # (a position-independent unit has NAME.pi.o beside NAME.o, the same object with its names prefixed)
            for i in [i for i in at if i.endswith('.pi') and i[:-3] in at]: del at[i]
            if other := [i for i in at if i not in tus()]: raise SystemExit('ladder: names: no unit of %s: %s' % (WHICH, ' '.join(other)))
            for x in names_of(at): print('\t'.join(x))
            more = panics.over(WHICH, at)
            for x in more: say('panics: ' + x)
            if not more: say('panics: %d units, none more than plan/panics.tsv has' % len(at))
            return int(bool(more))
        if c == 'checks':
            bad = 0
            for o in r:
                i = os.path.basename(o)[:-2]
                if i not in tus(): raise SystemExit('ladder: checks: no unit of %s: %s' % (WHICH, i))
                x = checks.compared(os.path.join(REF, tus()[i][2]), o); bad |= bool(checks.too_many(x))
                for y in x: print('\t'.join((i,) + y))
                for y in (t := checks.tables(os.path.join(REF, tus()[i][2]), o)): print('\t'.join((i, 'table') + y))
                bad |= bool(t)
            return int(bad)
        if c == 'units': print('\n'.join(ids_of(r) if r else tus())); return 0
        if c == 'prints':
            ids, best = ids_of(r), {}
            for k in os.listdir(CACHE + '/print'):
                m = json.load(open(pdir(k) + '/print.json'))
                if m['status'] == 'ok' and not m['foreign']: best[m['unit']] = max(best.get(m['unit'], (0, '')), (m['at'], pdir(k)))
            for i in ids: print('%s\t%s' % (i, best[i][1] if i in best else '-'))
            return 0 if all(i in best for i in ids) else 1
        if c == 'executed': return executed(*r)
        if c == 'options': return c2ropts.main(r or ['--table'])
        if c == 'table':
            return LT.main(WHICH, {i: source(i) for i in tus()}, batches())
    finally:
        if not os.environ.get('LADDER_KEEP'): shutil.rmtree(RUN, ignore_errors=True)
    print(__doc__); return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
