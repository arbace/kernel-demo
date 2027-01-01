#!/usr/bin/env python3
"""signatures.py RS...: what the judge of `repr-asm x86m compare --judge` reads, from the units' Rust: a line NAME RESULT [ARGUMENT...] for each
function with the C calling convention, its types p (a pointer), b, u8 u16 u32 u64 (an integer of either sign), - (none). A function that takes or
gives a structure by value, or whose convention is Rust's own, has its name alone (where its arguments lie is not known here), and is told on stderr.
SIZES=FILE, a crate of the kernel's headers (kernel.rs), whose assertions say how large each structure is: a pointer to one is p and its size (p40); to anything else, whose number isn't known, p.
UNREAD=FILE, a batch's NAME.args.tsv: an argument that the Rust doesn't read, and that LLVM's callers leave unset, is - (not compared)."""
import glob, hashlib, os, re, sys

INT = {**{s + str(n): 'u%d' % n for s in 'iu' for n in (8, 16, 32, 64)}, 'usize': 'u64', 'isize': 'u64', 'bool': 'b', 'c_char': 'u8', 'c_int': 'u32', 'c_uint': 'u32',
       'c_long': 'u64', 'c_ulong': 'u64', '()': '-', '!': '-'}

SIZE = {}


def split(s):
    out, d, cur = [], 0, ''
    for i, c in enumerate(s):
        if c in '([{<': d += 1
        elif c in ')]}' or c == '>' and s[i - 1] != '-': d -= 1
        if c == ',' and not d: out.append(cur); cur = ''
        else: cur += c
    return [x.strip() for x in out + [cur] if x.strip()]


def kind(t, alias, deep=0):
    t = t.strip()
    if (m := re.match(r'(?:\*(?:mut|const)|&(?:mut)?)\s*(?:\w+::)*(\w+)$', t)) and 0 < SIZE.get(m[1], 0) < 2 ** 31: return 'p%d' % SIZE[m[1]]
    if t.startswith(('*', '&')) or re.match(r'(::)?(core::option::)?Option<\s*(unsafe )?(extern "C" )?fn\b', t): return 'p'
    if t in INT: return INT[t]
    n = t.split('::')[-1]
    if n in alias and deep < 9: return kind(alias[n], alias, deep + 1)
    return INT.get(n)


def aliases(text):
    alias = {m[1]: m[2] for m in re.finditer(r'(?m)^\s*(?:pub )?type (\w+) = ([^;]+);', text)}
    alias.update({m[2]: m[1] for m in re.finditer(r'#\[repr\((\w+)\)\]\s*(?:#\[[^\]]*\]\s*)*(?:pub )?enum (\w+)', text) if m[1] in INT})
    return alias


def functions(text):
    """(name, what stands before it on its line, arguments, result's type or None) of each function that the text defines."""
    for m in re.finditer(r'\bfn (?:r#)?(\w+)\s*\(', text):
        i, d = m.end(), 1
        while d: d += {'(': 1, ')': -1}.get(text[i], 0); i += 1
        end = re.compile(r'[{;]').search(text, i)
        if not end or end[0] == ';': continue                       # a declaration
        ret = re.match(r'\s*->\s*(.*?)\s*$', text[i:end.start()], re.S)
        yield m[1], text[text.rfind('\n', 0, m.start()) + 1:m.start()], split(text[m.end():i - 1]), ret and ret[1]


def signatures(text):
    text = re.sub(r'//[^\n]*', '', text)
    alias = aliases(text)
    for name, head, args, ret in functions(text):
        if 'extern "C"' not in head: yield name, None, "Rust's convention"; continue
        ks = [re.sub(r'^p\d+$', 'p', kind(ret, alias) or '') or None if ret else '-'] + [kind(a.split(':', 1)[1], alias) if not re.match(r'(mut\s+)?c2r_(os|cp)\d', a) else '-' for a in args if '...' not in a]     # c2r_os...: an object's size, c2r_cp...: whether a number is known; parameters of our own that C's lacks
        if None in ks: yield name, None, 'a structure by value'
        else: yield name, ks, ''


if __name__ == '__main__':
    seen, n, out, off = set(), 0, [], []
    unread = {}
    if os.environ.get('SIZES'): SIZE.update((m[1], int(m[2])) for m in re.finditer(r'size_of::<(\w+)>\(\) == (\d+)', open(os.environ['SIZES']).read()))
    if os.environ.get('UNREAD'):
        for l in open(os.environ['UNREAD']):
            p = l.rstrip('\n').split('\t')
            if len(p) == 4 and p[1] == 'unread': unread[p[0], p[2]] = p[3].split()
    for f_ in sorted(sum((glob.glob(a + '/*.rs') if os.path.isdir(a) else [a] for a in sys.argv[1:]), [])):
        text = open(f_, 'rb').read()
        print('# unit', os.path.basename(f_)[:-3], hashlib.sha256(text).hexdigest())     # whose the lines after it are (bin/lib/compare_record.py)
        pi = '__pi_' if os.path.basename(f_).startswith('arch__x86__boot__startup__') else ''     # position independent: the kernel's build renames its symbols
        gone = {f: w for (u, f), w in unread.items() if u == os.path.basename(f_)[:-3]}
        names = {n: [re.sub(r'^\s*(mut\s+)?(r#)?', '', a.split(':')[0]).strip() for a in args if '...' not in a] for n, _, args, _ in functions(text.decode())} if gone else {}
        for name, ks, why in signatures(text.decode()):
            if ks and name in gone:
                for k, a in enumerate(names[name]):
                    if a in gone[name]: ks[k + 1] = '-'; off.append(name + ' ' + a)
            name = pi + name
            if name in seen: print('# also', name); continue
            seen.add(name)
            if ks is None: out.append('%s (%s)' % (name, why)); print(name)
            else: print(name, *ks); n += 1
    if off: print('unread: %d arguments of %d functions: %s' % (len(off), len({x.split()[0] for x in off}), ', '.join(off)), file=sys.stderr)
    print('signatures: %d functions, %d left out%s' % (n, len(out), ': ' + ', '.join(out) if out else ''), file=sys.stderr)
    sys.exit(0 if n else 1)
