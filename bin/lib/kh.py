#!/usr/bin/env python3
"""The generated harness (bin/run-kh; plan/KHARNESS.md): for a kernel unit whose Rust stands in the scratch, inputs drawn by the C types of
its functions' parameters, gcc's object and rustc's run on them in a process each, and what they return, write, call and where they end
compared, call by call. What a boot cannot prove is held this way, counted apart from what a boot proves.

  build ID...               the unit's two pairs of executables: `built`, the reference's own object against c2r's Rust as the ladder compiles
                            it, for the functions the unit exports; `open`, both compiled again with an entry to each static function
  run [-n N] [-s SEED] ID...   N cases a function (default 1500), half guided by gcc's blocks, a third by rustc's; one line a unit, the
                            functions that differ, KH/ID/functions.tsv; results/kh/units.tsv rewritten with the units run (-r)
  run -p K/N ... ID         the Kth of N parts of a unit too large for one run (every Nth function), kept beside its build; -p 0/N: the N parts put
                            together, judged and recorded as one run is; a part missing, or of another text or harness, is a fault
  run -u -p K/N ... ID      the unit's functions that no start of the kernel enters, alone (another reference than k0: KH_REF, WORK/entered.tsv)
  table ENTERED         (kh_table.py) every Rust function of a kernel that boots: entered by the boot, held here, both, neither and why; results/kh/table.tsv
  own [-r] [-p K/N] [-n N] ID...   (kh_own.py) `run` on cases that begin with half of the unit's own integers at another value; results/kh/own.tsv
  since [-r] [-u] -p K/N [-n N] OLD ID   (kh_since.py) a unit printed again: `run` for the functions whose text changed, the others keep their rows of OLD
  show ID MODE FUNCTION [K]    the first (or Kth) case where FUNCTION differs, both sides in words, the lines that differ
  mutants [-n N] [-s SEED] ID...   the control: N drawn edits of the unit's Rust, each must be found; results/kh/mutants.tsv
  again [-n N] ID...        (kh_again.py) the thin and void functions of a unit once more, other numbers and more cases; `never` takes the better answer
  never [-r]                (kh_never.py) of the functions no start of the kernel enters (KH_REF=alp): held, void, differing, not run; results/kh/REF/never.tsv
  code [-r] [-l] [-p PAIRS] [-o OBJECTS] CACHE (kh_code.py) the functions that a start or a program enters in the kernel before (alp-8) and no boot in this one: is their object code the same; results/kh/REF/code.tsv
  ends [-r]                 (kh_ends.py) every function no start enters and its end: held, entered by which program, c2r's own, or neither, why, and where it could be; results/kh/REF/ends.tsv
  wipes [-r] ID...          each function that clears memory by memzero_explicit: whether its object really holds the store; results/kh/wipes.tsv
  native [-n N] [-s SEED] [-r] ID...   the third voice: `run` with the object of Arbace's native back end (WORK/n/ID.o, bin/run-k3 native) in the place of
                            rustc's, the statics by its own compile of the opened text; the case numbers default to the Rust's row's; results/kh/native.tsv;
                            ID=MUTANT: with native-obj's planted fault, it must be refused
  self ID                   the harness's own controls: the reference broken, a side's record cut short, no case at all: each must fail by name

ID as bin/lib/k3.py's. A function is `held` when at least one call ended in gcc's object and every call that ended there gave the same in
Rust's; an input on which gcc's object itself faults is outside the function's contract and judges nothing (counted `void`).
"""
import bisect, collections, contextlib, copy, difflib, fcntl, hashlib, io, math, os, pickle, re, shutil, struct, subprocess, sys, time
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import k3, k3_exec, kh_types as ty

REPO, REF, WORK = k3.REPO, k3.REF, k3.WORK
KREF = os.environ.get('KH_REF', 'k0')
RES = REPO + '/results/kh' + ('' if KREF == 'k0' else '/' + KREF)
KH = os.environ['KH']
GEN = REPO + '/harness/gen/'
DATA0, STUB0, NSTUB, IMG = 0x5a000000, 0x48000000, 32768, 0x41000000
PATCHED = DATA0 + 0x3fff000      # the tables whose address the kernel patches into the code
SHIFT = {'dentry_hashtable': 'd_hash_shift'}
REC, CASE = struct.Struct('<i' + 'IIIIQQQQ' * 6), struct.Struct('<IIQ' + 'QQ' * 8)
SPECIAL = {'__ex_table', '__jump_table', '.altinstructions', '.altinstr_replacement', '.altinstr_aux', '__bug_table'}
DROP = re.compile(r'\.(discard|export_symbol|modinfo|orc_|comment|note|debug|BTF(?!_ids)|eh_frame|return_sites|call_sites|retpoline_sites|ibt_|static_call_sites|smp_locks|gnu|init\.orc|llvm)|__ksymtab|__patchable|__mcount')


# the ladder's own compile, the unit's name made a crate's (two functions of one body keep two addresses: bin/rust-sysroot's options)
_rustc = k3.rustc


def few(run):
    """rustc needs a hundred times the memory of a run: where units run side by side (KH_RUSTC, a number), so many of it at a time."""
    n = int(os.environ.get('KH_RUSTC', 0))
    if not n or getattr(k3, 'placed', False): return run()          # (this file may be loaded twice, as the command and as a module: one place is enough)
    fs = [open('%s/kh.rustc.%d' % (WORK, j), 'w') for j in range(n)]
    while True:
        for f in fs:
            try: fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB)
            except BlockingIOError: continue
            k3.placed = True
            try: return run()
            finally: k3.placed = False; [g.close() for g in fs]
        time.sleep(0.2)


k3.rustc = lambda rs, crate, o, more=(), ir=None: few(lambda: _rustc(rs, crate.replace('-', '_'), o, more, ir))


def out(cmd, **kw): return subprocess.run(cmd, capture_output=True, text=True, check=True, **kw).stdout
def sh(cmd, **kw): subprocess.run(cmd, check=True, **kw)


class Every(dict):
    """The parameters' rules; one whose function is '*' is for every function of the unit."""
    def get(self, k, d=None): return dict.get(self, k) or dict.get(self, ('*', k[1]), d)


class World:
    def __init__(self, unit=None):
        self.support, self.noreturn, self.pure, self.fills, self.var, self.name, self.param, self.member = [], set(), set(), set(), {}, {}, Every(), {}
        self.table, self.owned, self.gives, self.high, self.still = [], [], {}, {}, set()
        for l in open(GEN + 'world.tsv'):
            if l.startswith(';;') or not l.strip(): continue
            p = l.rstrip('\n').split('\t')
            if p[0] == 'support': self.support.append(p[1])
            elif p[0] in ('noreturn', 'pure', 'fills'): getattr(self, p[0]).add(p[1])
            elif p[0] in ('var', 'name'): getattr(self, p[0])[p[1]] = p[2].split() if p[0] == 'name' else p[2:]
            elif p[0] == 'param' and p[2] == '*': self.param.update({('*', p[3]): p[4].split(' ')} if p[1] == unit else {})
            elif p[0] == 'param': self.param[(p[1] + ' ' + p[2], p[3])] = p[4].split(' ')
            elif p[0] == 'member': self.member[(p[1], p[2])] = p[3].split(' ')
            elif p[0] == 'table':
                if p[1] == unit: self.table.append((p[2], p[3], p[4], p[5:6] == ['patched']))
            elif p[0] == 'gives':
                if p[3:4] in ([], [unit]) and (p[1] not in self.gives or p[3:]): self.gives[p[1]] = p[2]
            elif p[0] == 'high':
                if p[1] == unit: self.high[p[2]] = int(p[3], 16)
            elif p[0] == 'own':
                if p[1] == unit: self.owned.append((p[2], p[3], p[4]))
            elif p[0] == 'still':
                if p[1] == unit: self.still.add(p[2])
            elif p[0] == 'unit':
                if p[1] == unit: self.member[(p[2].replace('-', ''), p[3])] = p[4].split(' ')
            else: raise SystemExit('kh: world.tsv: ' + p[0])


# ------------------------------------------------------------- the objects
def sections(o):
    """[(name, flags, type, address, offset, size)] of an object."""
    r = []
    for l in out(['readelf', '-SW', o]).splitlines():
        m = re.match(r'\s*\[\s*\d+\]\s+(\S+)\s+([A-Z]\S*)\s+([0-9a-f]{16})\s+([0-9a-f]+)\s+([0-9a-f]+)\s+[0-9a-f]+\s+([A-Zoxl]*)\s', l)
        if m: r.append((m[1], m[6] if not m[6].isdigit() else '', m[2], int(m[3], 16), int(m[4], 16), int(m[5], 16)))
    return r


def nm(o):
    """[(address, size, letter, name)]"""
    r = []
    for l in out(['nm', '-S', o]).splitlines():
        p = l.split()
        if len(p) == 2: r.append((0, 0, p[0], p[1]))
        elif len(p) == 3: r.append((int(p[0], 16), 0, p[1], p[2]))
        elif len(p) == 4: r.append((int(p[0], 16), int(p[1], 16), p[2], p[3]))
    return r


ASKS = {b'\x0f\xa2': b'\x0f\x08', b'\x0f\x31': b'\x0f\x06', b'\x0f\x01\xf9': b'\x48\x0f\x06'}     # cpuid -> invd, rdtsc -> clts, rdtscp -> clts with a prefix


def random_bits(x):
    """rdrand or rdseed of 64 bits, 4x 0f c7 REG, made 4x 0f 08 REG: invd with a prefix it never has, the register behind it."""
    if len(x) != 4 or x[0] & 0xf8 != 0x48 or x[1:3] != b'\x0f\xc7': raise SystemExit('kh: %s: random bits of another width' % x.hex())
    return x[:2] + b'\x08' + x[3:]


def bases(x):
    """rdfsbase and its three like, f3 4x 0f ae REG, made f3 4x 0f 06 REG: clts with prefixes it never has."""
    if len(x) != 5 or x[0] != 0xf3 or x[1] & 0xf8 != 0x48 or x[2:4] != b'\x0f\xae': raise SystemExit('kh: %s: a base of another width' % x.hex())
    return x[:3] + b'\x06' + x[4:]


def asks(e):
    """What an instruction asks of the host's own CPU without a fault (cpuid, rdtsc, rdtscp, rdrand, rdseed) made one of the same length that faults, for the
    runner to answer from the tape: else each side has the answer of the CPU it happens to run on. Done in the linked executable: in an object whose
    sections share a name, objdump ends an instruction where another section's symbol has its address, and one cpuid of cpu/common was left."""
    sec = {n: (a, off) for n, _, _, a, off, z in sections(e) if n in ('utext', 'stext') and z}
    def found():
        n = None
        for l in out(['objdump', '-d', '-w'] + [x for n in sec for x in ('-j', n)] + [e]).splitlines():
            m = re.match(r'Disassembly of section (\S+):$', l)
            if m: n = m[1]; continue
            m = re.match(r'\s*([0-9a-f]+):\t([0-9a-f ]+)\t(\S+)', l)
            if m and m[3] in ('cpuid', 'rdtsc', 'rdtscp', 'invd', 'clts', 'rdrand', 'rdseed', 'rdfsbase', 'rdgsbase', 'wrfsbase', 'wrgsbase'): yield n, int(m[1], 16), bytes.fromhex(m[2]), m[3]
    at = list(found())
    for *_, k in at:
        if k in ('invd', 'clts'): raise SystemExit('kh: %s: %s is a mark of the harness (asks)' % (e, k))
    if not at: return
    b = bytearray(open(e, 'rb').read())
    for n, a, x, k in at: i = sec[n][1] + a - sec[n][0]; assert b[i:i + len(x)] == x; b[i:i + len(x)] = ASKS.get(x) or (bases if k.endswith('base') else random_bits)(x)
    with open(e, 'wb') as f: f.write(b)
    if any(k in ('cpuid', 'rdtsc', 'rdtscp', 'rdrand', 'rdseed', 'rdfsbase', 'rdgsbase', 'wrfsbase', 'wrgsbase') for *_, k in found()): raise SystemExit('kh: %s: an instruction still asks the host\'s CPU' % e)


def dress(o, to, pre):
    """An object of the kernel's for a hosted link: every name prefixed u_, its sections joined by kind into PRE's text, data and rodata."""
    a, seen = [], set()
    for n, fl, t, *_ in sections(o):
        if n in seen: continue
        seen.add(n)
        if 'A' not in fl and not DROP.match(n) or t in ('RELA', 'SYMTAB', 'STRTAB', 'GROUP') or n in SPECIAL: continue
        if DROP.match(n): a += ['-R', n, '-R', '.rela' + n]
        elif 'X' in fl: a += ['--rename-section', n + '=%stext,alloc,load,readonly,code,contents' % pre]
        elif 'W' in fl: a += ['--rename-section', n + '=%sdata,alloc,load,data,contents' % pre]
        else: a += ['--rename-section', n + '=%srodata,alloc,load,readonly,data,contents' % pre]
    # .bss has no bytes in the file: they are written first
    bss = [x for n, fl, t, *_ in sections(o) if t == 'NOBITS' for x in ('--set-section-flags', n + '=alloc,load,data,contents')]
    if bss: sh(['objcopy'] + bss + [o, to + '.b']); o = to + '.b'
    sh(['objcopy', '--prefix-symbols=u_'] + a + [o, to])


@contextlib.contextmanager
def alone():
    """What the units judged side by side share in the scratch and in results/ is made by one at a time."""
    import fcntl
    os.makedirs(KH, exist_ok=True)
    with open(KH + '/made.lock', 'w') as f: fcntl.flock(f, fcntl.LOCK_EX); yield


def support(w):
    """The archive of world.tsv's support objects, dressed; made once for a reference."""
    key = k3.k1.hashlib.sha256('dressed 2\n' '\n'.join(k3.sha(os.path.join(REF, m)) for m in w.support).encode()).hexdigest()[:16]
    d = '%s/support-%s' % (KH, key)
    with alone():
      if not os.path.exists(d + '/support.a'):
        shutil.rmtree(d, ignore_errors=True); os.makedirs(d)
        ms = []
        for m in w.support:
            to = '%s/%s' % (d, m.replace('/', '__')); dress(os.path.join(REF, m), to, 's'); sh(['objcopy', '--weaken-symbol=u_memcmp', to]); ms.append(to)        # run.c's memcmp comes before it: one that reads every byte
        sh(['ar', 'rcs', d + '/tmp.a'] + ms); os.rename(d + '/tmp.a', d + '/support.a')
    return d + '/support.a'


def runner():
    """run.c and stub.S compiled by the pinned gcc, hosted."""
    o = [KH + '/run.o', KH + '/stub.o']
    with alone():
      for s, x in zip(('run.c', 'stub.S'), o):
        if not os.path.exists(x) or os.path.getmtime(x) < max(os.path.getmtime(GEN + s), os.path.getmtime(__file__)):
            os.makedirs(KH, exist_ok=True); sh(['gcc', '-O2', '-g0', '-fno-strict-aliasing', '-mno-red-zone', '-mincoming-stack-boundary=3', '-c', '-o', x + '.new', GEN + s])
            sh(['objcopy', '-w', '--weaken-symbol=u_*', x + '.new'])       # a function the unit defines is the unit's, not our stub of that name
            os.rename(x + '.new', x)
    return o


def mine(text, also=()):
    """The functions a unit's own file defines, by gcc's line markers: [(name, static)], and the names some declaration says never return.
    ALSO: names of functions a header defines (an event's, a list's) that are the unit's own as well: gcc gave them code in this object."""
    own, buf, main = [], [], None
    on, every = False, []
    for l in text.split('\n'):
        m = re.match(r'# \d+ "([^"]*)"', l)
        if m:
            if main is None and not m[1].startswith('<'): main = m[1]
            on = m[1] == main or m[1].endswith('.c'); continue       # (kernel/sched's two units are lists of included .c files)
        if on: buf.append(l)
        elif also: every.append(l)
    def defined(lines):
        s = re.sub(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])+\'', '0', '\n'.join(lines))
        depth, start, i, heads, r = 0, 0, 0, [], []
        for m in re.finditer(r'[{};]', s):
            c = m[0]
            if c == '{':
                if depth == 0: heads.append(s[start:m.start()])
                depth += 1
            elif c == '}':
                depth -= 1
                if depth == 0: start = m.end()
            elif depth == 0: start = m.end()
        for h in heads:
            h = re.sub(r'__attribute(?:__)?\s*\(\((?:[^()]|\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\))*\)\)|\b(?:asm|__asm__)\s*\([^)]*\)', ' ', h)
            m = re.search(r'(\w+)\s*\(', h)
            if m and '=' not in h[:m.start()] and m[1] not in ('__attribute__', '__attribute', 'typeof', '__typeof__', '_Static_assert'): r.append((m[1], bool(re.search(r'\bstatic\b', h[:m.start()]))))
        return s, r
    s, own = defined(buf)
    if also: own = own + [x for x in dict.fromkeys(defined(every)[1]) if x[0] in also and x[0] not in {n for n, _ in own}]
    nor = set(re.findall(r'(?:\bnoreturn\b|__noreturn__|_Noreturn)[^;{}]*?(\w+)\s*\([^;{}]*\)\s*(?:__attribute__[^;{}]*)?;', text)) | \
        set(re.findall(r'(\w+)\s*\([^;{}()]*\)[^;{}()]*__attribute__\s*\(\(_*noreturn_*\)\)\s*;', text))
    pure = set(re.findall(r'__attribute__\s*\(\(_*(?:const|pure)_*\)\)[^;{}()]*?(\w+)\s*\([^;{}]*\)\s*;', text)) | \
        set(re.findall(r'(\w+)\s*\([^;{}()]*\)[^;{}()]*__attribute__\s*\(\(_*(?:const|pure)_*\)\)\s*;', text))
    return own, nor, pure, set(re.findall(r'\bstruct (\w+)', s))


SIZE = re.compile(r'c2r_os\d+_(\d+)$')        # a parameter of c2r's own: the size of an object the caller gave (__builtin_object_size), and the question's kind
def rust_sig(rs, name):
    """(parameters' types, result) of a private function of the Rust text, or None."""
    m = re.search(r'^(?:pub )?(?:unsafe )?(?:extern "C" )?fn %s\s*\(' % re.escape(name), rs, re.M)
    asm = not m and '.type \\"%s\\", @function' % name in rs         # its entry is assembler text (c2r keeps the caller's place so): declared like another object's
    if asm: m = re.search(r'^ +(?:pub )?fn %s\s*\(' % re.escape(name), rs, re.M)
    if not m: return None
    i, k = m.end(), 1
    while k: k += {'(': 1, ')': -1}.get(rs[i], 0); i += 1
    ps, res = rs[m.end():i - 1], rs[i:rs.index(';' if asm else '{', i)].strip()
    parts, k, cur = [], 0, ''
    for c in re.sub(r'\s+', ' ', ps):
        if c in '([<': k += 1
        elif c in ')]' or c == '>' and not cur.endswith('-'): k -= 1
        if c == ',' and k == 0: parts.append(cur); cur = ''
        else: cur += c
    if cur.strip(): parts.append(cur)
    if '...' in ps: return None
    names = [p.split(':', 1)[0].strip() for p in parts]
    if asm:     # the names stand at its body alone
        b = rust_sig(rs, 'c2r_ra_' + name)
        if b and len(b[2]) > len(names): names = b[2][:len(names)]
    return [p.split(':', 1)[1].strip() for p in parts], res, names


def value(raw, sec, a, z):
    """The number a variable of up to eight bytes begins with in an executable's bytes; None of a longer one."""
    for at, o, size in sec.values():
        if at and at <= a < at + size and z <= 8: return int.from_bytes(raw[o + a - at:o + a - at + z], 'little')


def hollow(o):
    """The static calls of an object that begin with no function (DEFINE_STATIC_CALL_NULL): a trampoline that only returns. What a call of one gives is whatever its register
    held, on each side another: in a kernel the key beside it is off until there is a function. So here they are imports: what they are given is compared, the answer drawn."""
    got, at = set(), None
    for l in out(['objdump', '-dr', '-w', '--no-show-raw-insn', o]).splitlines():
        m = re.match(r'[0-9a-f]+ <(?:u_)?(__SCT__\w+)>:$', l)
        if m: at = m[1]; continue
        if at and l.strip(): got |= {at} if '__x86_return_thunk' in l or re.search(r'\tret\b', l) else set(); at = None
    return got


def base(n):
    """A symbol's name as C wrote it: gcc's suffixes and Rust's mangling off; '' for a text of the compiler's or the translator's own."""
    if n.startswith('_R'):
        m = re.search(r'C(?:s[0-9a-zA-Z]*_)?(\d+)_?', n)
        if not m: return ''
        n = n[m.end() + int(m[1]):]; last = ''
        while True:
            m = re.match(r'(?:s[0-9a-zA-Z]*_)?(\d+)_?', n)
            if not m or not int(m[1]): break
            last = n[m.end():m.end() + int(m[1])]; n = n[m.end() + int(m[1]):]
        n = last
    if re.match(r'c2r_literal_\w+$', n): return '__compound_literal'      # gcc numbers them, c2r names them after what they stand in: all are one
    n = re.sub(r'\.(?:\d+|isra|constprop|part|cold|lto_priv|llvm|c2r_weak|inline)(?:\.?\d+)*', '', n)
    n = re.sub(r'^c2r_(?:rs|obj)_[0-9a-f]{8}_(?=\w)', '', n)              # a static function or variable of the text that c2r's C shim must name: exported under the unit's digest
    return '' if re.match(r'(STR_\d+|__func__|__FUNCTION__|__PRETTY_FUNCTION__|c2r_(?!static_)|c2r_static_\w*__(?:func|FUNCTION|PRETTY_FUNCTION)__$|\.L|anon\b|alloc_[0-9a-f]{32}\b|switch\.table|str\d*$|__UNIQUE_ID_(?!ddebug_\d+$)|kh_|C2R_)', n) or not n else n


class Unit:
    """A unit's two pairs of executables and the table both sides read."""
    voice, runtime = 'Rust', True
    def __init__(self, i, rs=None, like=None):
        self.i, self.w, self.like = i, World(i), like
        self.t = k3.tus()[i]
        self.d = '%s/%s%s' % (KH, i, '.mutant' if like else '')
        self.rs = rs or '%s/rs/%s.rs' % (WORK, i)
        os.makedirs(self.d, exist_ok=True)
        # the functions c2r left whole to C (ID.by's row gcc) are gcc's on both sides: comparing them would hold nothing, so they are absent
        by = self.rs.removesuffix('.rs') + '.by'
        self.left = {n for l in open(by) if l.startswith('gcc\t') for n in re.findall(r'\w+', l[4:])} if os.path.exists(by) else set()

    def c_side(self):
        """The C text with an entry to each static function and each import's type; its object and its types."""
        text = open('%s/i/%s.i' % (WORK, self.i)).read()
        ref = os.path.join(REF, self.t[2])
        self.ref = ref
        have = {base(n) for _, _, l, n in nm(ref) if l in 'tTwW'}; b = booted(self.i) if KREF != 'k0' else None
        own, self.nor, self.pure, self.words = mine(text, (b[1] - b[0]) & have if b else ())
        self.nor |= self.w.noreturn; self.pure |= self.w.pure
        self.ext = [n for n, st in own if not st and n in {x for _, _, l, x in nm(ref) if l in 'TW'}]
        self.static = [n for n, st in own if st]
        if not self.ext and not self.static: raise SystemExit('kh: %s: no function of its own: nothing to call' % self.i)
        self.hollow = hollow(ref)
        names = sorted({n for _, _, l, n in nm(ref) if l == 'U'} | self.hollow | self.leftover() | {n for _, _, l, n in nm(self.rust_o) if l == 'U' and not n.startswith('_R')})
        opens, probes = list(dict.fromkeys(self.static)), [n for n in names if re.fullmatch(r'\w+', n)]
        cmd = self.t[3].replace(' -c -o ' + self.t[2], ' -w -gbtf -c -o %s/c-open.o' % self.d) + ' -x cpp-output %s/open.i' % self.d
        grown = False
        for _ in range(12):
            with open(self.d + '/open.i', 'w') as f:
                f.write(text + '\n# 1 "kh-open"\n')
                for n in opens: f.write('extern __typeof__(%s) kh_%s __attribute__((alias("%s")));\n' % (n, n, n))
                for n in probes: f.write('__typeof__(%s) *kh_t_%s;\n' % (n, n))
            r = subprocess.run(cmd, shell=True, cwd=REF, capture_output=True, text=True)
            if r.returncode == 0:       # what only a function without a caller names is no import of the reference's object, which gcc left it out of
                more = [] if grown else sorted({n for _, _, l, n in nm(self.d + '/c-open.o') if l == 'U' and re.fullmatch(r'\w+', n)} - set(names))
                if not more: break
                probes += more; grown = True; continue
            bad = {int(x) for x in re.findall(r'kh-open:(\d+):\d+: error', r.stderr)}
            alone = {x for x in re.findall(r"(?:In function|inlined from) [‘'](\w+)[’']", r.stderr)} & set(opens)
            if not bad and alone: opens = [x for x in opens if x not in alone]; continue       # its asm wants a constant: it has code in its callers alone
            if not bad: raise SystemExit('kh: gcc refuses %s/open.i: %s' % (self.d, r.stderr[:1500]))
            n = len(opens)
            opens, probes = [x for j, x in enumerate(opens) if j + 1 not in bad], [x for j, x in enumerate(probes) if n + j + 1 not in bad]
        else: raise SystemExit('kh: %s: gcc still refuses the entries: %s' % (self.i, r.stderr[:1500]))
        self.static, self.probes = opens, set(probes)
        sh(['objcopy', '-O', 'binary', '--only-section=.BTF', '--set-section-flags', '.BTF=alloc', self.d + '/c-open.o', self.d + '/btf'])
        self.btf = ty.Btf(open(self.d + '/btf', 'rb').read())
        self.never = [n for n, st in own if st and n not in have]

    def leftover(self):
        a = support(self.w)
        if not os.path.exists(a + '.undef'): open(a + '.undef', 'w').write('\n'.join(sorted({n[2:] for l in out(['nm', '-u', a]).splitlines() for n in l.split()[1:] if n.startswith('u_')})))
        return set(open(a + '.undef').read().split())

    def rust_side(self):
        text = open(self.rs).read()
        self.rust_o, self.open_o = self.d + '/r-built.o', self.d + '/r-open.o'
        self.obj(self.rs, self.rust_o)
        self.text = text
        lost = [n for _, _, l, n in nm(self.rust_o) if l == 'U' and n.startswith(('c2r_stmt_', 'c2r_obj_'))]
        if lost: raise SystemExit("kh: %s: the text's outlined asm statements or variables with a section are not in the scratch (rs/%s.shim.c): %s" % (self.i, self.i, ' '.join(lost)))

    def obj(self, rs, o):
        said = io.StringIO()
        try:
            with contextlib.redirect_stdout(said): k3.obj1(self.i, rs, o)
        except SystemExit as e: raise SystemExit('%s\n%s' % (said.getvalue()[-3000:], e))

    def rust_open(self):
        entries, st, text = [], [], self.text
        for n in self.static:
            m = re.search(r'^(?=unsafe extern "C" fn %s\s*\([^{;]*\bc2r_va: \.\.\.)' % re.escape(n), text, re.M)
            if m: text = text[:m.start()] + '#[unsafe(export_name = "kh_%s")]\npub ' % n + text[m.start():]; st.append(n); continue       # an open list of arguments can't be handed on: the function itself has the entry's name
            g = rust_sig(self.text, n)
            if not g: continue
            ps, res, names = g; ps = [p for p, x in zip(ps, names) if not SIZE.match(x)]
            j = iter('a%d' % j for j in range(len(ps))); given = [(('!0' if int(m[1]) in (0, 1, 4, 5) else '0') if m else next(j)) for m in map(SIZE.match, names)]      # C's answer where it does not know an object's size
            entries.append('#[unsafe(no_mangle)] pub unsafe extern "C" fn kh_%s(%s) %s { unsafe { %s(%s) } }' % (n, ', '.join('a%d: %s' % x for x in enumerate(ps)), res, n, ', '.join(given)))
            st.append(n)
        with open(self.d + '/open.rs', 'w') as f: f.write(text + '\n' + '\n'.join(entries) + '\n')
        self.obj(self.d + '/open.rs', self.open_o)
        self.static = st

    def settle(self, o, to):
        """The object with the tables whose address the kernel patches into the code at its start (world.tsv, table ... patched): the address is the
        runner's, the shift of the hash 31, so the index is 0 or 1. Every place the object names is patched, or none is."""
        names = [n for n, *_, p in self.w.table if p]
        if not names: return o
        sec = {n: off for n, _, _, _, off, _ in sections(o)}; b = bytearray(open(o, 'rb').read()); done = 0
        for j, n in enumerate(names):
            for l in out(['objdump', '-r', '-j', 'runtime_ptr_' + n, '-j', 'runtime_shift_' + SHIFT[n], o]).splitlines():
                if l.startswith('RELOCATION'): what = 'shift' if 'runtime_shift_' in l else 'ptr'; continue
                x = re.match(r'[0-9a-f]{16} R_X86_64_PC32\s+(\.\S+?)\+0x([0-9a-f]+)$', l)
                if not x:
                    if ' R_X86_64' in l: raise SystemExit('kh: %s: %s: a place not understood: %s' % (self.i, n, l))
                    continue
                q = sec[x[1]] + int(x[2], 16)
                was, to_ = (b'\x0c', b'\x1f') if what == 'shift' else (bytes.fromhex('efcdab8967452301'), struct.pack('<Q', PATCHED + 64 * j))
                if b[q:q + len(was)] != was: raise SystemExit('kh: %s: no place of %s at %s+%s' % (self.i, n, x[1], x[2]))
                b[q:q + len(was)] = to_; done += 1
        if not done: raise SystemExit('kh: %s: no place of a patched table in %s' % (self.i, o))
        with open(to, 'wb') as f: f.write(b)
        return to

    def join(self, o, to, rust):
        dress(self.settle(o, to + '.set'), to + '.d', 'u')
        parts = [to + '.d']
        if rust:
            with alone(): k3.rt([o], to + '.rt', kernel=False)      # rustc puts rt.rs's own object into the folder it runs in
            dress(to + '.rt', to + '.rtd', 's'); parts.append(to + '.rtd')
        sh(['ld', '-m', 'elf_x86_64', '-r', '-u', 'u_vsnprintf', '-z', 'noexecstack', '-z', 'muldefs', '-o', to] + parts + [support(self.w)])

    def build(self):
        self.rust_side(); self.c_side(); self.rust_open()
        pairs = {'built': (self.ref, self.rust_o), 'open': (self.d + '/c-open.o', self.open_o)}
        for m, p in pairs.items():
            for s, o in zip('cr', p): self.join(o, '%s/%s-%s.j' % (self.d, m, s), s == 'r' and self.runtime)
        run = runner()
        self.known = known = {n[2:] for x in run for _, _, l, n in nm(x) if n.startswith('u_') and l in 'TWDB'}
        und = sorted(({n[2:] for m in pairs for s in 'cr' for _, _, l, n in nm('%s/%s-%s.j' % (self.d, m, s)) if l in 'Uvw'} | self.hollow) - known)
        self.table(und)
        for m in pairs:
            for s in 'cr': self.exe('%s/%s-%s' % (self.d, m, s), self.at)
            self.sides(m)
        return self

    def planted(self):
        """This text's Rust side alone, beside the C side and the table of the whole unit's (`like`); False when they do not fit it."""
        w = self.like
        self.rust_side()
        self.static = list(w.static); self.rust_open()
        for m, o in ('built', self.rust_o), ('open', self.open_o):
            j = '%s/%s-r' % (self.d, m)
            self.join(o, j + '.j', True)
            if {n[2:] for _, _, l, n in nm(j + '.j') if l in 'Uvw'} - w.known - set(w.at): return False
            self.exe(j, w.at)
        self.funcs = w.funcs
        for m in 'built', 'open':
            if not self.sides(m): return False
        return True

    def checked(self, m, what='bounds'):
        """The unit with gcc's own checks of array bounds and object sizes in its C (-fsanitize=bounds,object-size, a trap; bounds alone lets &table[its length] be read; the first bit set of zero is asked too): asked only where a case differs and gcc's object ended.
        None when it does not link (the check may keep an assertion's call that gcc else leaves out): nothing is excused then."""
        have = self.__dict__.setdefault(what, {})
        if m in have: return have[m]
        v = copy.copy(self); v.d, v.like = self.d + '.' + what + ('-%d' % PART[0] if PART[0] else ''), None; v.numbers, v.names, v.same, v.blocks = {}, {}, {}, {}
        os.makedirs(v.d, exist_ok=True); have[m] = None
        o = v.d + '/c.o'
        if not have.keys() - {m}:
            cmd = self.t[3].replace(' -c -o ' + self.t[2], {'bounds': ' -w -fsanitize=bounds,bool,object-size,builtin,integer-divide-by-zero,unreachable -fsanitize-undefined-trap-on-error', 'laid': ' -w -fdata-sections', 'loads': ' -w -fnon-call-exceptions -fno-delete-dead-exceptions -fno-tree-sink -fno-asynchronous-unwind-tables -fno-unwind-tables', 'consts': ' -w', 'aligned': ' -w -fsanitize=alignment', 'strings': ' -w -fnon-call-exceptions -fno-delete-dead-exceptions -fno-tree-sink -fno-asynchronous-unwind-tables -fno-unwind-tables' + ''.join(' -fno-builtin-' + f for f in ('strlen', 'strnlen', 'strcmp', 'strncmp', 'strchr', 'memcmp'))}[what] + ' -c -o ' + o) + ' -x cpp-output %s/open.i' % (v.d if what == 'consts' else self.d)
            if what == 'consts':
                with open(v.d + '/open.i', 'w') as f: f.write(unasked(open(self.d + '/open.i').read()))
            if os.path.exists(o): os.remove(o)
            p = subprocess.run(cmd, shell=True, cwd=REF, capture_output=True)
            if what == 'laid' and not p.returncode:      # behind each table a stretch of bytes no table has
                b, to = open(o, 'rb').read(), []
                for n, _, _, _, off, size in sections(o):
                    if re.match(r'\.(ro)?data\.(?!str|cst)', n) and size:
                        with open('%s/%d.tab' % (v.d, len(to) // 2), 'wb') as f: f.write(b[off:off + size] + b'\xa5' * 4096)
                        to += ['--update-section', '%s=%s/%d.tab' % (n, v.d, len(to) // 2)]
                if to: sh(['objcopy'] + to + [o])
            if p.returncode: SAID.append('no object with %s: %s' % (what, p.stderr.decode('latin1')[-300:]))
        if not os.path.exists(o): return None
        e = '%s/%s-' % (v.d, m)
        try:        # what the archive's other functions lack, and this object alone has drawn in (msecs_to_jiffies beside the system calls of time.c), stands at no address: nobody here calls it
            v.join(o, e + 'c.j', False); lack = {n[2:] for _, _, l, n in nm(e + 'c.j') if l == 'U'} & self.leftover() - self.known - set(self.at); v.exe(e + 'c', dict(self.at, **{n: 0x10 for n in lack}))
        except (SystemExit, subprocess.CalledProcessError) as x: SAID.append('no check of bounds: ' + str(x)[-300:]); return None
        if os.path.lexists(e + 'r'): os.remove(e + 'r')
        os.symlink('%s/%s-r' % (self.d, m), e + 'r')
        v.sides(m, self.numbers[m]); have[m] = v
        return v

    def exe(self, j, at):
        with open(j + '.rsp', 'w') as f: f.write('\n'.join('-Wl,--defsym=u_%s=0x%x' % x for x in at.items() if x[0] != 'vsnprintf'))
        sh(['gcc', '-static', '-no-pie', '-z', 'noexecstack', '-z', 'muldefs', '-Wl,-Ttext-segment=0x%x' % IMG, '-Wl,--section-start=khstub=0x%x' % STUB0, '-Wl,--no-warn-rwx-segments', '-o', j] + runner() + [j + '.j', '@' + j + '.rsp'])
        asks(j)

    def cast(self):
        """An untyped parameter that its function casts to a structure points to one of those, where world.tsv says nothing else of it."""
        structs = {x[0] for x in self.btf.t if x[1] == ty.STRUCT}
        for m in re.finditer(r'^(?:pub )?(?:unsafe )?(?:extern "C" )?fn (\w+)\(([^{;]*)\{(.*?)^}', self.text, re.M | re.S):
            for p in re.findall(r'(\w+): [ui]64\b', m[2]):         # a number that is an address (a helper for BPF programs has nothing but such)
                x = re.search(r'(?<![\w.])%s as usize as \*(?:mut|const) (\w+)' % p, m[3])
                if x and (x[1] in structs or x[1] == 'u8') and not self.w.param.get((self.i + ' ' + m[1], p)): self.w.param[(self.i + ' ' + m[1], p)] = ['as', x[1] if x[1] in structs else 'void']
            for p in re.findall(r'(\w+): \*(?:mut|const) (?:u8|c_void)\b', m[2]):
                x = re.search(r'(?<![\w.])%s as \*(?:mut|const) (\w+)' % p, m[3])
                if x and x[1] in structs and not self.w.param.get((self.i + ' ' + m[1], p)): self.w.param[(self.i + ' ' + m[1], p)] = ['as', x[1]]

    def table(self, und):
        """The spec: the types reached from the unit's functions and its imports; an address for each import."""
        b, tab = self.btf, None
        tab = ty.Tab(b, self.w); tab.inside(self.words)
        stubs, exts, self.at, at, made = [], [], {}, DATA0 + 0x1000, []
        for n in und:
            if n in self.w.high: self.at[n] = self.w.high[n]; continue
            v = b.vars.get('kh_t_' + n)
            tgt = b.t[b.strip(v)[0]][2] if v else None
            kind = b.t[b.strip(tgt)[0]][1] if tgt else 0
            if v and kind != ty.PROTO:
                i = b.strip(tgt)[0]
                size = tab.size(i) or 256
                rule = self.w.var.get(n, [''])[0].split()
                exts.append((at, tab.id(i), size, 3 if rule == ['all'] else 1 if rule == ['zero'] or tab.size(i) == 0 else 4 if rule[:1] == ['count'] else 5 if rule[:1] == ['below'] else 2 if rule else 0, int(rule[1], 0) if rule[1:] else 0)); self.at[n] = at
                step = (size + 0x3f) // 64 * 64 + 64
                if kind == ty.ARRAY and not tab.size(i):        # a table the linker bounds: its end, the next name, is a whole number of elements away (C subtracts the two)
                    z = tab.size(b.t[i][4][0]); z = z and math.lcm(z, 64)
                    if 0 < z <= 1 << 16: step = (step + z - 1) // z * z
                    if rule == ['all']: exts[-1] = exts[-1][:2] + (step,) + exts[-1][3:]
                at += step
            else:
                self.at[n] = STUB0 + 16 * len(stubs)
                j = tab.id(tgt) if v else -1; gives = v and self.w.gives.get(n)
                if gives and any(x[0] == gives and x[1] == ty.STRUCT for x in b.t):       # an untyped address: what lies there, world.tsv says
                    tab.rows.append(None); to = len(tab.rows) - 1; made.append((to, j, tab.as_(gives))); j = to
                stubs.append([n, j, (8 if gives else 0) | (1 if n in self.nor else 0) | (2 if n in self.pure else 0) | (4 if n in self.w.fills else 0)])
        if at > PATCHED: raise SystemExit('kh: %s: the imported variables take %d bytes' % (self.i, at - DATA0))
        funcs = []
        u = self.i.split('__')[-1]
        own = {}; self.cast()
        for n in self.ext + self.static:
            if n in b.funcs: own[n] = tab.func(b.funcs[n], '%s %s' % (self.i, n))
        # its own variables that can be written and may hold a pointer: on lent memory a null one there gets a place too (run.c, homes)
        self.homes = [(n, tab.id(b.vars[n])) for n in dict.fromkeys(re.findall(r'^[ \t]*(?:pub )?static mut (\w+): ', self.text, re.M)) if n in b.vars and tab.size(b.vars[n])]
        self.funcs = [(n, own[n], n in self.static) for n in self.ext + self.static if n in own]
        self.untyped = [n for n in self.ext + self.static if n not in own]
        self.tables = [(n, *((-1, int(x)) if s == 'bytes' else tab.place(s, x)), p) for n, s, x, p in self.w.table]
        for j in range(sum(p for *_, p in self.tables)): exts.append((PATCHED + 64 * j, -1, 16, 0, 0))
        tab.finish()
        for to, j, x in made: tab.rows[to] = tab.rows[j][:2] + [x] + tab.rows[j][3:]
        # the unit's own constant tables of a structure some pointer names (`if (f->f_op == &my_fops)`): a drawn pointer may be one of them
        named = {b.t[i][0]: j for i, j in tab.ids.items() if b.t[i][1] == ty.STRUCT}
        self.own = [(n, named[t]) for n, t in re.findall(r'^[ \t]*(?:pub )?static (\w+): (\w+) =', self.text, re.M) if t in named] + [(n, named[t] | 1 << 20) for n, t, _ in self.w.owned]
        # its own integers that can be written: a case may start with another value than the one they begin with
        self.ints = re.findall(r'^[ \t]*(?:pub )?static mut (\w+): (?:[iu](?:8|16|32|64)|[iu]size) = ', self.text, re.M)
        cbs = [-1] * len(tab.rows)
        for j, r in enumerate(tab.rows):
            if r[0] == 'f' and j not in own.values():
                cbs[j] = len(stubs); stubs += [['cb%d.%d' % (j, q), j, 0] for q in (0, 1)]
        if len(stubs) > NSTUB: raise SystemExit('kh: %s: %d imports' % (self.i, len(stubs)))
        ints, strs = self.dictionary()
        for m in ('built', 'open'):
            on = lambda st, n: (3 if (m == 'open') == st else 2 if m == 'open' else 0) | (4 if re.search(r'(^|_)(init|setup|alloc|create)(_|$)', n) else 0)
            with open('%s/%s.spec' % (self.d, m), 'w') as f:
                f.write('%d %d %d %d %d %d %d\n' % (len(tab.rows), len(tab.mem), len(stubs), len(exts), len(self.funcs), len(ints), len(strs)))
                for r, c in zip(tab.rows, cbs): f.write(' '.join(map(str, r + [c])) + '\n')
                for x in tab.mem: f.write('%d %d %d %d %d %d %d\n' % tuple(x[:5] + [(y + (1 << 63)) % (1 << 64) - (1 << 63) for y in x[5:]]))
                for s in stubs: f.write('%s %d %d\n' % (s[0][:63], s[1], s[2]))
                for x in exts: f.write('%x %d %d %d %x\n' % x)
                for n, t, st in self.funcs: f.write('%s %d %d\n' % (n[:79], t, on(st, n)))
                for k, x, y in self.asked(): f.write(' '.join(['%d %d %d' % (k, len(x), len(y))] + ['%x' % z for z in x] + ['%d %x' % z for z in y]) + '\n')
                for x in ints: f.write('%x\n' % x)
                for x in strs: f.write('x%s\n' % x.encode('latin1').hex())
        self.types = tab

    def asked(self):
        """For each function what its own code compares, tests and masks with, and what the unit's functions it calls do, two calls deep: (how many are its
        own, the numbers, [(offset, number)] of those a member at that offset from a pointer is tested with), at most 1024 of each; every number a jump
        table answers is one. Read from gcc's object."""
        if hasattr(self, 'asks_for'): return self.asks_for
        own, member, calls = (collections.defaultdict(dict) for _ in range(3)); at, held, less, span = '', {}, {}, None
        plain = lambda n: re.sub(r'\..*', '', n.removeprefix('kh_'))
        fam = lambda x: re.sub(r'^%(?:[re]?([abcd])[xlh]|[re]?(si|di|bp|sp)l?|(r\d+)[dwb]?)$', lambda m: m[1] or m[2] or m[3], x)
        def field(d, x):        # a byte of a word's tested alone: its place in the word
            for z in (1, 4, 8): member[at][d - d % z, x << 8 * (d % z)] = 1
        for l in out(['objdump', '-dr', '--no-show-raw-insn', self.d + '/c-open.o']).splitlines():
            m = re.match(r'[0-9a-f]+ <(.+)>:$', l)
            if m: at, held, less, span = plain(m[1]), {}, {}, None; continue
            m = re.search(r'R_X86_64_(?:PLT32|PC32)\s+([A-Za-z_]\w*(?:\.\w+)*)-0x4$', l) or re.search(r'\b(?:call|jmp)\s+[0-9a-f]+ <([^+>]+)>$', l)
            if m: calls[at][plain(m[1])] = 1; continue
            m = re.search(r'\t(\w+)\s+(\S+)(?: <.*>)?$', l)
            if span:        # `x - K` compared with N, and `above`: a switch's numbers, K to K + N
                if m and m[1] in ('ja', 'jbe'):
                    for z in range(span[1] + 1):
                        z = (z + span[0]) & 0xffffffff; own[at][z] = 1
                        if span[2] is not None: field(span[2], z)
                span = None
            if not m: continue
            a = re.split(r',(?![^(]*\))', m[2]); to = fam(a[-1])
            d = re.match(r'(?:0x([0-9a-f]+))?\(%\w+\)$', a[0])
            if m[1].startswith('mov') and d and len(a) == 2 and a[1][0] == '%': held[to] = int(d[1] or '0', 16); less.pop(to, None); continue
            d = re.match(r'(-?)0x([0-9a-f]+)\((%\w+)\)$', a[0])
            if m[1].startswith('lea') and d and len(a) == 2 and a[1][0] == '%':
                k = less.get(fam(d[3]), (0, held.get(fam(d[3])))); less[to] = k[0] + (int(d[2], 16) if d[1] else -int(d[2], 16)), k[1]; held.pop(to, None); continue
            if m[1].startswith('mov') and len(a) == 2 and a[0][0] == a[1][0] == '%':
                for t in held, less:
                    if fam(a[0]) in t: t[to] = t[fam(a[0])]
                    else: t.pop(to, None)
                continue
            if m[1] == 'test' and a[0] == a[-1] and to in held: member[at][held[to], 0] = 1
            x = re.match(r'\$0x([0-9a-f]+)$', a[0]); op = re.match(r'(cmp|sub|test|and|xor|movabs|bt)([bwlq]?)$', m[1])
            if x and op and len(a) == 2:
                x, d = int(x[1], 16), re.match(r'(?:0x([0-9a-f]+))?\(%\w+\)$', a[1])
                if op[1] == 'bt': x = 1 << x % 64
                if re.match(r'%[abcd]h$', a[1]): x <<= 8
                if op[1] == 'and' and x >> 31: x ^= (1 << 64) - 1 if x >> 32 else 0xffffffff       # the flags cleared
                if x == 0 and d and op[1] == 'cmp': member[at][int(d[1] or '0', 16), 0] = 1
                if x and x < 1 << 64:
                    own[at][x] = 1
                    if d: field(int(d[1] or '0', 16), x)
                    elif to in held: field(held[to], x)
                    if op[1] == 'cmp' and 3 <= x <= 640 and (d or a[1][0] == '%'):
                        k = (0, int(d[1] or '0', 16)) if d else less.get(to, (0, held.get(to))); span = k[0], x, k[1]
                if op[1] == 'sub': k = less.get(to, (0, held.get(to))); less[to] = k[0] + x, k[1]; held.pop(to, None); continue
                if op[1] in ('cmp', 'test', 'bt', 'and'): continue
            if len(a) > 1 and a[-1][0] == '%' and not m[1].startswith(('cmp', 'test', 'bt')): held.pop(to, None); less.pop(to, None)
        r = []
        for n, _, _ in self.funcs:
            x, y, last = dict(own.get(n, {})), dict(member.get(n, {})), [n]
            k = min(len(x), 1024)
            for _ in range(2):
                last = [c for a in last for c in calls.get(a, ()) if c in own or c in calls]
                for c in last: x.update(own.get(c, {})); y.update(member.get(c, {}))
            r.append((k, list(x)[:1024], [z for z in y if z[1] < 1 << 64][:1024]))
        self.asks_for = r
        return r

    def dictionary(self):
        """The numbers gcc's code compares with and the strings the unit names."""
        ints, strs = set(), set()
        for l in out(['objdump', '-d', '--no-show-raw-insn', self.d + '/c-open.o']).splitlines():
            m = re.search(r'\b(?:cmp|sub|test|and|xor|movabs)[a-z]*\s+\$0x([0-9a-f]+),', l)
            if m: ints.add(int(m[1], 16))
        raw = open(self.d + '/c-open.o', 'rb').read()
        for n, fl, t, _, o, s in sections(self.d + '/c-open.o'):
            if n.startswith('.rodata') and '.str' in n:
                for x in raw[o:o + s].split(b'\0'):
                    x = x.decode('latin1')
                    if 0 < len(x) <= 60 and '%' not in x and all(' ' <= c < '\x7f' for c in x): strs.add(x); strs.update(y for y in re.split(r'[ ,=:]+', x) if y)
        return sorted(ints)[:3000], sorted(strs)[:2000]

    def turned(self, n, c, r):
        """A variable LLVM keeps the other way round: one that only ever gets one other value than its first is a truth value to it, 'was it written?', which
        begins as zero. Where the text gives C's first value and the object zero, the variable is not compared (what the functions make of it still is)."""
        x = re.search(r'\bstatic mut (?:\w+__)?%s: \w+ = (\d+);' % re.escape(n), getattr(self, 'text', '')) if c and not r else None
        return bool(x) and int(x[1]) == c

    def sides(self, m, was=None):
        """The two SIDE files of a pair: addresses, the symbols under joint numbers, the variables compared, the blocks, the exception table.
        WAS: the numbers of another image's names, to be used here too."""
        S, w = {}, self.like
        for s in 'cr':
            exe = '%s/%s-%s' % (w.d if w and s == 'c' else self.d, m, s)
            sec = {n: (a, o, z) for n, _, _, a, o, z in sections(exe)}
            sy = [(a, z, l, n[2:]) for a, z, l, n in nm(exe) if n.startswith('u_')]
            S[s] = exe, sec, sy
        ids = {}
        for s in 'cr':
            for *_, n in S[s][2]:
                b = base(n)
                if b: ids.setdefault(b, len(ids) + 1)
        root, local = list(range(len(ids) + 1)), {}
        # a function's own static: C names it NAME.7, Rust c2r_static_FUNCTION__NAME or FUNCTION_NAME; which function's C's NAME.7 is, the symbols do not say, so all of a name are one
        only = {b for b in ids if not any(base(n) == b for *_, n in S['c'][2])}
        for b in {base(n) for *_, n in S['c'][2] if re.search(r'\.\d+$', n) and base(n)}:
            local.setdefault(b, [r for r in only if re.search(r'(^|_)%s(_*|__\d+x)$' % re.escape(b), r)])
        # two names of one address on a side are one thing on both
        def find(x):
            while root[x] != x: x = root[x]
            return x
        for b, rs in local.items():
            for r in rs: root[find(ids[r])] = find(ids[b])
        for s in 'cr':
            at = {}
            for a, z, l, n in S[s][2]:
                if base(n): at.setdefault(a, []).append(ids[base(n)])
            for v in at.values():
                for x in v[1:]: root[find(x)] = find(v[0])
        if w or was:       # the numbers are those the C side was run with
            was = was or w.numbers[m]; new = {}
            num = lambda n: was.get(n) or new.setdefault(n, 1 << 20 | len(new) + 1)
        else: num = lambda n: find(ids[n])
        self.numbers = getattr(self, 'numbers', {}); self.numbers[m] = {n: num(n) for n in ids}
        self.names = getattr(self, 'names', {}); self.names[m] = {num(n): n for n in reversed(ids)}
        inside = lambda sec, n, a: n in sec and sec[n][0] <= a < sec[n][0] + sec[n][2]
        data = {}
        for s in 'cr':
            exe, sec, sy = S[s]; d = collections.defaultdict(list)
            for a, z, l, n in sy:
                if z and base(n) and (inside(sec, 'udata', a) or inside(sec, 'urodata', a)): d[base(n)].append((a, z))
            data[s] = d
        for b, rs in local.items():
            if len(rs) == 1 and len(data['c'].get(b, ())) == 1 and b not in data['r'] and rs[0] in data['r']: data['r'][b] = data['r'].pop(rs[0])
        same = sorted(n for n in data['c'] if n in data['r'] and len(data['c'][n]) == len(data['r'][n]) == 1 and data['c'][n][0][1] == data['r'][n][0][1])
        raw = {s: open(S[s][0], 'rb').read() for s in 'cr'}
        same = [n for n in same if not self.turned(n, *(value(raw[s], S[s][1], *data[s][n][0]) for s in 'cr'))]
        self.data = {'both': same, 'c alone': sorted(set(data['c']) - set(same))}
        self.same = getattr(self, 'same', {}); self.same[m] = same
        if w and w.same[m] != same: return False
        self.blocks = getattr(self, 'blocks', {})
        for s in 'r' if w else 'cr':
            exe, sec, sy = S[s]
            byname = {n: a for a, z, l, n in sy}
            z0 = (0, 0, 0)
            rng = lambda n: (sec.get(n, z0)[0], sec.get(n, z0)[0] + sec.get(n, z0)[2])
            syms = sorted({a: (a, z, num(base(n))) for a, z, l, n in sorted(sy, key=lambda x: (x[1], x[3])) if base(n) and (z or inside(sec, 'utext', a))}.values())
            ex = sec.get('__ex_table', z0)
            bl = [] if w else self.watch(exe, m, s)
            fa = []
            for n, _, st in self.funcs:
                a = None if n in self.left else byname.get(('kh_' if st else '') + n)
                if a and not inside(sec, 'utext', a): raise SystemExit('kh: %s: %s is entered outside the unit\'s own code' % (self.i, n))
                fa.append(a or 0)
            with open(exe + '.side', 'w') as f:
                fl = self.flags(exe)
                f.write('%d %d %d %d %d %d %x %x %x %x %x %x\n' % ((len(fa), len(syms), len(same), len(bl), ex[2] // 12, len(fl)) + rng('utext') + rng('udata') + rng('sdata')))
                for a in fa: f.write('%x\n' % a)
                for x in syms: f.write('%x %x %x\n' % x)
                for n in same: f.write('%x %x %x\n' % (data[s][n][0] + (num(n),)))
                for a in bl: f.write('%x\n' % a)
                for j in range(ex[2] // 12): f.write('%x\n' % (ex[0] + 12 * j))
                for a in fl: f.write('%x\n' % a)
                tables = (w or self).tables
                f.write("%d\n" % len(tables))
                here = iter(range(PATCHED, PATCHED + 0x1000, 64))
                for n, t, off, p in tables: f.write('%x %d %d %d\n' % (next(here) if p else data[s].get(n, [(0, 0)])[0][0], t, off, p))
                own = [(n, t) for n, t in (w or self).own if n in same]
                f.write('%d\n' % len(own))
                for n, t in own: f.write('%x %d\n' % (data[s][n][0][0], t))
                own = [n for n in (w or self).ints if n in same and n not in World(self.i).still and all(inside(S[z][1], 'udata', data[z][n][0][0]) for z in 'cr')]
                self.drawn = max(len(own), getattr(self, 'drawn', 0))
                f.write('%d\n' % len(own))
                for n in own: f.write('%x %d\n' % data[s][n][0])
                own = [(n, t) for n, t in (w or self).homes if n in same and n not in World(self.i).still and all(any(inside(S[z][1], x, data[z][n][0][0]) for x in ('udata', 'sdata')) for z in 'cr')]
                f.write('%d\n' % len(own))
                for n, t in own: f.write('%x %d\n' % (data[s][n][0][0], t))
            miss = [n for (n, _, st), a in zip(self.funcs, fa) if not a and ((m == 'open') or not st)]
            if miss: self.missing = getattr(self, 'missing', set()) | set(miss)
        return True

    def flags(self, exe):
        """The addresses of every pushf and popf, and of every load of a segment register, of the kernel's code in an executable."""
        have = {n for n, *_ in sections(exe)}
        t = out(['objdump', '-d', '--no-show-raw-insn'] + [x for n in ('utext', 'stext') if n in have for x in ('-j', n)] + [exe])
        return [int(a, 16) for a in re.findall(r'^\s*([0-9a-f]+):\s+(?:pushf|popf|mov\s+%\w+,%[defgs]s\s*$)', t, re.M)]

    def watch(self, exe, m, s):
        """The blocks of the unit's text in an executable, by k3_exec's rule: {address: (function, offset)} kept, the addresses returned."""
        shim = set()
        if s == 'r':
            p = (self.rust_o if m == 'built' else self.open_o) + '.shim'
            if os.path.exists(p): shim = {n for *_, n in nm(p)}

        class Linked(k3_exec.Image):
            def __init__(self):
                self.elf = exe; self.bytes = b''; self.secs = {n: (a, o, z, t) for n, _, t, a, o, z in sections(exe)}
                self.funcs, self.sym = {}, {}
                for l in out(['readelf', '-sW', exe]).splitlines():
                    p = l.split()
                    if len(p) < 8 or not p[0][:-1].isdigit(): continue
                    a = int(p[1], 16)
                    if not self.text(a): continue
                    self.sym[p[7]] = a
                    if p[3] == 'FUNC': self.add(a, p[7], int(p[2], 0), None)

            def patched(self): return []
        was = k3_exec.TEXT; k3_exec.TEXT = ('utext',)
        try:
            im = Linked(); r = {}
            for a, (f, _) in im.blocks().items():
                n = im.funcs[f][0][2:].removeprefix('kh_')        # an entry's name and the function's are one place
                if n not in shim: r[a] = (base(n) or n, a - f)
        finally: k3_exec.TEXT = was
        self.blocks[m + s] = r
        return sorted(r)


# ------------------------------------------------------------- the run
OUT = {0: 'ended', 4: 'SIGILL', 5: 'SIGTRAP', 7: 'SIGBUS', 8: 'SIGFPE', 11: 'SIGSEGV', 100: 'no end', 101: 'noreturn', 102: 'an unknown import', 103: 'the arena full', 104: "a trap of gcc's own"}
TRAPS = 4, 104        # ud2: the kernel's (a line of its table of them), and gcc's, where C defines nothing: a sanitizer's, or a way nobody may go (only told apart where the kernel has the table)
GOOD = (4, 101)       # an end that is the function's own: BUG(), a call that does not return


class Ruined(SystemExit):
    """A call wrote over the runner itself: the case is run by that side no more. Ruined by both it is void, by Rust alone a difference."""


def process(u, m, s, mode, tag, *more, env=None, old=''):
    j = '%s/%s' % (u.d, m)
    cmd = ['%s-%s' % (j, s), j + '.spec', '%s-%s.side' % (j, s), mode, '%s.%s.cases' % (j, tag), '%s.%s%s.%s.out' % (j, tag, old, s), '%s.%s%s.%s.hits' % (j, tag, old, s)] + [str(x) for x in more]
    r = subprocess.run(cmd, capture_output=True, text=True, errors='replace', env=dict(os.environ, KH_ME={'c': '17', 'r': '18'}[s], KH_AT='%s-%s.at' % (j, s), **(env or {}), **({'KH_OLD': '1'} if old else {})))
    at = re.search(r', case (\d+); of function (\d+)', r.stderr) if r.returncode in (3, 4) else None
    if at: raise Ruined(s, at[1], at[2])
    if r.returncode < 0 and os.path.getsize('%s-%s.at' % (j, s)) == 16:
        n, f = struct.unpack('<QQ', open('%s-%s.at' % (j, s), 'rb').read())
        if n: raise Ruined(s, str(n - 1), str(f))
    if r.returncode: raise SystemExit('kh: %s %s: the %s side ended by %d: %s' % (u.i, m, {'c': "C's", 'r': "Rust's"}[s], r.returncode, r.stderr[-600:]))


def u_f(ju, u, m, tag, k, q):
    """Which of the unit's functions call q of case k is."""
    with open('%s/%s.%s.c.out' % (u.d, m, tag), 'rb') as f: f.seek(k * REC.size); return REC.unpack(f.read(REC.size))[2 + 8 * q]


PART = [0, 0]    # which part of how many
UNREAD = 'not looked at'
LENT_ONLY = 'on lent memory'       # a state of its own, not `held`: every call that ended did so in a case whose pointers may lead to lent memory (run.c)
OLD = '+old'     # the mark of a run whose stack holds a pattern, not zeros
SAID = []        # what the last shown cases said of their ends


def show(u, m, tag, k, last=None):
    r, old = [], tag.endswith(OLD); tag = tag.removesuffix(OLD)
    for s in 'cr':
        w = u.like or u
        j, e = '%s/%s' % (w.d, m), '%s/%s-%s' % ((u if s == 'r' else w).d, m, s)
        try:
            p = subprocess.run([e, j + '.spec', e + '.side', 'show', '%s.%s.cases' % (j, tag), str(k)], capture_output=True, timeout=60, env=dict({a: b for a, b in os.environ.items() if a != 'KH_LAST'}, **({'KH_OLD': '1'} if old else {}), **({} if last is None else {'KH_LAST': str(last)})))
            SAID.append(p.stderr.decode('latin1').strip()); t = p.stdout.decode('latin1')
        except subprocess.TimeoutExpired as x: t = (x.stdout or b'').decode('latin1') + '\n%s: the runner itself came to no end\n' % s
        r.append(re.sub(r'#([0-9a-f]+)', lambda x: '#' + u.names[m].get(int(x[1], 16), x[1]), t).splitlines())
    return r


def memory(x, y):
    """What is wrong with the memory of Rust's record y beside C's x, or None. C lets a store of a structure leave its padding or change it, so a
    padding that Rust clears and gcc leaves is no fault; one that gcc clears and Rust leaves shows what the memory held before."""
    if x[6] == y[6]: return None
    if x[7] != y[7]: return 'the memory'
    return None if y[3] < x[3] else "the padding: %d old bytes left, %d in gcc's" % (y[3], x[3])


def handed(x, y):
    """On a stack of old bytes: a structure there that is given to a function outside is logged by its members. Its padding is counted beside the log's length: the structures
    with an old byte in it, those with any that isn't zero. Rust's old ones may not be more than gcc's that aren't zero: else gcc's object has cleared what ours leaves."""
    a, b = y[2] >> 16 & 255, x[2] >> 24
    return None if a <= b else 'the padding of a structure on the stack that is handed out: old bytes in %d, in gcc\'s at most in %d' % (a, b)


def exact(text):
    """The Rust text with each difference of addresses divided as gcc does it: shifted by the size's power of two, times the inverse of what is left of it."""
    def f(m):
        n = int(m[1]); z = (n & -n).bit_length() - 1; v = pow(n >> z, -1, 1 << 64)
        return 'as usize as i64) >> %d).wrapping_mul(%d)' % (z, v - (1 << 64) if v >> 63 else v)
    return re.sub(r'as usize as i64\) / ([1-9]\d*)\)', f, text)


def unasked(text):
    """A preprocessed text with every __builtin_constant_p of something that has a name answered 0, as c2r answers it for a function's parameter."""
    out, i = [], 0
    for m in re.finditer(r'__builtin_constant_p\s*\(', text):
        if m.start() < i: continue
        w = re.findall(r'__compiletime_assert_\d+\(', text[max(0, m.start() - 4000):m.start()])
        if w and text.find(w[-1] + ')', m.start(), m.start() + 4000) >= 0: continue       # an assertion about the constant, no way of the code
        k = max(text.rfind(c, 0, m.start()) for c in ';{}')
        if text.count('[', k, m.start()) > text.count(']', k, m.start()): continue         # an array's length in a declaration has to be a constant
        depth, j = 1, m.end()
        while depth: depth += {'(': 1, ')': -1}.get(text[j], 0); j += 1
        a = re.sub(r'\b(?:unsigned|signed|long|int|char|short|sizeof|const|void|struct)\b|\b\d\w*', '', text[m.end():j - 1])
        if re.search(r'\b[a-z_]\w*', a): out += [text[i:m.start()], '0']; i = j
    return ''.join(out) + text[i:]


class Judge:
    def __init__(self, n): self.f = [collections.Counter() for _ in range(n)]; self.first, self.void = {}, {}; self.compared = self.once = self.olds = self.past = self.nulls = self.sizes = self.zeros = self.skew = self.lacks = 0; self.open = {}; self.runs = {}

    def pair(self, u, m, tag):
        j = '%s/%s.%s' % (u.d, m, tag)
        c, r = (open('%s.%s.out' % (j, s), 'rb').read() for s in 'cr')
        cases = os.path.getsize(j + '.cases') // CASE.size
        if not cases and not PART[1] and not os.environ.get('KH_ONLY') or len(c) != len(r) or len(c) != cases * REC.size: raise SystemExit('kh: %s %s: %d cases, %d and %d records: a side is short' % (u.i, tag, cases, len(c) // REC.size, len(r) // REC.size))
        for k in range(cases):
            a, b = REC.unpack_from(c, k * REC.size), REC.unpack_from(r, k * REC.size)
            for q in range(a[0]):
                x, y = a[1 + 8 * q:9 + 8 * q], b[1 + 8 * q:9 + 8 * q]
                e = self.f[x[1]]
                if x[0] == y[0] == 100 and x[5] == y[5] and q < b[0]: e['endless'] += 1; self.compared += 1; break      # neither ends, the same calls out
                if x[0] and x[0] not in GOOD:       # gcc's own object faults: no contract holds here
                    e['void'] += 1; e['by ' + OUT.get(x[0], str(x[0]))] += 1
                    if y[0] == 0: e['void, Rust ends'] += 1
                    self.void.setdefault((m, x[1]), (tag, k, q, 'void: ' + OUT.get(x[0], str(x[0]))))
                    break
                self.compared += 1
                if q >= b[0]: why = 'fewer calls'
                elif x[0] != y[0]: why = 'the end: %s, Rust %s' % (OUT.get(x[0], x[0]), OUT.get(y[0], y[0]))
                elif x[5] != y[5]: why = 'the calls out'
                elif x[4] != y[4]: why = 'the result'
                elif memory(x, y) or x[6] != y[6] and self.elsewhere(u, m, tag, k, q): why = memory(x, y) or 'the padding: old bytes left where gcc\'s object leaves none'
                else: e['same'] += 1; e['ended'] += x[0] == 0; e['ended on lent'] += x[0] == 0 and tag.startswith('l'); e['cleared'] += x[6] != y[6]; continue
                if why == 'the memory': why = self.padding(u, m, tag, k, q) or why
                if x[0] == 4 and y[0] != 4 and (e[LACKS] > 4 or self.unsized(u, m, tag, k, q)): e[LACKS] += 1; self.lacks += 1; break     # five proofs are enough: the function passes no more
                got = self.known(u, m, tag, k, q, a, b)
                if got: e[got] += 1; self.sizes += got != 'past an array'; self.past += got == 'past an array'; break
                if self.enough(e): break
                if x[0] == 0 and self.unsized(u, m, tag, k, q): e[LACKS] += 1; self.lacks += 1; break
                if (why.endswith('Rust no end') or e['differs'] < 3) and not self.again(u, m, tag, k, q, why.endswith('Rust no end')): e['alone the same'] += 1; self.once += 1; break
                os.environ['KH_LAST'] = str(q)          # the proofs ask nothing of what follows: a later call without an end costs each of them its seconds
                if x[0] in (0, 4) and q < b[0] and y[0] == 11 and self.unneeded(u, m, tag, k, q): e['unneeded'] += 1; self.nulls += 1; break
                if x[0] in (0, 4, 101) and self.undefined(u, m, tag, k, q): e['past an array'] += 1; self.past += 1; break
                if x[0] == 0 and self.constant(u, m, tag, k, q): e['a constant gcc knows'] += 1; self.sizes += 1; break
                if x[0] == 0 and q < b[0] and y[0] == 101 and self.undivided(u, m, tag, k, q): e['a division left out'] += 1; self.zeros += 1; break
                if x[0] in (0, 4) and self.misaligned(u, m, tag, k, q): e['a misaligned address'] += 1; self.skew += 1; break
                if self.between(u, m, tag, k, q, a): e[BETWEEN] += 1; self.skew += 1; break
                e['differs'] += 1; self.first.setdefault((m, x[1]), []).append((tag, k, q, why))
                break
        self.runs = {}

    def words(self, u, m, tag, k, q):
        """The words of memory after call q that the two sides leave different: {place: [C's, Rust's]}; None when something else differs too."""
        r = [{}, {}]
        for s, t in enumerate(show(u, m, tag, k, q)):
            at = -1
            for l in t:
                c = re.match(r'call (\d+): ', l)
                if c: at = int(c[1])
                w = at == q and re.match(r'  m (obj\d+)\.t(-?\d+)\+(\d+)\t(\S+)$', l)
                if w: r[s][w[1], int(w[2]), int(w[3])] = w[4]
                elif at == q: r[s].setdefault('else', []).append(l)
        if r[0].pop('else', 0) != r[1].pop('else', 0): return None
        return {p: [d.get(p, '0') for d in r] for p in r[0].keys() | r[1].keys() if r[0].get(p, '0') != r[1].get(p, '0')}

    def elsewhere(self, u, m, tag, k, q):
        """Rust leaves fewer old bytes than gcc's object: is there one among them that gcc's doesn't leave? (Five cases a function are looked at.)"""
        at = self.f[u_f(self, u, m, tag, k, q)]
        if at['cleared'] >= 5: return False
        for a, b in (self.words(u, m, tag, k, q) or {}).values():
            if re.fullmatch('[0-9a-f]+', a) and re.fullmatch('[0-9a-f]+', b) and any(int(b, 16) >> j & 255 == 0xb9 != int(a, 16) >> j & 255 for j in range(0, 64, 8)): return True
        return False

    def padding(self, u, m, tag, k, q):
        """Do the two sides differ in nothing but the bytes that harness/gen/padding.tsv names as padding of what this function makes?"""
        f = u.funcs[u_f(self, u, m, tag, k, q)][0]
        rows = [p for p in (l.rstrip('\n').split('\t') for l in open(REPO + '/harness/gen/padding.tsv') if not l.startswith(';;')) if p[:2] == [u.i, f]]
        w = rows and self.words(u, m, tag, k, q)
        if not w: return None
        for p in rows:
            a, n = int(p[3]), int(p[4])
            if all(t == -1 and re.fullmatch('[0-9a-f]+', x) and re.fullmatch('[0-9a-f]+', y) and all(a <= o + j < a + n for j in range(8) if (int(x, 16) ^ int(y, 16)) >> 8 * j & 255) for (_, t, o), (x, y) in w.items()):
                return 'the padding of %s: bytes %d to %d; %s; %s' % (p[2], a, a + n - 1, p[5], p[6])
        return None

    def pair_old(self, u, m, tag):
        """The same cases on a stack of old bytes. Where gcc's object gives what it gave on zeros, it depends on none of them, and Rust's may not
        either; where it does not, C leaves them open (the padding of a structure copied from the stack), and the rest of the case is counted."""
        j = '%s/%s.%s' % (u.d, m, tag)
        c, r, d = (open(j + x, 'rb').read() for x in ('.c.out', OLD + '.c.out', OLD + '.r.out'))
        if not len(c) == len(r) == len(d): raise SystemExit('kh: %s %s: %d, %d and %d bytes of records: a side is short' % (u.i, tag + OLD, len(c), len(r), len(d)))
        for k in range(len(c) // REC.size):
            z, a, b = (REC.unpack_from(x, k * REC.size) for x in (c, r, d))
            for q in range(z[0]):
                w, x, y = (t[1 + 8 * q:9 + 8 * q] for t in (z, a, b)); e = self.f[w[1]]
                if w[0] and w[0] not in GOOD: break
                if q >= a[0] or (w[0], w[4], w[5], w[7]) != (x[0], x[4], x[5], x[7]): e['open in C'] += 1; self.open.setdefault((m, w[1]), (tag + OLD, k, q)); break
                self.olds += 1
                if q < b[0] and (x[0], *x[4:6]) == (y[0], *y[4:6]) and not memory(x, y) and not handed(x, y): e['same on old'] += 1; continue
                if x[0] == 4 and y[0] != 4 and (e[LACKS] > 4 or self.unsized(u, m, tag + OLD, k, q)): e[LACKS] += 1; self.lacks += 1; break
                got = self.known(u, m, tag + OLD, k, q, a, b)
                if got: e[got] += 1; self.sizes += got != 'past an array'; self.past += got == 'past an array'; break
                if self.enough(e): break
                if x[0] == 0 and self.unsized(u, m, tag + OLD, k, q): e[LACKS] += 1; self.lacks += 1; break
                if q < b[0] and e['differs'] < 3 and not self.again(u, m, tag + OLD, k, q): e['alone the same'] += 1; self.once += 1; break
                os.environ['KH_LAST'] = str(q)          # the proofs ask nothing of what follows: a later call without an end costs each of them its seconds
                if x[0] in (0, 4) and q < b[0] and y[0] == 11 and self.unneeded(u, m, tag + OLD, k, q): e['unneeded'] += 1; self.nulls += 1; break
                if x[0] in (0, 4, 101) and self.undefined(u, m, tag + OLD, k, q): e['past an array'] += 1; self.past += 1; break
                if x[0] == 0 and self.constant(u, m, tag + OLD, k, q): e['a constant gcc knows'] += 1; self.sizes += 1; break
                if x[0] == 0 and q < b[0] and y[0] == 101 and self.undivided(u, m, tag + OLD, k, q): e['a division left out'] += 1; self.zeros += 1; break
                if x[0] in (0, 4) and self.misaligned(u, m, tag + OLD, k, q): e['a misaligned address'] += 1; self.skew += 1; break
                if self.between(u, m, tag + OLD, k, q, a): e[BETWEEN] += 1; self.skew += 1; break
                e['differs'] += 1; self.first.setdefault((m, w[1]), []).append((tag + OLD, k, q, 'old bytes: ' + ('fewer calls' if q >= b[0] else 'the end' if x[0] != y[0] else 'the calls out' if x[5] != y[5] else 'the result' if x[4] != y[4] else memory(x, y) or handed(x, y))))
                break
        self.runs = {}

    def batch(self, u, m, tag, what):
        """The records of all cases of TAG run once by C's object made as WHAT says (checked); None without one."""
        at = m, tag, what
        if at not in self.runs:
            self.runs[at] = None; v, j = u.checked(m, what), '%s/%s.%s' % (u.d, m, tag.removesuffix(OLD))
            if v:
                to = '%s/%s.%s.out' % (v.d, m, tag); e = '%s/%s-c' % (v.d, m)
                p = subprocess.run([e, '%s/%s.spec' % (u.d, m), e + '.side', 'replay', j + '.cases', to, to + '.hits'], capture_output=True, env=dict({a: b for a, b in os.environ.items() if a != 'KH_LAST'}, **({'KH_OLD': '1'} if tag.endswith(OLD) else {})))
                if not p.returncode: self.runs[at] = open(to, 'rb').read()
        return self.runs[at]

    def between(self, u, m, tag, k, q, a):
        """A difference of two addresses that is no multiple of the element's size: C defines none (6.5.6), gcc multiplies by the size's inverse, the
        Rust divides. The proof: the same Rust text with that multiplication in place of those divisions does what gcc's object does, in every call up to this one."""
        if 'exact' not in u.__dict__:
            u.exact, text = None, exact(u.text)
            if text != u.text:
                d = u.d + '.exact' + ('-%d' % PART[0] if PART[0] else ''); os.makedirs(d, exist_ok=True); rs = '%s/%s.rs' % (d, u.i)
                with open(rs, 'w') as f: f.write(text)
                v = Unit(u.i, rs, u); v.d = d
                try: u.exact = v if v.planted() else None
                except (SystemExit, subprocess.CalledProcessError) as x: SAID.append('no exact division: ' + str(x)[-300:])
        if not u.exact: return False
        at = m, tag, 'exact'
        if at not in self.runs:
            self.runs[at] = None; e = '%s/%s-r' % (u.exact.d, m); to = '%s/%s.%s.out' % (u.exact.d, m, tag)
            p = subprocess.run([e, '%s/%s.spec' % (u.d, m), e + '.side', 'replay', '%s/%s.%s.cases' % (u.d, m, tag.removesuffix(OLD)), to, to + '.hits'], capture_output=True, env=dict({x: y for x, y in os.environ.items() if x != 'KH_LAST'}, **({'KH_OLD': '1'} if tag.endswith(OLD) else {})))
            if not p.returncode: self.runs[at] = open(to, 'rb').read()
        if not self.runs[at]: return False
        z = REC.unpack_from(self.runs[at], k * REC.size)
        return z[0] > q and all(z[c * 8 + j] == a[c * 8 + j] for c in range(q + 1) for j in (1, 2, 5, 6)) and not any(memory(a[1 + 8 * c:9 + 8 * c], z[1 + 8 * c:9 + 8 * c]) for c in range(q + 1))

    def enough(self, e):
        """Each proof of an excuse runs a case by itself, up to ten programs for one call: units where one function differs in every case never came to an end. Three
        differences that no proof excused are a verdict: the next are counted with them. After forty calls that were looked at one by one the next are counted as not looked at."""
        if e['differs'] >= 3: e['differs'] += 1; return True
        if e['looked'] >= 40: e[UNREAD] += 1; return True
        e['looked'] += 1; return False

    def known(self, u, m, tag, k, q, a, b):
        """The two commonest reasons by their own objects' records of the whole file, without a run of the case by itself: `constant` (the object with the
        question answered 0 does what Rust's does, in every call up to this one) and `undefined` (a check of a bound stops where gcc's own object ended)."""
        x, y = a[1 + 8 * q:9 + 8 * q], b[1 + 8 * q:9 + 8 * q]
        t = self.batch(u, m, tag, 'consts') if x[0] == 0 and q < b[0] else None
        if t:
            z = REC.unpack_from(t, k * REC.size)
            if z[0] > q and all(z[c * 8 + j] == b[c * 8 + j] for c in range(q + 1) for j in (1, 2, 5, 6)) and not any(memory(z[1 + 8 * c:9 + 8 * c], b[1 + 8 * c:9 + 8 * c]) for c in range(q + 1)): return 'a constant gcc knows'
        t = self.batch(u, m, tag, 'bounds') if x[0] in (0, 101) or x[0] in TRAPS and y[0] == 101 else None       # (where both stop, the check must stop before gcc's own object: its trap is in no table of the kernel's, or it made fewer calls out)
        if t:
            z = REC.unpack_from(t, k * REC.size)
            if any(z[1 + 8 * c] in TRAPS and (a[1 + 8 * c] not in TRAPS or z[1 + 8 * c] != a[1 + 8 * c] or z[3 + 8 * c] < a[3 + 8 * c]) for c in range(min(q + 1, z[0], a[0]))): return 'past an array'

    def again(self, u, m, tag, k, q, slow=False):
        """Does the case differ run by itself, with two hundred times the time? Of one that had no end in time (slow), the padding is not asked again."""
        if not slow:
            a, b = show(u, m, tag, k, q)
            if a != b: return True
        a, b = show(u, m, tag, k)
        if slow: a, b = ([y for y in (re.sub(r'\b(m \S+\s+)([0-9a-f]+)$', lambda z: z[1] + bytes(c for c in int(z[2], 16).to_bytes(8, 'big')).replace(b'\xb9', b'\0').hex(), l) for l in x)
                          if not re.search(r'\bm \S+\s+0+$', y)] for x in (a, b))
        return a != b

    def undefined(self, u, m, tag, k, q):
        """A case differs and gcc's object ended: does C go past an array's end in call q or one before it? Then C says nothing of what follows.
        A trap of the unit's own (BUG) in the unchecked object is none, unless the check's own trap comes before it. A truth value that is neither 0 nor 1 is such a thing too."""
        v = u.checked(m)
        if not v: return False
        old = tag.endswith(OLD)
        def ends(e):
            p = subprocess.run([e, '%s/%s.spec' % (u.d, m), e + '.side', 'show', '%s/%s.%s.cases' % (u.d, m, tag.removesuffix(OLD)), str(k)], capture_output=True, env=dict(os.environ, **({'KH_OLD': '1'} if old else {})))
            r = {}
            for x in re.split(r'^(?=call \d+: )', p.stdout.decode('latin1'), flags=re.M)[1:]:
                o = re.search(r'^  outcome (\d+)\b', x, re.M); r[int(x[5:x.index(':')])] = int(o[1]) if o else None
            return r
        plain, held = ends('%s/%s-c' % (u.d, m)), ends('%s/%s-c' % (v.d, m))
        return any(held.get(c) in TRAPS and plain.get(c) not in (None, *TRAPS) or held.get(c) == 104 and plain.get(c) == 4 for c in range(q + 1)) or self.past_table(u, m, tag, k, q, plain) or self.laid(u, m, tag, k, q)

    def laid(self, u, m, tag, k, q):
        """The same C with bytes of no table behind each of its tables: where gcc's object then does another thing in call q or one before it,
        its answer hangs on what lies behind a table, which C doesn't say."""
        v = u.checked(m, 'laid')
        if not v: return False
        def calls(d, w):
            p = subprocess.run(['%s/%s-c' % (d, m), '%s/%s.spec' % (u.d, m), '%s/%s-c.side' % (d, m), 'show', '%s/%s.%s.cases' % (u.d, m, tag.removesuffix(OLD)), str(k)], capture_output=True, env=dict(os.environ, **({'KH_OLD': '1'} if tag.endswith(OLD) else {})))
            return [c for c in re.split(r'^(?=call \d+: )', re.sub(r'#([0-9a-f]+)', lambda x: '#' + w.names[m].get(int(x[1], 16), x[1]), p.stdout.decode('latin1')), flags=re.M) if c.startswith('call')][:q + 1]
        a, b = calls(u.d, u), calls(v.d, v)
        return len(a) == q + 1 and a != b

    def past_table(self, u, m, tag, k, q, plain):
        """The same question of the unit's own constant tables, which a drawn pointer may name: gcc's object runs the case with each table copied to
        the end of its pages (KH_TABLES). A fault in the page behind one, in call q or before it, where the plain run has none, is C's own reading
        past the table's end: what it finds there is each compiler's layout."""
        e = '%s/%s-c' % (u.d, m)
        p = subprocess.run([e, '%s/%s.spec' % (u.d, m), e + '.side', 'show', '%s/%s.%s.cases' % (u.d, m, tag.removesuffix(OLD)), str(k)], capture_output=True, env=dict(os.environ, KH_TABLES='1', **({'KH_OLD': '1'} if tag.endswith(OLD) else {})))
        s = p.stdout.decode('latin1')
        ends = [(int(c), int(o)) for c, o in re.findall(r'^call (\d+): (?:(?!^call ).)*?^  outcome (\d+)\b', s, re.M | re.S)]
        at = [int(a, 16) for a in re.findall(r'^signal \d+ at \S+ address (\S+)', p.stderr.decode('latin1'), re.M)]
        faults = [c for c, o in ends if o]
        if len(faults) != len(at): return False
        return any(c <= q and plain.get(c) == 0 and 0 <= a - 0x7c000000000 < 1 << 32 and (a >> 12) % 16 == 15 for c, a in zip(faults, at))

    def constant(self, u, m, tag, k, q):
        """The kernel's text has two ways where it asks __builtin_constant_p: gcc answers after inlining, c2r answers 0 for a parameter. Both are the
        text's own. The same C is compiled with the question answered 0: where that object does in every call up to this one just what Rust's does
        (calls out, end, result, memory: the same words), the difference is gcc's answer and nothing else."""
        v = u.checked(m, 'consts')
        if not v: return False
        def calls(e, names):       # the two images number their names apart
            p = subprocess.run([e, '%s/%s.spec' % (u.d, m), e + '.side', 'show', '%s/%s.%s.cases' % (u.d, m, tag.removesuffix(OLD)), str(k)], capture_output=True, env=dict(os.environ, **({'KH_OLD': '1'} if tag.endswith(OLD) else {})))
            return re.split(r'^(?=call \d+: )', re.sub(r'#([0-9a-f]+)', lambda x: '#' + names.get(int(x[1], 16), x[1]), p.stdout.decode('latin1')), flags=re.M)[:q + 2]
        a, b = calls('%s/%s-c' % (v.d, m), v.names[m]), calls('%s/%s-r' % (u.d, m), u.names[m])
        if len(a) != q + 2 or len(b) != q + 2 or a[:-1] != b[:-1]: return False
        # or that way of the text faults in this very call (a null function called): C's other answer has no contract here, and Rust ends there as well
        said = lambda c: [l for l in c.split('\n') if l.startswith(('call', '  c ')) and not l.startswith('  c panic')]
        return a[-1] == b[-1] or re.search(r'^  outcome 11\b', a[-1], re.M) is not None and re.search(r'^  outcome (11|101)\b', b[-1], re.M) is not None and said(a[-1]) == said(b[-1])

    def unneeded(self, u, m, tag, k, q):
        """Rust faults at an address and gcc's object ended: does C's text load there too, in that very call? The same C is compiled with every load
        that may fault kept, in its place (-fnon-call-exceptions -fno-delete-dead-exceptions -fno-tree-sink); its fault must be Rust's, call and
        address. gcc leaves out or puts off a load whose value it does not need; rustc makes it where the text has it."""
        steps = {}
        def calls(e, **more):
            steps.clear()
            p = subprocess.run([e, '%s/%s.spec' % (u.d, m), e + '.side', 'show', '%s/%s.%s.cases' % (u.d, m, tag.removesuffix(OLD)), str(k)], capture_output=True, env=dict(os.environ, **({'KH_OLD': '1'} if tag.endswith(OLD) else {}), **more))
            c = {int(c[5:c.index(':')]): c.split('\n')[0] for c in re.split(r'^(?=call \d+: )', p.stdout.decode('latin1'), flags=re.M)[1:]}
            x = re.findall(r'^signal 11 at \S+ address (\S+)', p.stderr.decode('latin1'), re.M)
            for w, to in re.findall(r'^stepped (\d+) address (\S+)', p.stderr.decode('latin1'), re.M): steps.setdefault(int(w), set()).add(to)
            return c, x[-1] if x else None
        b, at = calls('%s/%s-r' % (u.d, m))
        if at is None or max(b) != q: return False
        return any(self.loads_too(u.checked(m, what), m, q, calls, b, at, steps) for what in ('loads', 'strings'))         # a string's length nobody wants is a load too

    def undivided(self, u, m, tag, k, q):
        """C divides by zero, which it does not define, and nobody needs the quotient: gcc leaves the division out, Rust's stops in a panic. The object
        that keeps what may trap must trap there: a division fault in that very call, after the same calls out."""
        v = u.checked(m, 'loads')
        if not v: return False
        def calls(e, **more):
            p = subprocess.run([e, '%s/%s.spec' % (u.d, m), e + '.side', 'show', '%s/%s.%s.cases' % (u.d, m, tag.removesuffix(OLD)), str(k)], capture_output=True, env=dict(os.environ, **({'KH_OLD': '1'} if tag.endswith(OLD) else {}), **more))
            return re.split(r'^(?=call \d+: )', p.stdout.decode('latin1'), flags=re.M)[1:]
        b = calls('%s/%s-r' % (u.d, m))
        w = re.search(r'^  c panic "c2r: a Rust panic at (\S+):(\d+)";\n', b[q], re.M) if q < len(b) else None
        if not w or not os.path.exists(w[1]): return False
        f = re.findall(r'fn (\w+)\(', ''.join(open(w[1]).readlines()[:int(w[2])]))
        if not f or not re.fullmatch(r'[us](div|rem)_[iu]\d+', f[-1]): return False
        said = lambda c: [l for l in c.split('\n') if not l.startswith('  outcome') and not l.startswith('  c panic')]
        for how in ({}, {'KH_STEP': str(q)}, {'KH_ALONE': str(q)}):
            a = calls('%s/%s-c' % (v.d, m), **how)
            if q < len(a): return re.search(r'^  outcome 8\b', a[q], re.M) is not None and said(a[q]) == said(b[q])
        return False

    def misaligned(self, u, m, tag, k, q):
        """C goes through a pointer that its type's alignment does not divide, in call q or one before it: C defines nothing then. gcc's code does what the
        processor does, LLVM concludes that the low bits are zero (and leaves out a check of them). Shown by gcc's own check (-fsanitize=alignment)."""
        v = u.checked(m, 'aligned')
        if not v: return False
        p = subprocess.run(['%s/%s-c' % (v.d, m), '%s/%s.spec' % (u.d, m), '%s/%s-c.side' % (v.d, m), 'show', '%s/%s.%s.cases' % (u.d, m, tag.removesuffix(OLD)), str(k)], capture_output=True, env=dict(os.environ, **({'KH_OLD': '1'} if tag.endswith(OLD) else {})))
        c = re.split(r'^(?=call \d+: )', p.stdout.decode('latin1'), flags=re.M)[1:]
        return any(re.search(r'^  outcome 102 misaligned$', x, re.M) for x in c[:q + 1])

    def unsized(self, u, m, tag, k, q):
        """A check of an object's size that gcc's object makes and Rust's has not (gcc knows the object after inlining): C stops in the fortified functions'
        panic, or warns there and goes on, and Rust does neither. The proof: call q is the same to the letter but for the check's own words, and where C
        stops, C's calls out before it are the first of Rust's. It is no pass: a function with such a case has a state of its own."""
        check = re.compile(r'"(?:%s|mem\w+|str\w+): detected (?:buffer overflow|field-spanning)|^  c (?:__fortify_panic|__fortify_report)\(')
        a, b = (re.split(r'^(?=call \d+: )', '\n'.join(t), flags=re.M) for t in show(u, m, tag, k))
        a, b = ([y for y in z if y.startswith('call %d: ' % q)] for z in (a, b))
        if not a or not b: return False
        x, y = a[0].split('\n'), b[0].split('\n'); at = [j for j, l in enumerate(x) if check.search(l)]
        if not at or any(check.search(l) for l in y): return False
        out = lambda z: [l for l in z if l.startswith('  c ')]
        if '  outcome 4' in x: return '  outcome 4' not in y and out(x[:at[-1]]) == out(y)[:len(out(x[:at[-1]]))]
        return [l for j, l in enumerate(x) if j not in at] == y

    def loads_too(self, v, m, q, calls, b, at, steps):
        if not v: return False
        a, to = calls('%s/%s-c' % (v.d, m))
        if max(a) < q: a, to = calls('%s/%s-c' % (v.d, m), KH_STEP=str(q))         # it faults in an earlier call, at a load gcc leaves out there: those are stepped over
        if max(a) < q: a, to = calls('%s/%s-c' % (v.d, m), KH_ALONE=str(q))        # it faults in an earlier call, at a load gcc leaves out there: this call alone
        if max(a) == q and a[q] == b[q] and to == at: return True
        # C's text faults at an earlier load of this call, one that rustc left out: that is stepped over too, and Rust's must be the next, or one after it
        a, to = calls('%s/%s-c' % (v.d, m), KH_STEP=str(q + 1))
        return a.get(q) == b[q] and (at in steps.get(q, ()) or max(a) == q and to == at)


class Native(Unit):
    """The unit's pairs with the object of Arbace's native back end as the second side: `built` the one bin/run-k3 native left, `open` the text
    c_side opened, compiled by the same back end. No runtime goes with them."""
    voice, runtime = 'native', False

    def __init__(self, a):
        i, _, self.mutant = a.partition('=')
        super().__init__(i)
        self.d += '.native' + ('-mutant' if self.mutant else ''); os.makedirs(self.d, exist_ok=True)

    def rust_side(self):
        if self.mutant and k3.native([self.i], self.mutant, 'n-mutant'): raise SystemExit('kh: %s with %s: no object' % (self.i, self.mutant))
        self.rust_o, self.open_o = '%s/%s/%s.o' % (WORK, 'n-mutant' if self.mutant else 'n', self.i), self.d + '/r-open.o'
        self.by = dict(l.rstrip('\n').split('\t', 1) for l in open(self.rust_o + '.by'))
        if self.by['object'] != k3.sha(self.rust_o): raise SystemExit('kh: %s is not the object its record names' % self.rust_o)
        self.text = self.by['object']

    def rust_open(self):
        with open(self.d + '/open.tsv', 'w') as f: f.write('r-open\t%s/open.i\t%s\n' % (self.d, k3.READ_OPTS))
        r = subprocess.run([k3.ARBACE + '/bin/core-kernel', 'native-obj', self.d + '/open.tsv', self.d, '--skip-rax-setup'] + (['--regs', self.by['regs']] if 'regs' in self.by else []) + (['--mutant', self.mutant] if self.mutant else []),
                           cwd=k3.ARBACE, capture_output=True, text=True)
        if r.returncode: raise SystemExit('kh: %s: the opened text is refused: %s' % (self.i, r.stdout[-1500:]))


LENT = False
def counted(text):
    """The functions of a Rust text that ask c2r's runtime for what is left of an object."""
    if text not in COUNTED: COUNTED.clear(); COUNTED[text] = {base(m[1]) for m in re.finditer(r'^(?:pub )?(?:unsafe )?(?:extern "C" )?fn (\w+).*?^}', text, re.M | re.S) if re.search(r'\bc2r_rt::(part_)?left\(', m[0])}
    return COUNTED[text]
COUNTED = {}


def run(u, n, seed, modes=('built', 'open'), rounds=(('g', 'c', 1), ('h', 'r', 2))):
    """The cases drawn under gcc's blocks and replayed in Rust, then the other way; one Judge for both pairs, and the blocks hit."""
    ju, hits = Judge(len(u.funcs)), {}
    def turn(m, tag, lead, k, env):
        skip, of, no = {'c': [], 'r': []}, {'c': [], 'r': []}, {'c': set(), 'r': set()}       # a case, its function; three of one function are enough: the side runs none of it
        while True:
            try:
                process(u, m, lead, 'gen', tag, k, seed, env=dict(env, KH_SKIPC=','.join(skip['c']), KH_SKIPR=','.join(skip['r']), KH_NOTC=','.join(no['c']), KH_NOTR=','.join(no['r'])))
                process(u, m, 'r' if lead == 'c' else 'c', 'replay', tag)
                for s in 'cr': process(u, m, s, 'replay', tag, old=OLD)
                break
            except Ruined as x:
                s, at, f = x.args; of[s].append(f)
                if at in skip[s] or len(skip[s]) == 24: raise SystemExit("kh: %s %s: case %s of the %s side ruins the runner, and too many do" % (u.i, m, at, s))
                skip[s].append(at)
                if of[s].count(f) == 3: no[s].add(f)
        ju.pair(u, m, tag)
        ju.pair_old(u, m, tag)
        for s in 'cr':
            hits.setdefault(m + s, set()).update(int(x, 16) for x in open('%s/%s.%s.%s.hits' % (u.d, m, tag, s)))
    env, end = ({'KH_PART': '%d/%d' % tuple(PART)}, str(PART[0])) if PART[1] else ({}, '')
    for m in modes:
        mine = [j for j, (_, _, st) in enumerate(u.funcs) if st == (m == 'open') and (not PART[1] or j % PART[1] == PART[0] - 1)]
        if not mine: continue
        for tag, lead, part in rounds: turn(m, tag + end, lead, n // part, env)
        # what faulted on every draw is drawn once more, its pointers going deeper before they are null
        left = [u.funcs[j][0] for j in mine if ju.f[j]['void'] and not ju.f[j]['same'] and (m, j) not in ju.first]
        if left and len(rounds) > 1: turn(m, 'd' + end, 'c', n, dict(env, KH_ONLY=','.join(left), KH_DEPTH='6'))
        # and what still faults, on lent memory (run.c): no pointer ends in null because the drawing did, and what is asked for is drawn then. `again` asks it for the thin ones too
        left = [u.funcs[j][0] for j in mine if (m, j) not in ju.first and (LENT or ju.f[j]['void'] and not ju.f[j]['same'])]
        if left and len(rounds) > 1: turn(m, 'l' + end, 'c', n, dict(env, KH_ONLY=','.join(left), KH_LENT='1'))
        # what asks how much of an object is left (c2r_rt's left and part_left) has an array with a count: counts below zero and above the whole
        left = [u.funcs[j][0] for j in mine if (m, j) not in ju.first and u.funcs[j][0] in counted(u.text)]
        if left and len(rounds) > 1: turn(m, 'e' + end, 'c', n // 2, dict(env, KH_ONLY=','.join(left), KH_EDGE='1'))
    if not ju.compared and not PART[1]: raise SystemExit('kh: %s: no call was compared' % u.i)
    return ju, hits


def explain(u, m, f, ju):
    """The first differing case of a function in words: the reason, and the lines that differ."""
    tag, k, q, why = ju.first[(m, f)][0]
    a, b = show(u, m, tag, k)
    d = [l for l in difflib.unified_diff(a, b, 'C', 'Rust', n=0, lineterm='') if not l.startswith(('---', '+++', '@@'))]
    return '%s case %d, call %d: %s' % (tag, k, q, why.replace('Rust', u.voice)), a, d


def booted(i):
    """The unit's functions a boot of the reference runs, and all it has in the image (bin/run-k3 exec's exec.tsv); None when no set was measured."""
    if KREF != 'k0':        # WORK/entered.tsv: a unit, a function of its Rust in the image, 1 when any start of that kernel enters it, 2 when a program written since does, 3 a start of the kernel before, same code (kh_code)
        run, all_ = set(), set()
        for l in open(WORK + '/entered.tsv'):
            x = l.rstrip('\n').split('\t')
            if x[0] == i:
                all_.add(base(x[1]))
                if x[2] != '0': run.add(base(x[1]))
        return run, all_
    p = os.path.join(os.environ['KERNEL_DEMO_WORK'], 'k3/work/exec.tsv')
    if not os.path.exists(p): return None
    o, run, all_ = i.replace('__', '/') + ('.pi.o' if i in k3.PI else '.o'), set(), set()
    for l in open(p):
        x = l.rstrip('\n').split('\t')
        if x[0] == o:
            n = base(x[1][5:] if i in k3.PI else x[1]); all_.add(n)
            if int(x[4]): run.add(n)
    return run, all_


def lost_row(i, f):
    """What c2r's own record says of a size check a function lacks (the batch's lost.tsv): a check lost without a row there is a fault nobody knew."""
    p = os.path.dirname(RES.removesuffix('/' + KREF)) + '/k4/' + os.environ.get('KH_LOST', 'alp-8.lost.tsv')
    x = [l.split('\t')[1] for l in open(p) if l.startswith(i + '\t')] if os.path.exists(p) else []
    if f in x: return "c2r's record has a row of it"
    # or of one it calls, which gcc puts into it: along the Rust's own functions
    try: t = {base(m[1]): m[0] for m in re.finditer(r'^(?:pub )?(?:unsafe )?(?:extern "C" )?fn (\w+)\b.*?^}', open('%s/rs/%s.rs' % (WORK, i)).read(), re.M | re.S)}
    except OSError: t = {}
    way, seen = [f], {f}
    while way:
        for n in sorted(set(re.findall(r'\b(\w+)\(', t.get(way.pop(), ''))) & set(t) - seen):
            if n in x: return "c2r's record has a row of what it calls: " + n
            seen.add(n); way.append(n)
    return "c2r's record has rows of this unit, of others: " + ' '.join(sorted(set(x))) if x else "NO ROW in c2r's record"


def verdict(ju, j):
    """A function's state. It differs when a call of it does in either object: an exported one is called inside the opened object's cases too."""
    e = ju.f[j]
    why = [x[3].removeprefix('old bytes: ') for m in ('built', 'open') for x in ju.first.get((m, j), [])]
    return 'padding' if why and all(x.startswith('the padding') for x in why) else 'DIFFERS' if why else 'lacks a size check' if e[LACKS] else LENT_ONLY if e['ended'] and e['ended'] == e['ended on lent'] else 'held' if e['ended'] else 'held, never returning' if e['same'] or e['endless'] and not e['void'] else 'void'


def report(u, ju, hits):
    """[(function, kind, state, counts, C blocks, C reached, Rust blocks, Rust reached)] and the unit's totals."""
    rows, tot, boot = [], collections.Counter(), booted(u.i)
    bl = {}
    for key, r in u.blocks.items():
        for a, (f, _) in r.items():
            e = bl.setdefault((key, f), [0, 0]); e[0] += 1; e[1] += a in hits.get(key, ())
    for j, (n, _, st) in enumerate(u.funcs):
        m = 'open' if st else 'built'
        e = ju.f[j]
        state = 'absent' if n in getattr(u, 'missing', ()) else verdict(ju, j)
        cb, rb = bl.get((m + 'c', n), [0, 0]), bl.get((m + 'r', n), [0, 0])
        rows.append((n, 'static' if st else 'extern', state, e['same'], e['void'], e['differs'], *cb, *rb))
        tot[state.split(',')[0]] += 1
        if boot and n in boot[1] and n not in boot[0]:      # in the image, and no boot runs it
            tot['unbooted'] += 1; tot['unbooted held'] += state.startswith('held'); rows[-1] += ('no boot',)
        else: rows[-1] += ('boot' if boot and n in boot[0] else '-',)
    # every block of the unit's text once: its exported functions and what gcc left beside them in the reference's own object, the
    # statics by the open one
    for s in 'cr':
        got = {}
        for m in ('built', 'open'):
            for a, x in u.blocks[m + s].items():
                if a in hits.get(m + s, ()): got.setdefault(m, set()).add(x)
        allb = set(u.blocks['built' + s].values())
        tot[s + 'blocks'], tot[s + 'hit'] = len(allb), len(allb & got.get('built', set()))
        opn = set(u.blocks['open' + s].values()); tot[s + 'oblocks'], tot[s + 'ohit'] = len(opn), len(opn & got.get('open', set()))
    by = lambda j: ['%s %d' % (k[3:], v) for k, v in ju.f[j].most_common() if k.startswith('by ')]         # why no call of it was compared
    rows = [x + (', '.join((by(j) if x[2] == 'void' else []) + ['%s %d' % (k, ju.f[j][k]) for k in EXCUSES + ('cleared', UNREAD, 'ended on lent') if ju.f[j][k]]) or '-',) for j, x in enumerate(rows)]
    return rows, tot


LACKS = 'a size check ours lacks'
BETWEEN = 'a pointer between elements'
EXCUSES = LACKS, 'past an array', 'unneeded', 'a constant gcc knows', 'a division left out', 'a misaligned address', BETWEEN     # Judge.pair's counts of a function's cases


def in_part(i, n, seed, turn=None, label='part', also=(), said=''):
    """One part of a unit's functions run and kept, or, for part 0, all of them put together: (unit, Judge, blocks hit). A function's cases are its
    own seed's, so the parts together are what one run is."""
    k, N = PART; d = '%s/%s' % (KH, i)
    h = hashlib.sha256(open('%s/rs/%s.rs' % (WORK, i), 'rb').read())
    for p in (os.path.abspath(__file__), ty.__file__, GEN + 'run.c', GEN + 'stub.S', GEN + 'world.tsv', '%s/i/%s.i' % (WORK, i)): h.update(open(p, 'rb').read())
    base = h.hexdigest()                          # the build is one for every step's parts; a step's parts are of its own text too
    for p in also: h.update(open(p, 'rb').read())
    h.update(said.encode())
    key, at = h.hexdigest(), lambda k: '%s/%s-%d-%d-%d-%d' % (d, label, n, seed, k, N)
    def kept(p, key=key):
        if not os.path.exists(p): return None
        with open(p, 'rb') as f: was, x = pickle.load(f)
        return x if was == key else None
    def keep(p, x, key=key):
        with open(p + '.%d' % os.getpid(), 'wb') as f: pickle.dump((key, x), f)
        os.rename(p + '.%d' % os.getpid(), p)
    os.makedirs(d, exist_ok=True)
    import fcntl
    with open(d + '.lock', 'w') as lock:          # the parts side by side share one build
        fcntl.flock(lock, fcntl.LOCK_EX)
        u = kept(d + '/unit', base)
        if not u:
            if not k: raise SystemExit('kh: %s: no build of this text and harness: no part of it can be' % i)
            u = Unit(i).build(); keep(d + '/unit', u, base)
    if k:
        if not kept(at(k)): ju, hits = (turn or run)(u, n, seed); keep(at(k), (ju, hits))
        print('kh %s: part %d of %d is kept' % (i, k, N), flush=True); return None
    ju, hits = Judge(len(u.funcs)), {}
    for q in range(1, N + 1):
        x = kept(at(q))
        if not x: raise SystemExit('kh: %s: part %d of %d is missing, or of another text or harness' % (i, q, N))
        for a, b in zip(ju.f, x[0].f): a.update(b)
        for name in ('void', 'open'): getattr(ju, name).update(getattr(x[0], name))
        for f, l in x[0].first.items(): ju.first.setdefault(f, []).extend(l)      # a case calls other parts' functions too
        for name in ('compared', 'once', 'olds', 'past', 'nulls', 'sizes', 'zeros', 'skew', 'lacks'): setattr(ju, name, getattr(ju, name) + getattr(x[0], name))
        for m, s in x[1].items(): hits.setdefault(m, set()).update(s)
    if not ju.compared and label == 'part': raise SystemExit('kh: %s: no call was compared' % i)
    return u, ju, hits


def rust_rows(): return {x[0]: x for l in open(RES + '/units.tsv') if not l.startswith(';;') for x in [l.rstrip('\n').split('\t')]}


def step_native(ids, n, seed, write):
    """step_run with the native object, N and SEED the Rust's row's when 0; the rows beside the Rust's in results/kh/native.tsv."""
    rust, bad = rust_rows(), 0
    for a in ids:
        i, _, m = a.partition('=')
        if m:
            x = rust.get(i)
            st, _ = step_run([a], n or int(x[18]), seed or int(x[19]), False, Native)
            print('kh native %s: %s' % (a, 'refused' if st else 'PASSES')); bad |= not st
            continue
        if not os.path.exists('%s/n/%s.o' % (WORK, i)): print('kh native %s: no object in the scratch' % i); bad = 1; continue
        x = rust.get(i)
        if not x and not n: raise SystemExit('kh native %s: no row of the Rust, so -n and -s are asked' % i)
        try: st, lines = step_run([i], n or int(x[18]), seed or int(x[19]), False, Native)
        except SystemExit as e: print('kh native %s: %s' % (i, e)); bad = 1; continue
        bad |= st
        if write: record_native(lines, rust)
    return bad


def record_native(lines, rust):
    p = RES + '/native.tsv'
    old = {l.split('\t')[0]: l for l in open(p) if not l.startswith(';;')} if os.path.exists(p) else {}
    for x in lines:
        q = rust.get(x[0]); same = q and [str(x[18]), str(x[19])] == q[18:20]
        old[x[0]] = '\t'.join(map(str, x[:7] + x[9:18] + ('%s of %s' % (q[2], q[1]) if same else '-',) + x[18:])) + '\n'
    with open(p, 'w') as f:
        f.write(";; The third voice (bin/run-kh native): gcc's object of a unit against Arbace's native back end's. A unit, its own functions called, those held,\n"
                ";; void (no input on which gcc's object ended), differing, absent from a side, without a type; the basic blocks of the reference's object and those run, of\n"
                ";; the object with an entry to its statics and those run, of the native object and those run; the calls compared; the unit's variables compared, and gcc's the\n"
                ";; native object lacks by name or size; the functions the Rust holds, of its own, on the same number of cases and the same seed (results/kh/units.tsv;\n"
                ";; '-': no such row); the cases a function and the seed; Arbace's commit and its register allocator's mode; the object's SHA-256\n"
                ";; unit\tfunctions\theld\tvoid\tdiffer\tabsent\tuntyped\tC blocks\trun\topen\trun\tnative blocks\trun\tcalls\tvariables\tnot\tthe Rust\tcases\tseed\tArbace\tobject\n")
        f.writelines(old[k] for k in sorted(old))


def unentered(u):
    """The unit's own functions that are in the image under their name and that no start of the kernel enters."""
    b = booted(u.i)
    return {f for f, _, _ in u.funcs if b and f in b[1] and f not in b[0]}


def alone_run(u, n, seed):
    """`run` for the unentered functions alone."""
    f = sorted(unentered(u))
    if not f: raise SystemExit('kh: %s: no function of its own that no boot enters: nothing to call' % u.i)
    os.environ['KH_ONLY'] = ','.join(f)
    try: return run(u, n, seed)
    finally: os.environ.pop('KH_ONLY')


def step_run(ids, n, seed, write, kind=Unit, less=False):
    bad, lines = 0, []
    if PART[1] and kind is not Unit: raise SystemExit('kh: -p is for run alone')
    for i in ids:
        if kind is Unit and not os.path.exists('%s/rs/%s.rs' % (WORK, i)): print('kh %s: no Rust in the scratch' % i); continue
        if PART[1]:
            got = in_part(i, n, seed, alone_run, 'less', (), repr([sorted(x) for x in booted(i)]) if KREF != 'k0' else '') if less else in_part(i, n, seed)
            if not got: continue
            u, ju, hits = got
        else:
            u = kind(i).build()
            ju, hits = run(u, n, seed)
        rows, t = report(u, ju, hits)
        own = len(rows)
        if less:        # a row of what ran: the functions no boot enters, and one that differs inside their cases; the blocks are the functions' own added up
            a = unentered(u); rows = [x for x in rows if x[0] in a or x[2] in ('DIFFERS', 'padding')]; t = collections.Counter(x[2].split(',')[0] for x in rows)
            t['unbooted'], t['unbooted held'] = len(a), sum(x[0] in a and x[2].startswith('held') for x in rows)
            for k, j in ('cblocks', 6), ('chit', 7), ('coblocks', 6), ('cohit', 7), ('rblocks', 8), ('rhit', 9): t[k] = sum(x[j] for x in rows)
        with open(u.d + '/functions.tsv', 'w') as f:
            f.write(';; function\tkind\tstate\tcalls the same\tvoid\tdiffering\tC blocks\treached\tRust blocks\treached\tthe boots\texcused cases\n')
            for r in rows: f.write('\t'.join(map(str, r)) + '\n')
        nd = t['DIFFERS'] + t['padding']; bad += nd          # (a difference in padding alone is one, and has its own state in the table)
        if not ju.compared: bad += 1; print('kh %s: no call was compared: every function void' % i)       # (a unit whose few unentered functions are all void has its row, and no pass)
        line = (i, len(rows), t['held'], t['void'], nd, t['absent'], len(u.untyped), t['unbooted'], t['unbooted held'], t['cblocks'], t['chit'], t['coblocks'], t['cohit'], t['rblocks'], t['rhit'], ju.compared, len(u.data['both']), len(u.data['c alone']))
        lines.append(line + ((n, seed, printer(i), 'padding judged' + (', %d of %d by function: those no boot enters' % (len(rows), own) if less else '') + (', %d lack a size check of gcc\'s' % t['lacks a size check'] if t['lacks a size check'] else '') + (', %d on lent memory alone' % t[LENT_ONLY] if t[LENT_ONLY] else ''), hashlib.sha256(u.text.encode()).hexdigest()) if kind is Unit else (n, seed, u.by['native'][:10] + ' ' + u.by.get('regs', 'off'), u.by['object'])))
        print('kh %s: %d functions: %d held, %d void, %d differ, %d absent, %d untyped; no boot runs %d, held %d; C blocks %d of %d (open %d of %d), %s %d of %d; %d calls compared, %d on old bytes; %d variables compared, %d not%s' % (
            i, len(rows), t['held'], t['void'], nd, t['absent'], len(u.untyped), t['unbooted'], t['unbooted held'], t['chit'], t['cblocks'], t['cohit'], t['coblocks'], u.voice, t['rhit'], t['rblocks'], ju.compared, ju.olds, len(u.data['both']), len(u.data['c alone']), '; %d cases that differ in a run and not by themselves' % ju.once if ju.once else '') + ('; %d cases where C goes past the end of an array (gcc -fsanitize=bounds)' % ju.past if ju.past else '') + ('; %d cases where Rust faults at a load C has too and gcc leaves out' % ju.nulls if ju.nulls else '') + ('; %d cases where C does what Rust does once __builtin_constant_p of a parameter is answered 0' % ju.sizes if ju.sizes else '') + ('; %d cases where C goes through a misaligned pointer (gcc -fsanitize=alignment)' % ju.skew if ju.skew else '') + ('; %d cases where Rust stops at a division by zero C has too and gcc leaves out' % ju.zeros if ju.zeros else ''), flush=True)
        for (m, f) in sorted(ju.first):
            why, _, d = explain(u, m, f, ju)
            print('   %s %s: %s' % (m, u.funcs[f][0], why))
            for l in d[:6]: print('      ' + l[:200])
        for r in rows:
            if r[2] == 'lacks a size check': print('   lacks a size check: %s: %s; %s' % (r[0], r[11], lost_row(i, r[0])))
        at = {f: j for j, (f, _, _) in enumerate(u.funcs)}
        for r in rows:
            if r[2] == 'void': print('   void: %s: %s' % (r[0], ', '.join('%s %d' % (k[3:], v) for k, v in ju.f[at[r[0]]].most_common() if k.startswith('by '))))
        if t[LENT_ONLY]: print('   on lent memory alone: ' + ' '.join(r[0] for r in rows if r[2] == LENT_ONLY))
        if u.untyped: print('   untyped: ' + ' '.join(u.untyped))
        if getattr(u, 'missing', 0): print('   absent: ' + ' '.join(sorted(u.missing)))
    if write: record(lines)
    return (1 if bad else 0) if kind is Unit else (1 if bad else 0, lines)


def printer(i):
    """The commit of Arbace whose c2r printed a unit's Rust: beside it as ID.at, or in ID.by (K3's and the ladder's record); '-' when neither says."""
    p = '%s/rs/%s' % (WORK, i)
    if os.path.exists(p + '.at'): return open(p + '.at').read().strip()[:10]
    for l in open(p + '.by') if os.path.exists(p + '.by') else ():
        x = l.rstrip('\n').split('\t')
        if x[0] == 'c2r' and re.match(r'[0-9a-f]{10}', x[1]): return x[1][:10]
    return '-'


def record(lines):
    import fcntl
    lock = open(KH + '/record.lock', 'w'); fcntl.flock(lock, fcntl.LOCK_EX)      # several units may be judged side by side
    p = RES + '/units.tsv'
    os.makedirs(os.path.dirname(p), exist_ok=True)
    old = {l.split('\t')[0]: l for l in open(p) if not l.startswith(';;')} if os.path.exists(p) else {}
    for i, l in old.items():         # a row of before the c2r column: the commit is told where the Rust in the scratch still is the one judged
        x = l.rstrip('\n').split('\t'); rs = '%s/rs/%s.rs' % (WORK, i)
        if len(x) == 21: old[i] = '\t'.join(x[:-1] + [printer(i) if os.path.exists(rs) and k3.sha(rs) == x[-1] else '-', x[-1]]) + '\n'
    # a row of before the column of padding: 'padding not judged' where its c2r is older than 8bc4c5088c, the stack having been cleared to zeros then
    for i, l in old.items():
        x = l.rstrip('\n').split('\t')
        if len(x) == 22: old[i] = '\t'.join(x[:-1] + ['padding not judged' if x[20] in ('114f1c64b0', '2583a6a8e2', '7415b883d6', '891ee8e589', 'f2bc35af14', '-') else 'padding judged', x[-1]]) + '\n'
    for x in lines: old[x[0]] = '\t'.join(map(str, x)) + '\n'
    with open(p, 'w') as f:
        f.write(";; What the generated harness holds (bin/run-kh run): a unit, its own functions called, those held, void (no input on which gcc's object ended),\n"
                ";; differing, absent from a side, without a type; its functions in the image that no boot runs (bin/run-k3 exec), and those of them held; the basic blocks of the reference's object and those run, of the object with entries to its\n"
                ";; statics and those run, of the Rust object and those run; the calls compared; the unit's variables compared, and gcc's that Rust's object\n"
                ";; lacks by name or size; the cases a function and the seed; Arbace's commit whose c2r printed the Rust ('-': none is recorded) and that Rust's digest\n"
                ";; padding not judged: the row is of a c2r before 8bc4c5088c, judged on a stack cleared to zeros, where old bytes left in a structure's\n"
                ";; padding look like cleared ones; those units are to be printed and judged again (2026-12-26; plan/KHARNESS.md).\n"
                ";; unit\tfunctions\theld\tvoid\tdiffer\tabsent\tuntyped\tno boot\theld\tC blocks\trun\topen\trun\tRust blocks\trun\tcalls\tvariables\tnot\tcases\tseed\tc2r\tpadding\tthe Rust's SHA-256\n")
        f.writelines(old[k] for k in sorted(old))


# ------------------------------------------------------------- the controls
NUMBER = r'(?<![\w.#])(\d+)(?![\w.])'


def planted(text, names, n, seed):
    """[(function, line, kind, what, text)]: n faults drawn in the bodies of a unit's own functions, a third each a constant changed, a store
    dropped and a call's two arguments exchanged, and as many again of k3_harness's edits (a comparison, an operator, a sign)."""
    import random, k3_harness as h
    rnd, by = random.Random(seed), collections.defaultdict(list)
    for f in names:
        b = h.body(text, f)
        if not b: continue
        s, e = b
        for m in re.compile(NUMBER).finditer(text, s, e):
            l = text[text.rfind('\n', 0, m.start()) + 1:text.find('\n', m.end())]
            if '__UNIQUE_ID_' in l or re.search(r'^\s*let \w+: \[|align_offset', l) or text[m.start() - 2:m.start()] == "'c": continue
            by['constant'].append((f, m.start(), m.end(), str(int(m[1]) + 1)))
        for m in re.compile(r'(?<=[;{}\n])[ \t]*(?:\*|\(\*|[a-z_]\w*(?:\.|\[|\)))[^;={}]*(?<![=!<>])= [^;{}]*(?=[;}])', re.M).finditer(text, s, e): by['store'].append((f, m.start(), m.end(), ' '))
        for m in re.compile(r'\b\w+\((\w+), (\w+)(?=[,)])').finditer(text, s, e):
            if m[1] != m[2] and text[m.start():m.start() + 8] != 'options(': by['arguments'].append((f, m.start(1), m.end(2), '%s, %s' % (m[2], m[1])))
    r = []
    for k, places in sorted(by.items()):
        for f, s, e, z in rnd.sample(places, min(-(-n // 3), len(places))):
            r.append((f, text.count('\n', 0, s) + 1, k, '%s to %s' % (re.sub(r'\s+', ' ', text[s:e]).strip()[:60], z), text[:s] + z + text[e:]))
    own = [f for f in names if h.body(text, f)]
    L, _ = h.edits(text, own, n, seed) if own else ([], 0)
    return r + [(f, l, 'operator', w, t) for f, l, w, t in L]


def lines_run(u, hits):
    """The lines of a unit's Rust whose code the run reached: each of the two texts compiled again with line numbers, its instructions placed
    by their function and offset in the blocks hit. A function whose code the line numbers changed is a fault, not a guess. Given too: the
    lines that have code at all, since an expression's code may stand under its first line or a later one."""
    r, code = set(), set()
    for m, rs, obj in ('built', u.rs, u.rust_o), ('open', u.d + '/open.rs', u.open_o):
        if not u.blocks.get(m + 'r'): continue
        o = '%s/lines-%s.o' % (u.d, m)
        k3.rustc(rs, u.i, o, (list(k3.PI_FLAGS) if u.i in k3.PI else []) + ['-Cdebuginfo=1'])
        size = {n: z for n, z in sizes(obj).items()}
        at, line, f, start = collections.defaultdict(list), 0, None, 0
        for l in out(['objdump', '-dl', '--no-show-raw-insn', o]).splitlines():
            x = re.match(r'([0-9a-f]+) <(\S+)>:$', l)
            if x: f, start = base(x[2]) or x[2], int(x[1], 16); continue
            x = re.match(r'(\S+):(\d+)( \(discriminator \d+\))?$', l)
            if x:
                if x[1].endswith(os.path.basename(rs)): line = int(x[2])
                continue
            x = re.match(r'\s*([0-9a-f]+):\t', l)
            if x and f: at[f].append((int(x[1], 16) - start, line))
        for n, z in sizes(o).items():
            if size.get(n, z) != z: raise SystemExit('kh: %s: line numbers change the code of %s' % (u.i, n))
        b = collections.defaultdict(list)
        for a, (f, off) in u.blocks[m + 'r'].items(): b[f].append((off, a in hits.get(m + 'r', ())))
        for f, bs in b.items():
            bs.sort(); starts = [x for x, _ in bs]
            for off, n in at.get(f, ()):
                code.add(n)
                k = bisect.bisect_right(starts, off) - 1
                if k >= 0 and bs[k][1]: r.add(n)
    return r, code


def sizes(o):
    """{function: its bytes} of an object."""
    return {base(p[3]) or p[3]: int(p[1], 16) for p in (l.split() for l in out(['nm', '-S', o]).splitlines()) if len(p) == 4 and p[2] in 'tT'}


def find(u, whole, f, known):
    """The first call a planted fault makes different, of a function that did not differ before it: seen again in a run of its own."""
    j = [n for n, _, _ in u.funcs].index(f)
    for m in ('open', 'built') if u.funcs[j][2] else ('built', 'open'):
        w, at = '%s/%s' % (whole.d, m), 0
        if not os.path.exists(w + '.g.cases'): continue
        for _ in range(20):
            e = '%s/%s-r' % (u.d, m)
            r = subprocess.run([e, w + '.spec', e + '.side', 'check', w + '.g.cases', w + '.g.c.out', str(j), str(at)], capture_output=True, text=True, errors='replace')
            if r.returncode == 0: break
            if r.returncode != 1: return 'found: the run ended by %d' % r.returncode
            k, at, q = map(int, r.stdout.split())
            with open(w + '.g.c.out', 'rb') as o: o.seek(k * REC.size); g = REC.unpack(o.read(REC.size))[2 + 8 * q]
            if g in known: continue
            a, b = show(u, m, 'g', k)
            if a != b: return 'found by ' + u.funcs[g][0]
    return 'PASSES'


def same_code(u, whole):
    """Whether rustc made the very same code and data of a planted text: the edit changes nothing, whatever it is run on."""
    a, b = (['\n'.join(out(['objdump', '-d', '-r', '-s', o]).splitlines()[3:]) for o in (x.rust_o, x.open_o)] for x in (u, whole))
    return a == b


def digest(what): return hashlib.sha256(what.encode()).hexdigest()[:8]


def equal():
    """harness/gen/equal.tsv: the edits that change nothing, by unit, function, kind and the edit's digest."""
    p = REPO + '/harness/gen/equal.tsv'
    return {tuple(l.split('\t')[:4]) for l in open(p) if not l.startswith(';;')}


def wipes(text, name):
    """{function that wipes: whether taking the clearing store alone out of memzero_explicit changes its code}: rustc may drop a store to memory
    nobody reads again, and no comparison of a run shows what a dead stack holds. The barrier after the store stays, so only the store counts."""
    import k3_harness as h
    b = h.body(text, 'memzero_explicit')
    if not b: return {}
    s, e = b; without, n = re.subn(r'\bmemset\(s, 0, count\)', '()', text[s:e])
    if n != 1: raise SystemExit('kh: %s: memzero_explicit is not as c2r prints it' % name)
    code = []
    clear = 'k[0] = 0; k[1] = 0; k[2] = 0; k[3] = 0;'
    for k, t in enumerate((text.replace('KH_CLEAR', clear), (text[:s] + without + text[e:]).replace('KH_CLEAR', ''))):
        rs = '%s/%s.wipe%d.rs' % (KH, name, k); o = rs[:-3] + '.o'; open(rs, 'w').write(t); k3.rustc(rs, name, o); fs, f = {}, None
        for l in out(['objdump', '-dr', '--no-addresses', '--no-show-raw-insn', o]).splitlines():
            m = re.match(r'<(\S+)>:$', l)
            if m: f = base(m[1]) or m[1]; fs[f] = []
            elif f: fs[f].append(re.sub(r'<[^>]*>|\b[0-9a-f]+ (?=<)', '', l))
        code.append(fs)
    callers = [m[1] for m in re.finditer(r'\bfn (\w+)\(', text) if m[1] != 'memzero_explicit' and (x := h.body(text, m[1])) and re.search(r'memzero_explicit\(|KH_CLEAR', text[x[0]:x[1]])]
    return {f: code[0][f] != code[1].get(f) if f in code[0] else code[0] != code[1] for f in callers}


# two functions of ours beside the unit's: a local wiped with the barrier after it, and one cleared by plain stores with nothing after them
# (2026-12-26: with the ladder's options rustc leaves a clearing loop and a call to the kernel's memset in place even so)
WIPES = """
#[unsafe(no_mangle)] pub unsafe extern "C" fn kh_wiped(f: unsafe extern "C" fn(*mut u8) -> i32) -> i32 { unsafe {
    let mut k = [0u8; 64]; let r = f(&raw mut k as *mut u8); memzero_explicit(&raw mut k as *mut u8, 64); r } }
#[unsafe(no_mangle)] pub unsafe extern "C" fn kh_bare(a: u64) -> u64 { unsafe {
    let mut k = [0u64; 4]; let mut i = 0; while i < 4 { k[i] = a.wrapping_mul(i as u64 + 3); i += 1; } let r = k[(a & 3) as usize];
    KH_CLEAR r } }
"""


def step_wipes(ids):
    """Each wipe of a unit must be in its object, and so must kh_wiped's; kh_bare's, which nothing holds, must be seen as dropped."""
    rows = []
    for i in ids:
        rs = '%s/rs/%s.rs' % (WORK, i); text = open(rs).read()
        got = wipes(text + WIPES, i); ok = got.pop('kh_wiped', None) and not got.pop('kh_bare', True)
        for f, there in got.items():
            rows.append((i, f, 'THE CONTROLS FAIL' if not ok else 'wiped' if there else 'THE WIPE IS DROPPED', printer(i), k3.sha(rs))); print('  ' + ' '.join(rows[-1][:3]), flush=True)
    return rows


def step_self(i):
    """The harness's judge and its reference side against themselves: each broken in one place, each must be seen by name."""
    u = Unit(i).build(); bad = 0
    m = 'built' if any(not st for _, _, st in u.funcs) else 'open'
    ju, _ = run(u, 200, 1, (m,), (('g', 'c', 1),))
    files = {s: '%s/%s.g.%s.out' % (u.d, m, s) for s in 'cr'}
    whole = {s: open(p, 'rb').read() for s, p in files.items()}

    def judged():
        j = Judge(len(u.funcs)); j.again = lambda *a: True       # the records alone, which this step breaks
        # (nor the proofs of an excuse: they run the objects, which are whole, and would find that the broken record isn't what gcc's object does)
        for x in 'known', 'unsized', 'unneeded', 'undefined', 'constant', 'undivided', 'misaligned', 'between', 'padding', 'elsewhere': setattr(j, x, lambda *a: None)
        try: j.pair(u, m, 'g')
        except SystemExit as e: return str(e)
        return '%d calls compared, %d differ%s' % (j.compared, sum(e['differs'] for e in j.f), ': ' + j.first[min(j.first)][0][3] if j.first else '')

    def row(what, got, ok):
        nonlocal bad
        bad += not ok; print('%s: %s: %s' % ('ok' if ok else 'WRONG', what, got))

    def edit(s, k, at, v, b=None):
        b = bytearray(b or whole[s]); struct.pack_into('<I' if at in (1, 2, 3, 4) else '<Q', b, k * REC.size + {1: 4, 4: 16, 5: 20, 6: 28, 7: 36, 8: 44}[at], v); return bytes(b)
    recs = [REC.unpack_from(whole['c'], k * REC.size) for k in range(len(whole['c']) // REC.size)]
    k0 = next(k for k, r in enumerate(recs) if r[1] == 0 and r[5] and (m, r[2]) not in ju.first)     # a first call that ended with a result
    row('the two records as they are', judged(), not ju.first)
    def broken(what, s, b, want):
        open(files[s], 'wb').write(b); got = judged(); row(what, got, want(got)); open(files[s], 'wb').write(whole[s])
    broken("C's record with one result changed", 'c', edit('c', k0, 5, 7), lambda g: '1 differ: the result' in g)
    broken("Rust's record with one call's log changed", 'r', edit('r', k0, 6, 7), lambda g: '1 differ: the calls out' in g)
    broken("Rust's record with one call's memory changed", 'r', edit('r', k0, 7, 7, edit('r', k0, 8, 7)), lambda g: '1 differ: the memory' in g)
    broken("Rust's record with old bytes left in one call's padding", 'r', edit('r', k0, 7, 7, edit('r', k0, 4, 9999)), lambda g: '1 differ: the padding' in g)
    broken("C's record with more of them left than Rust's: allowed", 'c', edit('c', k0, 7, 7, edit('c', k0, 4, 9999)), lambda g: ' 0 differ' in g)
    broken('one of Rust\'s calls made a crash', 'r', edit('r', k0, 1, 11), lambda g: '1 differ: the end' in g)
    every = bytearray(whole['r'])
    for k in range(len(recs)): struct.pack_into('<I', every, k * REC.size + 4, 102)
    broken('all of Rust\'s calls made an unknown import', 'r', bytes(every), lambda g: g.startswith('kh') or int(re.search(r'(\d+) differ', g)[1]) == sum(r[1] in (0, 4, 101) for r in recs))
    broken("C's record one case short", 'c', whole['c'][:-REC.size], lambda g: 'a side is short' in g)
    for what, f in (('no case at all', lambda: run(u, 0, 1, (m,))), ('the reference\'s executable away', lambda: run(u, 10, 1, (m,)))):
        exe = '%s/%s-c' % (u.d, m); away = 'away' in what
        if away: os.rename(exe, exe + '.away')
        try: f(); got = 'nothing said'
        except SystemExit as e: got = str(e)
        except OSError as e: got = 'no executable: %s' % e.strerror
        finally:
            if away: os.rename(exe + '.away', exe)
        row(what, got[:120], 'no call was compared' in got or 'no executable' in got or 'a side is short' in got or 'cases' in got)
    print('kh self %s: %s' % (i, 'as it must be' if not bad else '%d WRONG' % bad)); return 1 if bad else 0


def options(a):
    o = {'n': 1500, 's': 1, 'c': 1500, 'r': False, 'u': False}
    while a and a[0].startswith('-'):
        k = a.pop(0)[1:]
        if k in 'ru': o[k] = True
        elif k == 'p': PART[:] = map(int, a.pop(0).split('/'))
        else: o[k] = int(a.pop(0))
    return o, a


def given(k, a): return k in a


def main(a):
    if not a: print(__doc__); return 2
    if a[0] == 'table':
        import kh_table
        return kh_table.main(sys.modules[__name__], a[1:])
    global HERE
    HERE = os.getcwd(); os.makedirs(KH, exist_ok=True); os.chdir(KH)        # rustc puts its passing files where it runs, by the crate's name alone
    if a[0] == 'code':
        import kh_code
        return kh_code.main(sys.modules[__name__], [os.path.join(HERE, x) if '/' in x else x for x in a[1:]])
    c, (o, r) = a[0], options(a[1:])
    if c == 'build':
        for i in r: u = Unit(i).build(); print('kh build %s: %d functions, %d without a type' % (i, len(u.funcs), len(u.untyped)))
        return 0
    if c == 'run': return step_run(r, o['n'], o['s'], o['r'], less=o['u'])
    if c == 'native': return step_native(r, 0 if not given('-n', a) else o['n'], 0 if not given('-s', a) else o['s'], o['r'])
    if c == 'again':
        import kh_again
        return kh_again.main(sys.modules[__name__], r, o['n'] if given('-n', a) else 1500, o['s'] if given('-s', a) else 2)
    if c == 'never':
        import kh_never
        return kh_never.main(sys.modules[__name__], o['r'])
    if c == 'ends':
        import kh_ends
        return kh_ends.main(sys.modules[__name__], o['r'])
    if c == 'since':
        import kh_since
        return kh_since.step(sys.modules[__name__], r, o['n'], o['s'], o['r'], less=o['u'])
    if c == 'own':
        import kh_own
        return kh_own.step(sys.modules[__name__], r, o['n'], o['s'], o['r'])
    if c == 'mutants':
        import kh_faults
        rows, bad = kh_faults.step_mutants(r, o['n'] if o['n'] != 1500 else 6, o['s'], o['c'])
        if o['r']:
            with alone():        # units side by side
                p = RES + '/mutants.tsv'; os.makedirs(os.path.dirname(p), exist_ok=True)
                old = [l for l in open(p) if not l.startswith(';;') and l.split('\t')[0] not in r] if os.path.exists(p) else []
                with open(p, 'w') as f: f.write(";; the generated harness's controls (bin/run-kh mutants): a unit, a function, the line of its Rust, the kind of fault, the verdict\n" + ''.join(sorted(old + ['\t'.join(x[:4] + x[5:]) + '\n' for x in rows])))
        return 1 if bad else 0
    if c == 'wipes':
        rows = step_wipes(r)
        if o['r']:
            p = RES + '/wipes.tsv'; old = [l for l in open(p) if not l.startswith(';;') and l.split('\t')[0] not in r] if os.path.exists(p) else []
            open(p, 'w').write(";; the wipes of dead memory (bin/run-kh wipes): a unit, a function, whether its object has the clearing store; c2r, SHA-256 of the Rust\n" + ''.join(sorted(old + ['\t'.join(x) + '\n' for x in rows])))
        return 1 if any(x[2] != 'wiped' for x in rows) else 0
    if c == 'self': return max(step_self(i) for i in r)
    if c == 'show':
        u = Unit(r[0]).build(); ju, _ = run(u, o['n'], o['s'], (r[1],))
        f = [x[0] for x in u.funcs].index(r[2])
        if len(r) > 3: ju.first[(r[1], f)] = ju.first[(r[1], f)][int(r[3]):]
        ju.first.setdefault((r[1], f), [ju.void.get((r[1], f))])
        if not ju.first[(r[1], f)][0]: print('kh show: no case of %s differs or is void' % r[2]); return 1
        why, a, d = explain(u, r[1], f, ju); print(why, SAID[-2:]); print('\n'.join(l[:400] for l in a if not l.startswith('  m'))); print('\n'.join(l[:400] for l in d)); return 0
    print(__doc__); return 2


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
