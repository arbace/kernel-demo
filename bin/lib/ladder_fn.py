"""One unit's object with each of its functions and objects from the Rust or from the C, chosen by name: what bin/ladder's search by function
boots (plan/LADDER.md). No text is translated again: the unit is compiled once from each side, and the linker chooses.

An item is a function or a file-scope object that both sides define. The Rust text's items are given weak linkage (`#[linkage = "weak"]`): a
weak definition may be replaced, so rustc neither inlines it nor reads its body or its value into another function. The C's are compiled
`noipa`, for the same reason, and made global. In both objects every use of an item is then a use of its symbol, and `ld -r` of the two
objects resolves them all to one definition: the C's where it is left strong, the Rust's, first in the link, where the C's is made weak too.
The body that loses stays, dead. What registers something with the kernel by its section alone (initcalls, parameters, exported symbols,
file-scope assembler) is taken out of the C's object: it stands in the Rust's, once.

Not an item, and so named with its callers: a function the C has no body of (always inlined there), a table entry, a string.
"""
import contextlib, io, os, re, shlex, shutil, subprocess
import k3

TABLES = re.compile(r'\.discard|\.init\.setup|__param|\.modinfo|\.initcall|\.con_initcall|\.export_symbol|_*ksymtab|\.init_array|\.fini_array|___srcu|__tracepoint')
RFN = re.compile(r'(?m)^(pub )?(unsafe )?(extern "C" )?fn (?:r#)?(\w+)(?=\()')
RST = re.compile(r'(?m)^(pub )?(static (?:mut )?(?:r#)?(\w+): )')


class No(Exception):
    """The unit cannot be taken apart, and why."""


def run(cmd, what, **kw):
    r = subprocess.run(cmd, capture_output=True, text=True, **kw)
    if r.returncode: raise No('%s: %s' % (what, next((l for l in r.stderr.splitlines() if 'rror' in l), r.stderr[:300])[:300]))
    return r.stdout


def syms(o):
    """{name: letter} of an object's defined symbols."""
    return {p[2]: p[1] for p in (l.split() for l in k3.out(['nm', o]).splitlines()) if len(p) == 3}


def weak_rust(text, fns):
    """The Rust with its items weak, FNS the C's functions it holds: (text, functions, objects)."""
    f, s = [], []
    def fn(m):
        if m[4] not in fns: return m[0]
        f.append(m[4])
        return ('' if m[3] and m[1] else '#[unsafe(no_mangle)]\n') + '#[linkage = "weak"]\npub ' + (m[2] or '') + 'extern "C" fn ' + m[0].split('fn ')[1]
    def st(m):
        if re.match(r'STR_\d+$|__UNIQUE_ID', m[3]): return m[0]
        s.append(m[3])
        return ('' if m[1] else '#[unsafe(no_mangle)]\n') + '#[linkage = "weak"]\npub ' + m[2]
    t = RST.sub(st, RFN.sub(fn, text))
    t = re.sub(r'(?m)^#\[inline(\(\w+\))?\]\n((?:#\[.*\]\n)*)(?=#\[(?:unsafe\(no_mangle\)|linkage))', r'\2', t)
    return '#![feature(linkage)]\n' + t, f, s


def no_file_asm(text):
    """Preprocessed C without its file-scope assembler (the Rust's object holds it), its lines' numbers kept."""
    r, at, depth, start, stmt = [], 0, 0, None, True
    for m in re.finditer(r'(?m)^#.*$|"(?:[^"\\]|\\.)*"|\'(?:[^\'\\]|\\.)*\'|[{}();]|\w+', text):
        k = m[0]
        if k[0] == '#': continue
        if depth == 0 and stmt and start is None and k in ('asm', '__asm__', '__asm'): start = m.start()
        if k in '{(': depth += 1
        elif k in '})': depth -= 1
        elif k == ';' and depth == 0 and start is not None:
            r += [text[at:start], '\n' * text.count('\n', start, m.end())]; at, start = m.end(), None
        stmt = k in ';}'
    return ''.join(r) + text[at:]


def globals_s(path, names):
    """The assembly PATH with each of NAMES global where it is defined (a local common one a definition like the others). The names it
    defines."""
    r, have = [], []
    for l in open(path).read().split('\n'):
        m = re.match(r'\s+\.(weak|globl|local)\s+([\w.$]+)$', l)
        if m and m[2] in names and m[1] != 'globl': continue
        m = re.match(r'\s+\.comm\s+([\w.$]+),(\d+),(\d+)$', l)
        if m and m[1] in names:
            have.append(m[1])
            r += ['\t.pushsection .bss', '\t.globl %s' % m[1], '\t.balign ' + m[3], '\t.type %s, @object' % m[1], '\t.size %s, %s' % (m[1], m[2]), m[1] + ':', '\t.zero ' + m[2], '\t.popsection']
            continue
        m = re.match(r'([\w.$]+):$', l)
        if m and m[1] in names: have.append(m[1]); r.append('\t.globl ' + m[1])
        r.append(l)
    open(path, 'w').write('\n'.join(r))
    return have


def gcc_s(t, src, s):
    """The unit's own command, to assembly."""
    return t[3].replace(' -c -o ' + t[2], ' -w -S -o ' + shlex.quote(s)) + ' -x cpp-output ' + shlex.quote(src)


def assemble(t, s, o):
    run([k3.k1.CC, '-c', '-o', o, s], 'the assembler')
    objtool(t, o)


def objtool(t, o):
    if t[4]: run(t[4] + ' ' + shlex.quote(o), 'objtool', shell=True, cwd=k3.REF)


class Unit:
    """Unit I compiled from both sides in directory D: its Rust RS, its shim (or None), its functions' rungs FNS, its C text C."""

    def __init__(self, i, rs, shim, fns, c, d):
        os.makedirs(d, exist_ok=True)
        self.i, self.d, self.t = i, d, k3.tus()[i]
        self.ref = syms(os.path.join(k3.REF, self.t[2]))
        text = open(rs).read()
        # the unit's functions in Rust, but the ones always inlined: gcc has no body of theirs to put in their place
        inl = set(re.findall(r'(?m)^#\[inline\(always\)\]\n(?:#\[.*\]\n)*[^#\n]*?\bfn (?:r#)?(\w+)', text))
        names = {r[0] for r in (l.rstrip('\n').split('\t') for l in open(fns)) if r[1] in ('S', 'V', 'U')} - inl
        self.both(text, names, shim, no_file_asm(open(c, encoding='latin-1').read()))
        # opaque items keep what the compilers fold away in the unit as it is: a name that is nowhere (a compile-time assertion, a function
        # not configured), in a branch never taken. Each is a trap here: a kernel that takes one dies there, by its name
        known = {l.split()[-1] for l in open(k3.REF + '/System.map')} | set(k3.syms(os.path.join(k3.REF, self.t[2]))[1])
        un = set().union(*(k3.syms(o)[1] for o in self.parts + [d + '/c.o'])) - set().union(*(syms(o) for o in self.parts + [d + '/c.o']))
        self.traps = sorted(u for u in un - known if not u.startswith('_R'))
        if self.traps:
            open(d + '/traps.s', 'w').write('\t.text\n' + ''.join('\t.globl %s\n\t.type %s, @function\n%s:\n\tud2\n\t.size %s, .-%s\n' % ((u,) * 5) for u in self.traps))
            assemble(self.t, d + '/traps.s', d + '/traps.o')
            self.parts.append(d + '/traps.o')
        R, C, S = syms(d + '/r.o'), syms(d + '/c.o'), syms(d + '/shim.o') if d + '/shim.o' in self.parts else {}
        both = [x for x in dict.fromkeys(self.have) if C.get(x, 'a').isupper() and R.get(x) in ('W', 'V')]
        self.fns = [x for x in both if C[x] in 'TW']
        self.objs = [x for x in both if x not in self.fns]
        self.items = self.fns + self.objs
        self.cglob = [x for x, k in C.items() if k.isupper()]
        # state both sides would hold apart: a C object of the file that no Rust or shim object of its name answers
        self.apart = sorted(x for x, k in C.items() if k in 'dbDB' and '.' not in x and x not in R and x not in S)

    def both(self, text, names, shim, ctext):
        i, d, t = self.i, self.d, self.t
        text, f, s = weak_rust(text, names)
        open(d + '/r.rs', 'w').write(text)
        with contextlib.redirect_stdout(io.StringIO()) as said:
            try: k3.rustc(d + '/r.rs', i, d + '/r.o', k3.PI_FLAGS if i in k3.PI else ())
            except SystemExit: raise No('rustc refuses the text with weak items: ' + said.getvalue()[:300])
        objtool(t, d + '/r.o')
        # the C, its items' bodies kept and opaque; one gcc cannot make so as it is
        tail = {g: 'extern __typeof__(%s) %s __attribute__((used, noipa));\n' % (g, g) for g in f}
        while True:
            open(d + '/c.i', 'w', encoding='latin-1').write(ctext + '\n' + ''.join(tail.values()))
            r = subprocess.run(gcc_s(t, d + '/c.i', d + '/c.s'), shell=True, cwd=k3.REF, capture_output=True, text=True)
            if r.returncode == 0: break
            bad = {g for g in tail if re.search(r"['\u2018]%s['\u2019]" % re.escape(g), r.stderr)}
            if not bad: raise No('gcc refuses its own text with the items kept: ' + r.stderr[-300:])
            for g in bad: del tail[g]
        self.parts, own = [d + '/r.o'], set()
        if shim and os.path.exists(shim):
            sh = k3.used_shim(d + '/r.o', shim, d + '/shim.c')
            own = set(re.findall(r'\bc2r_obj_[0-9a-f]{8}_(\w+)', open(sh).read()))
            run(gcc_s(t, sh, d + '/shim.s'), 'gcc on the shim', shell=True, cwd=k3.REF)
            globals_s(d + '/shim.s', own)
            assemble(t, d + '/shim.s', d + '/shim.o')
            if '.text' not in k3.sections(os.path.join(k3.REF, t[2])) and any(k in 'tT' for k in self.ref.values()):
                run(['objcopy', '--rename-section', '.text=.init.text', d + '/shim.o'], 'objcopy')
            self.parts.append(d + '/shim.o')
        self.have = globals_s(d + '/c.s', set(f) | set(s) | own | names)
        assemble(t, d + '/c.s', d + '/c.o')
        tab = sorted({p[1] for p in (l.split() for l in k3.out(['objdump', '-h', d + '/c.o']).splitlines()) if p and p[0].isdigit() and TABLES.match(p[1])})
        if tab: run(['objcopy'] + [a for x in tab for a in ('--remove-section', x, '--remove-section', '.rela' + x)] + [d + '/c.o'], 'objcopy')

    def link(self, rust, o):
        """The unit's object with the items RUST from the Rust and the others from the C."""
        b = o + '.w'
        rust = set(rust)
        weak = [x for x in self.cglob if x in rust or x not in self.items]
        open(b + '.names', 'w').write('\n'.join(weak) + '\n')
        shutil.copy(self.d + '/c.o', b)
        if weak: run(['objcopy', '--weaken-symbols=' + b + '.names', b], 'objcopy')
        run(['ld', '-m', 'elf_x86_64', '-r', '-z', 'noexecstack', '-o', o] + self.parts + [b], 'ld -r')
        have = syms(o)
        loc = [x for x, k in have.items() if k.isupper() and not self.ref.get(x, 'a').isupper() and not re.match(r'_R|c2r_|__c2r_', x)]
        wk = [x for x, k in have.items() if k.isupper() and self.ref.get(x) in ('W', 'V')]
        a = ['--localize-symbol=' + x for x in loc] + ['--weaken-symbol=' + x for x in wk]
        if a: run(['objcopy'] + a + [o], 'objcopy')
        os.remove(b); os.remove(b + '.names')
        return o
