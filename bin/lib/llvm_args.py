"""llvm_args.py: which static functions of a unit's Rust LLVM gave other arguments than their text has. LLVM drops an argument that a static function doesn't read and moves the others up,
hands over what a pointer points at instead of the pointer, drops a result nobody reads; and rustc passes a structure otherwise than C; the caller's code agrees, so nothing in the kernel is wrong. But a probe or a BPF program that finds
the function by its C name reads the registers by the C prototype, and would read others without an error. gcc names its own of that kind NAME.isra.0; so does the driver here
(k3.plain_names). Read from LLVM's last IR (rustc's --emit llvm-ir beside the object): its signature against the text's."""
import re
import signatures as S

LLVM = {'p': 'ptr', 'b': 'i1', 'u8': 'i8', 'u16': 'i16', 'u32': 'i32', 'u64': 'i64', '-': 'void'}


def texts(text):
    """{function: (result, [(argument, type)...])} of the Rust, a type as LLVM has it, None where the text's is a structure by value."""
    text = re.sub(r'//[^\n]*', '', text)
    alias, r = S.aliases(text), {}
    for name, _, args, ret in S.functions(text):
        k = lambda t: LLVM.get(S.kind(t, alias))
        a = [x.split(':', 1) if ':' in x else (x, x) for x in args if '...' not in x]
        r.setdefault(name, []).append((k(ret) if ret else 'void', [(re.sub(r'^\s*(mut\s+|ref\s+)?(r#)?', '', n).strip(), k(t)) for n, t in a if t.strip() != '()']))
    return {n: x[0] for n, x in r.items() if len(x) == 1}


def irs(ll):
    """{symbol: (local, result, [(type, name, attributes)...])} of the functions the IR defines; and {symbol: the places, from 0, of its arguments that a call hands a poison for}."""
    r, bad = {}, {}
    for l in ll.split('\n'):
        if l.startswith('define '):
            m = re.match(r'define (.*?)@("?)([\w.$]+)\2\(', l)
            i, d = m.end(), 1
            while d: d += {'(': 1, ')': -1}.get(l[i], 0); i += 1
            args, by_place = [], ''
            for x in S.split(l[m.end():i - 1]):
                if ' sret(' in x: by_place = 'place ' + re.search(r'sret\(\[(\d+) x i8\]', x)[1]     # (a structure for a result, of so many bytes)
                if by_place and not args and ' sret(' in x or x == '...': continue
                t = re.match(r'(\{.*?\}|\[.*?\]|<.*?>|[\w.]+)', x)[1]; n = re.search(r'%("?)([\w.]+)\1$', x)
                args.append((t, n[2] if n else '', x))
            r[m[3]] = (' internal ' in ' ' + m[1] or ' private ' in ' ' + m[1], by_place or re.search(r'(\{[^{}]*\}|\[[^\]]*\]|<[^>]*>|void|ptr|i\d+)\s*$', m[1])[1], args)
        elif 'poison' in l or 'undef' in l:
            m = re.search(r'\bcall\b[^@]*@("?)([\w.$]+)\1\((.*)\)', l)
            if m:
                x = [a for a in S.split(m[3]) if ' sret(' not in a]
                for k, a in enumerate(x):
                    if re.search(r'\b(poison|undef)$', a): bad.setdefault(m[2], set()).add(k)
    return r, bad


def eightbytes(a, b):
    """Whether a structure's two parts have a register each in C, too: one of them is as wide as a register (two small ones share it)."""
    return a in ('ptr', 'i64') or b in ('ptr', 'i64')


def differs(src, ir, arm64=False):
    """What LLVM's signature IR has otherwise than the text's SRC; '' if nothing. ARM64: there C, too, hands a structure of more than 16 bytes over by its place (AAPCS64), where x86-64 copies it to the stack."""
    (ret, want), (_, got_ret, got) = src, ir
    why, i, all_ = [], 0, {n for n, _ in want}
    same = lambda have, n: have.startswith(n) and have[len(n):].isdigit() and have not in all_      # LLVM numbers a name that it has twice
    if got_ret == 'void' and ret != 'void': why.append('result gone')
    elif got_ret.startswith('place'):                               # as C gives one of more than 16 bytes, and no smaller one
        if int(got_ret[6:]) <= 16: why.append('result, %s bytes, by its place' % got_ret[6:])
    elif ret is None and got_ret[0] == '{':
        x = S.split(got_ret.strip('{} '))
        if len(x) != 2 or not eightbytes(*x): why.append('result in %d parts' % len(x))
    elif ret is not None and ret != got_ret: why.append('result %s, not %s' % (got_ret, ret))
    for n, t in want:
        have = got[i] if i < len(got) else None
        if t is None:                                               # a structure: its parts, one by one, as Rust's convention gives them
            parts = []
            while i < len(got) and re.sub(r'\.\d+(\.\w+)*$', '', got[i][1]) == n: parts.append(got[i]); i += 1
            if not parts and have and re.fullmatch(r'\d+', have[1]): parts.append(have); i += 1
            m = parts and re.search(r'dereferenceable\((\d+)\)', parts[0][2])
            if not parts: why.append('%s gone' % n)
            elif parts[0][0] == 'ptr' and m and len(parts) == 1 and arm64 and int(m[1]) > 16: pass
            elif parts[0][0] == 'ptr' and m and len(parts) == 1: why.append('%s, %s bytes, by its place' % (n, m[1]))
            elif len(parts) == 1 and '.' in parts[0][1]: why.append('a part of %s gone' % n)
            elif len(parts) > 2 or len(parts) == 2 and not eightbytes(parts[0][0], parts[1][0]): why.append('%s in %d parts' % (n, len(parts)))
            continue
        if have and (have[1] == n or re.fullmatch(r'\d*', have[1]) or same(have[1], n)) and have[0] == t: i += 1; continue
        if have and (have[1].split('.')[0] == n or same(have[1].split('.')[0], n)): why.append('%s: %s, not %s' % (n, have[0], t)); i += 1; continue
        why.append('%s gone' % n)
    if i < len(got): why.append('%d more: %s' % (len(got) - i, ' '.join(x[0] + ' ' + x[1] for x in got[i:])))
    return '; '.join(why)


def changed(text, ll, own, arm64=False):
    """{function: what differs} of the unit's static functions; OWN gives a symbol's C name, or none. And {function: the arguments that a call of its unit gives a poison for}: LLVM does so where the
    function, which it can't change because others call it, doesn't read them."""
    src, (ir, bad) = texts(text), irs(ll)
    r = {}
    for s, x in ir.items():
        n = own(s)
        if x[0] and n in src:
            w = differs(src[n], x, arm64)
            if w: r[n] = w
    un = {}
    for s, ks in bad.items():
        if s not in ir: continue
        n, a = own(s) or s, ir[s][2]
        t = [x for x, _ in src[n][1]] if n in src and len(src[n][1]) == len(a) else [x[1] for x in a]
        k = [t[k] or 'argument %d' % (k + 1) for k in sorted(ks) if k < len(t)]
        if k: un[n] = ' '.join(k)
    return r, un
