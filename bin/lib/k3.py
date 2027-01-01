#!/usr/bin/env python3
"""K3's driver (bin/run-k3; plan/K3.md): the ladder. A vmlinux C unit read from gcc -E's output, printed as Rust by Arbace's c2r (with
a C shim beside it for its asm), compiled by the pinned rustc for the kernel's target, passed through the unit's own objtool
step, joined with its shim into the unit's one object, put in a copy of the reference's build tree in the C object's place,
the kernel relinked by Kbuild, booted by bin/kdvmm and judged by bin/judge-boot. K1's driver (bin/lib/k1.py) gives the units.

  pp [ID...]        WORK/i/ID.i by the unit's own command, its SHA-256 the one ref/units-k0.tsv records (K3-D6 (a))
  raise [ID...]     WORK/rs/ID.rs, ID.shim.c, ID.fns.tsv, objects.tsv (Arbace's bin/core-kernel c2r-objects), and ID.by, the print's
                    own record: c2r's commit, its switches, the texts' digests; K3_THREADS units at once (1)
  obj [ID...]       WORK/o/ID.o: rustc's object and the shim's (the unit's own gcc command) each through objtool's step,
                    joined by ld -r
  compare [ID...]   each object's defined symbols, undefined symbols and sections against the reference's, one line a unit
  rung NAME ID...   K3/NAME: a copy of REF's tree with the units' objects in place (the first with the runtime's object, rt),
                    Kbuild's relink (heavy: run it under Arbace's bin/heavy-lock); .k3-build.edn, the build's own record: what printed
                    the units, and whose code each of their functions is in vmlinux (k3_origin.py)
  boot NAME [N|options]  one boot of the rung: results/k3/NAME.{txt,edn} and build-NAME.edn (K0's records' shape); its Nth: NAME-N; at the
                    second command line (OPTIONS below): NAME-options
  entered NAME      one more boot of a recorded rung that stops at each function's first entry, judged: results/k3/NAME.entered.tsv (bin/ladder's columns)
  unentered NAME    results/k3/NAME.unentered.tsv: the units that boot enters nowhere, and what does or would (from ref/reach.tsv and plan/unreached-117.tsv)
  writable          results/k3/writable.tsv: the data that gcc puts into .rodata and the Rust into a section that can be written, over every object in WORK/o: a class of its own
  native [ID...]    (K3_REGS=MODE: native-obj's --regs) WORK/n/ID.o: Arbace's own native back end (bin/core-kernel native-obj) compiles WORK/i/ID.i, no gcc, no rustc and no
                    as; objtool's step as Kbuild runs it; ID.o.by, its record: Arbace's commit, the unit's functions, the object's digest
  native-compare [ID...]    compare, of those objects
  native-rung NAME ID...    rung, with those objects (no runtime's object: they name nothing of core); boot and judge as any rung's
  native-mutant NAME ID MUTANT [LINE]  such a rung with a planted fault (native-obj's --mutant: branch:FN:N, byte:OBJECT:N); its boot must fail the judge
  native-harness ID...      harness/ with this unit's native object on the Rust's side and C's others; ID=MUTANT: must be refused
  ref [LINE]        K3's references, ref/boot-k3.txt and boot-k3-options.txt: K0's build at K3's two command lines, booted twice, judged
  judge NAME        bin/judge-boot ref/boot-k3.txt results/k3/NAME.txt (ref/boot-k0.txt for a boot at K0's command line)
  mutant NAME ID [options]  a rung whose unit ID holds a planted fault (MUTANTS below); its boot must fail the judge
  run NAME ID...    obj, rung, boot, judge
  exec [N]          the executed set (bin/lib/k3_exec.py): WORK/exec.tsv and .blocks, N boots (3) of the reference at each command line joined
  executed TSV      the executed set by unit, for another host: a unit's source, its functions, those run, the first one's place in the order
                    of the first boot, and those run at the first command line alone (WORK/exec.tsv and exec-plain.tsv: `exec N plain`)
  held RUNG         results/k3/held.tsv: each unit of the rung, its functions and blocks run by the boot (exec), and held (harness.tsv);
                    unheld.tsv: the functions neither runs
  record-controls RUNG      the build's record against a scratch changed under it, a missing record, another image, a changed function
  harness [SEED CASES]      lib/'s first units, C against Rust, function by function (harness/): results/k3/harness.tsv
  harness-mutants-judge     its record again, each edit that passed against its reason (harness/equal.tsv)
  harness-mutants [N SEED CASES [UNIT...]]  its controls: N (12) edits a unit and the boot's mutants, each refused or named

ID is a unit's object path with `__` for `/` (lib__string). Default: LADDER, K3-D8's ten. Environment: bin/run-k3.
"""
import contextlib, io, os, re, shlex, shutil, subprocess, sys, time
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import k1, ladder_mod, llvm_args, mutant
from k1 import sha, sh, same

KD, ARBACE, REPO, SRC, REF = k1.KD, k1.ARBACE, k1.REPO, k1.SRC, k1.REF
K3 = os.environ['K3']
WORK = K3 + '/work'
LADDER = ('lib__ctype lib__hexdump lib__cmdline lib__sort lib__string lib__kstrtox lib__bitmap '
          'kernel__printk__printk_ringbuffer init__do_mounts kernel__panic').split()
# the options of the unit's command that change what the C says, as Arbace's reader takes them
# (the kernel's own flags that say what a preprocessed text means, Arbace models each; -ffreestanding is ours: no builtin
# of a name the kernel defines)
READ_OPTS = ('-std=gnu11 -funsigned-char -ffreestanding -fms-extensions -fshort-wchar -fno-strict-overflow -fno-common -fno-builtin-wcslen '
             '-fstrict-flex-arrays=3 -ftrivial-auto-var-init=zero -fzero-init-padding-bits=all -mno-sse -mno-mmx -mno-sse2 -mno-3dnow '
             '-mno-avx -mno-sse4a -mno-80387 -mno-fp-ret-in-387')
# a planted fault a unit: a pattern of names and digits matched once in its Rust, and its replacement (no line of the text itself
# stands here), or a place (mutant.within: a function, a line behind its head, the line's SHA-256, a column, how many bytes, the new ones), each a fault the boot's transcript shows but where said
MUTANTS = {
    # vsnprintf's digits: hex_asc_upper's 0 and 1 exchanged, so the e820 map's addresses print wrong
    'lib__hexdump': (r'(hex_asc_upper: [^=]*= \[\s*)48(,\s*)49', r'\g<1>49\g<2>48'),
    # sized_strscpy's last word: its first byte lost, so a name copied loses a character
    'lib__string': (r'(zero_bytemask\(\w+\))', r'(\1 & !255)'),
    # next_arg splits no `name=value`: a fault this boot does NOT show (its command line names the console the kernel takes by
    # itself), kept as the measure of what the judge sees
    'lib__cmdline': (r'== 61\b', '== 58'),
    # modules (bin/ladder batch --to ko --plant, bin/boot-ko's boot `ko`): ext2 counts its free blocks from the second group on; mbcache never finds an entry by its key, so a value that two
    # files have stands twice on the disk; virtio_blk asks for the even sector below an odd one, which no ext2 of 1 KiB blocks has
    'fs__ext2__balloc': (r'(fn ext2_count_free_blocks\([^{]*\{[^}]*?let mut i: i32 = )0;', r'\g<1>1;'),
    'fs__mbcache': ('__entry_find', 29, 'f641f45669e340c0a0db07adb140d9a5e65aea341482ab9d8ad70a424cb02697', 14, 1, '!'),
    'drivers__block__virtio_blk': ('virtblk_setup_cmd', 123, '5c9099cbb4042f94888a1d23c8d174ceb2f55158e538cd0519f5b1add52bd808', 50, 0, ' & !1'),
    # and bin/boot-fs's: a journal's block that was revoked is written again at the replay; an fsync that waits for nothing, which only the power's end shows; a right read from the disk that may never write
    'fs__jbd2__revoke': (r'(fn jbd2_journal_test_revoke\((?:(?!\n\})[\s\S])*\n    )1(\n\})', r'\g<1>0\2'),
    'fs__ext4__fsync': (r'(fn ext4_fsync_journal\([^{]*\{)', r'\1 if datasync < 2 { return 0; }'),
    'fs__ext4__acl': ('ext4_acl_from_disk', 42, '47d7b2003f799f2cef6569f9b40b8005a2d520bb75c584d2c555a36ce3d029ed', 42, 0, ' & 5'),
}


def mutated(i, t):
    """(the text T of unit I's Rust with its fault of MUTANTS in it, the function or object that has it)"""
    m = MUTANTS[i]
    if len(m) > 2: return mutant.within(t, *m), m[0]
    if (n := len(re.findall(m[0], t))) != 1: raise SystemExit('k3: the planted fault of %s matches %d times' % (i, n))
    return re.sub(m[0], m[1], t), re.findall(r'(?m)^(?:pub )?(?:unsafe )?(?:extern "C" )?(?:fn|static(?: mut)?) (?:r#)?(\w+)', t[:re.search(m[0], t).end()])[-1]


# vmlinux's position-independent C units (arch/x86/boot/startup, run before the kernel's own mapping): NAME.pi.o, not K1's
PI = ('arch__x86__boot__startup__gdt_idt', 'arch__x86__boot__startup__map_kernel')
# (and the two for AMD's encrypted memory, where the reference's configuration has them: alp's)
PI += tuple(i for i in ('arch__x86__boot__startup__sme', 'arch__x86__boot__startup__sev-startup') if os.path.exists('%s/arch/x86/boot/startup/.%s.o.cmd' % (REF, i.split('__')[-1])))
# their code generation as their commands ask (-fPIC -mcmodel=small -fno-jump-tables, hidden.h's visibility: no GOT)
PI_FLAGS = ['-Crelocation-model=pic', '-Ccode-model=small', '-Cjump-tables=no', '-Zdirect-access-external-data=yes', '-Zdefault-visibility=hidden']


hardened_rows = None                       # what a unit's Rust lacks beside gcc's object, where it is hardened too (bin/lib/harden.py's rows)
for_a_lot = contextlib.nullcontext       # what stands by while a lot of units is compiled (bin/lib/harden.py's: one objcopy for all)


def tus():
    f = WORK + '/tus.tsv'
    if not os.path.exists(f):
        os.makedirs(WORK, exist_ok=True)
        k1.BUILD, k1.TUS = REF, f
        k1.tus()
    u = {t[0]: t for t in (l.rstrip('\n').split('\t') for l in open(f))}
    for i in PI: u[i] = pi_tu(i)
    which = os.environ.get('LADDER_REF')
    if which: u.update({i: t[:5] for i, t in ladder_mod.tus(REPO, which, REF).items() if i not in u})
    return u


def pi_tu(i):
    """A `.pi` member's unit (K3-Q11): NAME.c's own command into NAME.o and its objtool step, as k1.tus reads one; Kbuild then makes
    NAME.pi.o of NAME.o (obj1)."""
    o = i.replace('__', '/') + '.o'
    d, b = os.path.split(o)
    saved = [l for l in open(os.path.join(REF, d, '.%s.cmd' % b)) if l.startswith('savedcmd_')][0].split(':=', 1)[1].strip()
    comp, _, rest = saved.partition(';')
    src, rest = comp.split()[-1], rest.strip()
    comp = re.sub(r'-Wp,-MMD,\S+\s+', '', comp).strip()[:-len(src)].strip()
    return [i, src, o, comp, rest[:-len(o)].strip() if rest else '']


def out(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, check=True, **kw).stdout


def pp(ids):
    rec = {l.split('\t')[1]: l.rstrip('\n').split('\t')[2] for l in open(REPO + '/ref/units-k0.tsv') if not l.startswith(';;')}
    os.makedirs(WORK + '/i', exist_ok=True)
    bad = 0
    for i in ids:
        t = tus()[i]
        p = '%s/i/%s.i' % (WORK, i)
        sh(t[3].replace(' -c -o ' + t[2], ' -E -o ' + shlex.quote(p)) + ' ' + t[1], cwd=REF, check=True)
        ok = sha(p) == rec.get(os.path.relpath(t[1], SRC) if t[1].startswith('/') else '@out/' + t[1])
        bad += not ok
        print('pp %-36s %8d bytes, %s' % (i, os.path.getsize(p), 'the recorded digest' if ok else 'NOT the recorded digest'))
    return 1 if bad else 0


def raise_(ids):
    d = WORK + '/rs'
    os.makedirs(d, exist_ok=True)
    lst = WORK + '/raise.tsv'
    with open(lst, 'w') as f:
        for i in ids:
            f.write('%s\t%s/i/%s.i\t%s\n' % (i, WORK, i, READ_OPTS + (' -fPIC' if i in PI else '')))   # K3-D24: a trap in such a unit
            for x in 'rs', 'shim.c', 'fns.tsv', 'by':
                if os.path.exists('%s/%s.%s' % (d, i, x)): os.remove('%s/%s.%s' % (d, i, x))
    at = c2r_at()
    st = subprocess.run([ARBACE + '/bin/core-kernel', 'c2r-objects', lst, d] + os.environ.get('K3_THREADS', '').split(), cwd=ARBACE).returncode
    if c2r_at() != at: print('k3 raise: Arbace changed under the print; nothing recorded'); return 1
    for i in ids: printed(i, at)
    return st


def c2r_at():
    """The Arbace that prints: its commit, and the digest of what differs from it in c2r's own paths, if anything does."""
    git = lambda *a: subprocess.run(['git', '-C', ARBACE] + list(a), capture_output=True, check=True).stdout
    d = git('diff', 'HEAD', '--', 'arbace', 'bin/lib/core', 'bin/core-kernel') + git('ls-files', '-o', '--exclude-standard', '--', 'arbace')
    return git('rev-parse', 'HEAD').decode().strip() + ('+' + k1.hashlib.sha256(d).hexdigest()[:16] if d else '')


def text_shas(i):
    """The digests of a unit's texts, its Rust and its shim's C."""
    return [sha(p) if os.path.exists(p) else '-' for p in ('%s/rs/%s.%s' % (WORK, i, x) for x in ('rs', 'shim.c'))]


def printed(i, at):
    """WORK/rs/ID.by, written as the unit is printed: c2r's commit, the switches it marked functions with, the texts' digests. Every
    later step takes these from here, never from the scratch as it then stands."""
    rs, fns = '%s/rs/%s.rs' % (WORK, i), '%s/rs/%s.fns.tsv' % (WORK, i)
    if not os.path.exists(rs): return
    rows = [l.rstrip('\n').split('\t') for l in open(fns)] if os.path.exists(fns) else []
    sw = sorted({r[-1] for r in rows if re.match(r'C2R_[A-Z_]+$', r[-1])})
    asm = sorted(r[0] for r in rows if len(r) > 1 and r[1] == 'C')     # whole functions gcc compiles, in the shim
    with open('%s/rs/%s.by' % (WORK, i), 'w') as f:
        f.write('c2r\t%s\nswitches\t%s\nrs\t%s\nshim\t%s\ngcc\t%s\n' % ((at, ' '.join(sw)) + tuple(text_shas(i)) + (' '.join(asm),)))


# A function without a word about inlining is put in early (rustc's MIR inliner, at opt-level 2 and 3) whether it stands in the unit's text or in the shared crate: without this word the two are other code there. For every unit
# and the crate, not for core, whose functions the units would then get as copies of their own. A static that such a function names is global in rustc's object: plain_names makes it local again, whether it gets another name or not.
EARLY = '-Zcross-crate-inline-threshold=always'
# rustc's MIR inliner follows the calls among a crate's own functions to see which could come back to their caller, and where that goes deeper than the recursion limit (128) it puts no function of the same crate into that caller, not even
# one marked inline(always). A function of another crate is asked nothing of the kind. So over the shared crate other functions were put in early than in the unit's whole text (net/ipv4/igmp: ip_mc_source, ip_mc_msfilter; 256 did there).
# It is a choice of the compiler's and no meaning; the limit stands above any depth of the kernel's, for every unit and the crate.
DEEP = '-Zcrate-attr=recursion_limit="4096"'


def rust():
    """(rustc, its flags with the sysroot)"""
    s, env = REPO + '/bin/rust-sysroot', dict(os.environ, RUST_CONFIG=REF + '/.config')      # the options of the kernel the unit goes into
    fl = out([s, '--flags'], env=env).split('\n')[:-1]
    return out([s, '--rustc']).strip(), fl + ['--sysroot', out([s], env=env).strip(), '-Zfunction-sections=n', '-Cdebuginfo=0', EARLY, DEEP]


def rust_lacks():
    """What gcc's options give the C of REF's kernel and rustc has no option for."""
    return out([REPO + '/bin/rust-sysroot', '--lacks'], env=dict(os.environ, RUST_CONFIG=REF + '/.config')).split('\n')[:-1]


def rustc(rs, crate, o, more=(), ir=None):
    """RS's object O and, where IR names a file, LLVM's last IR of it there: the object is the same with and without. A panic's place names the
    file alone, never the folder it was compiled in: the same texts give the same bytes wherever they stand. CRATE is a unit's name:
    a crate's holds no hyphen and no dot (x509.asn1). The name whole is its metadata, from which rustc hashes the crate's part of each name: a-b and a_b, two units of one crate name, have no global of one name."""
    exe, fl = rust()
    r = subprocess.run([exe] + fl + ['--remap-path-prefix=' + os.path.dirname(rs) + '/='] + list(more) + ['--crate-type', 'lib', '--crate-name', re.sub(r'[-.]', '_', crate), '-Cmetadata=' + crate, '-Dunsafe_op_in_unsafe_fn', '-Awarnings', '--emit', 'obj=' + o + (',llvm-ir=' + ir if ir else ''), rs],
                       capture_output=True, text=True, env=dict(os.environ, RUSTC_BOOTSTRAP='1'))
    if r.returncode != 0:
        print(r.stderr[:4000]); raise SystemExit('k3: rustc refuses ' + rs)


def used_shim(rust, shim, to):
    """The shim without the entry functions the Rust's object does not name (Arbace's shim-text marks each)."""
    used, keep, r = {l.split()[-1] for l in out(['nm', '-u', rust]).splitlines()}, True, []
    for l in open(shim):
        m = re.match(r'/\* c2r-(entry (\S+)|aliases) \*/', l)
        if m: keep = m.group(2) is None or m.group(2) in used
        if keep: r.append(l)
    open(to, 'w').writelines(r)
    return to


def nameless(i, shim):
    """The types a shim's text names in a parameter list and defines nowhere before it: a structure that only an object's declaration defined in the C (`struct slot { .. } first;`) and c2r left out.
    Behind a pointer gcc only warns of it, and `obj1` compiles shims with -w; the operand's size is then not the C's. By the unit's own command, syntax alone; it is no part of an object's key."""
    t = tus()[i]
    c = 'LC_ALL=C ' + t[3].replace(' -c -o ' + t[2], ' -fsyntax-only ') + ' -x cpp-output ' + shlex.quote(shim)
    r = sh(c, cwd=REF, capture_output=True, text=True)
    return sorted(set(re.findall(r"warning: '([^']+)' declared inside parameter list", r.stderr)))


def by(path):
    """A record of a print or an object (KEY tab VALUE); none is an error."""
    if not os.path.exists(path): raise SystemExit('k3: no record %s: print the unit with bin/run-k3 raise' % path)
    return dict(l.rstrip('\n').split('\t', 1) for l in open(path))


def own_name(s):
    """The C name of a unit's own function or variable, of rustc's mangled one; '' for c2r's own and what is no unit's."""
    m = re.match(r'_RNvCs[0-9A-Za-z]*_(\d+)_?', s)        # the crate itself, then the function: nothing between them
    m = m and re.match(r'(\d+)_?(\w+)$', s[m.end() + int(m[1]):])
    return m[2] if m and int(m[1]) == len(m[2]) and not m[2].startswith('c2r_') else ''


def helped(s):
    """The name for a function of c2r's own, of rustc's mangled one: the function it serves, a dot, and what it is, as gcc names a part of a function (`__schedule.c2r_ra`: its body behind an entry in assembly; `.c2r_down` and
    `.c2r_on`: a call with the stack moved; `.c2r_cleanup`: what C's cleanup attribute runs; `.c2r_key`); None for any other. A stop's report and a sleeping task's stack show it."""
    m = re.search(r'c2r_rt7CleanupNCNv(?:B[0-9A-Za-z]*_|Cs[0-9A-Za-z]*_(\d+)_?)', s)                               # (the closure of the function that has the variable)
    if m:
        k = re.match(r'(\d+)_?', s[m.end() + int(m[1] or 0):]); i = m.end() + int(m[1] or 0) + (k.end() if k else 0)
        return s[i:i + int(k[1])] + '.c2r_cleanup' if k and len(s) >= i + int(k[1]) else None
    m = re.match(r'_RI?NvCs[0-9A-Za-z]*_(\d+)_?', s); m = m and re.match(r'(\d+)_?(c2r_(?:ra|down|on|key)_\w+)', s[m.end() + int(m[1]):])
    if not m or len(m[2]) < int(m[1]): return None
    k, b = re.match(r'(c2r_(?:ra|down|on|key))_(\w+)', m[2][:int(m[1])]).groups(); q = re.match(r'(\d+)q_(?=.)', b)
    if q and len(b) - q.end() == int(q[1]): b = b[q.end():]                                                       # (10q___schedule is __schedule: a name that begins with _ comes with its length)
    return re.sub(r'(__\d+)+$', '', b) + '.' + k if k == 'c2r_key' else b + '.' + k


def helper_names(t, taken, sizes):
    """{rustc's name: another} for what has no name in C or not that one, of the symbols T (readelf's lines, split): a string constant c2r_str_N gets `.Lc2r_str_N`, which the kernel's own list of names leaves out, as gcc's
    `.LC5`; a static of a function's, c2r_static_FUNCTION__NAME, gets NAME.N, as gcc numbers its own (the numbers are not gcc's); a part of a variable that LLVM split, NAME.0, stands under NAME where it is as large as C's
    (SIZES: {C's name: its sizes}) and alone, else under NAME.0; a function of c2r's own gets the name of the one it serves (helped). No name is given that TAKEN has or that was given before."""
    r, n, split = {}, 0, {}
    def free(b):
        nonlocal n
        while '%s.%d' % (b, n) in taken: n += 1
        taken.add('%s.%d' % (b, n)); n += 1
        return '%s.%d' % (b, n - 1)
    for p in t:
        x = p[3] == 'FUNC' and helped(p[7])
        if x:
            if x in taken: x = free(x)
            r[p[7]] = x; taken.add(x); continue
        m = p[3] in ('OBJECT', 'NOTYPE') and re.match(r'_RNvCs[0-9A-Za-z]*_(\d+)_?', p[7])
        m = m and re.match(r'(\d+)_?(\w+?)(\.\d+)?$', p[7][m.end() + int(m[1]):])
        if not m or int(m[1]) != len(m[2]): continue
        if m[2].startswith('c2r_str_'):
            x = '.L' + m[2] + (m[3] or '')
            if x not in taken: r[p[7]] = x; taken.add(x)
        elif m[2].startswith('c2r_static_'):
            b = re.sub(r'__\d+x$', '', m[2][11:]); q = re.search(r'__(\d+)q_(?=.)', b)                      # (__5q___msg is __msg: a name that begins with _ comes with its length; __2x: the second of a name)
            r[p[7]] = free(b[q.end():] if q and len(b) - q.end() == int(q[1]) else b.rsplit('__', 1)[-1])
        elif m[3] and not m[2].startswith('c2r_'): split.setdefault(m[2], []).append((p[7], int(p[2], 0), m[3]))
    for b, x in split.items():
        for s, z, k in x:
            if len(x) == 1 and z in sizes.get(b, ()) and b not in taken: r[s] = b; taken.add(b)
            elif b + k not in taken: r[s] = b + k; taken.add(b + k)
            else: r[s] = free(b)
    return r


WEAK = '.c2r_weak'


def two_names(o):
    """{helper: what keeps it, or ''} of the names NAME.c2r_weak in O: c2r defines a weak NAME by such a global one and `.set`s NAME to it (stable rustc has no weak definition), so its place has two names where C's has one,
    and the kernel, asked for a place's name, gives the one that isn't weak. '' where NAME is there, weak, at the same place, of the same size and kind, and no relocation asks for the helper: then it can go."""
    if WEAK not in (t := out(['readelf', '-sW', o])): return {}
    at = {p[7]: p[1:7] for p in (l.split() for l in t.splitlines()) if len(p) == 8 and p[0].endswith(':') and p[0] != 'Num:'}
    asked = {re.sub(r'[+-]0x[0-9a-f]+$', '', l.split(None, 2)[2]) for l in out(['objdump', '-r', o]).splitlines() if WEAK in l}
    def why(n):
        a, b = at[n], at.get(n[:-len(WEAK)])
        if n in asked: return 'a relocation asks for it'
        if not b or b[5] == 'UND': return 'the object has no other name for its place'
        return '' if b[3] == 'WEAK' and [a[k] for k in (0, 1, 2, 5)] == [b[k] for k in (0, 1, 2, 5)] else 'the weak name stands for something else'
    return {n: why(n) for n in at if n.endswith(WEAK)}


def one_name(o, *more):
    """The helpers of `two_names` out of O and its parts MORE; one that something keeps stays, and with it the unit is refused (`ladder.names_once`). How many went."""
    n = 0
    for x in (o,) + more:
        if go := sorted(h for h, why in two_names(x).items() if not why):
            with open(x + '.weak', 'w') as f: f.write(''.join('%s\n' % h for h in go))
            subprocess.run(['objcopy', '--strip-symbols=' + x + '.weak', x], check=True); os.remove(x + '.weak')
        if x == o: n = len(go)
    return n


def plain_names(o, *more, changed=(), twice=(), sizes={}):
    """The unit's own functions and variables under the names its C gives them, not rustc's mangled ones: the kernel looks them up by their symbols (a struct_ops' stubs in the BTF, a
    per-CPU variable a BPF program names, a probe's place, a stop's report). They become local, as C's static ones are and rustc's are not where a table names them. Only what has a name that nothing else in the object has; two of one name keep rustc's,
    and so do other names of c2r's own (a compound literal's, c2r_literal_NAME), and those become local all the same: rustc has them global where a function that it may put in elsewhere names them. A static function that the shim calls has a global name of c2r's until the two are one object (c2r_rs_HASH_NAME); /proc/net/ptype showed arp's so. MORE: the object's parts, given the same names. {rustc's name: C's}.
    A function of CHANGED, whose arguments LLVM changed (llvm_args.py), is NAME.isra.0, as gcc names its own of that kind: by the bare name a probe or a BPF program would read other registers
    than it means, without an error. What c2r or LLVM named: helper_names. One of TWICE, which C's kernel has once, in another unit, is NAME.rust.0: a kprobe refuses a name that stands twice, and BPF takes the first."""
    r, have, new, all_ = {}, set(), {}, []
    for l in out(['readelf', '-sW', o]).splitlines():
        p = l.split()
        if len(p) != 8 or not p[0].endswith(':') or p[6] == 'UND' and p[7] == '': continue
        have.add(p[7]); all_.append(p)
        n = own_name(p[7]) or (re.match(r'c2r_rs_[0-9a-f]{8}_(\w+)$', p[7]) or [0, ''])[1]
        if n and p[3] in ('FUNC', 'OBJECT'): r.setdefault(n + ('' if p[3] == 'OBJECT' else '.isra.0' if n in changed else '.rust.0' if n in twice else ''), []).append(p[7])
    new = {x[0]: n for n, x in r.items() if len(x) == 1 and n not in have}
    new.update(helper_names([p for p in all_ if p[6] != 'UND' and p[7] not in new], have | set(new.values()), sizes))
    own = {p[7] for p in all_ if p[4] == 'GLOBAL' and p[6] != 'UND' and p[7].startswith('_R')} - set(new)
    if new or own:
        with open(o + '.names', 'w') as f: f.write(''.join('%s\n' % x for x in sorted(own | set(new))))
        for x in (o,) + more: subprocess.run(['objcopy', '--localize-symbols=' + o + '.names', x], check=True)
        with open(o + '.names', 'w') as f: f.write(''.join('%s %s\n' % x for x in sorted(new.items())))
        for x in (o,) + more: subprocess.run(['objcopy', '--redefine-syms=' + o + '.names', x], check=True)
        os.remove(o + '.names')
    return {s: n for s, n in new.items() if not n.startswith('.L')}


def fails_told(rs):
    """How often the Rust text RS calls __stack_chk_fail by itself: the entry of a function with a variable list of arguments is c2r's own assembly, its guard word the kernel's, per CPU, and compared there (Arbace's doc/core/SPEC.md §15.36)."""
    return open(rs).read().count('"call __stack_chk_fail"')


def protected(o, told=0):
    """Does O have rustc's stack protector? It reads __stack_chk_guard as a plain global; Alpine's kernel has it, per CPU: it would link, and protect
    nothing. Told by the call it always makes, once a function, beyond those that the text makes (TOLD: fails_told): a unit may define the guard, or set it, by its own text."""
    return sum(' __stack_chk_fail ' in l for l in out(['readelf', '-rW', o]).splitlines() if not word_of_address(l)) != told


def word_of_address(l):
    """Is L, a line of readelf's, a word that holds an address? It calls nothing: kernel/panic defines __stack_chk_fail, and its export names it. (bin/ladder's obj_how leaves this one question out of an object's key: it only takes a refusal away.)"""
    return bool(re.search(r' R_(X86_64_64|AARCH64_ABS64) ', l))


def obj1(i, rs=None, o=None, planted=False):
    """The unit's object from its Rust text and its shim, objtool's step run; ID.o.by its record: the print's, and the object's digest.
    A text that is not the one printed is refused, but for a planted fault, which the record names."""
    own = o is None
    if own:
        b = by('%s/rs/%s.by' % (WORK, i))
        if text_shas(i) != [b['rs'], b['shim']]:
            if not planted: raise SystemExit('k3: the text of %s is not the one %s/rs/%s.by records' % (i, WORK, i))
            b['rs'], b['shim'] = text_shas(i); b['planted'] = 'a fault, by hand'
    t = tus()[i]
    d = WORK + '/o'
    os.makedirs(d, exist_ok=True)
    rs, o = rs or '%s/rs/%s.rs' % (WORK, i), o or '%s/%s.o' % (d, i)
    rustc(rs, i, o + '.rust', PI_FLAGS if i in PI else (), o + '.ll')
    # the static functions whose arguments LLVM changed, and those that a call gives nothing for an argument they don't read (O.args)
    ch, un = llvm_args.changed(open(rs).read(), open(o + '.ll').read(), own_name)
    with open(o + '.args', 'w') as f: f.write(''.join('changed\t%s\t%s\n' % x for x in sorted(ch.items())) + ''.join('unread\t%s\t%s\n' % x for x in sorted(un.items())))
    os.remove(o + '.ll')
    if protected(o + '.rust', fails_told(rs)): raise SystemExit('k3: the driver refuses %s: its Rust calls __stack_chk_fail where its text doesn\'t: rustc\'s stack protector is not the kernel\'s' % i)
    parts = [o + '.rust']
    shim = '%s/rs/%s.shim.c' % (WORK, i)
    if os.path.exists(shim):
        shim = used_shim(o + '.rust', shim, o + '.shim.c')
        c = t[3].replace(' -c -o ' + t[2], ' -w -c -o ' + shlex.quote(o + '.shim')) + ' -x cpp-output ' + shlex.quote(shim)
        r = sh(c, cwd=REF, capture_output=True, text=True)
        if r.returncode != 0:
            print(r.stderr[:4000]); raise SystemExit('k3: gcc refuses the shim of ' + i)
        parts.append(o + '.shim')
        # a unit all of __init (the reference's object has no .text): its shim's helpers are too, else modpost refuses their
        # references to init data
        ref_ = sections(os.path.join(REF, t[2]))
        if '.text' not in ref_ and '.init.text' in ref_: subprocess.run(['objcopy', '--rename-section', '.text=.init.text', o + '.shim'], check=True)
    # objtool on each part, as Kbuild runs it on each compiler's output (it takes no linked object without --link)
    for p in parts if t[4] else []:
        r = sh(t[4] + ' ' + shlex.quote(p), cwd=REF, capture_output=True, text=True)
        for l in (r.stdout + r.stderr).splitlines():
            print('   objtool %s: %s' % (i, l.replace(p + ': ', '')))
        if r.returncode != 0:
            raise SystemExit('k3: objtool refuses ' + i)
    subprocess.run(['ld', '-m', 'elf_x86_64', '-r', '-z', 'noexecstack', '-o', o] + parts, check=True)
    if i in PI:   # what Kbuild makes of it (the rung's own make does it again): each name must be one of vmlinux's
        p = o[:-2] + '.pi.o'
        subprocess.run(['objcopy', '--prefix-symbols=__pi_', o, p], check=True)
        have = {l.split()[-1] for l in open(REF + '/System.map')}
        bad = [n for n in (l.split()[-1] for l in out(['nm', '-u', p]).splitlines()) if n not in have]
        if bad: raise SystemExit('k3: %s names what vmlinux has not: %s' % (p, ' '.join(bad)))
    if own:
        with open(o + '.by', 'w') as f: f.write(''.join('%s\t%s\n' % x for x in dict(b, object=sha(o)).items()))
    return o


REGS = os.environ.get('K3_REGS')     # native-obj's --regs (block, loop, body): the register allocator, off without it


def native(ids, mutant=None, sub='n'):
    """Each unit's object by Arbace's own native back end, from the text gcc -E gave; ID.o.by, its record. With a mutant, one unit's in SUB."""
    d = '%s/%s' % (WORK, sub)
    os.makedirs(d, exist_ok=True)
    at = c2r_at()
    for i in ids:     # a process a unit: units in one hold each other's memory
        lst = '%s/%s.tsv' % (d, i)
        with open(lst, 'w') as f: f.write('%s\t%s/i/%s.i\t%s\n' % (i, WORK, i, READ_OPTS + (' -fPIC -mcmodel=small' if i in PI else '')))
        for x in 'o', 'o.by':
            if os.path.exists('%s/%s.%s' % (d, i, x)): os.remove('%s/%s.%s' % (d, i, x))
        subprocess.run([ARBACE + '/bin/core-kernel', 'native-obj', lst, d, '--skip-rax-setup'] + (['--regs', REGS] if REGS else []) + (['--mutant', mutant] if mutant else []), cwd=ARBACE)
    if c2r_at() != at: print('k3 native: Arbace changed under the compile; nothing recorded'); return 1
    bad = 0
    for i in ids:
        o, t = '%s/%s.o' % (d, i), tus()[i]
        if not os.path.exists(o): print('k3 native: no object of ' + i); bad = 1; continue
        if t[4]:
            r = sh(t[4] + ' ' + shlex.quote(o), cwd=REF, capture_output=True, text=True)
            for l in (r.stdout + r.stderr).splitlines(): print('   objtool %s: %s' % (i, l.replace(o + ': ', '')))
            if r.returncode != 0: print('k3 native: objtool refuses ' + i); os.remove(o); bad = 1; continue
        with open(o + '.by', 'w') as f:
            f.write('native\t%s\n%s%sobject\t%s\n' % (at, 'regs\t%s\n' % REGS if REGS else '', 'planted\t%s\n' % mutant if mutant else '', sha(o)))
    return bad


def native_harness(ids):
    """harness/ whole, the C objects against themselves but for one unit's, the native one. ID=MUTANT takes the object with that fault: it
    must be refused."""
    import k3_harness as h
    st = 0
    for a in ids:
        i, _, m = a.partition('=')
        sub = 'n-mutant' if m else 'n'
        if m and native([i], m, sub): return 1
        d = WORK + '/harness-native'
        if i not in h.UNITS: raise SystemExit('k3 native-harness: %s is no unit of the harness' % i)
        exe = h.link(REF, lambda u: '%s/%s/%s.o' % (WORK, sub, u) if u == i else os.path.join(REF, u.replace('__', '/') + '.o'), None, h.UNITS, d)
        c, o, _, _ = h.run(exe, 1, 5000, d)
        last = (o.strip().splitlines() or ['no output'])[-1]
        same = c == 0 and last.startswith('harness: ')
        st |= same == bool(m)
        print('k3 native-harness %s: %s (status %d; %s)' % (a, ('PASSES' if same else 'refused') if m else ('the same' if same else 'DIFFERS'), c, last[:160]))
    return st


def syms(o):
    """({defined global name: letter}, {undefined names})"""
    de, un = {}, set()
    for l in out(['nm', o]).splitlines():
        p = l.split()
        if len(p) == 2 and p[0] == 'U': un.add(p[1])
        elif len(p) == 3 and p[1].isupper(): de[p[2]] = p[1]
    return de, un


def sections(o):
    s = {}
    for l in out(['objdump', '-h', o]).splitlines():
        p = l.split()
        if p and p[0].isdigit() and int(p[2], 16):
            s[p[1]] = s.get(p[1], 0) + int(p[2], 16)
    return {k: v for k, v in s.items() if not re.match(r'\.(comment|note|discard\.addressable)', k)}


def compare(ids, sub='o'):
    bad = 0
    for i in ids:
        a, b = os.path.join(REF, tus()[i][2]), '%s/%s/%s.o' % (WORK, sub, i)
        (da, ua), (db, ub) = syms(a), syms(b)
        db2 = {n: k for n, k in db.items() if not re.match(r'_R|c2r_', n)}
        miss, extra = sorted(set(da) - set(db2)), sorted(set(db2) - set(da))
        more, less = sorted(ub - ua), sorted(ua - ub)
        sa, sb = sections(a), sections(b)
        bad += bool(miss or extra)
        print('%-34s defined %d%s%s; undefined +%s -%s; sections %s' % (
            i, len(da), ', MISSING ' + ' '.join(miss) if miss else ' all', ', EXTRA ' + ' '.join(extra) if extra else '',
            ','.join(more) or '0', ','.join(less) or '0',
            ' '.join('%s:%d/%d' % (k, sb.get(k, 0), sa.get(k, 0)) for k in sorted(set(sa) | set(sb)))))
    return 1 if bad else 0


def rt(objs, o, kernel=True):
    """The runtime's object: rust/rt.rs (the panic handler: printk and the kernel's BUG(), with its table's entry where REF's configuration has one;
    not KERNEL: a harness's, which stops at panic()) with what the units name of core and no more (function sections of the sysroot's libcore,
    ld -r --gc-sections from the undefined names)."""
    on = set(re.findall(r'(?m)^CONFIG_(\w+)=y$', open(REF + '/.config').read()))
    cfg = [c for c, k in (('generic_bug', 'GENERIC_BUG'), ('bug_verbose', 'DEBUG_BUGVERBOSE')) if k in on] if kernel else ['harness']
    rustc(REPO + '/rust/rt.rs', 'k3_rt', o + '.rt', ['--cfg=' + c for c in cfg])
    parts = objs + [o + '.rt']
    need = sorted({u for x in parts for u in syms(x)[1] if u.startswith('_R')} - {n for x in parts for n in syms(x)[0]})
    fl = rust()[1]
    core = fl[fl.index('--sysroot') + 1] + '/lib/rustlib/x86_64-unknown-none/lib/libcore.rlib'
    if not need: shutil.copyfile(o + '.rt', o); return need        # a unit that names nothing of core (a harness's: a kernel has some that do)
    d = o + '.core'
    os.makedirs(d, exist_ok=True)
    subprocess.run(['ar', 'x', core], cwd=d, check=True)
    members = [os.path.join(d, m) for m in sorted(os.listdir(d)) if m.endswith('.o')]
    subprocess.run(['ld', '-m', 'elf_x86_64', '-r', '-z', 'noexecstack', '--gc-sections', '-T', REPO + '/rust/rt.lds', '-o', o, o + '.rt'] + members +
                   [a for n in need for a in ('-u', n)], check=True)
    shutil.rmtree(d)
    return need


def rung(name, ids, objs=None, own=False):
    """own: the objects are Arbace's native back end's, whole: no runtime's object goes with them."""
    b = '%s/%s' % (K3, name)
    if not os.path.exists(b + '/vmlinux'):
        os.makedirs(K3, exist_ok=True)
        subprocess.run(['cp', '-a', REF, b], check=True)
    objs = objs or {i: '%s/o/%s.o' % (WORK, i) for i in ids}
    if os.path.exists(b + '/.k3-build.edn'): os.remove(b + '/.k3-build.edn')     # written again when this build is whole
    made = {i: by(objs[i] + '.by') for i in ids}
    for i in ids:
        if made[i]['object'] != sha(objs[i]): print('k3 rung: %s is not the object its record names' % objs[i]); return 1
    r = '%s/o/rt-%s.o' % (WORK, name)
    need = [] if own else rt(list(objs.values()), r)
    if not own: print('k3 rung %s: the runtime\'s object holds %d names of core (%s)' % (name, len(need), ', '.join(re.sub(r'^_RN\w*?_4core', 'core.', n) for n in need) or 'none'))
    env = k1.make_env()
    hf = shlex.split(env.get('KD_HOSTFLAGS', ''))
    make = lambda log: subprocess.run(['make', '-C', SRC, 'O=' + b, 'ARCH=x86_64', '-j4'] + k1.MAKEVARS + hf + ['bzImage'], env=env, stdout=open(log, 'w'),
                                      stderr=subprocess.STDOUT).returncode
    # the tree built by Kbuild at its own path first (a copy of REF's rebuilds: its commands name their output directory), once
    if not os.path.exists(b + '/.k3-base'):
        if make('%s/%s-1.log' % (WORK, name)): print('k3 rung: the first make failed (%s/%s-1.log)' % (WORK, name)); return 1
        open(b + '/.k3-base', 'w').close()
    # the runtime's object goes with the first unit but a .pi one, whose every name Kbuild prefixes
    host = next((i for i in ids if i not in PI), None)
    if need and not host: print('k3 rung: %d names of core and no unit to hold them' % len(need)); return 1
    # an earlier rung's units not in this one go back to the C objects
    marks = b + '/.k3-units'
    old = open(marks).read().split() if os.path.exists(marks) else []
    placed = []
    for i in dict.fromkeys(old + list(ids)):
        o = tus()[i][2]
        if i in objs:
            if i == host and not own:
                subprocess.run(['ld', '-m', 'elf_x86_64', '-r', '-z', 'noexecstack', '-o', os.path.join(b, o), objs[i], r], check=True)
            else: shutil.copy(objs[i], os.path.join(b, o))
        else: shutil.copy(os.path.join(REF, o), os.path.join(b, o))
        placed.append(o)
    open(marks, 'w').write(' '.join(ids))
    time.sleep(1)
    for o in placed: os.utime(os.path.join(b, o))
    log = '%s/%s.log' % (WORK, name)
    if make(log): print('k3 rung: make failed (%s)' % log); print('\n'.join(open(log).read().splitlines()[-15:])); return 1
    built = [l.split() for l in open(log).read().splitlines() if re.match(r'\s+[A-Z]+\s', l)]
    hit = [x[1] for x in built if x[0] in ('CC', 'AS') and x[1] in placed]
    if hit: print('k3 rung: Kbuild compiled the C again for ' + ' '.join(hit)); return 1
    smap = {}
    for l in open(b + '/System.map'):
        p = l.split(); smap.setdefault(p[2], p[0])
    build_facts(b, name, ids, objs, made)
    print('k3 rung %s: %d units %s (%s); vmlinux %s, bzImage %s' % (name, len(ids), 'by Arbace\'s native back end' if own else 'in Rust', ' '.join(ids), sha(b + '/vmlinux')[:16], sha(b + '/arch/x86/boot/bzImage')[:16]))
    return 0


def build_facts(b, name, ids, objs, made):
    """K3/NAME/.k3-build.edn, the build's own record, written once beside its image: the units, c2r's commits and switches, the texts'
    digests, and whose code the units' functions are in vmlinux (k3_origin). boot reads this and nothing of the scratch."""
    import k3_origin as g
    v, q = g.image(b + '/vmlinux'), lambda s: '"%s"' % s
    if all('native' in made[i] for i in ids): return native_facts(b, name, ids, objs, made, g, v, q)
    at, sw, rows, tot = {}, {}, [], [0] * 5
    for i in ids:
        m = made[i]
        at.setdefault(m['c2r'], []).append(i)
        for s in m['switches'].split(): sw.setdefault(s, []).append(i)
        shim = objs[i] + '.shim'
        r = g.origin(v, g.Elf(os.path.join(REF, tus()[i][2])), {'rustc': g.Elf(objs[i] + '.rust'), 'gcc': g.Elf(shim) if m['shim'] != '-' and os.path.exists(shim) else None},
                     '__pi_' if i in PI else '', set(m['gcc'].split()))
        n = [len(r['rustc']), r['bytes']['rustc'], len(r['gcc']), r['bytes']['gcc'], len(r['replaced'])]
        tot = [x + y for x, y in zip(tot, n)]
        rows.append('  %s {:rs %s :shim %s :rustc %d :gcc %d%s%s%s}' % (q(i), q(m['rs']), q(m['shim']), n[0], n[2],
                    ' :c-whole [%s]' % ' '.join(map(q, sorted(r['whole']))) if r['whole'] else '', ' :replaced [%s]' % ' '.join(map(q, sorted(r['replaced']))) if r['replaced'] else '',
                    ' :planted %s' % q(m['planted']) if 'planted' in m else ''))
        if 'options' in m: rows[-1] = rows[-1][:-1] + ' :options %s}' % q(m['options'])
    vec = lambda d: '{%s}' % ' '.join('%s [%s]' % (q(k), ' '.join(map(q, x))) for k, x in d.items())
    with open(b + '/.k3-build.edn', 'w') as f:
        f.write(':rust [%s]\n :c2r %s  ;; Arbace\'s commit that printed each\n' % (' '.join(map(q, ids)), vec(at)))
        if sw: f.write(' :c2r-switches %s  ;; off by default (C2R_ASSERT_FOLD: Arbace\'s K3-D27, not ruled)\n' % vec(sw))
        f.write(' :origin {:rustc %d :rustc-bytes %d :gcc %d :gcc-bytes %d :replaced %d}  ;; the units\' functions in vmlinux, by the object their bytes came from\n' % tuple(tot))
        f.write(' :units {  ;; :gcc the shim\'s; :c-whole a function of the unit that is C whole; :replaced a weak one, by a strong one elsewhere\n%s}\n' % '\n'.join(rows))
        f.write(' :image %s' % q(sha(b + '/arch/x86/boot/bzImage')))
    print('k3 rung %s: %d functions of rustc\'s (%d bytes) and %d of gcc\'s (%d bytes) in vmlinux; %d weak ones replaced; C whole: %s' % (
        (name,) + tuple(tot) + (', '.join(re.findall(r'"(\w+)"', ' '.join(re.findall(r':c-whole \[([^]]*)', '\n'.join(rows))))) or 'none',)))


def native_facts(b, name, ids, objs, made, g, v, q):
    """The same record of a rung of native objects: each function of theirs is in vmlinux with their bytes."""
    rows, tot = [], [0, 0]
    for i in ids:
        r = g.origin(v, g.Elf(os.path.join(REF, tus()[i][2])), {'rustc': g.Elf(objs[i])}, '__pi_' if i in PI else '', set())     # (its first part, whoever wrote it)
        n = [len(r['rustc']), r['bytes']['rustc']]
        tot = [x + y for x, y in zip(tot, n)]
        rows.append('  %s {:arbace %s :object %s :functions %d :bytes %d%s%s}' % (q(i), q(made[i]['native']), q(made[i]['object']), n[0], n[1],
                    ' :regs %s' % q(made[i]['regs']) if 'regs' in made[i] else '', ' :planted %s' % q(made[i]['planted']) if 'planted' in made[i] else ''))
        if 'switches' in made[i]: rows[-1] = rows[-1][:-1] + ' :switches %s}' % q(made[i]['switches'])
    # objects of ours that stand for no unit of the list: the wrapper's, the setup part's, the vDSO's
    beside = ['  %s {:arbace %s :object %s%s}' % (q(o), q(m['native']), q(m['object']), ' :switches %s' % q(m['switches']) if 'switches' in m else '') for o, m in sorted(made.get('beside', {}).items())]
    with open(b + '/.k3-build.edn', 'w') as f:
        f.write(':native [%s]\n :origin {:native %d :native-bytes %d}  ;; the units\' functions in vmlinux with their object\'s bytes\n' % (' '.join(map(q, ids)), tot[0], tot[1]))
        f.write(' :units {  ;; Arbace\'s commit that compiled each, and its object after objtool\n%s}\n' % '\n'.join(rows))
        if beside: f.write(' :beside {  ;; Arbace\'s objects that are no unit of the list, as its compiler wrote them\n%s}\n' % '\n'.join(beside))
        f.write(' :image %s' % q(sha(b + '/arch/x86/boot/bzImage')))
    print('k3 rung %s: %d functions of Arbace\'s native back end (%d bytes) in vmlinux' % (name, tot[0], tot[1]))


# the units' own static functions, reached through the ones harness/lib.h names
STATICS = {'lib__sort': ('do_swap', 'do_cmp', '__sort_r'), 'lib__kstrtox': ('_kstrtoull', '_kstrtoudec64'), 'lib__cmdline': ('get_range',),
           'lib__bitmap': ('bitmap_pos_to_ord',),
           'kernel__printk__printk_ringbuffer': 'data_make_reusable desc_make_reusable desc_push_tail desc_reserve desc_reopen_last data_realloc prb_read copy_data count_lines desc_last_finalized_seq'.split(),
           'kernel__params': 'dash2underscore parse_one param_array check_kparam_locked'.split()}
# two units whose static functions no record of ours names, only counts: a `-` in the function's place
UNNAMED = ('lib__vsprintf', 'arch__x86__kernel__e820')


def folded(u):
    """The unit's own static functions that gcc folded into others: STATICS, or, of the unit whose names stand in no text of ours, the functions its C source defines."""
    if u != 'arch__x86__kernel__e820': return set(STATICS.get(u, ()))
    return set(re.findall(r'(?m)^(?:[A-Za-z_][^\n;={}()"]*[\s*])?(\w+)\((?=[^;{}]*?\)[^;{}()]*\{)', open(os.path.join(SRC, tus()[u][1])).read()))


# K3's command line (K3-D30): the console's own thread prints it, and drops a debug record it reaches before panic() raises the
# loglevel; with ignore_loglevel no record is dropped, whenever the thread runs. Its reference is ref/boot-k3.txt (the step ref)
CMDLINE = 'console=ttyS0 ignore_loglevel'
# the second one, `options`: what the units' own parameter handlers take, an early console that gives way to the real one, a root that is
# mounted (ramfs, after a type that is none) and pivoted into, and arguments left for init
OPTIONS = ('earlycon=uart8250,io,0x3f8,115200n8 console=ttyS0,115200n8 debug quiet loglevel=7 ignore_loglevel bootconfig rodata=x oops=panic p'
           'anic_on_taint=0x1000,nousertaint panic_print=0 panic_sys_info= log_buf_len=512K printk.devkmsg=ratelimit no_console_suspend consol'
           'e_msg_format=default reset_devices initcall_blacklist=none,neither init=/sbin/none rdinit=/none ro rw rootwait rootwait=1 rootdela'
           'y=1 rootflags=size=1M rootfstype=nofs,ramfs root=nodev unknown_option unknown.value=3 VAR=1 -- one two=2')
# typed at that boot (kdvmm -type) while /dev/console is open and the kernel waits its second for the root: text, a character taken back, a
# line's end, the flow stopped and let go, a break, the interrupt character
TYPED = ('-type', r'hi there\x7f\r\x13\x11\u2407\x03', '-after', 'before mounting root')
# a command line's name: the line, its reference, the VMM's other arguments
LINES = {'': (CMDLINE, 'ref/boot-k3', ()), 'options': (OPTIONS, 'ref/boot-k3-options', TYPED)}


def kdvmm(b, txt, edn, build, tree, n, head, line=''):
    """One boot of the tree b's bzImage at the command line named, as bin/ref-k0 boots K0's (128 MiB): the transcript txt and its record edn (K0's shape)."""
    os.makedirs(WORK, exist_ok=True)
    cmdline, _, more = LINES[line]
    image, err = b + '/arch/x86/boot/bzImage', '%s/boot-%s.err' % (WORK, os.path.basename(txt))
    with open(REPO + '/' + txt, 'wb') as o, open(err, 'wb') as e:
        r = subprocess.run([REPO + '/bin/kdvmm', '-mem', '128', '-timeout', '60s', '-cmdline', cmdline, *more, image], stdout=o, stderr=e)
    e, t = open(err).read(), open(REPO + '/' + txt, 'rb').read()
    print('k3 boot %s: %d lines, exit %d; %s' % (txt, t.count(b'\n'), r.returncode, e.strip()[:300]))
    for rip in re.findall(r'rip (?:0x)?([0-9a-f]+)', e): print('   ' + where(b, int(rip, 16)))
    m = lambda p, dflt: (re.search(p, e, re.M) or [None, dflt])[1]
    q = lambda s: '"' + s.replace('\\', '\\\\') + '"'
    vmm = out([REPO + '/bin/kdvmm', '--build']).split(' ', 1)[1].strip()
    cpu = [l.split(':', 1)[1].strip() for l in open('/proc/cpuinfo') if l.startswith('model name')][0]
    with open(REPO + '/' + edn, 'w') as f:
        f.write(head)
        f.write('{:tree %s :boot %d :build %s :transcript %s\n' % (q(tree), n, q(build), q(txt)))
        f.write(' :bzImage-sha256 %s\n :vmm {:source "vmm/" :build %s}\n :cmdline %s :mem-mib 128\n' % (q(sha(image)), q(vmm), q(cmdline) + (' :typed %s :after %s' % (q(more[1]), q(more[3])) if more else '')))
        f.write(' :stop %s :elapsed-ns %s :exits {%s}\n' % (q(m(r'^kdvmm: ([^;]*);', 'none')), m(r'; elapsed_ns (\d+);', '0'), re.sub(r'(\d+):(\d+)', r'\1 \2', m(r'; exits map\[(.*)\]$', ''))))
        f.write(' :lines %d :bytes %d :sha256 %s\n' % (t.count(b'\n'), len(t), q(k1.hashlib.sha256(t).hexdigest())))
        f.write(' :host {:cpu %s :kernel %s}}\n' % (q(cpu), q(os.uname().release)))
    return r.returncode


def ref(*lines):
    """K3's references: K0's reference build (unchanged: ref/build-k0.edn) booted twice at each of K3's command lines."""
    bz = re.search(r':bzImage \{:bytes \d+ :sha256 "(\w+)"', open(REPO + '/ref/build-k0.edn').read())[1]
    if sha(REF + '/arch/x86/boot/bzImage') != bz: print('k3 ref: %s is not the build ref/build-k0.edn records' % REF); return 1
    for line in lines or LINES:
        r = LINES[line][1]
        for n, f in (1, r), (2, r + '-2'):
            if kdvmm(REF, f + '.txt', f + '.edn', 'ref/build-k0.edn', 'a', n, ";; K3's reference (bin/run-k3 ref): K0's build at K3's command line%s (plan/K3.md, K3-D30), boot %d.\n" % (' `%s`' % line if line else '', n), line): return 1
        if subprocess.run([REPO + '/bin/judge-boot', r + '.txt', r + '-2.txt'], cwd=REPO).returncode: return 1
    return 0


def record(name, to, tree):
    """build-NAME.edn's text into TO: k1's facts of the build, and the build's own record; None when that is missing or another image's."""
    b = '%s/%s' % (K3, tree)
    if not os.path.exists(b + '/.k3-build.edn'): print('k3 boot: %s has no record of its build (.k3-build.edn): bin/run-k3 rung writes it' % b); return None
    facts = open(b + '/.k3-build.edn').read()
    if re.search(r':image "(\w+)"', facts)[1] != sha(b + '/arch/x86/boot/bzImage'): print('k3 boot: %s is not the image its build recorded' % b); return None
    k1.BUILD, k1.K1 = b, b
    k1.build_record(to)
    rec = open(to).read()
    rec = rec[rec.index('{:tree'):].replace(':tree "k1"', ':tree "k3/%s" %s' % (tree, facts[:facts.rindex('\n :image ')]), 1).replace(' :results "results/read-k1.edn"', '')
    how = 'units of :native replaced by Arbace\'s own native back end\'s objects' if facts.startswith(':native') else 'units of :rust replaced by their Rust (c2r, rustc)'
    open(to, 'w').write(";; K3's build record (bin/run-k3 boot): the reference build with the " + how + ", relinked\n;; by Kbuild: the facts of the build, none of its products.\n" + rec)
    return rec


def record_controls(name):
    """The build's record holds against the scratch: a rung's record made again with the scratch's files of a unit gone, and changed, is
    the same; without the build's own record, and with another image, there is none; a function changed in vmlinux is no longer found."""
    import k3_origin as g
    b, d, bad = '%s/%s' % (K3, name), WORK + '/record', 0
    shutil.rmtree(d, ignore_errors=True); os.makedirs(d)
    def row(what, ok):
        nonlocal bad
        bad += not ok; print('%s: %s' % ('ok' if ok else 'WRONG', what))
    first = record(name, d + '/first.edn', name)
    row('the build %s has its record' % name, first is not None)
    if not first: return 1
    u = re.findall(r'"([\w.-]+)"', (re.search(r':c2r-switches \{"\w+" \[([^]]*)', first) or re.search(r':rust \[([^]]*)', first))[1])[0]
    files = ['%s/rs/%s.%s' % (WORK, u, x) for x in ('fns.tsv', 'by', 'rs')]
    try:
        for f in files: shutil.move(f, d)
        row('%s\'s files gone from the scratch: the same record' % u, record(name, d + '/gone.edn', name) == first)
        for f in files: open(f, 'w').write('changed\n')
        row('and changed: the same record', record(name, d + '/changed.edn', name) == first)
    finally:
        for f in files: shutil.move(d + '/' + os.path.basename(f), f)
    try:
        shutil.move(b + '/.k3-build.edn', d)
        with contextlib.redirect_stdout(io.StringIO()): r = record(name, d + '/none.edn', name)
        row('no record of the build: refused', r is None)
        open(b + '/.k3-build.edn', 'w').write(re.sub(r':image "\w', ':image "x', open(d + '/.k3-build.edn').read()))
        with contextlib.redirect_stdout(io.StringIO()): r = record(name, d + '/other.edn', name)
        row('another image\'s record: refused', r is None)
    finally: shutil.move(d + '/.k3-build.edn', b + '/.k3-build.edn')
    # one byte of a unit's function changed in a copy of vmlinux
    v, i = g.image(b + '/vmlinux'), re.findall(r'"([\w.-]+)"', re.search(r':rust \[([^]]*)', first)[1])[1]
    o = g.Elf('%s/o/%s.o.rust' % (WORK, i))
    look = lambda: g.origin(v, g.Elf(os.path.join(REF, tus()[i][2])), {'rustc': o}, '__pi_' if i in PI else '', set())
    n = len(look()['rustc'])
    f = v.named[('__pi_' if i in PI else '') + o.funcs[0][0]][0]; _, addr, off, _ = v.secs[f[4]]
    x = bytearray(v.bytes); x[off + f[1] - addr] ^= 1; v.bytes = bytes(x)
    try: look(); r = False
    except SystemExit as e: r = o.funcs[0][0] in str(e)
    row('one byte of %s changed in vmlinux: %d of %s\'s functions found before, %s after' % (o.funcs[0][0], n, i, 'refused' if r else 'NOT REFUSED'), r)
    print('k3 record-controls %s: %s' % (name, 'as they must be' if not bad else '%d WRONG' % bad))
    return 1 if bad else 0


def boot(name, n=1, line=''):
    """One boot of the rung: results/k3/NAME.txt with its boot record NAME.edn and its build's facts build-NAME.edn, in K0's
    records' shape. At the command line `options`: NAME-options.{txt,edn}, the build's facts the same file."""
    b, d, tree = '%s/%s' % (K3, name), REPO + '/results/k3', name
    if n > 1: name = '%s-%d' % (name, n)   # a later boot of the same build beside the first, never over it
    os.makedirs(d, exist_ok=True)
    if record(name, '%s/build-%s.edn' % (d, name), tree) is None: return 1
    r = 'results/k3/%s' % name + ('-' + line if line else '')
    kdvmm(b, r + '.txt', r + '.edn', 'results/k3/build-%s.edn' % name, 'k3/' + tree, n, ";; K3's boot record (bin/run-k3 boot): the VMM's run of the build results/k3/build-%s.edn.\n" % name, line)
    return 0


def entered(name):
    """One more boot of a recorded rung, at the first command line, that stops at the first entry of each function (bin/lib/entries.py) and is judged as the others are:
    results/k3/NAME.entered.tsv, as bin/ladder's: a line a function of the rung's units in the image, rust, c (the shim's) or core (Rust's own library, in the first unit's object), and whether the boot enters it."""
    import checks, k3_exec
    b, build, d = '%s/%s' % (K3, name), '%s/results/k3/build-%s.edn' % (REPO, name), '%s/entered-%s' % (WORK, name)
    rs = dict(re.findall(r'(?m)^\s*(?::units \{)?"([\w.-]+)" \{:rs "(\w+)"', open(build).read()))
    if not rs: raise SystemExit('k3 entered: %s names no units' % build)
    for i, h in rs.items():
        if by('%s/o/%s.o.by' % (WORK, i))['rs'] != h: raise SystemExit('k3 entered: the object of %s in the scratch is of another text than %s has: compile that one again' % (i, build))
    p = subprocess.run([sys.executable, '-IB', REPO + '/bin/lib/entries.py', b, d, '%s/ref/boot-k3' % REPO, CMDLINE], env=dict(os.environ, ENTRIES_BUILD=build)).returncode
    if p: return p
    blind = {int(l, 16) for l in open(d + '.unwatched')}
    ran, unit = {int(l, 16) for l in open(d)}, {tus()[i][2][:-2] + ('.pi.o' if i in PI else '.o'): i for i in rs}
    rust = {i: {l.split()[-1] for l in out(['nm', '--defined-only', '%s/o/%s.o.rust' % (WORK, i)]).splitlines()} for i in rs}
    rows = [(unit[m], n, 'rust' if re.sub('^__pi_', '', n) in rust[unit[m]] else 'core' if n.startswith('_R') else 'c', str(size), 'entered' if a in ran else 'unwatched' if a in blind else '-') for a, (n, size, m) in sorted(k3_exec.Image(b).funcs.items()) if m in unit]
    with open('%s/results/k3/%s.entered.tsv' % (REPO, name), 'w') as f:
        f.write(";; bin/run-k3 entered %s: a unit, a function of its object in the image, rust, c (the shim's) or core (Rust's library), its bytes, whether the boot enters it; unwatched: it cannot be told (bin/lib/entries.py)\n" % name)
        for u, n, k, s, e in rows:
            hide = u in UNNAMED and (k == 'c' or n.startswith('_R'))     # two units' static functions are not named in a record, only counted
            f.write('\t'.join((u, '-' if hide else checks.own(n), k, s, e)) + '\n')
    r = [x for x in rows if x[2] == 'rust']; e = [x for x in r if x[4] == 'entered']
    print('k3 entered %s: %d of %d functions in Rust, in %d of %d units' % (name, len(e), len(r), len({x[0] for x in e}), len({x[0] for x in rows})))
    return 0


def unentered(name):
    """results/k3/NAME.unentered.tsv: the units of a rung of which its counted boot (entered) enters no Rust function, and what does or would: from the C kernels' boots (ref/reach.tsv) and, where none
    of these enters the unit either, from plan/unreached-117.tsv, read from the sources. A derived table: nothing is run."""
    def table(p):
        L = [l.rstrip('\n').split('\t') for l in open(REPO + p) if l[0] != '#' and l.strip()]
        return {r[0][:-2].replace('/', '__'): dict(zip(L[0], r)) for r in L[1:]}
    reach, un = table('/ref/reach.tsv'), table('/plan/unreached-117.tsv')
    rows = [l.rstrip('\n').split('\t') for l in open('%s/results/k3/%s.entered.tsv' % (REPO, name)) if l[0] != ';']
    ids = re.findall(r'(?m)^\s*(?::units \{)?"([\w.-]+)" \{:rs "', open('%s/results/k3/build-%s.edn' % (REPO, name)).read())
    boots, r, n = 'k0 options b2 b3 b4 alpine calls line oom b4c input clock'.split(), [], {}
    for i in ids:
        f = [x for x in rows if x[0] == i and x[2] == 'rust']
        if any(x[4] == 'entered' for x in f): continue
        c, u, blind = reach.get(i, {}), un.get(i), sum(x[4] == 'unwatched' for x in f)
        hit = ', '.join('%s %s' % (b, c[k]) for b in boots for k in (b + '_entered' if b in ('k0', 'b2', 'b3') else b,) if c.get(k, '-') not in ('0', '-'))
        why = ('no function', 'data alone, or nothing in this configuration') if not f else ('boot', hit) if hit else (u['how'], u['what']) if u else ('unknown', 'in neither table')
        if blind: why = why[0], why[1] + '; %d of its functions unwatched here' % blind
        r.append((i, str(len(f))) + why); n[why[0]] = n.get(why[0], 0) + 1
    with open('%s/results/k3/%s.unentered.tsv' % (REPO, name), 'w') as o:
        o.write(";; bin/run-k3 unentered %s: a unit of which the boot of results/k3/%s.entered.tsv enters no Rust function, its Rust functions in the image, and what enters or would enter it.\n"
                ";; boot: these boots of the C kernels do, with the number of functions (bin/reach: k0, options: this kernel; b2, b3, b4, b4c: other configurations, each with a first program; alpine: Alpine's userspace;\n"
                ";; calls, line, oom: a first program's calls, words on the command line, memory run out; input: a keyboard; clock: no KVM clock, a CMOS one). The others by plan/unreached-117.tsv: cpu: another CPU than the\n"
                ";; host's; program, line, monitor: a call, a word or a device not there yet; harness: nothing in these images calls it, so a caller of our own.\n" % (name, name))
        for x in r: o.write('\t'.join(x) + '\n')
    print('k3 unentered %s: %d of %d units: %s' % (name, len(r), len(ids), ', '.join('%s %d' % (k, v) for k, v in sorted(n.items(), key=lambda x: -x[1]))))
    return 0


def writable():
    """results/k3/writable.tsv: each object of a unit that is in .rodata in gcc's object and elsewhere in ours, both sections beside each other. gcc sees that nothing in the unit writes a static and moves it;
    a `static mut` stays where it is. By name alone: a name only one of the two objects has is not in the table."""
    import checks
    def data(o):
        sec = {m[1]: m[2] for m in re.finditer(r'(?m)^\s*\[\s*(\d+)\]\s+(\S+)', out(['readelf', '-SW', o]))}
        return {re.sub(r'\.\d+$', '', checks.own(p[7])): (sec.get(p[6], '?'), int(p[2], 0)) for p in map(str.split, out(['readelf', '-sW', o]).splitlines()) if len(p) > 7 and p[3] == 'OBJECT'}
    rows, n, both = [], 0, 0
    for i, r in sorted(tus().items()):
        c, o = os.path.join(REF, r[2]), '%s/o/%s.o' % (WORK, i)
        if not (os.path.exists(c) and os.path.exists(o)): continue
        a, b = data(c), data(o); n += 1; both += len(set(a) & set(b))
        rows += [(i, '-' if i in UNNAMED else x, str(a[x][1]), a[x][0], b[x][0]) for x in sorted(set(a) & set(b)) if a[x][0].startswith('.rodata') and not b[x][0].startswith('.rodata')]
    with open(REPO + '/results/k3/writable.tsv', 'w') as f:
        f.write(';; bin/run-k3 writable: constants gcc keeps in .rodata and the Rust leaves writable: %d in %d units, of %d units and %d data objects both have by name\n;; unit\tobject\tbytes\tgcc\'s section\tthe Rust\'s\n' % (len(rows), len({r[0] for r in rows}), n, both))
        for r in rows: f.write('\t'.join(r) + '\n')
    print('k3 writable: %d in %d of %d units' % (len(rows), len({r[0] for r in rows}), n))
    return 0


def executed(to):
    """TO: a line a unit of vmlinux, C and assembler, by its source's name: of its functions in the image, as gcc left them (one inlined
    everywhere is in no image), those some boot ran, the order of the unit's first among all first runs of blocks, and the functions run."""
    import units as U
    def read(p):
        r = {}
        for l in open(p):
            u, f, _, b, run, unw, first = l.rstrip('\n').split('\t')
            r.setdefault(u, []).append((f, int(run), int(b), int(unw), int(first) if first else None))
        return r
    both, plain = read(WORK + '/exec.tsv'), read(WORK + '/exec-plain.tsv')
    rows, tot = [], [0] * 4
    for kind, s, o, _ in U.units(REF, SRC):
        o = o[:-2] + '.pi.o' if '.pi' in kind else o
        a, p = both.get(o, []), plain.get(o, [])
        run = sorted((x for x in a if x[1]), key=lambda x: x[4] if x[4] is not None else 1 << 60)
        prun = sorted((x for x in p if x[1]), key=lambda x: x[4])
        blind = sum(1 for x in a if x[2] == x[3])
        rows.append((s, kind, len(a), len(prun), prun[0][4] if prun else '', len(run), blind, ' '.join(x[0] for x in run)))
        tot = [x + y for x, y in zip(tot, (len(a), len(prun), len(run), blind))]
    with open(to, 'w') as f:
        f.write('# unit, C or S (.pi), its functions in the image, those run at `%s`, the place of its first among the blocks\' first runs of that boot, those run there or at the\n'
                '# second command line (plan/K3.md, `options`), functions no watch could be set in, the names of those run (in the order of their first run in the first boot)\n'
                'unit\tkind\tfunctions\trun\tfirst\trun_either\tunwatched\tnames\n' % CMDLINE)
        for r in rows: f.write('\t'.join(map(str, r)) + '\n')
    none = both.get('None', [])
    print('k3 executed: %d units; %d functions, %d run, %d at either line, %d unwatched; of no unit: %d functions, %d run' % (len(rows), *tot, len(none), sum(x[1] > 0 for x in none)))
    return 0


def held(name):
    """What holds each unit of a rung's build: the boot's share of its C object's functions and blocks, and the harness's with it. A
    function that is C whole in the image (the build's own record, :c-whole) is counted apart: neither shows a Rust one."""
    rec = open('%s/results/k3/build-%s.edn' % (REPO, name)).read()
    if ':origin {' not in rec: print('k3 held: build-%s.edn does not say whose code its functions are' % name); return 1
    units = re.findall(r'"([\w.-]+)"', re.search(r':rust \[([^]]*)\]', rec)[1])
    whole = {u: set(re.findall(r'"(\w+)"', w)) for u, w in re.findall(r'^  "([\w.-]+)" \{.*:c-whole \[([^]]*)\]', rec, re.M)}
    ex, har, left = {}, {}, []
    for l in open(REPO + '/results/k3/harness.tsv'):
        p = l.rstrip('\n').split('\t')
        if len(p) == 9 and p[1].isdigit(): har[p[0]] = [int(x) for x in p[1:]]
    for u, f, _, b, run, *_ in (l.split('\t') for l in open(WORK + '/exec.tsv')):
        u, b, run = re.sub(r'(\.pi)?\.o$', '', u).replace('/', '__'), int(b), int(run)
        e = ex.setdefault(u, [0] * 5)
        if f.split('.')[0] in whole.get(u, ()): e[2] += 1; continue
        e[0] += 1; e[1] += run > 0; e[3] += b; e[4] += run
        if u in units and not run and u not in har: left.append((u, f, b))
    tot = [0] * 7
    with open(REPO + '/results/k3/held.tsv', 'w') as f:
        f.write(";; What holds each unit of %s (bin/run-k3 held): its C object's functions and basic blocks, those one boot or another of the reference runs\n"
                ";; (bin/run-k3 exec), and those held: run by the boot, or run by the harness with C's and Rust's results equal (harness.tsv). C: functions\n"
                ";; that are gcc's code whole in the image, by the build's record; not in the other columns.\n"
                ";; unit\tC\tfunctions\tboot\theld\tblocks\tboot\theld\tby\n" % name)
        for u in units:
            if u not in ex: f.write('%s\t0\t0\t0\t0\t0\t0\t0\ta table, compared whole\n' % u); continue
            n, a, w, b, c = ex[u]; h = har.get(u)
            if h and (h[0], h[4]) != (n, b): print('k3 held: %s: the harness counts %d functions and %d blocks, the executed set %d and %d' % (u, h[0], h[4], n, b)); return 1
            row = [w, n, a, h[3] if h else a, b, c, h[7] if h else c]
            tot = [x + y for x, y in zip(tot, row)]
            f.write('%s\t%s\t%s\n' % (u, '\t'.join(map(str, row)), 'harness and boot' if h else 'the boot alone'))
        f.write('all\t%s\t\n' % '\t'.join(map(str, tot)))
    if len(left) != tot[1] - tot[3]: print('k3 held: %d functions named as run by neither, %d counted' % (len(left), tot[1] - tot[3])); return 1
    with open(REPO + '/results/k3/unheld.tsv', 'w') as f:
        f.write(";; The functions of %s's units that neither the boot nor the harness runs (bin/run-k3 held): unit, function, blocks\n" % name)
        for x in sorted(left, key=lambda x: units.index(x[0])): f.write('%s\t%s\t%d\n' % x)
    print('k3 held: %s: %d units; %d functions C whole, %d in Rust: boot %d, held %d; blocks %d: boot %d, held %d' % ((name, len(units)) + tuple(tot)))
    return 0



def where(b, a):
    """An address as System.map names it."""
    best = None
    for l in open(b + '/System.map'):
        x, _, n = l.split()
        if int(x, 16) <= a: best = (n, a - int(x, 16))
        else: break
    return '%x = %s+0x%x' % ((a,) + best) if best else '%x' % a


def judge(name):
    # the reference at the record's own command line: r01 to r04 were booted at K0's
    c = re.search(r':cmdline "([^"]*)"', open('%s/results/k3/%s.edn' % (REPO, name)).read())[1]
    against = dict([('console=ttyS0', 'ref/boot-k0')] + [x[:2] for x in LINES.values()])[c]
    return subprocess.run([REPO + '/bin/judge-boot', against + '.txt', 'results/k3/%s.txt' % name], cwd=REPO).returncode


def harness(seed=1, cases=5000):
    """harness/harness.c over lib/'s first units (bin/lib/k3_harness.py): results/k3/harness.tsv, a unit's functions and blocks run by
    the boot (EXEC's .blocks, the step exec), by the harness and by either."""
    import k3_harness as h, collections
    d = WORK + '/harness'
    exe = h.link(REF, lambda u: '%s/o/%s.o' % (WORK, u), rt, h.UNITS, d)
    st, o, b, hits = h.run(exe, seed, cases, d)
    print('\n'.join(l for l in o.splitlines() if not l.endswith('\t0 traps\tsame')))
    if not o.strip().splitlines()[-1].startswith('harness: '): raise SystemExit('k3 harness: the run did not end: no record is written')
    rows = collections.defaultdict(list)
    for l in open(WORK + '/exec.blocks'):
        u, f, off, run = l.rstrip('\n').split('\t'); rows[u].append((f, int(off, 16), run == '1'))
    at = {(f, off): a in hits for f, l in b['c'].items() for off, a in l}
    with open(REPO + '/results/k3/harness.tsv', 'w') as f:
        f.write(";; K3's harness (bin/run-k3 harness %d %d): %s\n" % (seed, cases, o.strip().splitlines()[-1]))
        f.write(';; the C object\'s functions and basic blocks run: by the boot (bin/run-k3 exec), by the harness, by either\n;; unit\tfunctions\tboot\tharness\teither\tblocks\tboot\tharness\teither\n')
        for u in h.UNITS:
            R = rows[u.replace('__', '/') + ('.pi.o' if u in PI else '.o')]
            if u in PI: R = [(f[5:], off, b_) for f, off, b_ in R]         # __pi_NAME
            if not R: f.write('%s\tdata alone: its object compared whole\n' % u); continue
            fn = lambda k: len({x[0] for x in R if k(x)})
            bo, ha = (lambda x: x[2]), (lambda x: at.get(x[:2], False))
            e = lambda x: bo(x) or ha(x)
            f.write('\t'.join(map(str, [u, fn(lambda x: 1), fn(bo), fn(ha), fn(e), len(R), sum(map(bo, R)), sum(map(ha, R)), sum(map(e, R))])) + '\n')
            miss = collections.defaultdict(list)
            for x in R:
                if not e(x): miss[x[0]].append('0x%x' % x[1])
            for g, v in miss.items(): print('   not run by either: %s %s: %s' % (u, g, ' '.join(v)))
    print(open(REPO + '/results/k3/harness.tsv').read(), end='')
    r = [a in hits for l in b['r'].values() for _, a in l]
    print('k3 harness: status %d; the Rust objects\' blocks run: %d of %d' % (st, sum(r), len(r)))
    return st


def harness_mutants(n=12, seed=1, cases=2000, *units):
    """The harness's own controls: the boot's mutants (MUTANTS) and n drawn edits a unit, each must be refused; the ones that pass are named.
    With units named, theirs alone: the record's other rows stay.
    A mutant's run calls its own unit's functions alone, so no other unit's test refuses it."""
    import k3_harness as h
    d, tsv = WORK + '/mutants', REPO + '/results/k3/harness-mutants-%d.tsv' % seed
    os.makedirs(d, exist_ok=True)
    out_, kept = [], []
    if units: kept = [tuple(l.rstrip('\n').split('\t')) for l in open(tsv) if not l.startswith(';;')]
    for u in units or h.UNITS:
        text = open('%s/rs/%s.rs' % (WORK, u)).read()
        # the unit's own functions: the names its reference object has, and the ones gcc folded into them
        own = {p[2].split('.')[0] for p in h.nm(os.path.join(REF, tus()[u][2])) if len(p) == 3 and p[1] in 'tT'} | folded(u)
        own = [f for f in re.findall(r'\bfn (\w+)', text) if f in own]
        L, total = h.edits(text, own, n, seed) if own else ([], 0)
        if u in MUTANTS: L = [('the boot\'s', 0, 'MUTANTS', mutated(u, text)[0])] + L
        if u == 'lib__ctype': L = [('_ctype', 0, 'its first entry one more', re.sub(r'(_ctype: [^=]*= \[\s*)8,', r'\g<1>9,', text))]
        for f, line, what, tx in L:
            if tx == text: raise SystemExit('k3 harness-mutants: %s %s: the edit changes nothing' % (u, what))
            rs, o = d + '/m.rs', d + '/m.o'
            open(rs, 'w').write(tx)
            try:
                with contextlib.redirect_stdout(io.StringIO()): obj1(u, rs, o)
            except SystemExit: v = 'rustc'
            else:
                try: exe = h.link(REF, lambda x: o if x == u else '%s/o/%s.o' % (WORK, x), rt, h.UNITS, d, quiet=True)
                except subprocess.CalledProcessError: exe = None      # one of the kernel's compile-time assertions, reached
                p = exe and subprocess.run([exe, str(seed), str(cases)], capture_output=True, text=True, errors='replace', env=dict(os.environ, HARNESS_ONLY=u.split('__')[-1]))
                v = 'refused by the link' if not p else 'refused' if p.returncode == 1 else 'PASSES' if p.returncode == 0 else 'the harness failed (%d)' % p.returncode
            glob = u not in UNNAMED or f in {p[2] for p in h.nm(os.path.join(REF, tus()[u][2])) if p[1:2] == ['T']} or what == 'MUTANTS'
            out_.append((u, f if glob else '-', str(line), what, v))
            print('  %s %s line %s: %s: %s' % out_[-1], flush=True)
    with open(tsv, 'w') as f:
        f.write(";; the harness's controls (bin/run-k3 harness-mutants %d %d %d): a unit, the function, the line of its Rust, the edit, the verdict\n" % (n, seed, cases))
        for r in sorted([r for r in kept if r[0] not in units] + out_, key=lambda r: h.UNITS.index(r[0])): f.write('\t'.join(r) + '\n')
    return mutants_judge(seed)


def mutants_judge(*seeds):
    """results/k3/harness-mutants-SEED.tsv, each or all: an edit that passes needs its reason in harness/equal.tsv (one that begins
    'not reached' is no equal: a path one thread cannot take, counted apart), and the boot's own mutants none: refused."""
    rows = lambda p: [l.rstrip('\n').split('\t') for l in open(REPO + p) if not l.startswith(';;')]
    why, tally, bad = {tuple(r[:4]): r[4] for r in rows('/harness/equal.tsv')}, {}, 0
    files = ['harness-mutants-%d.tsv' % s for s in seeds] or sorted(f for f in os.listdir(REPO + '/results/k3') if f.startswith('harness-mutants-'))
    for u, f, n, what, v in [r for x in files for r in rows('/results/k3/' + x)]:
        t = tally.setdefault(u, [0] * 5)
        k = 0 if v.startswith('refused') else 1 if v == 'rustc' else 4 if why.get((u, f, n, what), '').startswith('not reached') else 2 if (u, f, n, what) in why else 3
        t[k] += 1
        if k == 3: bad += 1; print('k3 harness-mutants: %s %s line %s: %s: %s, with no reason' % (u, f, n, what, v))
    for u, t in tally.items(): print('k3 harness-mutants %s: %d refused, %d not Rust, %d that change nothing, %d holes, %d not reached' % (u, *t))
    s = [sum(t[i] for t in tally.values()) for i in range(5)]
    print('k3 harness-mutants: %d edits: %d refused, %d not Rust, %d that change nothing, %d holes, %d not reached' % (sum(s), *s))
    return 1 if bad or not tally else 0


def main(a):
    if not a: print(__doc__); return 2
    c, r = a[0], a[1:]
    if c == 'pp': return pp(r or LADDER)
    if c == 'raise': return raise_(r or LADDER)
    if c == 'obj':
        for i in r or LADDER: obj1(i); print('obj ' + i)
        return 0
    if c == 'compare': return compare(r or LADDER)
    if c == 'rung': return rung(r[0], r[1:])
    if c == 'boot': return boot(r[0], *([int(r[1])] if r[1:] and r[1].isdigit() else [1] + r[1:]))
    if c == 'ref': return ref(*r)
    if c == 'native': return native(r)
    if c == 'native-compare': return compare(r, 'n')
    if c == 'native-rung': return rung(r[0], r[1:], {i: '%s/n/%s.o' % (WORK, i) for i in r[1:]}, True)
    if c == 'native-harness': return native_harness(r)
    if c == 'native-mutant':
        name, i, m, line = r + [''] * (4 - len(r))
        if native([i], m, 'n-mutant') or rung(name, [i], {i: '%s/n-mutant/%s.o' % (WORK, i)}, True) or boot(name, 1, line): return 1
        st = judge(name + ('-' + line if line else ''))
        print('k3 native-mutant %s: %s' % (name, 'refused by the judge' if st else 'PASSES THE JUDGE'))
        return 0 if st else 1
    if c == 'exec':
        import k3_exec
        plain = r[1:] == ['plain']
        return k3_exec.main(REF, WORK + ('/exec-plain' if plain else '/exec'), int(r[0]) if r else 3, [(c, m) for c, _, m in LINES.values()][:1 if plain else None])
    if c == 'entered': return entered(r[0])
    if c == 'unentered': return unentered(r[0])
    if c == 'writable': return writable()
    if c == 'executed': return executed(*r)
    if c == 'harness': return harness(*map(int, r))
    if c == 'harness-mutants': return harness_mutants(*map(int, r[:3]), *r[3:])
    if c == 'held': return held(*r)
    if c == 'record-controls': return record_controls(*r)
    if c == 'harness-mutants-judge': return mutants_judge(*map(int, r))
    if c == 'judge': return judge(r[0])
    if c == 'mutant':
        name, i, line = r + [''] * (3 - len(r))
        rs = '%s/rs/%s.rs' % (WORK, i)
        # (a run killed before its cleanup leaves the fault in the text)
        if 'rs\t%s\n' % sha(rs) not in open(rs[:-3] + '.by').read(): raise SystemExit('k3 mutant: the text of %s is not the one its record names: print it again' % i)
        t = open(rs).read()
        bad = mutated(i, t)[0]
        shutil.copy(rs, rs + '.whole')
        try:
            open(rs, 'w').write(bad)
            obj1(i, planted=True)
            rung(name, [i]); boot(name, 1, line)
        finally:
            shutil.move(rs + '.whole', rs)
            obj1(i)
        st = judge(name + ('-' + line if line else ''))
        print('k3 mutant %s: %s' % (name, 'refused by the judge' if st else 'PASSES THE JUDGE'))
        return 0 if st else 1
    if c == 'run':
        for i in r[1:]: obj1(i)
        return rung(r[0], r[1:]) or boot(r[0]) or judge(r[0])
    print(__doc__); return 2


# RUST_HARDEN=1: the units with the stack guard and the cleared registers of the C (plan/HARDENING.md); without it no object and no key changes
if os.environ.get('RUST_HARDEN') == '1':
    import harden; harden.install(sys.modules[__name__])


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
