"""The checks of a copy (HARDENED_USERCOPY, FORTIFY_SOURCE) that a unit's Rust object makes and gcc's object of it does not, and the other way round: a check too many can stop a
kernel on a good copy, one too few is silent. And the tables the kernel walks (boot parameters, initcalls, exported names, module parameters): each object's part of one must have gcc's size and alignment, or the walk leaves
the entries' step. bin/ladder's (batch, checks)."""
import collections, hashlib, re, subprocess

ASK = '__check_object_size'

NAMES = re.compile(r'__check_object_size|__copy_overflow|_*fortify_panic|__fortify_report')


def own(f):
    """A function's name without rustc's mangling around it, where it has one."""
    if f.startswith('_R'):
        for m in re.finditer(r'(?=([1-9]\d*)_?([A-Za-z_]\w*)$)', f):
            if len(m[2]) == int(m[1]) or '_' + m[2] == f[-int(m[1]):]: return f[-int(m[1]):]
    return f


def plain(f):
    """A function's name as the C writes it: without gcc's suffixes too."""
    return re.sub(r'\.(cold|constprop|isra|part|llvm)\b.*', '', own(f))


def calls(o):
    """{function: ({a check it calls}, {a function of this object it calls or jumps to}, whether it asks __check_object_size about a size that is a number,
    how many places of it call each function of this object, and ASK)} of the object O."""
    at, sec, f, size, pushed, got, late = {}, '', None, False, False, {}, []
    shown, jumps = None, False
    for l in subprocess.run(['objdump', '-dr', '--no-show-raw-insn', o], capture_output=True, text=True, check=True).stdout.splitlines() + ['']:
        if shown and not re.search(r'R_X86_64_', l): got[shown[0]][1].add(shown[1]); got[shown[0]][3][shown[1]] += 1; shown = None
        if m := re.match(r'Disassembly of section (.+):$', l): sec = m[1]; continue
        if m := re.match(r'([0-9a-f]+) <(.+)>:$', l):
            f, size, pushed = plain(m[2]), False, False
            at[sec, int(m[1], 16)] = f; got.setdefault(f, (set(), set(), [], collections.Counter())); continue
        if f is None: continue
        if m := re.search(r'\tR_X86_64_(\w+)\s+([^\s+-]+)(?:([+-])0x([0-9a-f]+))?$', l) or re.search(r':\s*R_X86_64_(\w+)\s+([^\s+-]+)(?:([+-])0x([0-9a-f]+))?$', l):
            x, off = m[2], int((m[3] or '+') + (m[4] or '0'), 16)
            shown = None                                      # (a relocated call's own bytes name the next instruction, at a function's end the next function)
            if NAMES.fullmatch(x):
                got[f][0].add(x)
                if x == ASK: got[f][3][x] += 1
                if x == ASK and size: got[f][2].append(x)
            elif jumps and m[1] in ('PLT32', 'PC32', 'GOTPCREL', 'GOTPCRELX', 'REX_GOTPCRELX'): late.append((f, x, off + 4 if m[1] in ('PLT32', 'PC32') else off))
            continue
        x = l.split('\t')[-1].split(' #')[0].strip()
        jumps = bool(re.match(r'(call|j\w+)\s', x))
        if m := re.match(r'(?:call|j\w+)\s+[0-9a-f]+ <([^>+]+)(\+0x[0-9a-f]+)?>', x):
            if m[2] is None: shown = (f, plain(m[1]))
        if re.match(r'pop\w*\s+%rsi$', x): size = pushed
        elif re.search(r'[\s,]%(rsi|esi|si|sil)$', x) and not re.match(r'(cmp|test|push|call|jmp|nop)', x): size = bool(re.match(r'mov[lq]?(abs)?\s+\$0x[0-9a-f]+,%[er]si$', x))
        pushed = bool(re.match(r'push\w*\s+\$', x))
    for f, x, off in late: g = at.get((x, off), plain(x)); got[f][1].add(g); got[f][3][g] += 1
    return {f: (c, {g for g in to if g in got and g != f}, bool(n), k) for f, (c, to, n, k) in got.items()}


def reach(d, f):
    """The checks F makes itself or through functions of its own object."""
    seen, todo, r = {f}, [f], set()
    while todo:
        c, to, *_ = d[todo.pop()]
        r |= c; todo += to - seen; seen |= to
    return r


def asked(d, f, other, above=()):
    """At how many places F asks __check_object_size: its own, and for each of its calls of a function that the object OTHER has not, which may stand inlined there, that one's."""
    return d[f][3][ASK] + sum(n * asked(d, g, other, above + (f,)) for g, n in d[f][3].items() if g in d[f][1] and g not in other and g not in above)


def compared(ref, o):
    """[(function, check, 'constant' | 'asked' | 'more' | 'fewer')] of gcc's object REF and the Rust's O. `constant`: __check_object_size of a size that is a number, which C exempts; `asked`: that too, but
    gcc's object asks it at as many places of the same function or more, itself or in functions of its own that the Rust has inlined, where the number is an argument (`asked`). `more`, `fewer`: a
    function both objects have makes the check, itself or through its object's functions, in one of them alone; it is named where no function it calls is named for the same."""
    a, b = calls(ref), calls(o)
    both = sorted(set(a) & set(b))
    ra, rb = ({f: reach(d, f) for f in both} for d in (a, b))
    r = [(f, ASK, 'asked' if f in a and asked(b, f, a) <= asked(a, f, b) else 'constant') for f in sorted(b) if b[f][2]]
    for word, x, y, d in (('more', rb, ra, b), ('fewer', ra, rb, a)):
        for f in both:
            for n in sorted(x[f] - y[f]):
                if not any(g in x and n in x[g] - y[g] for g in d[f][1]): r.append((f, n, word))
    return r


FORTIFIED = 'strnlen strlen strscpy strlcat strcat strncat memset memcpy memmove memscan memcmp memchr memchr_inv kmemdup strcpy'.split()       # (include/linux/fortify-string.h's order)


def fortified(o):
    """{(check, 'read' | 'write') or ('field', the field and its place): the functions of object O that make it}: each place that calls __fortify_panic, by the number it hands
    over, each place that calls __copy_overflow (a copy to or from a user of more than the object has: it warns, and the copy is not made), and each warning that a copy runs past its field."""
    r, at, last = {}, '', None
    for l in subprocess.run(['objdump', '-dr', '--no-show-raw-insn', o], capture_output=True, text=True, check=True).stdout.splitlines():
        if m := re.match(r'[0-9a-f]+ <(.+)>:$', l): at, last = plain(m[1]), None
        elif re.search(r'R_X86_64_\w+\s+__fortify_panic\b', l):
            k = (FORTIFIED[last >> 1] if last >> 1 < len(FORTIFIED) else str(last), ('read', 'write')[last & 1]) if last is not None else ('?', '?')
            r.setdefault(k, []).append(at)
        elif re.search(r'R_X86_64_\w+\s+__copy_overflow\b', l): r.setdefault(('user copy', 'size'), []).append(at)
        elif re.search(r'\txor\s+%edi,%edi', l): last = 0
        elif m := re.search(r'\tmov\s+\$0x([0-9a-f]+),%edi$', l): last = int(m[1], 16)
        elif re.search(r',%[er]?di[l]?$', l): last = None
    # (the warning's text names the field by its expression in the kernel's source: here by the first 8 digits of its SHA-256, for two may stand on one line)
    for x, at in set(re.findall(rb'field "([^\0]{1,200}?)" at ([^\0]{1,120}?:\d+)', open(o, 'rb').read())): r['field', '%s at %s' % (hashlib.sha256(x).hexdigest()[:8], at.decode())] = ['-']
    return r


def fewer(ref, o):
    """[(gcc's functions, check, at how many places in gcc's object REF, in the Rust's O)] of the run-time checks of a size that O makes at fewer places: one may be lost, or proved,
    or stand once for two (plan/checks-less.tsv has what was read). The check of a copy to or from a program, against the size of the kernel's object (__copy_overflow), is
    counted by the function that both have and that makes it in gcc's alone (`compared`): 1 and 0."""
    a, b = fortified(ref), fortified(o)
    own = [(f, n, 1, 0) for f, n, w in compared(ref, o) if w == 'fewer' and n == '__copy_overflow']
    # (a function's own row says its loss: the class's row beside it stands only for what these leave)
    less = {k: len(f) - len(b.get(k, ())) - (len(own) if k == ('user copy', 'size') else 0) for k, f in a.items()}
    return own + [(' '.join(sorted(set(f))), ' '.join(k), len(f), len(b.get(k, ()))) for k, f in sorted(a.items()) if less[k] > 0]


def ways(o):
    """{check: by how many ways object O comes to a call of __fortify_panic, or __copy_overflow, for it}: the conditional branches that lead to it, straight or over jumps, and running into it from before. A compiler may let several
    checks share one call; `fortified` counts the calls, this the checks. One check of two conditions can count twice, so this helps the reader of a row (bin/ladder's `not read`) and decides nothing."""
    ins, sec, sym, last = {}, '', {}, None
    for l in subprocess.run(['objdump', '-t', o], capture_output=True, text=True, check=True).stdout.splitlines():
        if m := re.match(r'([0-9a-f]{16}) .{7} (\S+)\t[0-9a-f]+ (?:\.\w+ )?(\S+)$', l): sym[m[3]] = m[2], int(m[1], 16)
    for l in subprocess.run(['objdump', '-dr', '--no-show-raw-insn', o], capture_output=True, text=True, check=True).stdout.splitlines():
        if m := re.match(r'Disassembly of section (.+):$', l): sec = m[1]; ins[sec] = []
        elif last and (m := re.search(r'R_X86_64_\w+\s+([^\s+-]+)(?:([+-])0x([0-9a-f]+))?$', l)): last[2] = m[1], int((m[2] or '+') + (m[3] or '0'), 16)
        elif m := re.match(r'\s*([0-9a-f]+):\t(.+)$', l): last = [int(m[1], 16), re.sub(r'^(cs|ds|notrack|bnd) ', '', m[2].split(' #')[0].strip()), None]; ins[sec].append(last)
    at, into = {(s, x[0]): n for s, v in ins.items() for n, x in enumerate(v)}, collections.defaultdict(list)
    for s, v in ins.items():
        for n, (_, x, r) in enumerate(v):
            if not x.startswith('j'): continue
            to = (sym.get(r[0], (r[0], 0)) if r else None); to = (to[0], to[1] + r[1] + 4) if r else (s, int(m[1], 16)) if (m := re.match(r'j\w+\s+([0-9a-f]+)\b', x)) else None
            if to in at: into[to[0], at[to]].append((s, n))
    number = lambda x: 0 if re.match(r'xor\s+%edi,%edi$', x) else int(m[1], 16) if (m := re.match(r'mov\s+\$0x([0-9a-f]+),%edi$', x)) else None
    got, r = [], collections.Counter()
    def back(s, n, k, seen):
        while True:
            for y in into[s, n]:
                if not ins[y[0]][y[1]][1].startswith('jmp'): got.append((k, y))
                elif y not in seen: seen.add(y); back(*y, k, seen)
            n -= 1
            if n < 0: return
            x, to = ins[s][n][1], str((ins[s][n][2] or ('',))[0])
            if re.match(r'(jmp|ret|ud2|int3)', x) or re.search('panic|__stack_chk_fail', to): return
            if x[0] == 'j' or x.startswith('call'): got.append((k, (s, n))); return
            if k is None: k = number(x)
    for s, v in ins.items():
        for n, (_, x, to) in enumerate(v):
            if x.startswith('call') and to and to[0] == '__fortify_panic': back(s, n, None, set())
            elif to and to[0] == '__copy_overflow':                                  # (which returns: it may be a function's last, by a jump or by the branch itself)
                if x.startswith(('call', 'jmp')): back(s, n, -1, set())
                elif x[0] == 'j': got.append((-1, (s, n)))
    for k, (s, n) in got:
        if k == -1: r['user copy size'] += 1; continue
        while k is None and n >= 0: k = number(ins[s][n][1]); n -= 1            # (the number set before the branch)
        r['%s %s' % (FORTIFIED[k >> 1] if k >> 1 < len(FORTIFIED) else k, ('read', 'write')[k & 1]) if k is not None else '? ?'] += 1
    return r


def too_many(rows): return sorted({f for f, n, w in rows if n == ASK and w not in ('fewer', 'asked')})


# sections of code and data at large, and what is not in the image (.init.scratch is one unit's room to work in, no table: the link lays it at a multiple of 2 MiB, whatever the object asks, arch/x86/kernel/vmlinux.lds.S)
LARGE = re.compile(r'\.(text|rodata|data|bss|init\.(text|data|rodata|scratch)|exit\.(text|data)|debug|orc|note|noinstr|sched\.text|spinlock\.text|cpuidle|irqentry|softirqentry|ref\.|kprobes|head|entry|meminit|discard|no_trim_symbol|export_symbol|eh_frame|comment|llvm)')
# tables with an entry for a place in the code, so with as many as the compiler made, or whose entries are found by pointers: their alignment alone is held
BY_CODE = re.compile(r'\.altinstr\w*|__(bug_table|jump_table|ex_table|patchable_function_entries|mcount_loc)|\.(smp_locks|(return|retpoline|call|static_call)_sites|ibt_endbr_seal)|runtime_(ptr|shift)_\w+|__tracepoint\w*')


def sections(o):
    """{section: [size, alignment]} of what object O loads, sections of one name put end to end."""
    r = {}
    for l in subprocess.run(['readelf', '-SW', o], capture_output=True, text=True, check=True).stdout.splitlines():
        m = re.match(r'\s*\[\s*\d+\]\s+(\S+)\s+(?:PROGBITS|NOBITS|NOTE)\s+[0-9a-f]+ [0-9a-f]+ ([0-9a-f]+) \S+\s+([A-Za-z]*)\s+\d+\s+\d+\s+(\d+)', l)
        if not m or 'A' not in m[3]: continue
        a, size, al = r.setdefault(m[1], [0, 1]), int(m[2], 16), max(1, int(m[4]))
        a[0], a[1] = -(-a[0] // al) * al + size, max(a[1], al)
    return r


def tables(ref, o):
    """[(section, gcc's size and alignment, the Rust's)] where the two objects' parts of a walked table are not of one shape; of one with an entry a place in the code, where the Rust's is aligned higher."""
    a, b, r = sections(ref), sections(o), []
    for n in sorted(set(a) | set(b)):
        if LARGE.match(n): continue
        x, y = a.get(n), b.get(n)
        if (x and y and y[1] > x[1]) if BY_CODE.fullmatch(n) else x != y: r.append((n, '%d by %d' % tuple(x) if x else '-', '%d by %d' % tuple(y) if y else '-'))
    return r


def higher(ref, o):
    """[(section, gcc's alignment, the Rust's)] of the data that the Rust aligns higher than gcc does, and higher than a line of the cache: a variable that
    its C aligns lower than its type, which a static in Rust can't be. It moves what stands behind it, by pages where the type asks for some."""
    a = sections(ref)
    return [(n, a[n][1], y) for n, (_, y) in sorted(sections(o).items()) if n in a and LARGE.match(n) and '.text' not in n and y > max(a[n][1], 64)]


# code that must not leave its section but where the C says so (objtool --noinstr reads the C's own places)
APART = re.compile(r'\.(noinstr|entry|cpuidle)\.text\b')
# core's panics, which never come back: the kernel stops there, wherever they stand (let pass, not ruled; the driver tells each)
PANIC = re.compile(r'_RNv\w*_4core(9panicking|6option\d+(unwrap|expect)_failed|6result\d+unwrap_failed)\w*')


def of_c(f):
    """Whether the function F of an object is one that the C has: a name of C's, or rustc's of a function at the crate's top that c2r didn't add."""
    if not f.startswith('_R'): return True
    m = re.fullmatch(r'_RNvC(?:s[0-9A-Za-z]*_)?([1-9]\d*)_?(\w+)', f)
    if not m: return False
    n = own(f)
    return m[2][int(m[1]):].endswith(n) and re.fullmatch(r'\d+_?', m[2][int(m[1]):-len(n)]) is not None and not n.startswith('c2r_')


def leaving(o):
    """[(section, the function there, what it calls or names, where that stands)], one for each place in the code of the sections APART in object O, of the functions that the C doesn't have (a closure, a helper
    of c2r's, one of core's) in another section or another object."""
    def out(a): return subprocess.run(['readelf', '-W', a, o], capture_output=True, text=True, check=True).stdout.splitlines()
    s = {m[1]: m[2] for m in (re.match(r'\s*\[\s*(\d+)\]\s+(\S+)', l) for l in out('-S')) if m}
    if not any(APART.match(n) for n in s.values()): return []
    home, at, f, r, data = {}, {}, '', [], set()
    for l in out('-s'):
        p = l.split()
        if len(p) == 8 and p[3] == 'OBJECT' and p[6] in s: data.add(p[7])    # (a constant that the code reads, `verw NAME(%rip)`: nothing runs there)
        if len(p) == 8 and p[3] in ('FUNC', 'NOTYPE') and p[6] in s: home[p[7]] = s[p[6]]; at.setdefault((s[p[6]], int(p[1], 16)), p[7])
    for l in out('-r'):
        if m := re.match(r"Relocation section '\.rela(.+?)' at", l): f = m[1]; continue
        m = re.match(r'([0-9a-f]+)\s+[0-9a-f]+\s+R_X86_64_(\w+)\s+[0-9a-f]+\s+(\S+)(?: ([+-]) ([0-9a-f]+))?$', l)
        if not m or not APART.match(f): continue
        n, d = m[3], int((m[4] or '+') + (m[5] or '0'), 16) + (4 if m[2] in ('PLT32', 'PC32') else 0)
        if n in s.values(): n = at.get((n, d), n)                # (by its section and the place in it)
        if not of_c(n) and n not in data and home.get(n) != f:
            k = max((a for g, a in at if g == f and a <= int(m[1], 16)), default=None)
            r.append((f, own(at[f, k]) if k is not None else '?', n, home.get(n, 'another object')))
    return r


def outside(o):
    """[(section, what is called from it, where that stands)] of leaving(O) without core's panics: the translation took it out of a section that nothing may leave."""
    return sorted({(f, n, w) for f, _, n, w in leaving(o) if not PANIC.fullmatch(n)})


def panics(o):
    """{(the function, core's panic it calls): at how many places} of the code of the sections APART in object O: let pass, for the kernel ends there, and told."""
    return collections.Counter((g, own(n)) for _, g, n, _ in leaving(o) if PANIC.fullmatch(n))
