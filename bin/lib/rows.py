"""The rows of an object's tables (static branches, alternatives, faults' ways out, BUG and WARN, static calls, annotations, and every table the linker gathers) that the Rust's object lacks
beside gcc's, by function and by what the row says. A row that an asm statement writes is lost without a word when the C asks `__builtin_constant_p` before it and is answered 0.

  rows.py LIST OUT        LIST: a unit, gcc's object, the Rust's, a line each, between tabs; OUT: a row a difference; the counts by table
  rows.py --one REF O     the same of two objects, to the standard output
  rows.py --all O         every row of an object: table, function, what it says
  rows.py --record ROWS TEXTS OUT  ROWS (what the first form wrote) as the record is kept, each row that the Rust lacks asked of its text; TEXTS: a unit and its Rust's file, a line each
  rows.py --unread RECORD PLAN BUGS  the rows of RECORD that a program doesn't explain and no line of PLAN (plan/rows.tsv) or BUGS (plan/bugs-less.tsv) names: status 1
  rows.py --outline LIST  the units whose Rust's object calls the long way of bitmap_weight, and gcc's doesn't
  rows.py --controls LIST copies of an object of LIST with a row taken out, a key exchanged, a branch's kind, an exception's type and a feature changed: each must be told; an empty and an odd list
                          must fail

A row stands in the function that its first relocation points into. gcc and LLVM fold functions into their callers differently, so a function is compared with all it calls in its unit, each call
counted: what F has is its own rows and, for each place that calls G, what G has. Of a chain that lacks the same row only the lowest function is told.
OUT: unit, table, what the row says, `lost` (the Rust has it at no place of the unit) | `gone` (this function has none, another has) | `fewer` (in this function) | `alone` (gcc has it at no place of the unit) | `more`, function, gcc's, the Rust's, and
at how many places of the whole unit each. Objects of x86-64 and of arm64 (whose alternatives say a capability, whose calls a word). Python's standard library alone; run with -I."""
import bisect, collections, os, re, struct, subprocess, sys, tempfile
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bugs, tables_in_order

STEP = {'__jump_table': 16, '.altinstructions': 14, '__ex_table': 12, '__bug_table': 16, '.discard.annotate_insn': 8, '.discard.annotate_data': 8, '.discard.unwind_hints': 12, '.discard.ibt_endbr_noseal': 8,
        '.discard.addressable': 8, '.discard.func_stack_frame_non_standard': 8, '__patchable_function_entries': 8, '__tracepoints_ptrs': 4, '_kprobe_blacklist': 8, '__param': 40, '.init.setup': 24,
        '_ftrace_events': 8, '_ftrace_eval_map': 8, '__syscalls_metadata': 8, '__bpf_raw_tp_map': 32, '__tracepoint_str': 8, '__earlycon_table': 152, '__modver': 72, '.static_call_tramp_key': 8,
        '.apicdrivers': 8, '.x86_cpu_dev.init': 8, '__governor_thermal_table': 8, '.lsm_info.init': 112, '.early_lsm_info.init': 112, '.con_initcall.init': 4}
ENTRY = '__patchable_function_entries'                                                                # ftrace's: one a function, never its callers'
CALL = 'calls of __SCT__'                                                                          # what objtool makes .static_call_sites of, over vmlinux.o
A64 = {'.altinstructions': 12, '__bug_table': 12, '__kvm_ex_table': 8}                             # arm64's rows of another size
HEAD = re.compile(r'feature \S+( flags \w+)?|cap \d+')                                              # an alternative without what it calls or who patches it
CALLS64 = {282, 283}                                                                               # R_AARCH64_JUMP26, CALL26
PROBE = re.compile(r'__\w+_(of_table(_end)?|acpi_probe_table)$')                                  # what the early probes walk: a row's own bytes say which device
REL = {2, 4}                                                                                       # R_X86_64_PC32, PLT32


def step(n):
    if n in STEP: return STEP[n]
    if re.match(r'\.initcall\w*\.init$|runtime_(ptr|shift|mask)_', n): return 4
    if n.startswith('.pci_fixup'): return 16
    if PROBE.match(n): return 200 if '_of_table' in n else 32                                          # of_device_id; acpi_probe_entry


def size(e, n):
    """The bytes of a row of the table N in the object E"""
    return e.a64 and A64.get(n) or step(n)


class Obj(bugs.Elf):
    def __init__(s, path):
        super().__init__(path); s.path, s.lines = path, {}; s.a64 = struct.unpack_from('<H', s.b, 18)[0] == 183
        s.starts = {k: [f[0] for f in v] for k, v in s.funs.items()}
        s.at0 = {k: set(v) for k, v in s.starts.items()}
        s.named = collections.defaultdict(list)                                                    # section -> [(offset, size, name)] of all that has a name
        for nm, ty, shn, v, sz in s.syms:
            if ty in (0, 1, 2, 10) and nm and not nm.startswith(('.L', '$', '__pfx_', '__cfi_')) and 0 < shn < 0xff00: s.named[shn].append((v, sz, nm))
        for v in s.named.values(): v.sort()
        s.nstart = {k: [x[0] for x in v] for k, v in s.named.items()}
        s.r = {i: {o: (t, y, a) for o, t, y, a in v} for i, v in s.rel.items()}

    def place(s, y, a):
        """(section, offset) of what a relocation's symbol and addend mean; the section 0: another unit's"""
        _, _, shn, v, _ = s.syms[y]; return (shn if shn < 0xff00 else 0), v + a

    def func(s, shn, off):
        """The function (its own name in the object) at a place, C's `.cold` part with its function"""
        v = s.funs.get(shn)
        if not v: return None
        k = bisect.bisect_right(s.starts[shn], off) - 1
        while k >= 0 and v[k][0] == off - 0 and v[k][1] == 0 and k + 1 < len(v) and v[k + 1][0] == off: k += 1
        if k < 0 or v[k][1] and off > v[k][0] + v[k][1]: return None
        while k and v[k - 1][0] == v[k][0] and v[k - 1][1]: k -= 1
        return re.sub(r'\.cold(\.\d+)?$', '', v[k][2])

    def after(s, shn, off):
        """The function whose entry follows a place: ftrace's row names the first of the no-ops before it"""
        v = s.starts.get(shn, ()); k = bisect.bisect_left(v, off); return re.sub(r'\.cold(\.\d+)?$', '', s.funs[shn][k][2]) if k < len(v) and v[k] - off <= 64 else None

    def what(s, y, a):
        """What a place is, in words that both compilers' objects share: a string by its text, a debugging line by its function, file and line, a thing with a name by the C's name"""
        nm, ty, shn, v, _ = s.syms[y]
        if not 0 < shn < 0xff00: return own(nm) + ('+%d' % a if a else '')
        off, x = v + a, s.sec[shn]
        if x[0] == '__dyndbg':
            z = 56; b = off - off % z; r = s.r.get(shn, {}); q = [s.text(r[o]) for o in range(b, b + z, 8) if o in r]
            return 'debug line %s:%d%s' % (' '.join(map(str, q[1:3])), struct.unpack_from('<I', s.b, x[4] + b + 32)[0] & 0x3ffff, '+%d' % (off % z)) if len(q) > 2 else '__dyndbg?'
        w = s.named.get(shn, ()); k = bisect.bisect_right(s.nstart.get(shn, ()), off) - 1
        if x[2] & 0x20 or x[0] == '__tracepoints_strings' or k >= 0 and re.match(r'_R.*c2r_str_\d+|c2r_str_\d+|__func__|__FUNCTION__', w[k][2]) and off < w[k][0] + w[k][1]: return repr(s.at(x[4] + off))[:100]
        while k >= 0:
            if off < w[k][0] + w[k][1] or off == w[k][0]: return own(w[k][2]) + ('+%d' % (off - w[k][0]) if off != w[k][0] else '')
            if w[k][0] < off - 65536: break
            k -= 1
        t = s.at(x[4] + off) if x[0].startswith('.rodata') else ''                                # (a string whose name a tool has taken away, as naming does before the link)
        if t and t.isprintable(): return repr(t)[:100]
        return re.sub(r'(\.rodata|\.text|\.data|\.bss)\..*', r'\1', x[0]) + '?'

    def text(s, r):
        shn, off = s.place(r[1], r[2]); return s.at(s.sec[shn][4] + off) if shn else '?'

    def rows(s):
        """[(table, function or None, what it says)]"""
        out = []
        for i, x in enumerate(s.sec):
            z = size(s, x[0])
            if not z or x[1] in (4, 8) or not x[5]: continue
            if x[5] % z: raise ValueError('%s is no table of %d' % (x[0], z))
            r = s.r.get(i, {}); n = x[0]
            for k in range(0, x[5], z):
                b = x[4] + k; f, w = None, None
                if k in r: f = s.after(*s.place(*r[k][1:])) if n == '__patchable_function_entries' else s.func(*s.place(*r[k][1:]))
                if f and f.startswith('__SCT__'): f = '-'                                          # (a trampoline's own rows: no function's)
                if n == '__jump_table':
                    _, y, a = r[k + 8]; w = '%s %s' % (s.what(y, a & ~3 if a >= 0 else a - (a & 3)), a & 3)
                    # (relative to the row itself: PC64 at the place of the key, its two low bits the kind of the branch)
                elif s.a64 and n == '.altinstructions':
                    c, = struct.unpack_from('<H', s.b, b + 8); w = 'cap %d' % (c & 32767) + (' by ' + s.what(*r[k + 4][1:]) if c >> 15 else '')
                elif s.a64 and n in ('__ex_table', '__kvm_ex_table'):                               # (its data name registers, which are the compiler's to choose)
                    w = 'type %d' % struct.unpack_from('<H', s.b, b + 8)[0] if z == 12 else '-'
                elif s.a64 and n == '__bug_table':
                    w = '%s:%d %x' % (re.sub(r'^(\./|(\.\./)+)', '', s.text(r[k + 4])) if k + 4 in r else '-', *struct.unpack_from('<HH', s.b, b + 8))
                elif n == '.altinstructions':
                    ft, l, m = struct.unpack_from('<IBB', s.b, b + 8); w = 'feature %d*32+%d%s' % ((ft & 0xffff) >> 5, ft & 31, ' flags %x' % (ft >> 16) if ft >> 16 else '')
                    if m and k + 4 in r:
                        q, o = s.place(*r[k + 4][1:]); c = [own(s.syms[y][0]) for p, (t, y, a) in s.r.get(q, {}).items() if o < p < o + m and t in REL and s.syms[y][0] and s.b[s.sec[q][4] + p - 1] in (0xe8, 0xe9)]
                        if c: w += ' ' + ' '.join(re.sub(r'(thunk\w*?)_r\w+$', r'\1', v) for v in c)
                elif n == '__ex_table':
                    d, = struct.unpack_from('<I', s.b, b + 8); w = 'type %d flags %x imm %d' % (d & 255, d >> 12 & 15, d >> 16)
                elif n == '__bug_table':
                    ln, fl = struct.unpack_from('<HH', s.b, b + 12); w = '%s:%d %x' % (re.sub(r'^(\./|(\.\./)+)', '', s.text(r[k + 8])) if k + 8 in r else '-', ln, fl)
                elif n.startswith('.discard.annotate_'):
                    w = 'type %d' % struct.unpack_from('<I', s.b, b + 4)[0]
                    if f is None and k in r: w += ' in ' + base(s.sec[s.place(*r[k][1:])[0]][0])
                elif n.startswith('runtime_') or n == '.discard.unwind_hints': w = '-'
                elif n == '__patchable_function_entries': w = '-'
                else:
                    w = ' '.join(s.what(*r[o][1:]) for o in range(k, k + z, 4) if o in r) or s.b[b:b + z].hex(); f = '-'
                    if PROBE.match(n): w += ' ' + repr(b''.join(b'' if o in r else s.b[b + o - k:b + o - k + 8] for o in range(k, k + z, 8)).strip(b'\0').replace(b'\0\0', b''))[1:]
                out.append((n, f, w))
        for i, r in s.rel.items():
            if i < len(s.sec) and s.sec[i][2] & 4:
                for o, t, y, a in r:
                    if t in (CALLS64 if s.a64 else REL) and s.syms[y][0].startswith('__SCT__'): out.append((CALL, s.func(i, o), s.syms[y][0][7:]))
        return out

    def begins(s, i):
        """Where the instructions of a section begin, by objdump"""
        if i not in s.lines:
            t = subprocess.run(['objdump', '-d', '-w', '--no-show-raw-insn', '-j', s.sec[i][0], s.path], capture_output=True, text=True, check=True).stdout
            s.lines[i] = {int(m[1], 16) for m in re.finditer(r'(?m)^ *([0-9a-f]+):\t', t)}
        return s.lines[i]

    def calls64(s, g, d):
        """arm64's: an instruction is a word, a `bl` or `b` has its distance in it or a relocation, an address is taken by an `adrp` or `adr`"""
        for i, x in enumerate(s.sec):
            if x[1] != 1 or not x[2] & 4 or not x[5]: continue
            r = s.r.get(i, {}); at = s.at0.get(i, set()); m = sorted((v, nm[1]) for nm, _, shn, v, _ in s.syms if shn == i and nm[:2] in ('$x', '$d')); code = [v for v, _ in m]
            for o, (t, y, a) in r.items():
                e = g if t in CALLS64 else d if t in (274, 275) else None
                if e is None: continue
                q, p = s.place(y, a)
                if q in s.at0 and p in s.at0[q] and (h := s.func(q, p)) and (f := s.func(i, o)) and h != f: e[f][h] += 1
            for k, (w,) in enumerate(struct.iter_unpack('<I', s.b[x[4]:x[4] + x[5] - x[5] % 4])):
                if w >> 26 & 31 != 5 or 4 * k in r: continue
                p = 4 * k + ((w & 0x3ffffff ^ 0x2000000) - 0x2000000) * 4
                if p in at and (not m or m[max(0, bisect.bisect_right(code, 4 * k) - 1)][1] == 'x') and (f := s.func(i, 4 * k)) and (h := s.func(i, p)) != f: g[f][h] += 1

    def calls(s):
        """{function: Counter of the functions of this object that it calls or jumps to}, and the same with those whose address it takes"""
        g, d = collections.defaultdict(collections.Counter), collections.defaultdict(collections.Counter)
        if s.a64: s.calls64(g, d)
        for i, x in enumerate(s.sec):
            if s.a64 or x[1] != 1 or not x[2] & 4 or not x[5]: continue
            b = s.b[x[4]:x[4] + x[5]]; r = s.r.get(i, {}); st = {f[0]: f[2] for f in s.funs.get(i, ())}
            for o, (t, y, a) in r.items():
                if t in REL and o and (b[o - 1] in (0xe8, 0xe9) or o > 1 and b[o - 2] == 15 and b[o - 1] >> 4 == 8):
                    q, p = s.place(y, a + 4)
                    if q in s.at0 and (h := s.func(q, p)) and (f := s.func(i, o)) and h != f and p in s.at0[q]: g[f][h] += 1
                elif t in (10, 11) or t in REL and o > 2 and b[o - 2] == 0x8d:                       # R_X86_64_32, 32S, or a lea: the function's address, handed to one that calls it (one compiler
                    q, p = s.place(y, a + (4 if t in REL else 0))                                    # folds the two, the other doesn't)
                    if q in s.at0 and p in s.at0[q] and (h := s.func(q, p)) and (f := s.func(i, o)) and h != f: d[f][h] += 1
            for m in re.finditer(rb'\xeb', b):                                                       # (a short jump, if an instruction begins there: a byte of another often looks like one)
                o = m.end(); p = o + 1 + struct.unpack_from('<b', b, o)[0] if o < len(b) else -1
                if p in st and (f := s.func(i, m.start())) and (h := s.func(i, p)) != f and m.start() in s.begins(i): g[f][h] += 1
            for m in re.finditer(rb'[\xe8\xe9]|\x0f[\x80-\x8f]', b):                                  # (to a place of the same section the assembler leaves no relocation; a wrong hit would have to
                o = m.end()                                                                          # begin an instruction and meet the very beginning of a function)
                if o + 4 > len(b) or any(k in r for k in range(o, o + 4)): continue
                p = o + 4 + struct.unpack_from('<i', b, o)[0]
                if p in st and (f := s.func(i, o)) and (h := s.func(i, p)) != f and m.start() in s.begins(i): g[f][h] += 1
        for c in *g.values(), *d.values(): c.pop('__stack_chk_fail', None)                          # (which functions have a guard, gcc and rustc choose by rules of their own)
        return g, {f: g.get(f, collections.Counter()) + d.get(f, collections.Counter()) for f in set(g) | set(d)}


def base(n): return re.sub(r'^(\.(?:init\.|exit\.|ref\.)?(?:text|rodata|data|bss)).*', r'\1', n)


def own(n):
    """The C's name of a thing, of gcc's and of rustc's object"""
    n = tables_in_order.plain(n)
    if n.startswith('_R'): n = bugs.plain(n)
    n = re.sub(r'__\d+x$', '', n)                                                                # (c2r's mark on the second static of a name in one function)
    n = re.sub(r'^__UNIQUE_ID_(\w*?)_?\d+$', r'__UNIQUE_ID_\1', n)
    return re.sub(r'(\.(\d+|cold|constprop|isra|part|llvm))+$', '', n)


def spread(rows, g):
    """{function: Counter{(table, what)}} with what is called, each call counted"""
    mine = collections.defaultdict(collections.Counter)
    for t, f, w in rows: mine[f][t, w] += t != '__patchable_function_entries'
    up, low, no, on, st, of = {}, {}, [0], set(), [], {}                                              # (functions that call each other in a ring count as one: Tarjan's components)
    def ring(f):
        up[f] = low[f] = no[0]; no[0] += 1; st.append(f); on.add(f)
        for h in g.get(f, ()):
            if h not in up: ring(h); low[f] = min(low[f], low[h])
            elif h in on: low[f] = min(low[f], up[h])
        if low[f] == up[f]:
            m = []
            while True:
                h = st.pop(); on.discard(h); m.append(h)
                if h == f: break
            c = collections.Counter()
            for h in m: c.update(mine.get(h, {}))
            for h in m:
                for q, n in g.get(h, {}).items():
                    if q not in m:
                        for k, v in of[q].items(): c[k] += min(n * v, 1 << 30)
            for h in m: of[h] = c
    sys.setrecursionlimit(20000)
    def go(f):
        if f not in of: ring(f)
        return of[f]
    return go


class Text:
    """The Rust's text of a unit: which tables' rows its functions' asm statements write"""
    def __init__(s, path):
        t = open(path, encoding='utf-8', errors='replace').read(); s.body, s.strs, s.debug, s.memo = {}, {}, {}, {}
        f = None
        for l in t.split('\n'):
            if m := re.match(r'(?:pub )?(?:const )?(?:unsafe )?(?:extern "C" )?fn (?:r#)?(\w+)', l): f = m[1]; s.body[f] = [l[m.end():]]
            elif f is None: continue
            elif l[:1] == '}': f = None
            else: s.body[f].append(l)
        s.body = {k: '\n'.join(v) for k, v in s.body.items()}
        for i in re.findall(r'(?m)^core::arch::global_asm!\((.*?)\);$', t):                          # c2r's entry in assembly, an item of its own: it names the function behind it
            for n in re.findall(r'"\\"(\w+)\\":"', i): s.body.setdefault(n, i)
        for m in re.finditer(r'(?sm)^static (?:mut )?(\w+): \[\s*u8;\s*\d+\s*\] = \*b"((?:[^"\\]|\\.)*)"', t): s.strs[m[1]] = re.sub(r'\\0$', '', m[2])
        for n, b in re.findall(r'(?ms)^static mut (\w+): _ddebug = _ddebug \{(.*?)\};$', t):
            x = [re.search(r'\b%s: (?:&raw (?:const|mut) (\w+)|c"([^"]*)")' % k, b) for k in ('function', 'filename')]; y = re.search(r'c2r_bf_0: \[\s*(\d+),\s*(\d+),\s*(\d+)', b)
            if all(x) and y: s.debug[n] = 'debug line %s %s:%d' % (*(s.strs.get(v[1], '?') if v[1] else v[2] for v in x), int(y[1]) | int(y[2]) << 8 | (int(y[3]) & 3) << 16)

    def own(s, f):
        if f in s.memo: return s.memo[f]
        b, c = s.body[f], collections.Counter()
        for l in re.findall(r'(?s)asm!\((.*?options\([^)]*\))', b) + [b]:
            if l is not b:
                sy = dict(re.findall(r'(\w+) = sym (\w+)', l)); name = lambda x: sy.get(x.strip('{}'), x)
                for k, off in re.findall(r'\.quad(?:\\t|\s)+(\{\w+\}|\w+)\s*(\+\d+)?', l) if '__jump_table' in l else ():
                    k = name(k); c['__jump_table', s.debug.get(k, own(k)) + (off if off != '+0' else '')] += 1
                fs, rs = re.findall(r'\.4byte ([^\\]*)\\n', l), re.findall(r'\\n774:\\n(.*?)\\n775:', l)
                for i, e in enumerate(fs):
                    a, w = re.search(r'(\d+)\s*\*\s*32\s*\+\s*\(?\s*(\d+)', e), 0
                    if not a: continue
                    for n in re.findall(r'\(1 << (\d)\)', e.split('<< 16')[0] if '<< 16' in e else ''): w |= 1 << int(n)
                    q = re.findall(r'(?:call|jmp) (\{?\w+\}?)', rs[i]) if i < len(rs) else []
                    c['.altinstructions', ' '.join(['feature %s*32+%s%s' % (a[1], a[2], ' flags %x' % w if w else '')] + [own(name(x)) for x in q if x[0].isalpha() or name(x) != x])] += 1
                for z, n in re.findall(r'\.pushsection \.altinstructions(?:(?!\.popsection).)*?\.word (\w+|\{\w+\}) ?- \.\\n \.hword ([^\\]*)\\n', l):    # (arm64's: the capability, and the function that patches)
                    if m := re.search(r'\d+$|\b\d+\)?$', n) if '{' not in n else None: c['.altinstructions', 'cap %d' % (flags(n) & 32767) + (' by ' + own(name(z)) if not z[0].isdigit() else '')] += 1
                for n in re.findall(r'__ex_table(?:(?!popsection).)*?\.short(?:\\t|\s)+\((\d+)\)', l): c['__ex_table', 'type ' + n] += 1
                for f1, n, w in re.findall(r'(?s)\.pushsection __bug_table,(?:(?!__bug_table).)*?\.string \\"([^"\\]*)\\"(?:(?!__bug_table).)*?\.short (\d+); \.short ([^;]+);', l): c['__bug_table', '%s:%s %x' % (re.sub(r'^(\./|(\.\./)+)', '', f1), n, flags(w))] += 1
                for n in re.findall(r'\.word (\d+)\\t# bug_entry::line', l):
                    g = re.search(r'\.word (\d+)\\t# bug_entry::flags', l); fl = re.search(r'\.long (\{\w+\}) - \.\\t# bug_entry::file', l)
                    c['__bug_table', '%s:%s %x' % (re.sub(r'^(\./|(\.\./)+)', '', s.strs.get(name(fl[1]), '?')) if fl else '-', n, int(g[1]) if g else 0)] += 1
                for n in re.findall(r'__ex_table.*?\.long (\d+) \\n \.popsection', l): c['__ex_table', 'type %d flags %x imm %d' % (int(n) & 255, int(n) >> 12 & 15, int(n) >> 16)] += 1
                for n, e in re.findall(r'extable_type_reg reg=[^,]*, type=\(?(\d+)(?: \| \(\((-?\d+)\) << 16)?', l): c['__ex_table', 'type %s flags 0 imm %d' % (n, int(e or 0) & 0xffff)] += 1
                for n in re.findall(r'\.discard\.annotate_insn.*?\.long \d+b - \., (\d+);', l): c['.discard.annotate_insn', 'type ' + n] += 1
                for n in re.findall(r'\.pushsection (runtime_\w+)', l): c[n, '-'] += 1
            else:
                for h, n in re.findall(r'(\w+)::<\{\s*(\d+)\s*\}>', b):
                    if '{cpucap}' in s.body.get(h, ''): c['.altinstructions', 'cap ' + n + ''.join(' by ' + z for z in re.findall(r'\.word ([a-z]\w+) ?- \.', s.body[h])[:1])] += 1
                    if '4byte {feature}' in s.body.get(h, ''): c['.altinstructions', 'feature %d*32+%d' % divmod(int(n), 32)] += 1
                for n in re.findall(r'\b__SCT__(\w+)', l): c[CALL, n] += 1
        g = collections.Counter(w for w in re.findall(r'\w+', b) if w in s.body and w != f); s.memo[f] = c, g; return s.memo[f]

    def all(s, f):
        """What F writes with all it names, each place counted"""
        if f not in s.body: return None
        rows, g, st = [], {}, [f]
        while st:
            h = st.pop()
            if h in g: continue
            c, g[h] = s.own(h); rows += [(k[0], h, k[1]) for k, n in c.items() for _ in range(n)]; st += g[h]
        return spread(rows, g)(f)


def differ(ref, o):
    a, b = Obj(ref), Obj(o); ra, rb = a.rows(), b.rows(); (ga, xa), (gb, xb) = a.calls(), b.calls()
    ua, ub = (collections.Counter((t, w) for t, _, w in r) for r in (ra, rb)); go, ho, gx, hx = spread(ra, ga), spread(rb, gb), spread(ra, xa), spread(rb, xb)
    node, first = {}, {}
    def by(e):
        d = collections.defaultdict(set)
        for v in e.funs.values():
            for a, _, n in v: node[id(e), re.sub(r'\.cold(\.\d+)?$', '', n)] = first.setdefault((id(v), a), re.sub(r'\.cold(\.\d+)?$', '', n)); n = re.sub(r'\.cold(\.\d+)?$', '', n); d[own(n)].add(n)
        return d
    na, nb = by(a), by(b); one = lambda d, f: f if f in d[f] else min(d[f]) if len(d[f]) == 1 else None
    both = {f: (node[id(a), one(na, f)], node[id(b), one(nb, f)]) for f in na if f in nb and one(na, f) and one(nb, f)}
    out, less = [], {}; ea, eb = (collections.Counter(f for t, f, _ in r if t == ENTRY) for r in (ra, rb))
    for f, (x, y) in both.items():
        p, q, v, w = go(x), ho(y), gx(x), hx(y); less[f] = {}                                      # (told only if it differs with the addresses that a function takes counted as calls and without)
        for k in set(p) | set(q):
            if (p[k] > q[k] and v[k] > w[k]) or (p[k] < q[k] and v[k] < w[k]): less[f][k] = (p[k], q[k]) if q[k] or not w[k] else (v[k], w[k])
        if ea[x] != eb[y]: less[f][ENTRY, '-'] = ea[x], eb[y]
    told = set()
    for f, d in sorted(less.items()):
        x, y = both[f]; under = {own(h) for h in xa.get(x, ())} | {own(h) for h in xb.get(y, ())}
        for k, (p, q) in sorted(d.items(), key=str):
            if any(k in less.get(h, ()) and (less[h][k][0] > less[h][k][1]) == (p > q) for h in under if h != f and k[0] != ENTRY): continue
            if k[0] == ENTRY and p > q and any(own(h) in ('c2r_ra_' + f, 'c2r_ra_%dq_%s' % (len(f), f)) for h in eb): out.append((ENTRY, k[1], 'moved', f, p, q, ua[k], ub[k])); told.add((k, True)); continue
            kind = ('lost' if not ub[k] else 'gone' if not q else 'fewer') if p > q else 'alone' if not ua[k] else 'more'
            out.append((k[0], k[1], kind, f, p, q, ua[k], ub[k])); told.add((k, p > q))
    for h in sorted(eb):                                                                             # (the function behind an entry in assembly: a row of its own beside the entry's)
        if m := re.match(r'c2r_ra_(?:\d+q_)?(\w+)$', own(h) if h else ''):
            if any(own(x) == m[1] for x in eb if x): out.append((ENTRY, '-', 'beside', m[1], 1, 2, ua[ENTRY, '-'], ub[ENTRY, '-']))
    for k in sorted(set(ua) | set(ub), key=str):                                                    # what no function that both have shows
        if ua[k] != ub[k] and (k, ua[k] > ub[k]) not in told:
            fs = lambda r: ' '.join(sorted({own(f) if f and f != '-' else '-' for t, f, w in r if (t, w) == k}))[:200]
            kind = ('lost' if not ub[k] else 'unit fewer') if ua[k] > ub[k] else 'alone' if not ua[k] else 'unit more'
            if kind == 'unit fewer':                                                                 # of gcc's functions that have the row those not held by the comparison above, each with its count
                hs = sorted({f for t, f, w in ra if (t, w) == k and f and f != '-'}); held = lambda h: own(h) in both and k not in less[own(h)] and one(na, own(h)) == h
                out.append((k[0], k[1], kind, ' '.join('%s=%d' % (own(h), go(node[id(a), h])[k]) for h in hs if not held(h)) or 'held', '-', '-', ua[k], ub[k])); continue
            out.append((k[0], k[1], kind, fs(ra if ua[k] > ub[k] else rb) or '-', '-', '-', ua[k], ub[k]))
    n = [collections.Counter(t for t, _, _ in r) for r in (ra, rb)]; nof = [collections.Counter(t for t, f, _ in r if f is None) for r in (ra, rb)]
    return out, n, nof, len(both), len(na)


def flags(w):
    """A sum of shifts in an asm statement's text, as `(1 << 0)|(((9) << 8))`"""
    n = 0
    for m in re.finditer(r'(\d+)[()\s]*(?:<<[()\s]*(\d+))?', w): n |= int(m[1]) << int(m[2] or 0)
    return n


def by_design(t, w, kind):
    """Why a kind of difference is none of a function's: a class counted in the record's head, its rows left out"""
    if t == ENTRY: return {'beside': 'ftrace: c2r_ra_NAME, the function behind an entry in assembly, has a row of its own beside NAME\'s: ftrace can stop at both, C has the one', 'moved': 'ftrace: the row stands at c2r_ra_NAME, the function behind an entry in assembly', 'unit fewer': 'ftrace: a function folded into its callers has none',
                           'unit more': 'ftrace: a function that gcc folds and rustc keeps has one'}.get(kind)
    if t == '.discard.addressable' and w.startswith('__SCK__'): return 'marks of static calls\' keys for the tools, one a copy of the macro that is left; the link drops them'
    if t.startswith('.discard.annotate_') and w.startswith('type '): return 'marks for objtool at rows and instructions; not compared further here; the link drops them'


def record(rows, lst, to):
    """The record: of ROWS (what the first form wrote) those of the tables a kernel reads, each that the Rust lacks with how many places of its text, the function's and all it names, write such a row,
    and a class: `whole` as many as gcc's places or more, so rustc has folded or proved away what is missing; `copies` fewer than gcc's places but some, so gcc has made copies of a place, or the
    text lacks one of several; `none` no place of the text; `held` (a unit's sum alone is fewer) each function that both objects have has as many, else the least of those that only gcc's has; `-` not asked (no function that both objects have differs)"""
    of, cur, n, z, out = dict(l.rstrip('\n').split('\t')[:2] for l in open(lst)), [None, None, None], collections.Counter(), collections.Counter(), []
    for l in open(rows):
        u, t, w, kind, f, p, q, a, b = r = l.rstrip('\n').split('\t')
        if d := by_design(t, w, kind): z[t, kind, d] += 1; continue
        k, v = '-', 'held' if kind == 'unit fewer' and f == 'held' and t != ENTRY else '-'
        def ask(f, p):
            if cur[0] != u: cur[:] = u, Text(of[u]), {}
            x = cur[1]; g = f if f in x.body else next((h for h in x.body if own(h) == f), None)
            if g is None: return 0
            if g not in cur[2]: cur[2][g] = x.all(g)
            key = re.sub(r' \d$', '', w) if t == '__jump_table' else w; k = cur[2][g][t, key]
            if not k and t == '.altinstructions': k = sum(n for (y, o), n in cur[2][g].items() if y == t and HEAD.match(o)[0] == HEAD.match(w)[0])
            return k
        say = lambda k, p: 'whole' if k >= p else 'copies' if k else 'none'
        if kind == 'unit fewer' and f != 'held':
            q3 = [(ask(h, int(c)), int(c)) for h, c in (z.rsplit('=', 1) for z in f.split())]; vs = [say(*z) for z in q3]; k = ' '.join(str(z[0]) for z in q3); v = max(vs, key=('whole', 'copies', 'none').index)
        if kind in ('lost', 'gone', 'fewer') and p != '-':
            k = ask(f, int(p)); v = say(k, int(p))
        n[t, kind, v] += 1; out.append('\t'.join(r + [str(k), v]) + '\n')
    with open(to, 'w') as o:
        o.write(';; bin/lib/rows.py: the rows of tables that the Rust\'s objects have otherwise than gcc\'s. unit, table, what the row says, lost|gone|fewer|unit fewer|alone|more|unit more, function,\n'
                ';; at how many places gcc\'s has it, the Rust\'s, in the whole unit gcc\'s, the Rust\'s; places of the Rust\'s text that write it, held|whole|copies|none|- (bin/lib/rows.py says what each is)\n')
        for (t, kind, d), v in sorted(z.items()): o.write(';; left out: %s, %s: %d: %s\n' % (t, kind, v, d))
        o.writelines(out)
    for k, v in sorted(n.items()): print(*k, v, sep='\t')
    return 0


# The rows that a helper of the kernel's writes only where `__builtin_constant_p` says yes, by what they say (every use in the built units' headers and .c files read, 2026-12-29): nf_hook and
# nf_hook_list ask it for the key's index; bitmap_weight, _and and _andnot for a set of 64 bits at most (small_const_nbits), whose hweight_long has the alternative. No other key can go so.
GUARDED = {'__jump_table': r'nf_hooks_needed\b', '.altinstructions': r'feature 4\*32\+23\b'}
OUTLINE = {'__bitmap_weight', '__bitmap_weight_and', '__bitmap_weight_andnot'}


def outline(lst):
    """Units of LST whose Rust's object calls bitmap_weight's long way (OUTLINE) and gcc's doesn't, or at more places: where it was told no; nf_hook's loss shows by its key alone"""
    n = k = bad = 0
    for l in open(lst):
        u, a, b = l.rstrip('\n').split('\t'); c = []
        for o in (a, b):
            e = bugs.Elf(o); c.append(collections.Counter(e.syms[y][0] for i, v in e.rel.items() if e.sec[i][2] & 4 for _, _, y, _ in v if e.syms[y][0] in OUTLINE))   # (a section of code)
        n += 1; k += bool(c[0]); new = set(c[1]) - set(c[0]); bad += bool(new)
        for w in sorted(set(c[1])):
            if c[1][w] > c[0][w]: print('NEW' if w in new else 'more', u, w, c[0][w], c[1][w], sep='\t')
    if not k: sys.exit('rows: no unit of the list calls a long way')
    print('rows: %d units, %d of gcc\'s call a long way, %d of the Rust\'s one that gcc\'s doesn\'t' % (n, k, bad)); return 1 if bad else 0


def same(u):
    """A unit's name in x86's lists (a__b_c) and in arm64's (a-b-c), as one"""
    return u.replace('__', '-').replace('_', '-')


def unread(rec, *plans):
    """Every row of a record that the Rust lacks and no program explains has its reading in a plan: `lost` in the whole unit, at no place of the text, or `copies` of a key that a helper may lose
    (GUARDED); a BUG or WARN's in the plan of bin/lib/bugs.py"""
    known = {tuple(l.split('\t')[:3]) for l in open(plans[0]) if l[0] != ';'}; lines = {(same(l.split('\t')[0]), l.split('\t')[1]) for l in open(plans[1]) if l[0] != ';'}; n = bad = some = 0; used = set()
    for l in open(rec):
        if l[0] == ';': continue
        r = l.rstrip('\n').split('\t')
        if len(r) != 11: sys.exit('rows: a line of %d parts, not 11: %s' % (len(r), l[:80]))
        u, t, w, kind, f, p, q, a, b, k, v = r
        some += v == 'copies'
        if not (kind == 'lost' or v == 'none' or v == 'copies' and t in GUARDED and re.match(GUARDED[t], w)):
            if (u, t, w) in known: used.add((u, t, w))
            continue
        n += 1
        if t == '__bug_table' and kind == 'lost' and (same(u), w.split()[0]) in lines: continue
        if t == CALL and w == 'WARN_trap' and any(x[0] == same(u) for x in lines): continue
        if (u, t, w) in known: used.add((u, t, w)); continue
        bad += 1; print('NOT READ', u, t, w, kind, f, 'gcc', p, 'Rust', q, sep='\t')
    if not n: sys.exit('rows: nothing to read in ' + rec)
    print('rows: %d rows lost in a unit, at no place of the text or, of %d at fewer places of it, of a key that a helper may lose; %d not read; %d lines of the plan used, %d not' % (n, some, bad, len(used), len(known) - len(used))); return 1 if bad else 0


def controls(lst):
    """Copies of the Rust's object of a unit of LST: a row taken out of a table, a key exchanged for another, the kind of a branch turned, an exception's type changed"""
    bad = 0; L = [l.rstrip('\n').split('\t') for l in open(lst)]
    def say(ok, what, got): nonlocal bad; bad += not ok; print('%s: %s: %s' % ('ok' if ok else 'WRONG', what, got))
    def first(t, two=False):
        for u, _, o in L:
            e = Obj(o); i = next((i for i, x in enumerate(e.sec) if x[0] == t and x[5] >= 2 * size(e, t)), None)
            if i is not None and (not two or len({x[2] for x in e.rows() if x[0] == t}) > 1): return u, o, e, i
        sys.exit('rows: no unit of the list has two rows in ' + t)
    with tempfile.TemporaryDirectory() as d:
        def plant(e, i, change):
            b = bytearray(e.b); change(b, e.sec[i], next(x for x in e.sec if x[1] == 4 and x[7] == i)); f = d + '/x.o'; open(f, 'wb').write(b); return f
        def cut(e, i):                                                                               # the table's last row goes, with its relocations
            z = size(e, e.sec[i][0]); end = e.sec[i][5] - z
            def g(b, x, y):
                m = [k for k in range(y[5] // 24) if struct.unpack_from('<Q', b, y[4] + 24 * k)[0] < end]; q = b''.join(bytes(b[y[4] + 24 * k:y[4] + 24 * k + 24]) for k in m)
                b[y[4]:y[4] + len(q)] = q; so = struct.unpack_from('<Q', b, 40)[0]
                for s, n in (e.sec.index(x), end), (e.sec.index(y), len(q)): struct.pack_into('<Q', b, so + 64 * s + 32, n)
            return g
        for t in '__jump_table', '.altinstructions', '__ex_table', '__bug_table':
            u, o, e, i = first(t); got = [r for r in differ(o, plant(e, i, cut(e, i)))[0] if r[0] == t]; f = [x for x in e.rows() if x[0] == t][-1]
            say(bool(got) and {r[1] for r in got} == {f[2]} and all(r[2] in ('lost', 'gone', 'fewer') for r in got), '%s: the last row of %s taken out' % (u, t), got[:1])
        u, o, e, i = first('__jump_table', True); say(not [r for r in differ(o, o)[0]], u + ': an object beside itself', 'no row')
        ks = [k for k in range(0, e.sec[i][5], 16)]; a = ks[0]; c = next((k for k in ks if e.what(*e.r[i][k + 8][1:]) != e.what(*e.r[i][a + 8][1:])))
        def swap(b, x, y):
            for k in range(y[5] // 24):
                at = y[4] + 24 * k
                if struct.unpack_from('<Q', b, at)[0] == a + 8: b[at + 8:at + 24] = struct.pack('<QQ', e.r[i][c + 8][1] << 32 | e.r[i][c + 8][0], e.r[i][c + 8][2] & (1 << 64) - 1)
        got = [r for r in differ(o, plant(e, i, swap))[0]]; say({r[2] in ('lost', 'gone', 'fewer') for r in got} == {True, False}, u + ': a key exchanged for another', got[:2])
        def turn(b, x, y):
            for k in range(y[5] // 24):
                at = y[4] + 24 * k
                if struct.unpack_from('<Q', b, at)[0] == a + 8: struct.pack_into('<q', b, at + 16, struct.unpack_from('<q', b, at + 16)[0] ^ 1)
        got = [r for r in differ(o, plant(e, i, turn))[0]]; say({r[2] in ('lost', 'gone', 'fewer') for r in got} == {True, False}, u + ': the kind of a branch turned', got[:2])
        u, o, e, i = first('__ex_table')
        got = [r for r in differ(o, plant(e, i, lambda b, x, y: struct.pack_into('<H', b, x[4] + 8, 99)))[0]]; say(any(r[1].startswith('type 99') for r in got) and any(r[2] in ('lost', 'gone', 'fewer') for r in got), u + ": an exception's type changed", got[:2])
        u, o, e, i = first('.altinstructions'); new = (9, 'cap 9') if e.a64 else (21 * 32 + 31, 'feature 21*32+31')
        got = [r for r in differ(o, plant(e, i, lambda b, x, y: struct.pack_into('<H', b, x[4] + 8, new[0])))[0]]; say(any(new[1] in r[1] for r in got), u + ": an alternative's feature changed", got[:2])
        for t, what in ('', 'an empty list'), ('a\tb\n', 'a line of two parts'):
            open(d + '/l', 'w').write(t); q = subprocess.run([sys.executable, '-I', os.path.abspath(__file__), d + '/l', d + '/o'], capture_output=True, text=True); say(q.returncode == 1 and 'not three parts' in q.stderr, what, q.stderr.strip())
    return 1 if bad else 0


def main(a):
    if a[:1] == ['--all'] and len(a) == 2:
        for r in Obj(a[1]).rows(): print('\t'.join(str(own(x) if i == 1 and x else x) for i, x in enumerate(r)))
        return 0
    if a[:1] == ['--one'] and len(a) == 3:
        for r in differ(*a[1:])[0]: print('\t'.join(map(str, r)))
        return 0
    if a[:1] == ['--record'] and len(a) == 4: return record(*a[1:])
    if a[:1] == ['--outline'] and len(a) == 2: return outline(a[1])
    if a[:1] == ['--unread'] and len(a) == 4: return unread(*a[1:])
    if a[:1] == ['--controls'] and len(a) == 2: return controls(a[1])
    if len(a) != 2 or a[0][:2] == '--': sys.exit(__doc__)
    L = [l.rstrip('\n').split('\t') for l in open(a[0])]
    if not L or any(len(l) != 3 for l in L): sys.exit('rows: %s: %d lines, not three parts in each' % (a[0], len(L)))
    N, F, C, nb, na = (collections.Counter(), collections.Counter()), (collections.Counter(), collections.Counter()), collections.Counter(), 0, 0
    with open(a[1], 'w') as out:
        for u, x, y in L:
            d, n, nof, p, q = differ(x, y); nb += p; na += q
            for i in 0, 1: N[i].update(n[i]); F[i].update(nof[i])
            for r in d: C[r[0], r[2]] += 1; out.write('\t'.join((u,) + tuple(map(str, r))) + '\n')
    if not sum(N[0].values()) or not sum(N[1].values()): sys.exit('rows: nothing compared')
    print('rows: %d units, %d functions of gcc\'s, %d of them compared by name' % (len(L), na, nb))
    for t in sorted(set(N[0]) | set(N[1])):
        print('%-38s gcc %6d, Rust %6d; without a function %d, %d; %s' % (t, N[0][t], N[1][t], F[0][t], F[1][t], ', '.join('%s %d' % (k, C[t, k]) for k in ('lost', 'gone', 'fewer', 'unit fewer', 'alone', 'more', 'unit more') if C[t, k]) or 'the same'))
    return 0


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
