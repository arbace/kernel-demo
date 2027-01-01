"""arm64's hardening of a unit, beside gcc's object of it (plan/HARDENING.md, "arm64, prepared"): bin/lib/harden.py's compile and judge, and what differs on that machine.
  harden_arm.py units TO LIST KERNEL [--planted]   the units of LIST (NAME, its .rs, gcc's object, tabs between) compiled and judged, a line each, function by function in TO/NAME.tsv; KERNEL: a linked arm64
                                         kernel of gcc's with .BTF, for the types of results. --planted: in each unit's object one fault of each kind besides, which must be told. Status 1 for a fault
  harden_arm.py whole TO LIST KERNEL [--minutes M] [--workers N]   as `units`, for a kernel's worth: LIST's lines have the words of gcc's command that count here (-fstack-protector-strong,
                                         -mbranch-protection=pac-ret; a unit whose C has neither gets neither) and rustc's own for the unit behind. In lots, each with one start of objcopy; what is made and
                                         judged stays in TO by the digests of all it is made of, so a second call goes on. Status 3: M minutes are over and units are left. No kernel without the hardening
                                         is made beside: "without" counts the text with the shape's two attributes alone
  harden_arm.py told TO LIST             what `whole` has judged: TO/units.tsv, TO/said.tsv, and the sums; status 1 for a fault, 3 for a unit that isn't judged
  harden_arm.py signed OBJECT...         where a return address is saved unsigned, or used unchecked, by the ways through each function (gcc's objects too)
  harden_arm.py controls                 each step left out or done wrong, on a text of its own
Environment: HARDENED_OBJDUMP, ARBACE as harden.py; RUSTC, SYSROOT (core for aarch64-unknown-none-softfloat); ARM64_GUARD (2112), the guard's place behind sp_el0, asm-offsets' TSK_STACK_CANARY.
What differs from x86-64: no target of our own, so core stays rustc's. Two attributes more, both of the C's own options: disable-tail-calls (-fno-optimize-sibling-calls: no call in the last place, so
no register handed on, no piece, no jump turned) and frame-pointer=non-leaf (a leaf has no frame and signs nothing, as gcc's). LLVM lays the clearings among the last instructions, not behind them.
x0, where there is no result: LLVM clears it only where the function's own instructions name it, not what its last call left; such a function is told to clear all (`handed`), x18 too, which a kernel with
CONFIG_SHADOW_CALL_STACK keeps for itself (this one has it off).
x16 and x17 stay where only a call may have used them: gcc clears them there. x8, where a caller wants a structure: nothing is owed in it at the return, and gcc clears it too."""
import collections, concurrent.futures as cf, contextlib, functools, hashlib, inspect, json, os, re, struct, subprocess, sys, tempfile, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import harden, hardened, results_kept

GUARD = int(os.environ.get('ARM64_GUARD', '2112'))
SHAPE = 'disable-tail-calls=true', 'frame-pointer=non-leaf'
SIGNED = harden.SIGNED
FLAGS = ['--edition', '2024', '--target', 'aarch64-unknown-none-softfloat', '-Cllvm-args=-force-attribute=null_pointer_is_valid', '-Zmerge-functions=disabled', '-Zcross-crate-inline-threshold=always', '-Ctarget-feature=-strict-align', '-Cpanic=abort',
         '-Ccodegen-units=1', '-Copt-level=2', '-Crelocation-model=static', '-Cforce-frame-pointers=y', '-Cforce-unwind-tables=no']
VENEER = {'x16', 'x17'}
NOP, PACIASP, AUTIASP = 0xd503201f, 0xd503233f, 0xd50323bf
ENDS = r'__stack_chk_fail\b|panic\b|__fortify_panic\b|make_task_dead\b|do_exit\b|_R\w*(?:panic|unwrap_failed)'      # (calls that don't come back)
jump = lambda i: i[0] in ('b', 'br', 'ret', 'cbz', 'cbnz', 'tbz', 'tbnz') or i[0].startswith('b.')


def code(o):
    """[(function, [[instruction, operands, relocation, its place, address, the address it goes to or None]])] of the arm64 object O, in hardened.lines' shape."""
    t, fs, sec = subprocess.run([hardened.OBJDUMP, '-dr', '--no-show-raw-insn', o], capture_output=True, text=True, check=True).stdout.splitlines(), [], None
    size = {(p[7], int(p[1], 16)): int(p[2], 0) for p in map(str.split, subprocess.run(['readelf', '-sW', o], capture_output=True, text=True, check=True).stdout.splitlines()) if len(p) == 8 and p[3] == 'FUNC'}
    if not any('aarch64' in l for l in t[:4]): raise SystemExit('harden_arm: no arm64 object: ' + o)
    for l in t:
        if m := re.match(r'Disassembly of section (.+):$', l): sec = m[1]
        elif m := re.match(r'([0-9a-f]+) <(.+)>:$', l): fs.append((m[2], [], sec)); at = int(m[1], 16); end = at + (size.get((m[2], at)) or 1 << 40)
        elif (m := re.match(r'\s+([0-9a-f]+):\s+(R_\S+)\s+(\S+)', l)) and fs and fs[-1][1]: fs[-1][1][-1][2:4] = [m[3], (sec, int(m[1], 16))]
        elif (m := re.match(r'\s*([0-9a-f]+):\s+(\S+)\s*(.*)', l)) and fs and not m[2].startswith('<') and int(m[1], 16) < end:      # (behind a function's end: what the kernel may write over some of its instructions)
            x = re.sub(r'\s*// .*', '', m[3]); g = re.search(r'\b0x([0-9a-f]+) <', x)
            fs[-1][1].append([m[2], x, '', None, int(m[1], 16), int(g[1], 16) if g and jump([m[2]]) else None])
    return [f for f in fs if f[1] and not re.match(r'\.L|__pfx_|\$', f[0])]


own_code = code
read = functools.lru_cache(8)(lambda o, _: tuple((f, tuple(map(tuple, c)), s) for f, c, s in own_code(o)))


@functools.lru_cache(8)
def module_names(o, _):
    """{the name that every module's entry or end has: the name that the module's own text gives the function at that place}: a disassembly shows one name of a place, and gcc's and ours not the same.
    (Names in an object's table, read; nothing here loads a module.)"""
    every = lambda n: re.fullmatch('(init|cleanup)_module', n)
    return {n: min(own) for n, ns in hardened.aliases(o).items() if every(n) and (own := [x for x in ns if not every(x)])}


@functools.wraps(own_code)
def code(o):      # (read once as long as the file stands)
    at = os.stat(o).st_mtime_ns; own = module_names(o, at)
    return [(own.get(f, f), list(map(list, c)), s) for f, c, s in read(o, at)]


def settled(c):
    """C with each clearing that stands among the last instructions before a return moved right before it, where nothing behind it names its register and nothing jumps in between: the same doing."""
    at, c = {i[5] for i in c}, list(c)
    for k in [k for k, i in enumerate(c) if i[0] == 'ret']:
        j = k
        while j and not jump(c[j - 1]) and not c[j - 1][0].startswith('bl') and c[j][4] not in at: j -= 1
        zero = [p for p in range(j, k) if (r := hardened.cleared('arm', c[p])) and not any(re.search(r'\b[xw]%s\b' % r[1:], c[q][1]) for q in range(p + 1, k))]
        c[j:k] = [c[p] for p in range(j, k) if p not in zero] + [c[p] for p in zero]
    return c


def last(f, own=hardened.last):
    """hardened.last, and the name of one of c2r's own generic functions (c2r_on_NAME, c2r_down_NAME), whose mangled name ends with its arguments (and has the crate's name in it, too: Cs.._LENGTH NAME)."""
    for m in re.finditer(r'(?<!\d)(\d+)(?=c2r_)', f) if f.startswith('_RI') else ():
        if len(n := f[m.end():m.end() + int(m[1])]) == int(m[1]) and not re.search(r'Cs[0-9A-Za-z]*_$', f[:m.start()]): return n
    # (the crate's name left out: it may hold a number, arm64, and by chance as many letters behind it)
    if (m := re.match(r'_R[A-Za-z]*?Cs[0-9A-Za-z]*_(\d+)', f)) and (n := own(g := '_RNv' + f[m.end() + int(m[1]):])) != g: return n
    return own(f)


@contextlib.contextmanager
def handed(void):
    """While this holds, a function of VOID (the C's names) that leaves x0 leaves it for harden.compile too, which then has all registers cleared there (all-gpr): LLVM clears what the function's own instructions
    name, and x0 may be what the last call left, or what assembly alone names."""
    own = hardened.table
    def table(o):
        arch, t = own(o); calls = {f: any(i[0].startswith('bl') or re.search(r'\b[xw]0\b', i[1]) for i in c) for f, c, _ in code(o)}
        for f, r in t.items():
            if last(f) in void and calls[f] and not r['naked']: r['returns'] = [(c, l | {'x0'} - c) for c, l in r['returns']]
        return arch, t
    hardened.table = table
    try: yield
    finally: hardened.table = own


own_handed = handed


def weak_too(void): return set(void) | {n[9:] for n in void if n.startswith('c2r_weak_')}      # (the C's weak functions: c2r_weak_NAME in the text, NAME.c2r_weak in the object, NAME by `last`)


@functools.wraps(own_handed)
def handed(void): return own_handed(weak_too(void))


hardened.last = last
hardened.lines, hardened.OFFSET = lambda o: ('arm', [(f, settled([i for i in c if i[0] != 'nop'])) for f, c, _ in code(o)]), GUARD      # (its judges and harden.py's read an object by this)


def slot(arg):
    """Where in the frame the operands ARG of a store or a load have x30: the distance from sp, or the words of a store that moves it; None."""
    if not (m := re.match(r'(?:(x30)|\w+, (x30))(?:, x\w+)?, (\[sp.*)', arg)): return None
    return int(n[1] or '0', 16) + (8 if m[2] else 0) if (n := re.fullmatch(r'\[sp(?:, #(0x[0-9a-f]+))?\]', m[3])) else m[3]


def ways(c):
    """[what]: what is wrong with x30 on the ways through the code C. A state is what x30 holds (plain; signed; called: a call's; bare: a copy, or what xpaclri leaves for the kernel to print), what the frame keeps of it, where, and in which places x30 stands as any other register, and whether it is doubted: behind a call or a trap that
    may not come back, or in code that nothing jumps to, which a table's jump, a jump that the kernel writes over a nop, or a nop over a jump, when it starts, may enter from anywhere it stands. A fault is one of a state that
    isn't doubted, or, where all are, one of each of them."""
    at, bad, seen, hops, heads, signs = {i[4]: k for k, i in enumerate(c)}, collections.defaultdict(set), collections.defaultdict(set), set(), [k + 1 for k, i in enumerate(c) if i[0] == 'brk'], any(i[0] == 'paciasp' for i in c)
    todo = [(0, ('plain', None, False))]
    while True:
        if not todo:
            k = next((k for k in range(len(c)) if k not in seen), None)
            if k is None or not hops: break
            heads.append(k); todo += [(k, s) for s in hops]
        k, s = todo.pop()
        if k >= len(c) or s in seen[k]: continue
        seen[k].add(s); (x, kept, doubt), (op, arg, rel, _, _, to), say = s, c[k], None
        if op in ('nop', 'br', 'b') and (h := (x, kept, True)) not in hops: hops.add(h); todo += [(j, h) for j in heads]
        out = op == 'b' and to not in at and not re.search(r'\.cold', arg + rel)
        if op == 'paciasp': say = 'signs what is ' + x if x != 'plain' else None; x = 'signed'
        elif op == 'autiasp': say = 'checks what is ' + x if x != 'signed' else None; x = 'plain'
        elif op in ('stp', 'str') and (m := slot(arg)):
            say = 'saves its return address unsigned' if x == 'plain' else None
            if kept and x in ('bare', 'called') and m != kept[1]: kept = (*kept[:2], kept[2] | {m})      # (x30 as any other register, put away elsewhere in the frame)
            elif x != 'bare': kept = (x, m, frozenset())
        elif op in ('ldp', 'ldr') and (m := slot(arg)): x = kept[0] if kept and m not in kept[2] else 'called'
        elif op in ('bl', 'blr'): x = 'called'; doubt = doubt or bool(re.match(ENDS, rel))
        elif op == 'xpaclri' or re.match(r'[xw]30, ', arg) and op not in ('stp', 'str', 'cmp', 'cmn', 'tst', 'cbz', 'cbnz', 'tbz', 'tbnz') or op == 'ldp' and re.match(r'x\d+, x30, ', arg): x = 'bare'
        elif op == 'brk': doubt = True
        elif op == 'ret' and not arg or out: say = 'returns by an address that is ' + x if x != 'plain' and (x != 'bare' or signs) else None
        if say: bad[k].add((say, s))
        if op in ('ret', 'br', 'eret') or op == 'b' and to not in at: continue
        if to in at: todo.append((at[to], (x, kept, doubt)))
        if op != 'b': todo.append((k + 1, (x, kept, doubt)))
    return sorted({w for k, ws in bad.items() for w, s in ws if not s[2] or len({s for _, s in ws}) == len(seen[k])})


def signed(o):
    """[(function, what)] of the object O. And one that signs and keeps no frame: nothing there could change its return address."""
    r = []
    for f, c, _ in code(o):
        if '.cold' in f: continue      # (gcc's: entered from the middle of FUNCTION)
        r += [(f, w) for w in ways(c)]
        if any(i[0] == 'paciasp' for i in c) and not any(i[0] in ('stp', 'str') and slot(i[1]) is not None for i in c): r.append((f, 'signs and saves no return address'))
    return r


def typed(types, rs):
    """TYPES, gcc's, and from the text RS those of the functions that gcc's kernel has no type of, for it put them into their callers: 0 or 8 bytes, or None for a structure, a union or 128 bits."""
    r = {}
    with open(rs) as f: text = f.read()
    for m in re.finditer(r'\bfn (?:r#)?(\w+)\s*(?:<.*?>\s*)?\(', text):
        k, deep = m.end(), 1
        while deep: deep += {'(': 1, ')': -1}.get(text[k], 0); k += 1      # (an argument may be a function's pointer, with a result of its own)
        if t := re.match(r'\s*(?:->\s*([^{;]+?)\s*)?\{', text[k:k + 300]):
            r.setdefault(m[1], set()).add(0 if t[1] in (None, '()', '!') else 8 if re.match(r'\*|bool\b|[iuf](?:8|16|32|64|size)\b|Option\b|core::option\b', t[1]) else None)
    return {**{n: x.pop() for n, x in r.items() if len(x) == 1}, **types}


def measured(types, rs):
    """TYPES, and what the text RS says of a function whose result is a structure. rustc's own functions hand two numbers or pointers back in x0 and x1, however small they are (16 here); all else goes by its size."""
    with open(rs) as f: text = f.read()
    fields = {m[1]: re.findall(r'(?m)^\s+(?:pub )?(?:r#)?\w+: (.+?),?$', m[2]) for m in re.finditer(r'(?ms)^(?:pub )?struct (\w+) \{\n(.*?)^\}', text)}
    def width(t):
        if m := re.fullmatch(r'[iuf](8|16|32|64|size)', t): return 8 if m[1] == 'size' else int(m[1]) // 8
        return 1 if t == 'bool' else 8 if re.match(r'\*|(?:core::option::)?Option<.*fn', t) else None
    def size(t, deep=0):
        if n := width(t): return n, n
        if deep > 9 or not fields.get(t) or None in (ns := [size(x, deep + 1) for x in fields[t]]): return None
        at, most = 0, max(a for _, a in ns)
        for n, a in ns: at = -(-at // a) * a + n
        return -(-at // most) * most, most
    say = collections.defaultdict(set)
    for m in re.finditer(r'(extern "C" )?\bfn (?:r#)?(\w+)\s*\([^{;]*?\)\s*->\s*([^{;()]+?)\s*[{;]', text):
        pair = not m[1] and m[0][-1] == '{' and len(fields.get(m[3], ())) == 2 and all(map(width, fields[m[3]]))
        n = 16 if pair else (size(m[3]) or (None,))[0]
        if pair or types.get(m[2]) is None: say[m[2]].add(n)
    r = types | {f: n for f, ns in say.items() if len(ns) == 1 for n in ns if n}
    r = {**{f[9:]: n for f, n in r.items() if f.startswith('c2r_weak_')}, **r}
    # (another name of a function of this text's: the object's table may give either)
    own = typed({}, rs); return r | {a: r[b] for a, b in re.findall(r'\.set (\w+), (\w+)"', text) if b in own and b in r}


def results(hard, bare, types):
    """[(function, what)]: the results that HARD's returns clear: x0 or x1 cleared there at more returns than in BARE, the same text without the clearing, where its type (TYPES, `typed`) has it hold the
    result. One whose size nobody says is told too."""
    n = lambda t: {f: collections.Counter(x for c, _ in r['returns'] for x in c & {'x0', 'x1'}) for f, r in t.items()}
    a, b, r = n(hard), n(bare), []; types = {**types, 'c2r_rt': 0, **{f: 0 for f in hard if re.search(r'4Drop4dropB\w*_$', f)}}      # (c2r's own, for C's cleanup: a method, which `typed` has no name of; and what drops one of c2r_rt's)
    for f in sorted(a):
        for x, least in ('x0', 1), ('x1', 9):
            if a[f][x] <= b.get(f, a[f])[x]: continue
            if types.get(f) is None: r.append((f, 'clears %s, and nothing says the size of its result' % x))
            elif least <= types[f] <= 16: r.append((f, 'CLEARS ITS RESULT, %s of %d bytes' % (x, types[f])))
    return r


def left(g, h, types):
    """[(function, what)]: x0 where there is no result, x1 where it is in one register or in memory, named in ours and left at a return, whether gcc's names it or not."""
    return [(f, 'leaves %s (result)' % x) for f in sorted(h) if types.get(f) is not None for x, no in (('x0', types[f] == 0), ('x1', types[f] < 9 or types[f] > 16)) if no and any(x not in c and x in l for c, l in h[f]['returns_all'])]


def table(o):
    """hardened.whole's table of O, and in `returns_all` what a return leaves with the result's registers among it."""
    t = hardened.whole(o)[0]; named = collections.defaultdict(set)
    for f, c, _ in code(o): named[hardened.body_of(last(f)) or last(f)] |= {'x' + r for i in c for r in re.findall(r'\b[xw]([01])\b', i[1])} | ({'x0'} if any(i[0].startswith('bl') for i in c) else set())
    for f, r in t.items(): r['returns_all'] = [(c, l | named[f] - c) for c, l in r['returns']]
    return t


def make(rs, name, o, exe, flags, how='hard', guard=GUARD, place=True, command=None):
    """RS compiled into O: `hard`; `bare`, only the shape's two attributes, which is what `results` holds the other to; `plain`, as rustc has it."""
    run = harden.runner(rs, name, flags, exe)
    if how == 'plain': run([], 'obj=' + o); return
    try:
        harden.SIGNED = {'hard': SIGNED + SHAPE, 'bare': SHAPE, 'unsigned': SHAPE, 'shapeless': SIGNED, 'unguarded': SIGNED + SHAPE, 'named': SIGNED + SHAPE}[how if command is None or how != 'hard' or '-mbranch-protection=pac-ret' in command.split() else 'unsigned']
        bare = how == 'bare'
        with handed({n for n, z in typed({}, rs).items() if z == 0} if how == 'hard' else ()): harden.compile(run, rs, name, o, command='-fno-stack-protector' if bare or how == 'unguarded' or not harden.guarded_unit(command) else None, zero='zero-call-used-regs=skip' if bare else harden.ZERO, place=place, arm=guard, again=not bare, turn=False)
    finally: harden.SIGNED = SIGNED


FREE = 'clears its result, which nobody takes: LLVM returns poison'
harden.read = lambda: by_eye()
ONCE = 'reads the guard once and keeps it in a register: it calls nothing that could put it away'
READ = harden.REPO + '/plan/guard-read-arm64.tsv'
OPEN = "c2r's own few lines before the body hand on an address of their frame and have no guard, gcc's function has one"
BACK = 'hands its caller the address it returns to, in a register that its few lines before the body set'
fault = lambda w: not w.startswith('unguarded') and w not in (FREE, ONCE, BACK)


def by_eye():
    """plan/guard-read-arm64.tsv: what was read by eye, {(function, its code's digest): why it needs no guard}; another code of the same name is read again."""
    with open(READ) as f: return {tuple(l.split('\t')[1:3]): l.rstrip('\n').split('\t')[3] for l in f if l[0] != ';'}


def held(c):
    """Does the code C compare its frame's copy with the register that it stored there, and call nothing but what ends it?"""
    if any(i[0] in ('bl', 'blr') and not re.match(ENDS, i[2]) for i in c): return False
    reg = next((c[k + n][1].split(',')[0] for k, i in enumerate(c) if i[0] == 'mrs' and i[1].endswith(', SP_EL0') for n in range(1, 12) if k + n < len(c) and c[k + n][0] == 'ldr'
                and c[k + n][1].endswith('[%s, #%#x]' % (i[1].split(',')[0], GUARD))), None)
    put = [k for k, i in enumerate(c) if reg and i[0] in ('str', 'stur') and i[1].startswith(reg + ', [')]
    return bool(put) and any(i[0] == 'cmp' and reg in i[1].split(', ') for i in c[put[0]:]) and not any(re.match(r'(ld|mov|add|sub|mrs|and|orr|eor|csel)', i[0]) and re.match(r'[xw]%s\b' % reg[1:], i[1]) for i in c[put[0] + 1:next(k for k, i in enumerate(c) if k > put[0] and i[0] == 'cmp' and reg in i[1].split(', '))])


def zeros(c):
    """The registers that hold 0 at each return of C, whatever way led there."""
    at, seen, todo = {i[4]: k for k, i in enumerate(c)}, {}, [(0, frozenset())]
    while todo:
        k, z = todo.pop()
        if k >= len(c) or k in seen and seen[k] <= z: continue
        z = seen[k] = seen.get(k, z) & z; op, arg, _, _, _, to = c[k]
        if n := hardened.cleared('arm', c[k]): z |= {n}
        elif op.startswith('bl'): z = frozenset()
        elif not (jump(c[k]) or op in ('cmp', 'cmn', 'tst', 'ccmp', 'prfm', 'nop', 'dmb', 'dsb', 'isb', 'msr') or re.match(r'st(r|p|ur|lr|trb?|tr)[bh]?$', op) and not arg.endswith('!') and '], ' not in arg): z -= {'x' + r for r in re.findall(r'\b[xw](\d+)\b', arg)}
        if op in ('ret', 'br', 'eret'): continue
        if to in at: todo.append((at[to], z))
        if op != 'b': todo.append((k + 1, z))
    return frozenset.intersection(*r) if (r := [seen[k] for k, i in enumerate(c) if i[0] == 'ret' and k in seen]) else frozenset()


def judged(gcc, rust, bare, types, signs=True):
    """[(function, what)]: everything that is wrong with RUST or that it lacks beside GCC."""
    g, h, b = table(gcc), table(rust), hardened.whole(bare)[0]
    r = [(last(f), w) for f, w in harden.refuse(rust)] + [(last(f), w) for f, w in (signed(rust) if signs else ())] + results(h, b, types) + left(g, h, types)
    r = [(f, ONCE if w == 'calls __stack_chk_fail and reads the guard 1 times' and f in alone else w) for alone in [{last(n) for n, c, _ in code(rust) if held(c)}] for f, w in r]
    for f, w in harden.beside(gcc, rust):
        if w.startswith('leaves ') and w.split()[1] in VENEER and not any(w.split()[1] in c for c, _ in g.get(f, dict(returns=()))['returns']): continue
        r.append((f, w))
    # (a clearing before a small loop at the end, one that only waits, is one too)
    if any(w.startswith('leaves ') for _, w in r): z = {last(n): zeros(c) for n, c, _ in code(rust)}; r = [(f, w) for f, w in r if not w.startswith('leaves ') or w.split()[1] not in z.get(f, ())]
    if any(w.startswith('leaves ') for _, w in r): e = backs([(n, c) for n, c, _ in code(rust)]); r = [(f, BACK if w.startswith('leaves ') and (f, w.split()[1]) in e else w) for f, w in r]
    r += [(f, OPEN) for f in sorted(opened([(n, c) for n, c, _ in code(rust)])) if g.get(f, dict(guard=0))['guard']]
    for f in sorted(set(g) & set(h)):
        if g[f]['signs'] and not h[f]['signs'] and (saves(rust, f)): r.append((f, 'gcc signs its return address, ours keeps it unsigned'))
    return r


def backs(cs):
    """{(function, register)}: a function of c2r's own few lines, which put the return address into a register and jump to the body (c2r_ra_NAME), and the body has no instruction with that register: it comes back as it went in."""
    body = {hardened.body_of(last(n)): c for n, c in cs}
    return {(n, m[1]) for n, c in cs if len(c) == 2 and c[1][0] == 'b' and c[0][0] == 'mov' and (m := re.fullmatch(r'(x\d+), x30', c[0][1])) and (b := body.get(n)) and not any(re.search(r'\b[xw]%s\b' % m[1][1:], i[1]) for i in b)}


def opened(cs):
    """The functions of c2r's own few lines (table: read with their body as one, so the body's guard hides that these have none) that call the body with an address of their own frame: a variadic one's list."""
    of = {hardened.body_of(last(n)) for n, _ in cs}
    return {n for n, c in cs if n in of and any(i[0].startswith('bl') for i in c) and not any(re.search('(?i)sp_el0', i[1]) or 'stack_chk_guard' in i[2] for i in c)
            and any((m := re.match(r'x(\d+), (sp|x29)\b', i[1])) and m[1] != '29' and (i[0] in ('add', 'sub') or i[0] == 'mov' and m[2] == 'sp') for i in c)}      # (x29 itself is __builtin_frame_address, no object's)


def saves(o, f): return any(i[0] in ('stp', 'str') and slot(i[1]) is not None for n, c, _ in code(o) if last(n) == f for i in c)


def patched(o, to, sec, at, word):
    """O with the instruction at SEC+AT another one, as TO."""
    d = bytearray(open(o, 'rb').read())
    m = next(m for l in subprocess.run(['readelf', '-SW', o], capture_output=True, text=True, check=True).stdout.splitlines() if (m := re.match(r'\s*\[ *\d+\]\s+(\S+)\s+PROGBITS\s+\S+\s+([0-9a-f]+)', l)) and m[1] == sec)
    struct.pack_into('<I', d, int(m[2], 16) + at, word)
    with open(to, 'wb') as f: f.write(d)


def plants(o, types):
    """[(what, function, section, place, the instruction there instead, what must be said)]: a fault of each kind in the object O, at the first place that has one."""
    r, had = [], set()
    def one(what, f, sec, i, word, said):
        if what not in had: had.add(what); r.append((what, f, sec, i[4], word, said))
    for f, c, sec in code(o):
        n = last(f)
        if hardened.body_of(n) or any(i[0] == 'br' for i in c): continue
        named = {x for i in c for x in hardened.regs('arm', i)}
        for k, i in enumerate(c):
            if i[0] == 'autiasp': one('a return address not checked', n, sec, i, NOP, 'returns by an address that is signed')
            if i[0] == 'paciasp': one('a return address not signed', n, sec, i, NOP, 'saves its return address unsigned')
            z = hardened.cleared('arm', i)
            # (the last before the return, in a function with one: what is cleared there is cleared nowhere else)
            if z and z not in ('x0', 'x1') and c[k + 1:][:1] and c[k + 1][0] == 'ret' and sum(x[0] == 'ret' for x in c) == 1:
                reg, n_ = int(z[1:]), types.get(n) or 0
                one('a clearing left out', n, sec, i, NOP, 'leaves %s ' % z)
                one('a register written behind its clearing', n, sec, i, 0xaa0003e0 | reg, 'leaves %s ' % z)      # mov xN, x0
                if 0 < n_ <= 8 and 'x0' not in {hardened.cleared('arm', x) for x in c}: one('the result cleared', n, sec, i, 0xd2800000, 'CLEARS ITS RESULT, x0')
                if 8 < n_ <= 16 and 'x1' not in {hardened.cleared('arm', x) for x in c}: one('the result\'s second half cleared', n, sec, i, 0xd2800001, 'CLEARS ITS RESULT, x1')
            if i[0] == 'ldr' and re.search(r'\[x\d+, #0x%x\]' % GUARD, i[1]): one('a guard read elsewhere', n, sec, i, NOP, 'reads the guard')
    return r


def units(to, rows, kernel, planted):
    exe, flags = os.environ['RUSTC'], FLAGS + ['--sysroot', os.environ['SYSROOT']]
    s = results_kept.section(kernel, '.BTF')
    with open(kernel, 'rb') as f: f.seek(s[1]); known = results_kept.btf(f.read(s[2]))
    os.makedirs(to, exist_ok=True); bad, all_ = 0, collections.Counter()
    for name, rs, gcc in rows:
        o, t0 = to + '/' + name, time.time()
        for w in 'plain', 'bare', 'hard': make(rs, name, '%s.%s.o' % (o, w), exe, flags, w)
        sec, types = time.time() - t0, measured(typed(known, rs), rs); g, h, p = table(gcc), table(o + '.hard.o'), hardened.whole(o + '.plain.o')[0]
        with open(rs) as f: said = judged(gcc, o + '.hard.o', o + '.bare.o', types) + [(f_, w) for f_, w in harden.gone(g, h, f.read())]
        faults = [x for x in said if fault(x[1])]
        veneer = [f for f in set(g) & set(h) if any(c & VENEER for c, _ in g[f]['returns']) and not any(c & VENEER for c, _ in h[f]['returns'])]
        n = lambda t, q: sum(q(r) for r in t.values())
        with open(o + '.tsv', 'w') as f:
            f.write(';; function\tguard gcc\tguard ours\treturns gcc\treturns ours\tsigned gcc\tsigned ours\tleft by ours\n')
            for x in sorted(set(g) | set(h)):
                v = lambda t, q: q(t[x]) if x in t else '-'
                f.write('\t'.join(map(str, [x] + [v(t, q) for q in (lambda r: int(r['fail'] > 0), lambda r: len(r['returns']), lambda r: int(r['signs'] > 0)) for t in (g, h)] + [' '.join(w.split()[1] for y, w in said if y == x and w.startswith('leaves ')) or '0'])) + '\n')
        row = lambda t: '%d functions, %d guarded, %d returns, %d signed' % (len(t), n(t, lambda r: r['fail'] > 0), n(t, lambda r: len(r['returns'])), n(t, lambda r: r['signs'] > 0))
        print('%s: gcc %s; ours %s; registers left %d, without the hardening %d; signed in ours alone %d, in gcc\'s alone %d; x16, x17 cleared in gcc\'s alone: %d functions; code %d, without %d; %.0f s' % (
            name, row(g), row(h), sum(w.startswith('leaves ') for _, w in said), n(p, lambda r: sum(len(l) for _, l in r['returns'])), sum(bool(h[f]['signs'] and not g[f]['signs']) for f in set(g) & set(h)),
            sum(bool(g[f]['signs'] and not h[f]['signs']) for f in set(g) & set(h)), len(veneer), hardened_size(o + '.hard.o'), hardened_size(o + '.plain.o'), sec), flush=True)
        for x in said: print('   %s: %s' % x)
        bad |= bool(faults); all_.update('fault' if x in faults else 'unguarded, with its reason' for x in said)
        if planted:
            for what, f_, s_, at, word, must in plants(o + '.hard.o', types):
                patched(o + '.hard.o', o + '.planted.o', s_, at, word)
                got = [x for x in judged(gcc, o + '.planted.o', o + '.bare.o', types) if x not in said]
                ok = any(f_ == x[0] and must in x[1] for x in got); bad |= not ok; all_['planted, told' if ok else 'PLANTED, NOT TOLD'] += 1
                print('   planted, %s, in %s: %s' % (what, f_, 'told' if ok else 'NOT TOLD: %s' % got[:3]), flush=True)
    print('harden_arm: %d units; %s' % (len(rows), ', '.join('%d %s' % (n, x) for x, n in sorted(all_.items())) or 'nothing to say'))
    return int(bad)


def one_made(a):
    """A unit of `whole`: its two objects, the guard's place not said yet. What refused, or None."""
    to, (name, rs, _, command, own) = a; own = own.split(); base = [] if '--sysroot' in own else ['--sysroot', os.environ['SYSROOT']]
    try:
        for w in 'bare', 'hard': make(rs, 'c2r_' + name, '%s/%s.%s.o' % (to, name, w), os.environ['RUSTC'], FLAGS + base + own, w, place=False, command=command)
    except (SystemExit, OSError, subprocess.CalledProcessError) as e: return str(e)[:600]


def untaken(rs, name, own, fs):
    """Of the functions FS (the C's names) those whose result LLVM knows nobody takes: static ones that return poison or undef on each way in its text of them. A compile more."""
    base = [] if '--sysroot' in own else ['--sysroot', os.environ['SYSROOT']]
    with tempfile.TemporaryDirectory() as d:
        harden.runner(rs, 'c2r_' + name, FLAGS + base + own, os.environ['RUSTC'])([], 'llvm-ir=' + d + '/ll')
        with open(d + '/ll') as f: t = f.read()
    r = {}
    for m in re.finditer(r'(?ms)^define (internal |[^@\n]*)[^@\n]*@"?([\w.$]+)"?\(.*?^}', t):
        if (n := last(m[2])) in fs: r.setdefault(n, []).append(m[1] == 'internal ' and all(x in ('poison', 'undef') for x in re.findall(r'(?m)^  ret \S+ (\S+)', m[0])))
    return {n for n, x in r.items() if all(x)}


def one_judged(a):
    """The same, its guard's place said: what `units` tells of it, for TO/NAME.json."""
    read.cache_clear()
    to, (name, rs, gcc, command, _), known = a; o = '%s/%s.hard.o' % (to, name); bare = '%s/%s.bare.o' % (to, name)
    try:
        types, signs = measured(typed(known, rs), rs), '-mbranch-protection=pac-ret' in command.split(); g, h, b = table(gcc), table(o), hardened.whole(bare)[0]
        with open(rs) as f: said = judged(gcc, o, bare, types, signs) + [(f_, w) for f_, w in harden.gone(g, h, f.read())]
        if (fs := {f for f, w in said if w.startswith('CLEARS')}) and (fs := untaken(rs, name, a[1][4].split(), fs)): said = [(f, FREE if f in fs and w.startswith('CLEARS') else w) for f, w in said]
    except (SystemExit, OSError, ValueError, KeyError, IndexError, AttributeError, subprocess.CalledProcessError) as e: return dict(refused='the judge: %s: %s' % (type(e).__name__, str(e)[:300]))
    n = lambda t, q: sum(q(r) for r in t.values())
    row = lambda t: [len(t), n(t, lambda r: r['fail'] > 0), n(t, lambda r: len(r['returns'])), n(t, lambda r: r['signs'] > 0)]
    both = set(g) & set(h)
    return dict(gcc=row(g), ours=row(h), left=sum(w.startswith('leaves ') for _, w in said), without=n(b, lambda r: sum(len(l) for _, l in r['returns'])), ours_signs=sorted(f for f in both if h[f]['signs'] and not g[f]['signs']),
                gcc_signs=sorted(f for f in both if g[f]['signs'] and not h[f]['signs']), size=hardened_size(o), bare=hardened_size(bare), said=said)


def digests(rows, kernel):
    """{unit: [the digest of all that its object is made of, and of all that it is judged by]}. The first leaves out what only judges."""
    def text(f):
        with open(f, 'rb') as x: return x.read()
    sha = lambda b: hashlib.sha256(b).digest(); made, own = hashlib.sha256(), hashlib.sha256()
    mine, theirs = text(harden.__file__).decode(), text(hardened.__file__).decode()
    for f in harden.beside, harden.gone, harden.by_result, harden.rows, harden.units, harden.image, harden.controls, harden.install, harden.served: mine = mine.replace(inspect.getsource(f), '')
    for f in hardened.lay, hardened.pieces_text, hardened.pieces_wrong, hardened.whole, hardened.size, hardened.show, hardened.total: theirs = theirs.replace(inspect.getsource(f), '')
    for x in mine, theirs, repr((SHAPE, SIGNED, FLAGS)), *map(inspect.getsource, (code, settled, last, handed, typed, make, one_made, placed)): made.update(sha(x.encode()))
    for f in harden.REPO + '/plan/guard-none.tsv', harden.ARBACE + '/arbace/asm/guard.ae', os.environ['RUSTC']: made.update(sha(text(f)))
    for f in __file__, harden.__file__, hardened.__file__, results_kept.__file__, harden.REPO + '/plan/guard-read.tsv', READ, kernel: own.update(sha(text(f)))
    r = {}
    for l in rows:
        h = made.copy(); h.update(repr((l[0], l[3], l[4], GUARD, os.environ['SYSROOT'])).encode()); h.update(sha(t := text(l[1]))); h.update(b'weak ones' * (b'.c2r_weak' in t))
        j = own.copy(); j.update(h.digest()); j.update(sha(text(l[2]))); r[l[0]] = [h.hexdigest(), j.hexdigest()]
    return r


def kept(to, name):
    """The two digests that TO/NAME.json was written with."""
    try:
        with open('%s/%s.json' % (to, name)) as f: return json.load(f).get('keys', ['', ''])
    except (OSError, ValueError): return ['', '']


def whole(to, rows, kernel, minutes, workers, lot=24):
    os.makedirs(to, exist_ok=True); to, began = os.path.abspath(to), time.time()
    s = results_kept.section(kernel, '.BTF')
    with open(kernel, 'rb') as f: f.seek(s[1]); known = results_kept.btf(f.read(s[2]))
    keys = digests(rows, kernel); have = {l[0]: kept(to, l[0]) for l in rows}; todo = sorted((l for l in rows if have[l[0]] != keys[l[0]]), key=lambda l: any(have[l[0]]))      # (what was never made first)
    made = {n for n, k in have.items() if k[0] == keys[n][0] and all(os.path.exists('%s/%s.%s.o' % (to, n, x)) for x in ('bare', 'hard'))}
    print('harden_arm: %d units, %d to do, %d of these to judge only' % (len(rows), len(todo), sum(l[0] in made for l in todo)), flush=True)
    with cf.ProcessPoolExecutor(workers) as p:
        while todo:
            if time.time() - began > minutes * 60: print('harden_arm: %d units left' % len(todo)); return 3
            now, todo, t0 = todo[:lot], todo[lot:], time.time(); new = [l for l in now if l[0] not in made]
            for l in new:
                if os.path.exists(j := '%s/%s.json' % (to, l[0])): os.remove(j)      # (its objects are about to be others)
            r = {l[0]: dict(refused=x) for l, x in zip(new, p.map(one_made, [(to, l) for l in new])) if x}
            r |= {n: dict(refused=x) for n, x in placed(to, [l[0] for l in new if l[0] not in r and harden.guarded_unit(l[3])]).items()}; good = [l for l in now if l[0] not in r]
            for l, x in zip(good, p.map(one_judged, [(to, l, known) for l in good])): r[l[0]] = x
            for l in now:
                with open('%s/%s.json.new' % (to, l[0]), 'w') as f: json.dump(dict(r[l[0]], keys=keys[l[0]]), f)
                os.replace('%s/%s.json.new' % (to, l[0]), '%s/%s.json' % (to, l[0]))
            print('harden_arm: %d units, %d refused, %.0f s; %d left' % (len(now), sum('refused' in x for x in r.values()), time.time() - t0, len(todo)), flush=True)
    return 0


def placed(to, names):
    """The guard's place said in the objects of NAMES, by one start of objcopy: {name: why it was refused}."""
    if not names: return {}
    with open(to + '/place.list', 'w') as f: f.writelines('%s/%s.hard.o\t%s/%s.hard.o.g\n' % (to, n, to, n) for n in names)
    r = subprocess.run([harden.ARBACE + '/bin/repr-asm', 'objcopy', '--stack-guard=sp_el0+%d' % GUARD, '@%s/place.list' % to], capture_output=True, text=True)
    no = {p[1].rsplit('/', 1)[-1][:-len('.hard.o')]: ' '.join(p[2:]) for l in r.stdout.splitlines() if (p := l.split('\t'))[0] in ('refused', 'failed')}
    if bool(r.returncode) != bool(no) or not set(no) <= set(names): raise SystemExit('harden_arm: %s' % (r.stderr[-600:] or r.stdout[-600:]))
    for n in names:
        if n not in no: os.replace('%s/%s.hard.o.g' % (to, n), '%s/%s.hard.o' % (to, n))
    return no


def told(to, rows):
    all_, missing, refused, faults = collections.Counter(), [], [], []
    with open(to + '/units.tsv', 'w') as u, open(to + '/said.tsv', 'w') as q:
        u.write(';; unit\tfunctions, guarded, returns, signed: gcc\tours\tregisters left\twithout the hardening\tsigned in ours alone\tin gcc\'s alone\tcode\twithout\n'); q.write(';; unit\tfunction\twhat\n')
        for l in rows:
            try:
                with open('%s/%s.json' % (to, l[0])) as f: r = json.load(f)
            except OSError: missing.append(l[0]); continue
            if 'refused' in r: refused.append((l[0], r['refused'])); continue
            u.write('\t'.join([l[0], ' '.join(map(str, r['gcc'])), ' '.join(map(str, r['ours']))] + [str(x) for x in (r['left'], r['without'], len(r['ours_signs']), len(r['gcc_signs']), r['size'], r['bare'])]) + '\n')
            q.writelines('%s\t%s\t%s\n' % (l[0], *x) for x in r['said'])
            faults += [(l[0], *x) for x in r['said'] if fault(x[1])]; all_.update(re.sub(r'\b0x[0-9a-f]+|\d+', 'N', x[1])[:110] for x in r['said'])
            all_['(units)'] += 1
    for w, n in all_.most_common(): print('%6d  %s' % (n, w))
    for x in refused: print('REFUSED %s: %s' % (x[0], x[1].replace('\n', ' | ')[:300]))
    print('harden_arm: %d units judged, %d refused, %d not yet; %d faults' % (all_['(units)'], len(refused), len(missing), len(faults)))
    return 1 if faults or refused else 3 if missing else 0


def hardened_size(o): return sum(int(m[1], 16) for m in re.finditer(r'(?m)PROGBITS\s+\S+\s+\S+\s+([0-9a-f]+)\s+\S+\s+AX', subprocess.run(['readelf', '-SW', o], capture_output=True, text=True, check=True).stdout))


TEXT = '''#![feature(no_core, lang_items, rustc_attrs)]
#![allow(internal_features)]
#![no_core]
#[lang = "pointee_sized"] trait PointeeSized {}
#[lang = "meta_sized"] trait MetaSized: PointeeSized {}
#[lang = "sized"] trait Sized: MetaSized {}
#[lang = "copy"] trait Copy {}
impl Copy for u64 {} impl Copy for u8 {} impl<T: PointeeSized> Copy for *mut T {}
#[rustc_builtin_macro] macro_rules! asm { () => {}; }
#[rustc_builtin_macro] macro_rules! naked_asm { () => {}; }
#[repr(C)] pub struct Two { a: u64, b: u64 }
#[repr(C)] pub struct Big { a: u64, b: u64, c: u64 }
unsafe extern "C" { fn away(p: *mut u8) -> u64; fn tail(p: u64) -> u64; fn hand(a: u64, b: u64, c: u64) -> u64; static mut word: u64; }
#[unsafe(no_mangle)] pub unsafe extern "C" fn array(a: u64) -> u64 { let mut b = [0u8; 32]; unsafe { away(&raw mut b as *mut u8); tail(a) } }
#[unsafe(no_mangle)] pub unsafe extern "C" fn store(a: u64, b: u64, c: u64) { unsafe { word = c } }
#[unsafe(no_mangle)] pub unsafe extern "C" fn both(a: u64, b: u64, c: u64) -> u64 { match a { 0 => { unsafe { word = c }; 3 } _ => unsafe { hand(b, a, c) } } }
#[unsafe(no_mangle)] pub unsafe extern "C" fn passes(a: u64) { unsafe { tail(a); } }
#[unsafe(no_mangle)] pub unsafe extern "C" fn two(a: u64, b: u64, c: u64) -> Two { unsafe { word = c }; Two { a: b, b: a } }
#[unsafe(no_mangle)] pub unsafe extern "C" fn big(a: u64) -> Big { unsafe { word = a }; Big { a: 1, b: a, c: 3 } }
#[unsafe(no_mangle)] pub unsafe extern "C" fn said(a: u64) -> u64 { let r: u64; unsafe { asm!("add x9, {0}, #3", "mov {1}, x9", in(reg) a, out(reg) r, out("x9") _, options(nostack)) }; r }
#[unsafe(no_mangle)] #[unsafe(naked)] pub unsafe extern "C" fn entry(a: u64) -> u64 { naked_asm!("mov x1, x30", "b {body}", body = sym c2r_ra_entry) }
#[inline(never)] unsafe extern "C" fn c2r_ra_entry(a: u64, r: u64) -> u64 { unsafe { word = r; tail(a) } }
'''
BYTES = dict(array=8, store=0, passes=0, both=8, two=16, big=24, said=8, entry=8)


def controls():
    d = os.environ['TMPDIR'] + '/harden-arm'; os.makedirs(d, exist_ok=True); rs, o, st = d + '/text.rs', d + '/text', 0
    with open(rs, 'w') as f: f.write(TEXT)
    exe = os.environ['RUSTC']
    def row(what, want, got):
        nonlocal st
        ok = not got if want is None else any(want in ' '.join(x) for x in got); st |= not ok
        print('%s   %s: %s' % ('ok  ' if ok else 'FAIL', what, '; '.join('%s %s' % x for x in got[:4]) or 'nothing'))
    def made(how, name=None, **k): x = '%s.%s.o' % (o, name or how); make(rs, 'text', x, exe, FLAGS, how, **k); return x
    try: hard, bare, plain = made('hard'), made('bare'), made('plain')
    except SystemExit as e: print('FAIL   ' + str(e)); return 1
    # (the hardened object stands for gcc's: what is looked for is what the other lacks)
    say = lambda x: judged(hard, x, bare, BYTES); t = table(hard)
    row('as it is', None, say(hard))
    row('without any of it', 'no return clears a register', say(plain)); row('and its return address', 'unsigned', say(plain))
    row('unsigned', 'saves its return address unsigned', say(made('unsigned'))); row('a guarded function that signs nothing', 'signs no return', say(o + '.unsigned.o'))
    row('without a guard', 'array no guard', say(made('unguarded')))
    row('a call in the last place', 'both leaves x2 (tail)', say(made('shapeless')))
    row('what the last call leaves in x0', 'passes leaves x0 (result)', say(made('named')))
    row('the guard\'s place not said', 'reads the guard as __stack_chk_guard', say(made('hard', 'unsaid', place=False)))
    row('the guard at another place', 'reads the guard 0 times', say(made('hard', 'elsewhere', guard=GUARD + 8)))
    for what, want, got in (('guarded', ['array'], [f for f in sorted(t) if t[f]['fail']]), ('signed: those that call', ['array', 'both', 'entry', 'passes'], [f for f in sorted(t) if t[f]['signs']]), ('no call in the last place', [], [f for f in t if t[f]['tails'] and f != 'entry']),
                            ('x8, by which big gives its result, cleared as gcc does', True, all('x8' in c for c, _ in t['big']['returns'])), ('x0 and x1 of two kept', True, not any(c & {'x0', 'x1'} for c, _ in t['two']['returns']))):
        st |= got != want; print('%s   %s: %s' % ('ok  ' if got == want else 'FAIL', what, got))
    ps = plants(hard, BYTES); kinds = {x[0] for x in ps}
    for what, f, sec, at, word, must in ps:
        patched(hard, o + '.planted.o', sec, at, word); row('planted, %s, in %s' % (what, f), must, [x for x in say(o + '.planted.o') if x[0] == f])
    st |= len(kinds) != 7; print('%s   kinds of planted faults: %d' % ('ok  ' if len(kinds) == 7 else 'FAIL', len(kinds)))
    # the ways of a return address, on code written by hand
    def way(what, want, *c):
        nonlocal st
        k = [[*(x + ('',))[:2], '', None, 4 * i, x[2] if len(x) > 2 else None] for i, x in enumerate(c)]; got = ways(k); st |= got != want
        print('%s   %s: %s' % ('ok  ' if got == want else 'FAIL', what, '; '.join(got) or 'nothing'))
    P, S, C, L, A, R = ('paciasp', ''), ('stp', 'x29, x30, [sp, #-0x10]!'), ('bl', '0x0 <g>'), ('ldp', 'x29, x30, [sp], #0x10'), ('autiasp', ''), ('ret', '')
    way('a frame, a call, the way back', [], P, S, C, L, A, R)
    way('a way out before the frame', [], ('cbz', 'x0, 0x1c <f>', 28), P, S, C, L, A, R, R)
    way('two ways out of the frame, one unchecked', ['returns by an address that is signed'], P, S, ('cbz', 'x0, 0x18 <f>', 24), L, A, R, L, R)
    way('a call and no frame', ['returns by an address that is called'], C, R)
    way('the frame joined from a way that did not sign', ['checks what is plain', 'saves its return address unsigned'], ('cbz', 'x0, 0x8 <f>', 8), P, S, C, L, A, R)
    way('the address kept for the kernel to print', [], P, S, ('mov', 'x0, x30'), ('xpaclri', ''), ('stp', 'x30, x0, [sp, #0x18]'), C, L, A, R)
    way('the register put away for something else', [], P, S, C, ('ldur', 'x30, [x8, #-0x28]'), ('str', 'x30, [sp, #0x70]'), C, ('str', 'x30, [sp, #0x70]'), ('ldr', 'x30, [sp, #0x70]'), L, A, R)
    way('and taken for the return address', ['checks what is called'], P, S, C, ('str', 'x30, [sp, #0x70]'), ('ldr', 'x30, [sp, #0x70]'), A, R)
    way('behind a trap that comes back', [], P, S, ('brk', '#0x800'), L, A, R)
    # the size of a result that gcc's kernel has no type of
    with tempfile.TemporaryDirectory() as d:
        with open(d + '/m.rs', 'w') as f: f.write('struct one {\n    val: u64,\n}\nstruct two {\n    a: one,\n    b: u32,\n}\nunion some {\n    a: u64,\n}\nstruct odd {\n    a: some,\n}\n' + ''.join(
            'unsafe fn f_%s(x: *mut fn(u8) -> u8) -> %s {\n}\n' % (t, t) for t in ('one', 'two', 'some', 'odd', 'u8', 'pair')) + 'struct pair {\n    a: i32,\n    b: i32,\n}\nextern "C" fn g_pair() -> pair {\n}\nglobal_asm!(".globl other", ".set other, g_pair");\n')
        got = measured({'f_one': None, 'f_u8': 1, 'f_pair': 8, 'g_pair': 8, 'other': 0}, d + '/m.rs'); ok = got == {'f_one': 8, 'f_two': 16, 'f_u8': 1, 'f_pair': 16, 'g_pair': 8, 'other': 8}; st |= not ok; print('%s   results by the text: %s' % ('ok  ' if ok else 'FAIL', got))
    got = weak_too({'f', 'c2r_weak_one'}); st |= got != {'f', 'c2r_weak_one', 'one'}; print('%s   a weak function without a result is asked for by its name in the object' % ('ok  ' if got == {'f', 'c2r_weak_one', 'one'} else 'FAIL'))
    # an entry of c2r's own that hands on an address of its frame
    I = lambda *c: [[*x, '', None, 4 * i, None] for i, x in enumerate(c)]; F, B, Z = ('stp', 'x29, x30, [sp, #-0x70]!'), ('bl', '0x8 <f+0x8>'), ('c2r_ra_f', I(('ret', '')))
    for what, want, c in (('an entry that hands on its list', {'f'}, [('f', I(F, ('add', 'x3, sp, #0x10'), B)), Z]), ('one that hands on nothing', set(), [('f', I(F, ('mov', 'x29, sp'), ('mov', 'x2, x30'), ('mov', 'x3, x29'), B)), Z]),
                          ('one with a guard', set(), [('f', I(F, ('mrs', 'x9, SP_EL0'), ('add', 'x3, sp, #0x10'), B)), Z]), ('a function of rustc\'s', set(), [('f', I(F, ('add', 'x3, sp, #0x10'), B))])):
        got = opened(c); st |= got != want; print('%s   %s: %s' % ('ok  ' if got == want else 'FAIL', what, sorted(got)))
    # a module's two names of the C's interface
    ENTRY, END = ('%s_module' % x for x in ('init', 'cleanup')); keep, hardened.aliases = hardened.aliases, lambda o: {n: ns for ns in ({ENTRY, 'a_init'}, {END, 'a_exit'}, {'b', 'c'}) for n in ns}
    got, hardened.aliases = module_names('no object', 0), keep; ok = got == {ENTRY: 'a_init', END: 'a_exit'}; st |= not ok; print('%s   the names of a module\'s entry and end: %s' % ('ok  ' if ok else 'FAIL', got))
    # the return address in a register of c2r's own
    I = lambda *c: [[*x, '', None, 4 * i, None] for i, x in enumerate(c)]; E1 = I(('mov', 'x1, x30'), ('b', '0x4 <f+0x4>'))
    for what, want, e, b in (('its return address comes back', {('f', 'x1')}, E1, I(('ret', ''))), ('and the body uses the register', set(), E1, I(('add', 'x8, x1, #0x8'), ('ret', ''))), ('and its half', set(), E1, I(('mov', 'w1, w8'), ('ret', ''))), ('and no body', set(), E1, None)):
        got = backs([('f', e)] + ([('c2r_ra_f', b)] if b else [])); st |= got != want; print('%s   %s: %s' % ('ok  ' if got == want else 'FAIL', what, sorted(got)))
    # clearings before a loop that only waits
    def zero(what, want, *c):
        nonlocal st
        k = [[*(x + ('',))[:2], '', None, 4 * i, x[2] if len(x) > 2 else None] for i, x in enumerate(c)]; got = set(zeros(k)); st |= got != want; print('%s   %s: %s' % ('ok  ' if got == want else 'FAIL', what, sorted(got)))
    X1, W = ('mov', 'x1, #0x0'), ('cbnz', 'x9, 0x8 <f>', 8)
    zero('a clearing before a loop that waits', {'x1'}, X1, ('eor', 'x9, x9, x9'), W, ('ret', ''))
    zero('written again behind it', set(), X1, ('ldr', 'x1, [x9]'), W, ('ret', ''))
    zero('on one way only', set(), ('cbz', 'x9, 0x8 <f>', 8), X1, ('ret', ''))
    zero('a call behind it', set(), X1, ('bl', '0x0 <g>'), ('ret', ''))
    way('the second of a pair', [], P, ('stp', 'xzr, x30, [sp, #0x38]'), ('mov', 'w30, w2'), ('ldr', 'x30, [sp, #0x40]'), A, R)
    way('and another place', ['checks what is called'], P, ('stp', 'xzr, x30, [sp, #0x38]'), C, ('str', 'x30, [sp, #0x38]'), ('ldr', 'x30, [sp, #0x38]'), A, R)
    # the guard read once
    def once(what, want, *c):
        nonlocal st
        got = held([[*(x + ('',))[:2], x[2] if len(x) > 2 else '', None, 4 * i, None] for i, x in enumerate(c)]); st |= got != want; print('%s   %s: %s' % ('ok  ' if got == want else 'FAIL', what, got))
    G = [('mrs', 'x8, SP_EL0'), ('ldr', 'x8, [x8, #%#x]' % GUARD), ('str', 'x8, [sp, #0x8]')]; E = [('ldr', 'x9, [sp, #0x8]'), ('cmp', 'x8, x9'), ('b.ne', '0x90 <f>'), ('ret', ''), ('bl', '0x90 <f>', '__stack_chk_fail')]
    once('the guard kept in a register', True, *G, *E)
    once('kept over a call', False, *G, ('bl', '0x0 <g>', 'g'), *E)
    once('its register written in between', False, *G, ('ldr', 'x8, [x0]'), *E)
    once('no comparing with it', False, *G, E[0], ('cmp', 'x9, x10'), *E[2:])
    print('harden_arm: controls ' + ('failed' if st else 'ok')); return int(bool(st))


if __name__ == '__main__':
    a = sys.argv[1:]
    if a[:1] == ['units'] and len(a) in (4, 5) and a[4:] in ([], ['--planted']): sys.exit(units(a[1], [l.rstrip('\n').split('\t') for l in open(a[2]) if l[0] != ';'], a[3], len(a) == 5))
    if a[:1] in (['whole'], ['told']) and len(a) > 2:
        rows = [(x := l.rstrip('\n').split('\t') + ['', ''])[:3] + [x[3] or '-', x[4]] for l in open(a[2]) if l[0] != ';']; opt = dict(zip(a[4::2], a[5::2]))
        if a[0] == 'told' and len(a) == 3: sys.exit(told(a[1], rows))
        if a[0] == 'whole' and len(a) % 2 == 0 and set(opt) <= {'--minutes', '--workers'}: sys.exit(whole(a[1], rows, a[3], float(opt.get('--minutes', 1e6)), int(opt.get('--workers', 1))))
    if a[:1] == ['signed'] and len(a) > 1:
        n = 0
        for o in a[1:]:
            for x in signed(o): n += 1; print('%s: %s: %s' % (os.path.basename(o), *x))
        print('harden_arm: %d objects, %d places' % (len(a) - 1, n)); sys.exit(int(n > 0))
    if a == ['controls']: sys.exit(controls())
    print(__doc__); sys.exit(2)
