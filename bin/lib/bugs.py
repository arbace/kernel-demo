"""The BUG(), WARN() and other traps of a unit that the Rust's object lacks beside gcc's, and the other way round, by the lines the C gives them: an optimizer that takes a promise of
Rust's types for a fact (a pointer that was written through is aligned, is not null) can prove a check away that the C makes.

  bugs.py REF O                 what differs between gcc's object REF and the Rust's O
  bugs.py --list FILE [OUT]     the same for each line of FILE, a unit, REF and O between tabs; to OUT, a row a difference, and the counts
  bugs.py --unread ROWS PLAN    the lines and copies of ROWS (what --list wrote) that the Rust has not and PLAN (plan/bugs-less.tsv) does not name: nobody has read them; status 1
  bugs.py --controls CC         objects made by CC, one with a check taken out: it must be told, by its line or its call

A row: unit, `line` | `count` | `call` | `count-call`, what (the entry of __bug_table: file:line and flags in hex; or the function that a failed check calls), at how many places gcc's object has it and
in which functions, at how many the Rust's and in which. `line` and `call`: one of the two has none; `count` and `count-call`: both have it, copies of a function make other counts.
Python's standard library alone; run with -I. It reads the objects themselves, no other tool."""
import collections, os, re, struct, subprocess, sys, tempfile

# what a failed check calls, by name (__stack_chk_fail left out: gcc and rustc choose the functions with a guard by rules of their own)
FAILED = re.compile(r'_?panic|nmi_panic|__fortify_\w+|fortify_panic|__copy_overflow|usercopy_abort|refcount_warn_saturate|__list_(add|del_entry)_valid_or_report|__warn_printk|__warn|__warn_\w+|warn_slowpath\w*'
                    r'|__SC[TK]__WARN_trap|__WARN_trap|__ubsan_\w+|lockdep_\w+|__might_\w+|rcu_lockdep\w*|debug_\w*_fail\w*|bad_\w+_fault|__read_overflow\w*|__write_overflow\w*|do_exit|make_task_dead'
                    r'|_R\w*(panicking|panic_)\w*|c2r_\w*(panic|bug|trap)\w*')


class Elf:
    def __init__(self, path):
        b = self.b = open(path, 'rb').read()
        if b[:6] != b'\x7fELF\x02\x01' or struct.unpack_from('<H', b, 16)[0] != 1: raise ValueError(path + ': no x86-64 object')
        off, n, sn = struct.unpack_from('<Q', b, 40)[0], *struct.unpack_from('<HH', b, 60)
        s = [struct.unpack_from('<IIQQQQIIQQ', b, off + 64 * i) for i in range(n or 1)]
        if n == 0: n = s[0][5]; s = [struct.unpack_from('<IIQQQQIIQQ', b, off + 64 * i) for i in range(n)]
        if sn == 0xffff: sn = s[0][6]
        self.sec = [(self.at(s[sn][4] + x[0]),) + x[1:] for x in s]                # name, type, flags, addr, offset, size, link, info, align, entry
        self.syms, more = [], None
        for x in self.sec:
            if x[1] == 18: more = struct.unpack_from('<%dI' % (x[5] // 4), b, x[4])
        for x in self.sec:
            if x[1] != 2: continue
            for k in range(x[5] // 24):
                nm, info, _, shn, v, sz = struct.unpack_from('<IBBHQQ', b, x[4] + 24 * k)
                if shn == 0xffff and more: shn = more[k]
                self.syms.append((self.at(self.sec[x[6]][4] + nm), info & 15, shn, v, sz))
        self.rel = collections.defaultdict(list)                                    # section -> [(offset, type, symbol, addend)]
        for x in self.sec:
            if x[1] == 4:
                for k in range(x[5] // 24):
                    o, i, a = struct.unpack_from('<QQq', b, x[4] + 24 * k); self.rel[x[7]].append((o, i & 0xffffffff, i >> 32, a))
        self.funs = collections.defaultdict(list)
        for nm, ty, shn, v, sz in self.syms:
            if ty == 2: self.funs[shn].append((v, sz, nm))
        for v in self.funs.values(): v.sort()

    def at(self, o): return self.b[o:self.b.index(b'\0', o)].decode('latin-1')

    def fun(self, shn, off):
        """The function at the place OFF of the section SHN, by the name the C gives it"""
        r = '?'
        for v, sz, nm in self.funs.get(shn, ()):
            if v > off: break
            if off < v + sz or sz == 0: r = nm
        return plain(r)


def plain(f):
    if f.startswith('_R'):
        for m in re.finditer(r'(?=([1-9]\d*)_?([A-Za-z_]\w*)$)', f):
            if len(m[2]) == int(m[1]) or '_' + m[2] == f[-int(m[1]):]: f = f[-int(m[1]):]; break
    return re.sub(r'\.(cold|constprop|isra|part|llvm)\b.*', '', f)


def bugs(e, size=16):
    """{(file, line, flags): [the functions it stands in]} of the object's __bug_table (x86-64: address, format, file, line, flags)"""
    r = collections.defaultdict(list)
    for i, x in enumerate(e.sec):
        if x[0] != '__bug_table' or x[1] != 1: continue
        if x[5] % size: raise ValueError('__bug_table is no table of %d' % size)
        rel = {o: (e.syms[s], a) for o, _, s, a in e.rel[i]}
        for k in range(0, x[5], size):
            line, flags = struct.unpack_from('<HH', e.b, x[4] + k + 12)
            (_, _, shn, v, _), a = rel[k]; f = e.fun(shn, v + a)
            if k + 8 in rel: (_, _, fs, fv, _), fa = rel[k + 8]; file = e.at(e.sec[fs][4] + fv + fa)
            else: file = '-'
            r[re.sub(r'^(\./|(\.\./)+)', '', file), line, flags].append(f)
    return r


def failed(e):
    """{the function that a failed check calls: [the functions it is called from]}"""
    r = collections.defaultdict(list)
    for i, rs in e.rel.items():
        if i >= len(e.sec) or not e.sec[i][2] & 4: continue
        for o, t, s, a in rs:
            nm = e.syms[s][0]
            if t in (2, 4, 9, 41, 42) and FAILED.fullmatch(nm): r['WARN_trap' if 'WARN_trap' in nm else plain(nm) if not nm.startswith('_R') else 'a Rust panic'].append(e.fun(i, o))
    return r


def named(fs):
    """Functions, each with how many places it has when more than one: f g*3"""
    return ' '.join(f if n == 1 else '%s*%d' % (f, n) for f, n in collections.Counter(fs).items()) or '-'


def differ(ref, o):
    """[(kind, what, places in gcc's, its functions, places in the Rust's, its functions)]"""
    a, b, r = Elf(ref), Elf(o), []
    for kind, x, y in ('line', bugs(a), bugs(b)), ('call', failed(a), failed(b)):
        for k in sorted(set(x) | set(y), key=str):
            p, q = x.get(k, []), y.get(k, [])
            if len(p) != len(q): r.append((kind if not p or not q else 'count' if kind == 'line' else 'count-call', '%s:%d %x' % k if kind == 'line' else k, len(p), named(p), len(q), named(q)))
    return r


def unread(rows, plan):
    """Each line of the C that ROWS has in gcc's object and at no place in the Rust's must have its reading in PLAN; so must a pointer's alignment asked at fewer places
    (scatterlist.h, list_bl.h, rculist_bl.h), since a copy may lose it alone"""
    known = {tuple(l.split('\t')[:2]) for l in open(plan) if l[0] != ';'}; n = bad = 0
    for l in open(rows):
        u, kind, what, a, fa, b, _ = l.rstrip('\n').split('\t')
        if int(b) >= int(a) or not (kind == 'line' or kind == 'count' and re.search(r'/(scatterlist\.h:137|r?c?u?list_bl\.h:\d+) ', what)): continue
        n += 1
        if (u, what.split()[0]) not in known: bad += 1; print('NOT READ', u, what, 'gcc', a, fa, 'Rust', b, sep='\t')
    print('bugs: %d lines or copies that the Rust has not, %d not read' % (n, bad)); return 1 if bad else 0


def controls(cc):
    src = '''void __fortify_panic(unsigned char, unsigned long, unsigned long) __attribute__((noreturn));
#define TRAP(line) do { __asm__ volatile("1: ud2\\n.pushsection __bug_table,\\"aw\\"\\n2: .long 1b - .\\n.long %%c[f] - .\\n.long %%c[f] - .\\n.word %%c[l]\\n.word 0\\n.org 2b + 16\\n.popsection" : : [f] "i" ("a/b.c"), [l] "i" (line)); __builtin_unreachable(); } while (0)
static __attribute__((noinline)) int g(int *p) { if (*p == 7) TRAP(11); return *p; }
int f(int *p, unsigned long n) { if (n > 8) __fortify_panic(1, 8, n); if ((unsigned long)p & 3) TRAP(12); return g(p) + g(p + 1); }
'''.replace('%%c', '%c')
    bad = 0
    with tempfile.TemporaryDirectory() as d:
        def obj(n, t):
            open('%s/%s.c' % (d, n), 'w').write(t); subprocess.run([cc, '-O2', '-fno-pie', '-c', '-o', '%s/%s.o' % (d, n), '%s/%s.c' % (d, n)], check=True); return '%s/%s.o' % (d, n)
        whole = obj('whole', src)
        for what, t, want in (('the same', src, []), ('the misaligned pointer\'s taken out', src.replace('if ((unsigned long)p & 3) TRAP(12);', ''), [('line', 'a/b.c:12 0', 1, 'f', 0, '-')]),
                              ('the other function\'s taken out', src.replace('if (*p == 7) TRAP(11);', ''), [('line', 'a/b.c:11 0', 1, 'g', 0, '-')]), ('one more', src.replace('return *p;', 'if (*p == 9) TRAP(13); return *p;'), [('line', 'a/b.c:13 0', 0, '-', 1, 'g')]),
                              ('a copy of one', src.replace('noinline', 'always_inline'), [('count', 'a/b.c:11 0', 1, 'g', 2, 'f*2')]), ('the size\'s taken out', src.replace('if (n > 8) __fortify_panic(1, 8, n);', ''), [('call', '__fortify_panic', 1, 'f', 0, '-')])):
            got = differ(whole, obj('x', t)); ok = got == want; bad += not ok
            print('%s: %s: %s' % ('ok' if ok else 'WRONG', what, got))
    return 1 if bad else 0


if __name__ == '__main__':
    a = sys.argv[1:]
    if a[:1] == ['--controls'] and len(a) == 2: sys.exit(controls(a[1]))
    if a[:1] == ['--list'] and len(a) in (2, 3):
        n, c, o = 0, collections.Counter(), open(a[2], 'w') if len(a) == 3 else sys.stdout
        for l in open(a[1]):
            u, ref, ob = l.rstrip('\n').split('\t'); n += 1
            for r in differ(ref, ob): c[r[0], 'fewer' if r[4] < r[2] else 'more'] += 1; o.write('\t'.join((u,) + tuple(map(str, r))) + '\n')
        print('bugs: %d units; %s' % (n, ', '.join('%s %s %d' % (*k, v) for k, v in sorted(c.items())))); sys.exit(0)
    if a[:1] == ['--unread'] and len(a) == 3: sys.exit(unread(a[1], a[2]))
    if len(a) != 2: sys.exit(__doc__)
    for r in differ(*a): print('\t'.join(map(str, r)))
