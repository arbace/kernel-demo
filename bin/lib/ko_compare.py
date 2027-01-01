"""ko_compare.py C.ko RUST.ko...: what one module has and the other has not (plan/MODULES-ALP.md): exports and their versions, .modinfo, the names asked for, sections, the entries of the tables the
kernel walks, the functions' and variables' names. A line a difference, NAME of the kind first; 1 where what another module or the loader reads differs (export, modinfo, this_module, param). Python's standard library
alone; reads with readelf, any machine's modules."""
import collections, os, re, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from modules_arm64 import Elf

run = lambda *a: subprocess.run(a, capture_output=True, text=True, check=True, env=dict(os.environ, LC_ALL='C')).stdout
# the tables: bytes of an entry, and whether the loader or the kernel would do other work by them
STEP = {'__bug_table': 16, '__jump_table': 16, '__ex_table': 12, '__patchable_function_entries': 8, '.static_call_sites': 8, '.retpoline_sites': 4, '.return_sites': 4, '.call_sites': 4, '.ibt_endbr_seal': 4,
        '.altinstructions': 14, '.smp_locks': 4, '__param': 40, '__tracepoints_ptrs': 4, '_ftrace_events': 8, '.orc_unwind_ip': 4, '.init_array': 8, '__ksymtab': 12, '__kcrctab': 4}


class Ko:
    def __init__(s, f):
        s.f, s.sec, s.sym, s.rel, s.raw = f, {}, [], collections.Counter(), Elf(f)
        names = {}
        for l in run('readelf', '-SW', f).splitlines():
            if m := re.match(r'\s*\[\s*(\d+)\] (\S+)\s+(\S+)\s+[0-9a-f]+ [0-9a-f]+ ([0-9a-f]+) [0-9a-f]+\s+([A-Za-z]*)\s+\d+\s+\d+\s+(\d+)', l): names[m[1]] = m[2]; s.sec[m[2]] = (int(m[4], 16), m[5], int(m[6]), m[3])
        for l in run('readelf', '-sW', f).splitlines():
            p = l.split()
            if len(p) == 8 and p[0].endswith(':') and p[0] != 'Num:': s.sym.append((p[7], p[3], p[4], names.get(p[6], p[6]), int(p[2], 0), int(p[1], 16)))
        s.und = {x[0] for x in s.sym if x[3] == 'UND'}
        at = None
        for l in run('readelf', '-rW', f).splitlines():
            if m := re.match(r"Relocation section '\.rela(.*)' at", l): at = m[1]
            elif at and re.match(r'[0-9a-f]{12,}\s', l):
                p = l.split(None, 4); s.rel[at, p[2], re.sub(r' [+-] [0-9a-f]+$', '', p[4]) if len(p) > 4 else ''] += 1

    def data(s, n):
        if n not in s.sec: return b''
        return s.raw.data(s.raw.of(n))


def compare(a, b):
    r, out = 0, lambda k, *x: print('\t'.join((k,) + tuple(map(str, x))))
    info = lambda k: sorted(k.data('.modinfo').split(b'\0'))
    x, y = info(a), info(b)
    # (the names in `depends=` stand in the order in which modpost comes upon a name of each module; the kernel doesn't read the line, and modprobe loads all of them: the set counts, another order is told)
    dep = lambda l: [b'depends=' + b','.join(sorted(q[8:].split(b','))) if q.startswith(b'depends=') else q for q in l]
    if x != y and dep(x) == dep(y): out('modinfo', 'another order', *(q.decode() for z in (x, y) for q in z if q.startswith(b'depends=')))
    x, y = dep(x), dep(y)
    for q in x:
        if q not in y: out('modinfo', 'C alone', q.decode()); r = 1
    for q in y:
        if q not in x: out('modinfo', 'Rust alone', q.decode()); r = 1
    exp = lambda k: {n[len(p):]: (n[:len(p)]) for n, ty, *_ in k.sym for p in ('__ksymtab_',) if n.startswith(p) and ty != 'SECTION'}      # (__ksymtab_strings is a section)
    crc = lambda k: {n[9:]: k.data('__kcrctab')[v:v + 4].hex() for n, _, _, s, _, v in k.sym if n.startswith('__crc_') and s == '__kcrctab'}
    for n in sorted(set(exp(a)) ^ set(exp(b))): out('export', 'C alone' if n in exp(a) else 'Rust alone', n); r = 1
    if a.data('__kcrctab') != b.data('__kcrctab') or a.data('__kflagstab') != b.data('__kflagstab'): out('export', 'the versions or flags differ'); r = 1
    out('exports', len(exp(a)), len(exp(b)))
    if a.data('.gnu.linkonce.this_module') != b.data('.gnu.linkonce.this_module'): out('this_module', 'differs'); r = 1
    out('asks', 'C alone', ' '.join(sorted(a.und - b.und)) or '-'); out('asks', 'Rust alone', ' '.join(sorted(b.und - a.und)) or '-')
    same = lambda n: re.match(r'\.rela|\.strtab|\.symtab|\.shstrtab|\.note\.gnu\.build-id|\.BTF$', n)
    for n in sorted(set(a.sec) | set(b.sec)):
        if same(n): continue
        p, q = a.sec.get(n), b.sec.get(n)
        if not p or not q: out('section', n, 'C alone, %d' % p[0] if p else 'Rust alone, %d' % q[0]); continue
        k = STEP.get(n, 1)
        if p[1:] != q[1:]: out('section', n, 'flags, alignment, type', p[1:], q[1:])
        if p[0] != q[0]: out('table' if n in STEP else 'size', n, p[0] // k, q[0] // k)
    if a.data('.BTF') != b.data('.BTF'): out('types', 'the .BTF differs'); r = 1
    if a.data('.BTF_ids') != b.data('.BTF_ids'): out('types', 'the .BTF_ids differ')
    # (relocations in the tables that name something outside: how often each name)
    for n in sorted({k[0] for k in a.rel} | {k[0] for k in b.rel}):
        if n in ('.text', '.init.text', '.exit.text', '.text.unlikely') or n.startswith(('.orc', '.return', '.call_s', '.retp', '__patch', '.ibt', '.rodata', '__bug', '__jump')): continue
        f = lambda k: {(t, x) for (s, t, x) in k.rel if s == n and not re.match(r'\.|\S*c2r|_R', x.split()[-1] if x else '')}
        g = lambda z: ' '.join(sorted({x.split()[-1] for _, x in z if x}))
        if f(a) != f(b): out('relocations', n, 'C alone:', g(f(a) - f(b)) or '-', 'Rust alone:', g(f(b) - f(a)) or '-')
    fn = lambda k, t: {re.sub(r'\.(cold|constprop|isra|part|rust|llvm)\b.*|\.\d+$', '', x[0]) for x in k.sym if x[1] == t and x[3] != 'UND'}
    for t, w in ('FUNC', 'functions'), ('OBJECT', 'variables'):
        i, j = fn(a, t), fn(b, t)
        out(w, 'C %d, Rust %d, both %d' % (len(i), len(j), len(i & j)), 'C alone:', ' '.join(sorted(i - j)) or '-', 'Rust alone:', ' '.join(sorted(j - i)) or '-')
    return r


if __name__ == '__main__':
    c, bad = Ko(sys.argv[1]), 0
    for f in sys.argv[2:]: bad |= compare(c, Ko(f))
    sys.exit(bad)
