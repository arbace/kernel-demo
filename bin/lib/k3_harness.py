#!/usr/bin/env python3
"""The C-against-Rust harness (harness/harness.c; bin/run-k3 harness, plan/K3.md): each unit's reference C object and c2r's Rust object
linked into one hosted program, every function of harness/lib.h called in both with the same arguments. k3.py's step harness is
the front; run() returns the harness's status.

A side is its units' objects joined, every symbol prefixed (c_, r_); what stays undefined is the harness's own h_NAME (the calls out, the
same function for both sides) or, for SUPPORT's units, the reference's object itself (k_NAME, once): no code of the kernel's is
written again but the three stubs lib/vsprintf.c and lib/math own (harness.c). The Rust side holds its runtime's object (k3.rt).
"""
import collections, os, subprocess, sys
REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
UNITS = 'lib__string lib__hexdump lib__kstrtox lib__cmdline lib__sort lib__bitmap lib__ctype kernel__printk__printk_ringbuffer kernel__params arch__x86__kernel__e820 arch__x86__boot__startup__gdt_idt lib__vsprintf'.split()
SUPPORT = ['lib/find_bit.o', 'arch/x86/lib/hweight.o', 'lib/hweight.o', 'lib/siphash.o', 'lib/uuid.o', 'lib/string_helpers.o', 'kernel/time/timeconv.o']


def sh(cmd, quiet=False): subprocess.run(cmd, check=True, stderr=subprocess.DEVNULL if quiet else None)
def nm(o): return [l.split() for l in subprocess.run(['nm', o], capture_output=True, text=True, check=True).stdout.splitlines()]
def undefined(o): return {p[1] for p in nm(o) if p[0] == 'U'}
def defined(o): return {p[2] for p in nm(o) if len(p) == 3 and p[1].isupper()}


def side(pre, objs, d, kern):
    j, o = '%s/%s.join.o' % (d, pre), '%s/%s.o' % (d, pre)
    sh(['ld', '-m', 'elf_x86_64', '-r', '-z', 'noexecstack', '-o', j] + objs)
    ren = '%s/%s.ren' % (d, pre)
    # objcopy renames, then prefixes: a name the side lacks goes in as itself and comes out as the harness's or the support's
    sh(['objcopy', '--prefix-symbols=%s_' % pre, j, o + '.1'])
    with open(ren, 'w') as f:
        for u in sorted(undefined(j)): f.write('%s_%s %s_%s\n' % (pre, u, 'k' if u in kern else 'h', u))
    # one text for both kinds of a unit's functions; the early options' table under a name ld gives its ends
    sh(['objcopy', '--redefine-syms=' + ren, '--rename-section', '.init.text=.text', '--rename-section', '.init.setup=%s_setup' % pre, '--rename-section', '.initcall4.init=%s_initcall4' % pre, o + '.1', o])
    return o


def link(build, robj, rt, units, d, quiet=False):
    """The harness's executable from the reference tree BUILD, the Rust objects robj(unit) and rt(objects, path)."""
    os.makedirs(d, exist_ok=True)
    sup = [os.path.join(build, m) for m in SUPPORT if os.path.exists(os.path.join(build, m))]
    kern = set().union(*map(defined, sup))
    c = side('c', [os.path.join(build, u.replace('__', '/') + '.o') for u in units], d, kern)
    rs = [robj(u) for u in units]
    if rt: rt(rs, d + '/rt.o', kernel=False); rs.append(d + '/rt.o')     # (native objects name nothing of the runtime's)
    r = side('r', rs, d, kern)
    sh(['ld', '-m', 'elf_x86_64', '-r', '-z', 'noexecstack', '-o', d + '/k.join.o'] + sup)
    sh(['objcopy', '--prefix-symbols=k_', d + '/k.join.o', d + '/k.o'])
    # what the support itself lacks is C's where a unit here has it; the rest (find_random_bit's) traps when called
    has = defined(d + '/c.o')
    absent = ['-Wl,--defsym=k_%s=%s' % (u, 'c_' + u if 'c_' + u in has else 'h_panic') for u in sorted(undefined(d + '/k.join.o'))]
    exe = d + '/harness'
    # the stack boundary: the kernel's code keeps its stack 8 bytes aligned, and calls the harness's
    sh(['gcc', '-O1', '-g0', '-Wall', '-static', '-no-pie', '-fno-builtin', '-mincoming-stack-boundary=3', '-z', 'noexecstack', '-o', exe, REPO + '/harness/harness.c', c, r, d + '/k.o'] + absent, quiet)
    return exe


def blocks(exe):
    """{side: {function: [(offset, address)]}} of the two sides' text, by k3_exec's rule."""
    sys.path.insert(0, REPO + '/bin/lib')
    import k3_exec

    class Linked(k3_exec.Image):
        def __init__(self):
            self.elf = exe; self.bytes = open(exe, 'rb').read(); self.secs = {}
            for l in k3_exec.out(['readelf', '-SW', exe]).splitlines():
                m = k3_exec.re.match(r'\s*\[\s*\d+\]\s+(\S+)\s+(\S+)\s+([0-9a-f]{16})\s+([0-9a-f]+)\s+([0-9a-f]+)', l)
                if m: self.secs[m[1]] = (int(m[3], 16), int(m[4], 16), int(m[5], 16), m[2])
            self.funcs, self.sym = {}, {}
            for l in k3_exec.out(['readelf', '-sW', exe]).splitlines():
                p = l.split()
                if len(p) < 8 or not p[0][:-1].isdigit(): continue
                a = int(p[1], 16); self.sym[p[7]] = a
                if p[3] == 'FUNC' and self.text(a): self.add(a, p[7], int(p[2], 0), None)

        def patched(self): return []
    im = Linked()
    r = {'c': collections.defaultdict(list), 'r': collections.defaultdict(list)}
    for a, (f, w) in im.blocks().items():
        n = im.funcs[f][0]
        if n[:2] in ('c_', 'r_'): r[n[0]][n[2:]].append((a - f, a))
    return r


def run(exe, seed, cases, d):
    """(status, output, blocks, hits): one run with every block of both sides watched."""
    b = blocks(exe)
    with open(d + '/blocks', 'w') as f:
        for s in b.values():
            for l in s.values():
                for _, a in l: f.write('%x\n' % a)
    if os.path.exists(d + '/hits'): os.remove(d + '/hits')
    p = subprocess.run([exe, str(seed), str(cases), d + '/blocks', d + '/hits'], capture_output=True, text=True, errors='replace')     # (a faulty object's text may be any bytes)
    hits = {int(x, 16) for x in open(d + '/hits')} if os.path.exists(d + '/hits') else set()
    return p.returncode, p.stdout + p.stderr, b, hits


# (a byte read signed equals an ASCII constant when the unsigned one does: not drawn)
# an edit of a unit's Rust, each drawn at one of its places: the faults a translation could make
EDITS = [(r' < ', ' <= '), (r' > ', ' >= '), (r' <= ', ' < '), (r' >= ', ' > '), (r' == ', ' != '), (r' != ', ' == '), (r' \+ 1\b', ' + 2'), (r' - 1\b', ' - 2'),
         (r' & ', ' | '), (r' \| ', ' & '), (r' << ', ' >> '), (r' >> ', ' << '), (r' as i32\b(?! [!=]= (?:\d\d?|1[01]\d|12[0-7])\b)', ' as i8 as i32'), (r'\breturn 0\b', 'return 1'),
         (r'\bwrapping_add\((?!0usize)', 'wrapping_sub('), (r'\bwrapping_sub\(', 'wrapping_add('), (r' && ', ' || '), (r' \|\| ', ' && '), (r'!\(', '(')]


def body(text, name):
    """The span of the function name's body in a unit's Rust, or None."""
    m = __import__('re').search(r'\bfn %s\b[^{;]*\{' % __import__('re').escape(name), text)
    if not m: return None
    k, i = 1, m.end()
    while k: k += {'{': 1, '}': -1}.get(text[i], 0); i += 1
    return m.end(), i


def edits(text, names, n, seed):
    """n drawn edits [(function, line, what, text)], in the bodies of names alone (the unit's own functions, not its headers')."""
    import random, re
    rnd, places = random.Random(seed), []
    for f in names:
        b = body(text, f)
        for a, z in EDITS if b else []:
            # min()'s and max()'s checks of their operands' types are constant: an edit there changes nothing
            places += [(f, m.start(), m.end(), a, z) for m in re.compile(a).finditer(text, *b)
                       if not re.search(r'__UNIQUE_ID_|} & if (true|false)', text[text.rfind('\n', 0, m.start()):text.find('\n', m.end())])]
    r = []
    for f, s, e, a, z in rnd.sample(places, min(n, len(places))):
        r.append((f, text.count('\n', 0, s) + 1, '%s to %s' % (text[s:e].strip(), z.strip()), text[:s] + z + text[e:]))
    return r, len(places)
