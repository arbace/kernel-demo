"""What an object's functions have of the hardening that Alpine's C has by gcc's options (plan/HARDENING.md): the stack guard, the registers cleared at a return, signed returns. x86-64 and arm64.
  hardened.py show OBJECT [FUNCTION...]        a line a function: guard, returns, what each return leaves uncleared of what the function names
  hardened.py sum OBJECT...                    the same, summed over objects
Read from the disassembly and its relocations (llvm-objdump; HARDENED_OBJDUMP names one that isn't on the path), so of what stands in the object, not of what the compiler was told."""
import hashlib, os, re, subprocess, sys

OFFSET = int(os.environ.get('HARDENED_GUARD_OFFSET', '0'))     # arm64: the guard's place behind what sp_el0 holds (asm-offsets' TSK_STACK_CANARY)
OBJDUMP = os.environ.get('HARDENED_OBJDUMP', 'llvm-objdump')
# x86-64: each name a register has, and the whole register's
X = {}
for r in 'ax', 'bx', 'cx', 'dx':
    for n in 'r' + r, 'e' + r, r, r[0] + 'l', r[0] + 'h': X[n] = 'r' + r
for r in 'si', 'di', 'bp', 'sp':
    for n in 'r' + r, 'e' + r, r, r + 'l': X[n] = 'r' + r
for i in range(8, 16):
    for s in '', 'd', 'w', 'b': X['r%d%s' % (i, s)] = 'r%d' % i
CALL_USED = {'x86': ['rax', 'rcx', 'rdx', 'rsi', 'rdi', 'r8', 'r9', 'r10', 'r11'], 'arm': ['x%d' % i for i in range(19) if i not in (16, 17, 18)] + ['x16', 'x17', 'x18']}
PIECE = '__return_clear_'                                       # a return by one of our pieces of code, whose name says what it clears before the thunk (harden.py)
SHORT = {'rax': 'ax', 'rcx': 'cx', 'rdx': 'dx', 'rsi': 'si', 'rdi': 'di', 'r8': '8', 'r9': '9', 'r10': '10', 'r11': '11'}
RESULT = {'x86': ('rax', 'rdx'), 'arm': ('x0', 'x1')}


def lines(o):
    """[(function, [(instruction, its operands, its relocation or '', where that stands: section, offset)])] of O, padding left out, and which machine."""
    t = subprocess.run([OBJDUMP, '-dr', '--no-show-raw-insn', o], capture_output=True, text=True, check=True).stdout.splitlines()
    arch = 'arm' if any('aarch64' in l for l in t[:4]) else 'x86'
    fs, sec = [], None
    for l in t:
        if m := re.match(r'Disassembly of section (.+):$', l): sec = m[1]
        elif m := re.match(r'[0-9a-f]+ <(.+)>:$', l): fs.append((m[1], []))
        elif m := re.match(r'\s+([0-9a-f]+):\s+(R_\S+)\s+(\S+)', l):
            if fs and fs[-1][1]: fs[-1][1][-1][2] += (' ' if fs[-1][1][-1][2] else '') + m[3]; fs[-1][1][-1][3] = (sec, int(m[1], 16))
        elif (m := re.match(r'\s*[0-9a-f]+:\s+(\S+)\s*(.*)', l)) and fs and not m[1].startswith('nop'):
            fs[-1][1].append([m[1], re.sub(r'\s*(#|//) .*', '', m[2]), '', None])
    return arch, [f for f in fs if f[1] and not re.match(r'\.L|__pfx_|__cfi_|__SCT__', f[0])]          # (__SCT__NAME: a static call's jump with a mark behind it that never runs, the kernel's own)


def regs(arch, i):
    """The call-used general registers that instruction I names, a memory operand's among them."""
    if arch == 'x86': return {X[r] for r in re.findall(r'%(\w+)', i[1]) if X.get(r) in CALL_USED['x86']}
    return {'x' + r for r in re.findall(r'\b[xw](\d+)\b', i[1]) if 'x' + r in CALL_USED['arm']}


def cleared(arch, i):
    if arch == 'x86':
        m = re.fullmatch(r'%(\w+), %(\w+)', i[1]) if i[0] in ('xorl', 'xorq') else None
        return X[m[1]] if m and m[1] == m[2] and m[1] in X else None
    m = re.fullmatch(r'([xw])(\d+), #0x0', i[1]) if i[0] in ('mov', 'movz') else None
    return 'x' + m[2] if m else None


def is_piece(n):
    """Is N a piece's name as harden.turns makes it, its registers in SHORT's order?"""
    return bool(re.match(re.escape(PIECE) + r'(?=.)' + '_?'.join('(?:%s)?' % s for s in SHORT.values()) + '$', n))


def pieces_text(names):
    """The pieces NAMES in assembly: each clears what its name says and returns by the kernel's thunk. In .noinstr.text, for functions there jump to them too, and may go to no other section."""
    e = {'8': '%r8d', '9': '%r9d', '10': '%r10d', '11': '%r11d'}
    return '\t.section .noinstr.text, "ax", @progbits\n' + ''.join('\t.balign 16\n\t.skip 16, 0x90\n\t.globl %s\n\t.type %s, @function\n%s:\n' % (n, n, n) + ''.join(
        '\txorl %s, %s\n' % ((e.get(s, '%e' + s),) * 2) for s in n[len(PIECE):].split('_')) + '\tjmp __x86_return_thunk\n\t.size %s, .-%s\n' % (n, n) for n in sorted(names)) + '\t.section .note.GNU-stack, "", @progbits\n'


def pieces_wrong(o):
    """[(piece, what)]: the pieces in O, an object or a linked kernel, that aren't what their names say: those registers cleared, nothing else, then the thunk."""
    r = []
    for f, c in lines(o)[1]:
        if not f.startswith(PIECE): continue
        want, got = by_piece(('', '', f)), [cleared('x86', i) for i in c[:-1]]
        if set(got) != want or len(got) != len(want): r.append((f, 'clears %s, its name says %s' % (' '.join(sorted(map(str, got))) or 'nothing', ' '.join(sorted(want)))))
        if c[-1][0] != 'jmp' or '__x86_return_thunk' not in c[-1][1] + c[-1][2]: r.append((f, 'ends by %s %s' % (c[-1][0], c[-1][2] or c[-1][1])))
    return r


def lay(objs, to):
    """The pieces that the objects OBJS ask for, once, as the object TO: its path, or None where they ask for none. A kernel has one such object, and so has each module: no piece is exported."""
    ps = set()
    for o in objs:
        for l in subprocess.run(['nm', '-u', o], capture_output=True, text=True, check=True).stdout.split():
            if l.startswith(PIECE): ps.add(l)
    if not ps: return None
    if bad := sorted(p for p in ps if not is_piece(p)): raise SystemExit('pieces: no such piece: ' + ' '.join(bad))
    with open(to + '.S', 'w') as f: f.write(pieces_text(ps))
    subprocess.run(['as', '-o', to, to + '.S'], check=True); os.remove(to + '.S')
    if bad := pieces_wrong(to): raise SystemExit('pieces: ' + '; '.join('%s %s' % x for x in bad))
    return to


def is_return(arch, i):
    return i[0].startswith('ret') or arch == 'x86' and i[0] == 'jmp' and ('__x86_return_thunk' in i[2] or i[2].startswith(PIECE))


def by_piece(i):
    """The registers that the piece clears by which the return I goes; none where it goes by the thunk itself."""
    return {r for r, s in SHORT.items() if s in re.sub(r'[-+]0x[0-9a-f]+$', '', i[2])[len(PIECE):].split('_')} if i[2].startswith(PIECE) else set()


def addressed(arch, code):
    """Does this code make an address of its own frame, or index into it? If not, it has no array and no local whose address goes anywhere: what a guard is for. (Saving the pointer itself in the frame
    pointer, and moving it, are none.)"""
    sp = 'rsp' if arch == 'x86' else 'sp'
    fp = arch == 'x86' and any(i[0] == 'movq' and i[1] == '%rsp, %rbp' for i in code[:6])
    for i in code:
        if arch == 'arm':
            if re.match(r'(add|sub|mov)$', i[0]) and re.search(r', sp\b', i[1]) and not re.match(r'(sp|x29), sp\b', i[1]): return True
            if re.search(r'\[sp, [xw]\d', i[1]): return True
            continue
        base = '%rsp' if not fp else '%(?:rsp|rbp)'
        if i[0] == 'leaq' and re.search(r'\(' + base + r'[,)]', i[1]) and not re.search(r', %(rsp|rbp)$', i[1]): return True
        if i[0] == 'movq' and re.match(r'%rsp, %r', i[1]) and i[1] != '%rsp, %rbp': return True
        if re.search(r'\(' + base + r',%r', i[1]) or re.search(r'\(%r\w+,' + base + r'\b', i[1]): return True
    return False


def digest(code):
    """The function's instructions, but for where its calls and branches go: the same code at another place is the same."""
    return hashlib.sha256('\n'.join(i[0] + ' ' + ('' if '<' in i[1] or i[2] else i[1]) for i in code).encode()).hexdigest()[:16]


def look(arch, code, name=''):
    """{guard: how often the guard is read; places: what it is read by; fail: calls of __stack_chk_fail; returns: [(cleared, left)]; signs, checks: arm64's return addresses}"""
    named = set().union(*(regs(arch, i) for i in code)) if code else set()
    r = dict(guard=0, places=set(), fail=0, returns=[], tails=0, signs=0, checks=0, thunk=0, bare=0, through=0, open=0, addressed=addressed(arch, code), naked=set(), code=digest(code), at=[], first=0, second=0, pieces=0, own=0)
    for k, i in enumerate(code):
        # (start_kernel sets the word: a store to it, or its address made as a number)
        if 'stack_chk_guard' in i[2] and not re.match(r'\$|%r\w+, %gs:', i[1] if i[0] == 'movq' else '') or OFFSET and i[0] == 'ldr' and re.search(r'\[x\d+, #0x%x\]' % OFFSET, i[1]) and any(re.search('(?i)sp_el0', x[1]) for x in code[max(0, k - 24):k]):
            r['guard'] += 1; r['places'].add(re.sub(r'[-+]0x[0-9a-f]+$', '', i[2]) or 'sp_el0')
        if re.match(r'__stack_chk_fail\b', i[2]): r['fail'] += 1
        # x86-64: returns by the kernel's thunk and bare ones; calls and jumps through a register by a thunk, and open ones
        if arch == 'x86':
            r['thunk'] += '__x86_return_thunk' in i[2] or i[2].startswith(PIECE); r['pieces'] += i[2].startswith(PIECE); r['bare'] += i[0].startswith('ret'); r['through'] += '__x86_indirect_thunk_' in i[2]
            r['open'] += i[0].startswith(('call', 'jmp')) and i[1].startswith('*') and 'pv_ops' not in i[2]      # (the hypervisor's table: written over when the kernel starts)
        if i[0] in ('paciasp', 'pacibsp'): r['signs'] += 1
        if i[0] in ('autiasp', 'autibsp', 'retaa', 'retab'): r['checks'] += 1
        # (a call in the last place may be behind a condition: je OTHER)
        if (i[0] == 'b' if arch == 'arm' else i[0].startswith('j')) and (i[2] and '__x86_return_thunk' not in i[2] and not i[2].startswith(PIECE) or not i[2] and (m := re.search(r'<([^+>]+)>', i[1])) and m[1] != name): r['tails'] += 1
        if is_return(arch, i):
            c, j = by_piece(i), k - 1
            while j >= 0 and (x := cleared(arch, code[j])): c.add(x); j -= 1
            r['own'] += bool(c - by_piece(i)); r['at'].append(i[3]); r['second'] += arch == 'x86' and 'rdx' in named and 'rdx' not in c; r['first'] += arch == 'x86' and 'rax' not in c and ('rax' in named or any(x[0].startswith('call') for x in code))      # (a result's registers, where there is one)
            r['returns'].append((frozenset(c), frozenset(named - c - set(RESULT[arch]))))
    return r


def aliases(o):
    """{name: all the names at its place}: the functions of the object O that have more than one (the disassembly shows one). A place is a section and an address: in an object each section begins at 0,
    and by the address alone NAME_init of .init.text is NAME_exit of .exit.text, which has no result."""
    at = {}
    for p in map(str.split, subprocess.run(['readelf', '-sW', o], capture_output=True, text=True, check=True).stdout.splitlines()):
        if len(p) == 8 and p[3] == 'FUNC' and p[6].isdigit(): at.setdefault((p[6], int(p[1], 16)), set()).add(p[7])
    return {n: ns for ns in at.values() if len(ns) > 1 for n in ns}


def table(o):
    arch, fs = lines(o)
    t = {f: look(arch, c, f) for f, c in fs}
    bodies = {body_of(n) for n in map(last, t)} - {None}
    for f in t:          # (what the few lines around a body leave, not what the body does)
        if last(f) in bodies: t[f]['naked'] = set().union(*(l for _, l in t[f]['returns']))
    return arch, t


def whole(t):
    """The same table by the name in the C, one entry a function: gcc's FUNCTION.cold and the like counted with FUNCTION, a static function's Rust name (its last part) as gcc's. {name: look}, and
    {name: [the names in the object]}. Two static functions of one name in one object are one entry here. T is a table, or an object's file, read here for the judge: where a frame is given back between
    the clearing and the return (c2r's own lines: `xorl %r11d, %r11d; popq %rbp; jmp`), the two change places, for neither touches what the other does."""
    def before(code):
        code = list(code)
        for k in [k for k, i in enumerate(code) if is_return('x86', i)]:
            j = k
            while j and (cleared('x86', code[j - 1]) or gives(code[j - 1])): j -= 1
            z = compared(code, j)
            code[j:k] = [i for i in code[j:k] if gives(i)] + z + [i for i in code[j:k] if not gives(i)]
        return code
    def compared(code, j):
        """The guard compared before the instruction J, `subq %gs:GUARD, %r11; jne` to a call of __stack_chk_fail: who comes by has 0 in the register, as if it were cleared there."""
        if j < 2 or code[j - 1][0] != 'jne' or code[j - 2][0] != 'subq' or 'stack_chk_guard' not in code[j - 2][2] or not (m := re.fullmatch(r'%gs:\S+, %(r\d+|r[a-d]x|r[sd]i)', code[j - 2][1])): return []
        to = re.match(r'0x([0-9a-f]+)\b', code[j - 1][1])
        if not to or not any(i[0].startswith('call') and re.match(r'__stack_chk_fail\b', i[2]) and i[3] and i[3][1] == int(to[1], 16) + 1 for i in code): return []
        x = next(k for k, r in X.items() if r == m[1] and k != m[1]); return [['xorl', '%%%s, %%%s' % (x, x), '', None]]
    gives = lambda i: i[0] == 'popq' and i[1] == '%rbp' or i[0] in ('leave', 'leaveq') or i[0] == 'addq' and re.fullmatch(r'\$0x[0-9a-f]+, %rsp', i[1])
    if isinstance(t, str):
        o, (arch, t) = t, table(t)
        for f, c in lines(o)[1] if arch == 'x86' else ():
            if (b := before(c)) != c: t[f] = dict(look(arch, b, f), code=t[f]['code'], naked=t[f]['naked'])
        for f in t:
            if t[f]['naked']: t[f]['naked'] = set().union(*(l for _, l in t[f]['returns']))
    w, named = {}, {}
    for f, r in t.items():
        n = last(f)
        named.setdefault(n, []).append(f)
        if n not in w: w[n] = dict(r, places=set(r['places']), returns=list(r['returns']), at=list(r['at'])); continue
        for k, v in r.items():
            if k in ('places', 'addressed', 'naked'): w[n][k] |= v
            elif k == 'code': w[n][k] += ' ' + v
            else: w[n][k] += v
    # c2r's `c2r_ra_NAME` is the body of a naked NAME that does nothing but call it: one function in the C. What the body clears stays cleared, for the call is the last that NAME does with registers
    for m, n in [(m, body_of(m)) for m in w if body_of(m) in w]:
        a, b = w[n], w.pop(m)
        done = frozenset.intersection(*(c for c, _ in b['returns'])) if b['returns'] else frozenset()
        a.update({k: 0 for k, x in (('first', 'rax'), ('second', 'rdx')) if x in done})
        for k in 'guard', 'fail', 'tails', 'signs', 'checks', 'thunk', 'bare', 'through', 'open', 'at', 'first', 'second', 'pieces', 'own': a[k] += b[k]
        a['returns'] = [(c | done, l - done) for c, l in a['returns']]; a['naked'] = set().union(*(l for _, l in a['returns'])); a['returns'] += b['returns']; a['places'] |= b['places']; a['addressed'] = b['addressed']; a['code'] = b['code']
    return w, named


def body_of(n):
    """NAME, of which c2r's `c2r_ra_NAME` is the body; `c2r_ra_16q___request_module` where NAME holds two underscores or begins with one (its length, a q); None for any other function."""
    m = re.match(r'c2r_ra_(?:\d+q_)?(.+)', n)
    return m and m[1]


def last(f):
    """The C's name of an object's function: `_RNvCsHASH_4unit3foo`, `foo.isra.0.cold`, c2r's `c2r_rs_HASH_foo` (a static one that assembly names) and `foo.c2r_weak` are foo."""
    if not f.startswith('_R'): return re.sub(r'^c2r_rs_[0-9a-f]{8}_|\.(isra|constprop|part|cold|lto_priv|llvm|c2r_weak).*$', '', f)
    s = re.match(r'_R[A-Za-z]*?Cs[0-9A-Za-z]*_', f)        # (the crate's hash holds digits too, which may be just the length of what follows)
    for m in re.compile(r'(?=([1-9]\d*))').finditer(f, s.end() if s else 0):          # LENGTH, an underscore before a name that begins with one or a digit, NAME
        a = m.end(1); a += f[a:a + 1] == '_'
        if len(f) - a == int(m[1]): return f[a:]
    return f


def size(rs):
    """The bytes that clear the registers RS."""
    return sum(4 if x[0] == 'x' else 3 if x[1:].isdigit() else 2 for x in rs)


def show(o, names):
    arch, t = table(o)
    for f, r in t.items():
        if names and f not in names: continue
        print('%s\tguard %s fail %d\tsigns %d checks %d\t%s' % (f, r['guard'] and '%d by %s' % (r['guard'], ','.join(sorted(r['places']))), r['fail'], r['signs'], r['checks'],
              '; '.join('clears %s leaves %s' % (','.join(sorted(c)) or '-', ','.join(sorted(l)) or '-') for c, l in r['returns']) or 'no return'))


def total(os_):
    n = dict(functions=0, guarded=0, returns=0, whole=0, mixed=0, bytes=0, cleared=0, signed=0)
    left = {}
    for o in os_:
        for f, r in table(o)[1].items():
            n['mixed'] += bool(r['tails'] and r['returns']); n['functions'] += 1; n['guarded'] += r['fail'] > 0; n['signed'] += r['signs'] > 0
            for c, l in r['returns']:
                n['returns'] += 1; n['whole'] += not l; n['bytes'] += size(l); n['cleared'] += size(c)
                for x in l: left[x] = left.get(x, 0) + 1
    print(' '.join('%s %d' % x for x in n.items()), 'left', ' '.join('%s:%d' % x for x in sorted(left.items(), key=lambda x: -x[1])))


if __name__ == '__main__':
    a = sys.argv[1:]
    if a[:1] == ['show'] and len(a) > 1: show(a[1], a[2:])
    elif a[:1] == ['sum'] and len(a) > 1: total(a[1:])
    else: print(__doc__); sys.exit(2)
