"""A unit's Rust with the hardening its C has by gcc's options (plan/HARDENING.md): the stack guard behind %gs, the registers cleared at a return. RUST_HARDEN=1 puts `rustc` here in the place of
k3.py's; without it nothing of this is part of an object or of its key.
  harden.py try RS O [--flags FILE]      one text compiled so, FILE its options a line each (bin/rust-harden --flags and a sysroot's when left out; arm64's by its target); then what `refuse` says of O
  harden.py beside GCC RUST              what gcc's object of a unit has and the Rust's hasn't, a function a line; status 1 if a guard is missing
  harden.py units TO LIST                units compiled with and without, beside gcc's, function by function; nothing linked (`units` says what LIST holds)
  harden.py image VMLINUX                the pieces in a linked kernel: each clears what its name says and ends by a return that the kernel will patch
  harden.py left OBJECTS                 the registers left behind a return where gcc clears them, of all units of a kernel (its objects.tsv; K1_REF: the C's build); status 1 if there are any
  harden.py controls                     each step left out or done wrong, on a text of its own: `refuse` must name the fault
How: LLVM's pass that forces attributes takes them from a file, a function a line, so the functions are listed first (the IR before any pass) and each is told what gcc's options tell the C: the
registers, the guard, on arm64 the signed return. The guard is read from %gs:MARK (x86-64) or by the name __stack_chk_guard (arm64), and Arbace's objcopy --stack-guard makes each such read gcc's.
LLVM says nothing about a file that isn't there or an attribute misspelt: so the object itself is asked, always."""
import concurrent.futures as cf, contextlib, hashlib, inspect, multiprocessing, os, re, shutil, socket, subprocess, sys, tempfile, threading, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hardened

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
GUARD = '__ref_stack_chk_guard'
ZERO, STRONG, SIGNED = 'zero-call-used-regs=used-gpr', 'sspstrong', ('sign-return-address=non-leaf', 'sign-return-address-key=a_key')
ARBACE = os.environ.get('ARBACE', '')


def out(c, **k): return subprocess.run(c, capture_output=True, text=True, check=True, **k).stdout
def mark(): return int(out([REPO + '/bin/rust-harden', '--mark']))
def without(): return {tuple(l.split('\t')[:2]) for l in open(REPO + '/plan/guard-none.tsv') if l[0] != ';'}

def read(): return {tuple(l.split('\t')[1:3]): l.rstrip('\n').split('\t')[3] for l in open(REPO + '/plan/guard-read.tsv') if l[0] != ';'}


def functions(ir):
    """The functions the module IR (its text) defines."""
    return [m[1] or m[2] for m in re.finditer(r'(?m)^define [^@]*@(?:"([^"]+)"|([\w.$]+))\(', ir)]


def second(ir):
    """The functions of the module IR whose result may stand in rdx too (two registers of it); those that aren't called as C's or Rust's own are: of these none is turned; and those without a result.
    One that writes its result where its caller says (`sret`) is void there, but returns that place in rax, as the machine's convention has it: it has a result."""
    two, other, void = set(), set(), set()
    for m in re.finditer(r'(?m)^define ([^@]*)@(?:"([^"]+)"|([\w.$]+))\((.*)', ir):
        n = m[2] or m[3]
        if re.search(r'[{\[<]|\bi(?:6[5-9]|[7-9]\d|\d{3,})\b|\bx86_fp80\b', re.sub(r'\b(?:range|align|dereferenceable(?:_or_null)?|captures|nofpclass)\([^)]*\)', '', m[1])): two.add(n)
        if m[1].split()[-1:] == ['void'] and ' sret(' not in m[4]: void.add(n)
        if re.search(r'\b(?:preserve_\w+cc|coldcc|cc ?\d+|x86_\w+cc|anyregcc|ghccc)\b', m[1]): other.add(n)
    return two, other, void


def turns(o, names, two, other, void):
    """[(section, place, the thunk, the piece)]: the returns of O's functions NAMES that leave a register, for a call in the last place hands on in it, or rax though they have no result, each to go by the piece
    that clears those (guard/retargeted of Arbace turns the jump: no code moves). An assembly function's isn't touched, nor a naked one's. A piece clears a register's forerunners too, which no caller may read
    either: r9's r8, r8's rcx, rcx's rsi, rsi's rdi; r10's r11. So there are 47 at most, 6 by 2 by 2 by 2 less the empty one."""
    r, also = [], hardened.aliases(o)
    for f, x in hardened.table(o)[1].items():
        f = next((n for n in sorted(also.get(f, ())) if n in names), f)      # (`.set WEAK, NAME`: the module defines NAME)
        if f not in names or f in other or not (x['tails'] or x['first'] and f in void): continue
        for (c, l), at in zip(x['returns'], x['at']):
            l = set(l) if x['tails'] else set()
            if x['tails'] and x['second'] and 'rdx' not in c and f not in two: l.add('rdx')
            if x['first'] and 'rax' not in c and f in void: l.add('rax')
            for a, b in ('r9', 'r8'), ('r8', 'rcx'), ('rcx', 'rsi'), ('rsi', 'rdi'), ('r10', 'r11'): l |= {b} if a in l else set()
            if l and at: r.append(at + ('__x86_return_thunk', hardened.PIECE + '_'.join(s for k, s in hardened.SHORT.items() if k in l)))
    return r


def guarded_unit(command):
    """Does the C of this command get a guard? The last of its words on it counts; None, no command: yes."""
    w = [x for x in (command or '-fstack-protector-strong').split() if re.match(r'-f(no-)?stack-protector', x)]
    return bool(w) and w[-1] == '-fstack-protector-strong'


def compile(run, rs, crate, o, more=(), ir=None, command=None, unit=None, zero=ZERO, place=True, arm=None, again=True, turn=True):
    """RUN(options, output words) compiles RS once; two or three times here. O, and IR as k3.rustc's. ARM: arm64's, the guard's place behind what sp_el0 holds."""
    run(list(more) + ['-Cno-prepopulate-passes'], 'llvm-ir=' + o + '.all.ll')
    ir_ = open(o + '.all.ll').read(); names = functions(ir_); sorts = second(ir_); os.remove(o + '.all.ll')
    bad = [n for n in names if ',' in n or '\n' in n]
    if bad: raise SystemExit('harden: %s: a function whose name a file of attributes can\'t hold: %s' % (rs, bad[0]))
    none, whole = without(), set()
    while True:
        with open(o + '.attrs', 'w') as f:
            for n in names:
                guard = [STRONG] if guarded_unit(command) and (unit or crate, n) not in none else []
                f.write(''.join('%s,%s\n' % (n, x) for x in [zero.replace('used-gpr', 'all-gpr') if n in whole else zero] + guard + list(SIGNED if arm else ())))
        run(list(more) + ['-Cllvm-args=-forceattrs-csv-path=' + o + '.attrs'], 'obj=' + o + (',llvm-ir=' + ir if ir else ''))
        # what an assembly statement alone names LLVM doesn't count as used: such a function clears all it may, by a compile more
        asm = {f for f, r in hardened.table(o)[1].items() if f in names and any(w == 'asm' for w, _ in left(r))} if again and not whole else set()
        if not asm: break
        whole = asm
    os.remove(o + '.attrs')
    if place and not os.path.exists(ARBACE + '/arbace/asm/guard.ae'): raise SystemExit('harden: ARBACE names no checkout with objcopy --stack-guard: %r' % ARBACE)
    if place: said_place(o, 'sp_el0+%d' % arm if arm else '%%gs:%d=%s' % (mark(), GUARD), turns(o, set(names), *sorts) if turn and not arm else ())


def said_place(o, where, turned=()):
    """The guard's place said in O, and its jumps TURNED (`turns`), by Arbace's objcopy: a process of its own, or the one that `served` keeps for this place."""
    at, _, to = os.environ.get('HARDEN_SERVED', '').partition(' '); o = os.path.abspath(o); line = '\t'.join([o, o + '.g'] + ([o + '.turn'] if turned else []))
    if turned:
        with open(o + '.turn', 'w') as f: f.write(''.join('%s\t%d\t%s\t%s\n' % t for t in turned))
    if to and to == where:
        with socket.socket(socket.AF_UNIX) as s:
            s.connect(at); s.sendall((line + '\n').encode())
            with s.makefile() as f: r = f.readline().rstrip('\n')
        if r != 'ok\t' + o: raise SystemExit('harden: %s: %s' % (o, r or 'the served objcopy ended'))
    else:
        with open(o + '.list', 'w') as f: f.write(line + '\n')
        r = subprocess.run([ARBACE + '/bin/repr-asm', 'objcopy', '--stack-guard=' + where, '@' + o + '.list'], capture_output=True, text=True); os.remove(o + '.list')
        if r.returncode: raise SystemExit('harden: %s: %s' % (o, '\n'.join(l for l in r.stdout.splitlines() if l.startswith(('refused', 'failed'))) or r.stderr[-600:]))
    if turned: os.remove(o + '.turn')
    os.replace(o + '.g', o)


@contextlib.contextmanager
def served():
    """While this holds, said_place, here and in this process's children (HARDEN_SERVED), has one objcopy for all x86-64 objects: its start is 3 s, an object some hundredths. One object at a time."""
    where, d = '%%gs:%d=%s' % (mark(), GUARD), tempfile.mkdtemp(prefix='hs')
    p = subprocess.Popen([ARBACE + '/bin/repr-asm', 'objcopy', '--stack-guard=' + where, '@-'], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, bufsize=1)
    s = socket.socket(socket.AF_UNIX); s.bind(d + '/s'); s.listen(64)
    def run():
        while True:
            try: c, _ = s.accept()
            except OSError: return
            with c, c.makefile('rw') as f:
                l = f.readline()
                try: p.stdin.write(l); f.write(p.stdout.readline())
                except OSError: pass
    threading.Thread(target=run, daemon=True).start()
    before = os.environ.get('HARDEN_SERVED'); os.environ['HARDEN_SERVED'] = d + '/s ' + where
    try: yield
    finally:
        os.environ.pop('HARDEN_SERVED')
        if before: os.environ['HARDEN_SERVED'] = before
        s.close(); p.stdin.close(); p.wait(); shutil.rmtree(d)


def left(r):
    """What of a function's look (hardened.look) isn't hardened, a class a line: `tail`, a register that a call in the last place hands on in another way out (LLVM clears it nowhere then); `asm`, one that
    is named and in no list LLVM keeps (an assembly statement's own); `naked`, one of c2r's own few lines around a function that asks for its return address: no pass of LLVM's changes those."""
    return sorted({('naked' if x in r['naked'] else 'tail' if r['tails'] else 'asm', x) for c, l in r['returns'] for x in l})


def refuse(o, zero=True):
    """What must not be in an object of these options: [(function, what)]. A guard that isn't the kernel's; one half of a guard; and, ZERO, an object in which no return clears anything though its
    functions name registers: the attributes didn't arrive."""
    (arch, t), bad = hardened.table(o), []
    ours = 'sp_el0' if arch == 'arm' else GUARD
    for f, r in t.items():
        if r['places'] - {ours}: bad.append((f, 'reads the guard as ' + ' '.join(sorted(r['places'] - {ours}))))
        if arch == 'arm' and r['fail'] and not r['signs']: bad.append((f, 'calls, and signs no return'))
        if r['fail'] and r['guard'] < 2: bad.append((f, 'calls __stack_chk_fail and reads the guard %d times' % r['guard']))
        if r['guard'] and not r['fail']: bad.append((f, 'reads the guard and never fails'))
    if zero:
        n = [r for r in t.values() if not r['tails']]        # (what a piece clears the attributes didn't)
        if any(l for r in n for _, l in r['returns']) and not any(r['own'] for r in n): bad.append(('-', 'no return clears a register'))
    return bad


def ends(r):
    """Does this function return at all, or go on in another? One that doesn't never reads its guard's copy again: LLVM lays none."""
    return bool(r['returns'] or r['tails'])


def why(f, r):
    """Why LLVM laid no guard in F, or 'no guard' where nobody knows. The last of them by plan/guard-read.tsv, for this very code: another code of the same name is read again."""
    return ('unguarded, for its frame has no array and no address of it is made' if not r['addressed'] else 'unguarded, for it never returns' if not ends(r)
            else 'unguarded, for ' + k if (k := read().get((f, r['code']))) else 'no guard')


def beside(gcc, rust):
    """[(function, what)]: what gcc's object has and the Rust's of the same function hasn't; and what the Rust's returns leave, by class."""
    a, b, r = hardened.whole(gcc)[0], hardened.whole(rust)[0], []
    for f in sorted(set(a) & set(b)):
        if a[f]['fail'] and not b[f]['fail']: r.append((f, why(f, b[f])))
    for f in sorted(b):
        if b[f]['bare'] and b[f]['bare'] != a.get(f, b[f] | {'bare': 0})['bare']: r.append((f, '%d returns past the thunk' % b[f]['bare']))
        if b[f]['open'] and not a.get(f, b[f])['open']: r.append((f, '%d calls through a register without a thunk' % b[f]['open']))
    # (what a function that is assembly itself leaves gcc's object leaves too: no lack beside it)
    for f in sorted(b): r += [(f, 'leaves %s (%s)' % (x, w)) for w, x in left(b[f]) if w != 'asm' or f not in a or (w, x) not in left(a[f])]
    return r


def by_result(g, h, given, pairs=()):
    """The registers of a result left where there is none, [(function, what)]: rdx where gcc clears it at each return of its function; rax the same in a function of GIVEN, those that the text gives no
    result (gcc's xor of eax may be a 0 returned: so the text is asked); not rdx in one of PAIRS, whose result is a structure or of 128 bits: it may be its second half."""
    return [(f, 'leaves %s (%s)' % (r, 'naked' if h[f]['naked'] else 'tail' if h[f]['tails'] else 'asm')) for f in sorted(h) for k, r in (('first', 'rax'), ('second', 'rdx'))
            if h[f][k] and (f not in pairs if r == 'rdx' else f in given) and f in g and g[f]['returns'] and all(r in c for c, _ in g[f]['returns'])]


def rows(gcc, rust, rs):
    """What a kernel's record says of a unit made so (bin/ladder's NAME.unhardened.tsv), [(function, what)]: beside gcc's object, and gcc's guarded functions that ours has under no name."""
    g, h = (hardened.whole(x)[0] for x in (gcc, rust))
    # (one place with two names, as a module's init_module and its own function: the disassembly tells it by either)
    for n, ns in hardened.aliases(rust).items():
        for f in {hardened.last(x) for x in ns} & set(g) - set(h):
            if hardened.last(n) in h: h[f] = h[hardened.last(n)]
    text = open(rs).read(); f = {(m[1], m[2] == '{') for m in re.finditer(r'\bfn (?:r#)?(\w+)\s*\([^{;]*?\)\s*(\{|->)', text)}
    pairs = {m[1] for m in re.finditer(r'\bfn (?:r#)?(\w+)\s*\([^{;]*?\)\s*->\s*(?!\*|\(\)|!|bool\b|[iuf](?:8|16|32|64|size)\b|Option\b|core::option\b)', text)}
    return beside(gcc, rust) + by_result(g, h, {n for n, no in f if no and (n, False) not in f}, pairs) + gone(g, h, text)


def image(v, piece=hardened.PIECE):
    """What is wrong with the pieces in the linked kernel V, [(piece, what)], and how many there are: each clears what its name says and ends by a jump to the thunk, which .return_sites lists, so that the
    kernel patches it when it starts."""
    syms = sorted((int(l.split()[0], 16), l.split()[2]) for l in out(['nm', v]).splitlines() if len(l.split()) == 3)
    ps = [(a, n) for a, n in syms if n.startswith(piece)]
    if not ps: return [], 0
    m = re.search(r'\]\s+\.return_sites\s+\S+\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)', out(['readelf', '-SW', v]))
    if not m: return [('-', 'the kernel has no .return_sites')], len(ps)
    at, off, size = (int(x, 16) for x in m.groups())
    with open(v, 'rb') as f: f.seek(off); d = f.read(size)
    sites, bad = {at + i + int.from_bytes(d[i:i + 4], 'little', signed=True) for i in range(0, size, 4)}, []
    for a, n in ps:
        t = out([hardened.OBJDUMP, '-d', '--no-show-raw-insn', '--start-address=%d' % a, '--stop-address=%d' % (a + 48), v])
        c = [(int(x[1], 16), x[2], x[3]) for x in re.finditer(r'(?m)^\s*([0-9a-f]+):\s+(\S+)[ \t]*(.*)$', t)]
        k = next((k for k, i in enumerate(c) if i[1] == 'jmp'), None)
        got = {hardened.cleared('x86', (i[1], i[2], '', None)) for i in c[:k]}
        if got != hardened.by_piece(('', '', n)): bad.append((n, 'clears %s' % ' '.join(sorted(map(str, got)))))
        if k is None or '<__x86_return_thunk>' not in c[k][2]: bad.append((n, 'does not end at the thunk'))
        elif c[k][0] not in sites: bad.append((n, 'ends by a jump that .return_sites does not list'))
    return bad, len(ps)


def left_of(r, ref):
    """[(unit, function, what)]: the registers that a unit's functions leave where gcc's clear them. Not `__raw_callee_save_...`: the kernel's own assembly, which has to leave them as they were."""
    return [(r[0], f, w) for f, w in rows(os.path.join(ref, r[1]), r[2] + ('.rust' if os.path.exists(r[2] + '.rust') else ''), r[4]) if w.startswith('leaves ') and not f.startswith('__raw_callee_save_')]


def units(to, rows):
    """`harden.py units TO LIST`: LIST's units (NAME, its .rs, its C's object, objtool's command, the C's own command, tabs between) compiled three ways, never linked: the plain target without the two
    hardenings, the kernel's target without, and hardened. TO/NAME.tsv: function by function beside gcc's. A line a unit."""
    exe = out([REPO + '/bin/rust-sysroot', '--rustc']).strip()
    more = ['-Zfunction-sections=n', '-Cdebuginfo=0']; bad = 0
    way = {n: out([REPO + '/bin/' + s, '--flags']).split('\n')[:-1] + ['--sysroot', out([REPO + '/bin/' + s]).strip()] + more for n, s in (('plain', 'rust-sysroot'), ('kernel', 'rust-harden'))}
    os.makedirs(to, exist_ok=True)
    text = lambda o: re.sub(r'(?m)^.*file format.*$', '', out([hardened.OBJDUMP, '-dr', '--no-show-raw-insn', o]))
    for name, rs, gcc, tool, command in rows:
        o, t0, sec = to + '/' + name, time.time(), {}
        for w in way: runner(rs, name, way[w], exe)([], 'obj=%s.%s.o' % (o, w)); sec[w] = time.time() - t0; t0 = time.time()
        a, b = text(o + '.plain.o'), text(o + '.kernel.o')
        same = 'the same code under both targets' if a == b else 'ANOTHER CODE under the kernel\'s target: %d lines' % sum(x != y for x, y in zip(a.split('\n'), b.split('\n')))
        compile(runner(rs, name, way['kernel'], exe), rs, name, o + '.o', command=command, unit=name); sec['hard'] = time.time() - t0
        no, said = refuse(o + '.o'), []
        for w in '.kernel.o', '.o':          # (objtool writes into what it reads: a copy)
            shutil.copyfile(o + w, o + '.tool.o')
            r = subprocess.run(tool + ' ' + o + '.tool.o', shell=True, cwd=os.environ['K1_REF'], capture_output=True, text=True); os.remove(o + '.tool.o')
            said.append([l.replace(o + '.tool.o: ', '') for l in (r.stdout + r.stderr).splitlines()] + ['status %d' % r.returncode] * (r.returncode != 0))
        without_, said = said[0], [l for l in said[1] if re.sub(r'\+0x[0-9a-f]+', '', l) not in {re.sub(r'\+0x[0-9a-f]+', '', x) for x in said[0]}]
        g, h = (hardened.whole(x)[0] for x in (gcc, o + '.o'))
        with open(o + '.tsv', 'w') as f:
            f.write(';; function\tguard gcc\tguard ours\treturns gcc\treturns ours\tby thunk gcc\tby thunk ours\tthrough a thunk gcc\tthrough a thunk ours\tleft by ours\n')
            for n in sorted(set(g) | set(h)):
                v = lambda t, q: q(t[n]) if n in t else '-'
                f.write('\t'.join(map(str, [n] + [v(t, q) for q in (lambda r: int(r['fail'] > 0), lambda r: len(r['returns']), lambda r: r['thunk'], lambda r: r['through']) for t in (g, h)] + [v(h, lambda r: ' '.join('%s:%s' % x for x in left(r)) or '0')])) + '\n')
        s = lambda t, q: sum(q(r) for r in t.values()); b = [x for x in beside(gcc, o + '.o') if not x[1].startswith('leaves')] + gone(g, h, open(rs).read())
        n = lambda t: '%d functions, %d guarded, %d returns (%d past the thunk), %d through thunks (%d open)' % (len(t), s(t, lambda r: r['fail'] > 0), s(t, lambda r: len(r['returns'])), s(t, lambda r: r['bare']), s(t, lambda r: r['through']), s(t, lambda r: r['open']))
        cl = [w for r in h.values() for w, _ in left(r)]
        print('%s: gcc %s; ours %s; left: %d asm, %d tail, %d naked; %s; %s; code %d, without %d; seconds %s' % (name, n(g), n(h), cl.count('asm'), cl.count('tail'), cl.count('naked'), same, 'objtool says %s' % ('MORE THAN WITHOUT' if said else 'nothing' if not without_ else 'what it says without (%d lines)' % len(without_)), *(sum(int(l.split()[2], 16) for l in out([hardened.OBJDUMP, '-h', o + x]).splitlines() if len(l.split()) > 4 and 'TEXT' in l) for x in ('.o', '.kernel.o')), ' '.join('%s %.1f' % x for x in sec.items())), flush=True)
        for x in said + ['%s %s' % x for x in no] + ['%s: %s' % x for x in b]: print('   ' + x, flush=True)
        bad |= bool(said or no or [x for x in b if not x[1].startswith('unguarded')])
    return int(bad)


def gone(g, h, rs):
    """[(function, what)]: those that gcc guards and ours' object has not: LLVM put them into the callers that the Rust text RS names, each of which must be guarded itself or have no address of its frame. (The callers;
    where nobody calls it by name, those who name it, or a table that holds it: LLVM knows a pointer that is always the same.)"""
    r, at, body = [], None, {}
    for l in rs.split('\n'):
        if m := re.match(r'(?:pub )?(?:unsafe )?(?:(?:extern "C" )?fn|static mut|static|const) (\w+)', l): at = m[1]; body[at] = [l[m.end():]]
        elif at: body[at].append(l)
    text = {n: '\n'.join(b) for n, b in body.items()}
    def callers(f, seen, call=r'(?:::<.*?>)?\('):
        """Where F's code is: a copy of it that stands (c2r's `c2r_key_F__..`, one for each constant it is called with), else the function that calls F or the copy."""
        s = set()
        for x in {f, 'c2r_inline_' + f} | {n for n in text if re.fullmatch(r'c2r_key_(?:\d+q_)?%s__\w+' % re.escape(f), n)}:
            if x in h: s.add(x); continue
            for n, b in text.items():
                if n not in seen and re.search(r'(?<!")\b%s%s' % (re.escape(x), call), b):
                    seen.add(n); k = hardened.body_of(n) or n; s |= {k} if k in h else callers(n, seen, call)
        return s
    for f in sorted(f for f in g if g[f]['fail'] and f not in h):
        c = callers(f, {f}) or callers(f, {f}, r'\b'); no = [n for n in c if not h[n]['fail'] and why(n, h[n]) == 'no guard']
        r.append((f, 'gcc guards it, ours has no such function and none calls it' if not c else 'gone into %s, WITHOUT A GUARD' % ' '.join(sorted(no)) if no else
                  'unguarded, for it went into ' + ', '.join('%s (%s)' % (n, 'guarded' if h[n]['fail'] else why(n, h[n]).removeprefix('unguarded, for ')) for n in sorted(c))))
    return r


def runner(rs, crate, flags, exe):
    def run(more, emit):
        r = subprocess.run([exe] + flags + ['--remap-path-prefix=' + os.path.dirname(rs) + '/='] + more + ['--crate-type', 'lib', '--crate-name', re.sub(r'[-.]', '_', crate), '-Cmetadata=' + crate, '-Dunsafe_op_in_unsafe_fn', '-Awarnings', '--emit', emit, rs],
                           capture_output=True, text=True, env=dict(os.environ, RUSTC_BOOTSTRAP='1'))
        if r.returncode: print(r.stderr[:4000]); raise SystemExit('harden: rustc refuses ' + rs)
    return run


def install(k3):
    """RUST_HARDEN=1: k3.rustc and k3.protected from here, k3.rust with bin/rust-harden's options."""
    # (an object's key holds rustc's options and the text of the functions it finds in k3 (ladder.obj_key): what this module and the step after it do goes in by an option that says nothing)
    # (without the text of what only judges: another judge makes no other object)
    mine, theirs = open(__file__).read(), open(hardened.__file__).read()
    for f in beside, gone, by_result, rows, units, image, controls: mine = mine.replace(inspect.getsource(f), '')
    for f in hardened.lay, hardened.pieces_text, hardened.pieces_wrong, hardened.whole, hardened.size, hardened.show, hardened.total: theirs = theirs.replace(inspect.getsource(f), '')
    key = hashlib.sha256('\0'.join([mine, theirs, open(REPO + '/plan/guard-none.tsv').read(), open(ARBACE + '/arbace/asm/guard.ae').read()]).encode()).hexdigest()[:16]

    def rust():
        env = dict(os.environ, RUST_CONFIG=k3.REF + '/.config'); s = REPO + '/bin/rust-harden'
        return k3.out([REPO + '/bin/rust-sysroot', '--rustc']).strip(), k3.out([s, '--flags'], env=env).split('\n')[:-1] + ['--sysroot', k3.out([s], env=env).strip(), '-Zfunction-sections=n', '-Cdebuginfo=0', k3.EARLY, '--cfg=harden_' + key]

    def rustc(rs, crate, o, more=(), ir=None):
        exe, fl = k3.rust(); t = k3.tus().get(crate) if hasattr(k3.tus(), 'get') else None
        compile(runner(rs, crate, fl, exe), rs, crate, o, more, ir, t and t[3], crate, turn=crate not in k3.PI)      # (a .pi unit's names get a prefix: no piece has it)
        bad = refuse(o)
        if bad: raise SystemExit('harden: %s: %s' % (crate, '; '.join('%s %s' % x for x in bad[:8])))

    k3.rust, k3.rustc, k3.protected, k3.rust_lacks, k3.for_a_lot, k3.hardened_rows = rust, rustc, (lambda o, told=0: bool(refuse(o, False))), (lambda: []), served, rows


TEXT = '''#![feature(no_core, lang_items, rustc_attrs)]
#![allow(internal_features)]
#![no_core]
#[lang = "pointee_sized"] trait PointeeSized {}
#[lang = "meta_sized"] trait MetaSized: PointeeSized {}
#[lang = "sized"] trait Sized: MetaSized {}
#[lang = "copy"] trait Copy {}
impl Copy for u64 {} impl Copy for u8 {} impl<T: PointeeSized> Copy for *mut T {}
#[rustc_builtin_macro] macro_rules! asm { () => {}; }
#[rustc_builtin_macro] macro_rules! global_asm { () => {}; }
unsafe extern "C" { fn away(p: *mut u8) -> u64; fn tail(p: u64) -> u64; static mut word: u64; }
#[unsafe(no_mangle)] pub unsafe extern "C" fn array(a: u64) -> u64 { let mut b = [0u8; 32]; unsafe { away(&raw mut b as *mut u8); tail(a) } }
#[unsafe(no_mangle)] pub unsafe extern "C" fn store(a: u64) { unsafe { word = a } }
#[inline(never)] unsafe extern "C" fn own(p: *mut u64) { unsafe { *p = tail(7) } }
#[unsafe(no_mangle)] pub unsafe extern "C" fn said(a: u64) -> u64 { let r: u64; unsafe { asm!("lea ({0},{0},2), %r9; mov %r9, {1}", in(reg) a, out(reg) r, out("r9") _, options(att_syntax)) }; r }
#[unsafe(no_mangle)] pub unsafe extern "C" fn sets(a: u64) { unsafe { asm!("movq {0}, %gs:__stack_chk_guard(%rip)", in(reg) a, options(att_syntax)) } }
global_asm!(".pushsection .static_call.text, \\"ax\\"; .globl __SCT__call; __SCT__call: jmp __x86_return_thunk; .byte 0x0f, 0xb9, 0xcc; .popsection", options(att_syntax));
#[unsafe(no_mangle)] pub unsafe extern "C" fn both(a: u64, b: u64) -> u64 { match a { 0 => { unsafe { word = b }; 3 } _ => unsafe { tail(b) } } }
#[unsafe(no_mangle)] pub unsafe extern "C" fn mine() -> u64 { let mut x = 0u64; unsafe { own(&raw mut x) }; x }
'''
# (two functions at one address, each in its own section: the first has no result, the second has, and another name)
PAIR = '\n'.join(l for l in TEXT.split('\n')[:10] if 'asm!' not in l or 'macro' in l) + '''
unsafe extern "C" { fn away(p: *mut u8) -> u64; static mut word: u64; }
#[unsafe(no_mangle)] #[unsafe(link_section = ".exit.text")] pub unsafe extern "C" fn a_exit() { unsafe { word = away(&raw mut word as *mut u8) } }
#[unsafe(no_mangle)] #[unsafe(link_section = ".init.text")] pub unsafe extern "C" fn b_init() -> u64 { unsafe { let r = away(&raw mut word as *mut u8); word = r; r } }
#[repr(C)] pub struct Big { a: u64, b: u64, c: u64 }
#[unsafe(no_mangle)] pub unsafe extern "C" fn big() -> Big { unsafe { away(&raw mut word as *mut u8) }; Big { a: 1, b: 2, c: 3 } }
global_asm!(".globl b_also; .set b_also, b_init", options(att_syntax));
'''


def controls():
    d = os.environ['TMPDIR'] + '/harden'; os.makedirs(d, exist_ok=True)
    rs = d + '/text.rs'; open(rs, 'w').write(TEXT)
    exe, fl = out([REPO + '/bin/rust-sysroot', '--rustc']).strip(), out([REPO + '/bin/rust-harden', '--flags']).split('\n')[:-1]
    st = 0
    def row(what, want, f, flags=fl, unit='text', command=None, **k):
        nonlocal st
        try: compile(runner(rs, 'text', flags, exe), rs, 'text', d + '/text.o', command=command, unit=unit, **k); got = f(d + '/text.o')
        except SystemExit as e: got = [('-', str(e))]
        ok = not got if want is None else any(want in w for _, w in got)
        st |= not ok; print('%s   %s: %s' % ('ok  ' if ok else 'FAIL', what, '; '.join('%s %s' % x for x in got) or 'nothing'))
    row('as it is', None, refuse)
    n = {f: r['fail'] for f, r in hardened.table(d + '/text.o')[1].items()}
    ok = sorted(f for f in n if n[f]) == ['array', 'mine'] and len(n) == 7; st |= not ok; print('%s   guarded: %s of %d functions' % ('ok  ' if ok else 'FAIL', ' '.join(sorted(f for f in n if n[f])), len(n)))
    row('nothing left at a return', None, lambda o: [x for f, r in hardened.table(o)[1].items() for x in left(r)])
    row('no second look at what an assembly statement names', 'leaves r9 (asm)', lambda o: [(f, 'leaves %s (%s)' % (x, w)) for f, r in hardened.table(o)[1].items() for w, x in left(r)], again=False)
    row('the unit that C keeps without a guard', None, lambda o: [(f, 'a guard') for f, r in hardened.table(o)[1].items() if r['guard'] or r['fail']], command='gcc -fstack-protector-strong -O2 -fno-stack-protector')
    row('a return beside a call in the last place, not turned', 'both leaves', lambda o: [(f, '%s leaves %s (%s)' % (f, x, w)) for f, r in hardened.table(o)[1].items() for w, x in left(r) if w == 'tail'], turn=False)
    rs = d + '/pair.rs'; open(rs, 'w').write(PAIR); by = lambda o: [(f, 'returns by a piece') for f, r in hardened.table(o)[1].items() if r['pieces'] and f != 'a_exit']
    row('functions with a result: at the address that one without has in another section, and by a place in memory', None, by)
    names = hardened.aliases(d + '/text.o'); ok = set(names) == {'b_init', 'b_also'}; st |= not ok; print('%s   the names of one place: %s' % ('ok  ' if ok else 'FAIL', ' '.join(sorted(names))))
    own = second
    def blind(ir): a, b, c = own(ir); return a, b, c | {'big'}
    globals()['second'] = blind; row('a function that returns the place of its result, taken for one without', 'big returns by a piece', lambda o: [(f, '%s %s' % (f, w)) for f, w in by(o)]); globals()['second'] = own
    kept, hardened.aliases = hardened.aliases, lambda o: {'b_init': {'a_exit', 'b_init'}, 'b_also': {'a_exit', 'b_init'}}
    row('the first, its place told by the address alone', 'returns by a piece', by); hardened.aliases, rs = kept, d + '/text.rs'
    whole = open(d + '/text.o', 'rb').read() if not compile(runner(rs, 'text', fl, exe), rs, 'text', d + '/text.o') else b''
    with served():
        row('by the served objcopy, twice', None, lambda o: refuse(o) + ([] if open(o, 'rb').read() == whole and not compile(runner(rs, 'text', fl, exe), rs, 'text', o) and open(o, 'rb').read() == whole else [('-', 'other bytes than alone')]))
        row('an object that it refuses', '(guard-elsewhere)', refuse, [x for x in fl if 'guard-offset' not in x])
        row('and the next', None, refuse)
    row('the guard\'s place not said to the kernel', 'reads the guard', refuse, place=False)
    row('the plain target', 'guard-elsewhere', refuse, ['--target=x86_64-unknown-none' if x.startswith('--target=') else x for x in fl])
    row('the place left to LLVM (%gs:0x28)', 'guard-elsewhere', refuse, [x for x in fl if 'guard-offset' not in x])
    row('the attribute misspelt', 'no return clears', refuse, zero='zero-call-used-reg=used-gpr')
    row('beside an object with a guard more', 'no guard', lambda o: beside(d + '/whole.o', o), command='gcc') if not compile(runner(rs, 'text', fl, exe), rs, 'text', d + '/whole.o') else None
    row('returns past the thunk', '7 returns past the thunk', lambda o: [(f, '%d returns past the thunk' % sum(r['bare'] for r in hardened.table(o)[1].values()))
                                                                 for f, w in beside(d + '/whole.o', o)[:1] if 'past the thunk' in w], [x for x in fl if 'function-return' not in x])
    g, h = (hardened.whole(hardened.table(d + '/whole.o')[1])[0] for _ in 'gh'); own = {k: h.pop(k) for k in ('own', 'array')}; g['own'] = dict(own['own'], fail=1)
    def told(what, want, got):
        nonlocal st
        ok = got == want; st |= not ok; print('%s   %s: %s' % ('ok  ' if ok else 'FAIL', what, '; '.join('%s %s' % x for x in got)))
    told('a guarded function gone into its callers', [('array', 'gcc guards it, ours has no such function and none calls it'), ('own', 'unguarded, for it went into mine (guarded)')], gone(g, h, TEXT.replace('#[unsafe(no_mangle)] ', '').replace('#[inline(never)] ', '')))
    h['mine']['fail'] = 0
    told('and into one without a guard', [('own', 'gone into mine, WITHOUT A GUARD')], gone(g, h, TEXT.replace('#[unsafe(no_mangle)] ', '').replace('#[inline(never)] ', ''))[1:])
    h['mine']['fail'] = 1; keyed = TEXT.replace('#[unsafe(no_mangle)] ', '').replace('#[inline(never)] ', '').replace('own(', 'c2r_key_own__7(')
    told('a copy for a constant, gone into its caller', [('own', 'unguarded, for it went into mine (guarded)')], gone(g, h, keyed)[1:])
    h['c2r_key_own__7'] = dict(own['own'], fail=0, addressed=True)
    k = dict(own['own'], fail=1, tails=1, returns=[(frozenset({'rsi'}), frozenset({'rdi'}))], naked=set()); a = dict(k, fail=0, tails=0, returns=[(frozenset(), frozenset({'r11', 'rsi'}))], naked={'r11', 'rsi'})
    # a result's registers that nothing clears: seen without a result only, and not where the body of a naked pair clears them
    look = lambda c, n='f': hardened.look('x86', [i + (None,) for i in c], n); call, ret = ('callq', '', 'g-0x4'), ('jmp', '', '__x86_return_thunk-0x4'); clr = [('xorl', '%eax, %eax', ''), ('xorl', '%edx, %edx', '')]
    use = ('movq', '%rdx, (%rdi)', ''); c = {'f': look(clr + [ret])}
    told('rax and rdx left where gcc clears them', [('f', 'leaves rax (asm)'), ('f', 'leaves rdx (asm)')], by_result(c, {'f': look([use, call, ret])}, {'f'}))
    told('the same in a function with a result', [('f', 'leaves rdx (asm)')], by_result(c, {'f': look([use, call, ret])}, set()))
    told('rdx as a result\'s second half', [], by_result(c, {'f': look([use, ret])}, set(), {'f'}))
    told('a body that clears them, the lines around it not', [], by_result(c, hardened.whole({'f': look([use, call, ret]), 'c2r_ra_f': look([use, call] + clr + [ret], 'c2r_ra_f')})[0], {'f'}))
    told('a call in the last place behind a condition', [('f', 'leaves rdx (tail)')], by_result(c, {'f': look([use, ('je', '0x1ab0 <g>', ''), ret])}, {'f'}))
    told('a jump inside the function', [('f', 'leaves rdx (asm)')], by_result(c, {'f': look([use, ('je', '0x1ab0 <f+0x20>', ''), ret])}, {'f'}))
    k = hardened.whole({'a__b': a, 'c2r_ra_4q_a__b': k})[0]; told('a body and the lines around it, one function: what each leaves', [('a__b', 'naked r11, tail rdi')], [(' '.join(k), ', '.join('%s %s' % x for x in left(k['a__b'])))])
    k = dict(own['own'], fail=0, addressed=True, returns=[], tails=0); told('one that never returns', [('own', 'unguarded, for it never returns')], [('own', why('own', k))])
    k = next(l.split('\t') for l in open(REPO + '/plan/guard-read.tsv') if l[0] != ';'); r = dict(own['own'], fail=0, addressed=True, returns=[1])
    told('one that was read, and the same with other code', [(k[1], 'unguarded, for ' + k[3].strip()), (k[1], 'no guard')], [(k[1], why(k[1], dict(r, code=c))) for c in (k[2], k[2][::-1])])
    told('a copy that stands without a guard', [('own', 'gone into c2r_key_own__7, WITHOUT A GUARD')], gone(g, h, keyed)[1:])
    for n, want in (('_RNvCsgJ68qUpbhIV_30drivers__cpufreq__intel_pstate26intel_pstate_update_limits', 'intel_pstate_update_limits'), ('_RNvCs1_4unit3__2x', '_2x')):
        ok = hardened.last(n) == want; st |= not ok; print('%s   the name in %s: %s' % ('ok  ' if ok else 'FAIL', n, hardened.last(n)))
    ps = {i[2].split('-')[0] for _, c in hardened.lines(d + '/whole.o')[1] for i in c if i[2].startswith(hardened.PIECE)}; text = hardened.pieces_text(ps | {hardened.PIECE + 'cx_dx_8_11'})
    def pieces(what, want, text):
        open(d + '/pieces.S', 'w').write(text); subprocess.run(['as', '-o', d + '/pieces.o', d + '/pieces.S'], check=True)
        nonlocal st
        got = hardened.pieces_wrong(d + '/pieces.o'); ok = (not got) if want is None else any(want in w for _, w in got); st |= not ok; print('%s   %s: %s' % ('ok  ' if ok else 'FAIL', what, '; '.join('%s %s' % x for x in got) or 'nothing'))
    if not ps: st = 1; print('FAIL   no return goes by a piece')
    # a frame given back behind the clearing: cleared; a register written again behind its clearing, a clearing left out, or something else between: not
    def framed(what, want, *between, clear='xorl %r11d, %r11d'):
        nonlocal st
        with open(d + '/frame.S', 'w') as f: f.write('\t.globl f\n\t.type f, @function\nf:\tpushq %%rbp\n\tmovq %%rsp, %%rbp\n\tmovq %%rdi, %%r11\n\tmovq %%r11, word(%%rip)\n\txorl %%edi, %%edi\n\t%s\n%s\tjmp __x86_return_thunk\n' % (clear, ''.join('\t%s\n' % x for x in between)))
        subprocess.run(['as', '-o', d + '/frame.o', d + '/frame.S'], check=True); got = [(f, '%s (%s)' % (x, w)) for f, r in hardened.whole(d + '/frame.o')[0].items() for w, x in left(r)]
        ok = got == want; st |= not ok; print('%s   %s: %s' % ('ok  ' if ok else 'FAIL', what, '; '.join('%s leaves %s' % x for x in got) or 'nothing'))
    framed('the clearing right before the return', [], *()); framed('a frame given back between them', [], 'popq %rbp'); framed('the same by leave', [], 'leave'); framed('and by a sum', [], 'addq $16, %rsp', 'popq %rbp')
    framed('a register loaded behind its clearing', [('f', 'r11 (asm)'), ('f', 'rdi (asm)')], 'popq %r11', 'popq %rbp'); framed('another callee-saved one, which c2r never gives back so', [('f', 'r11 (asm)'), ('f', 'rdi (asm)')], 'popq %rbx')
    framed('the clearing left out', [('f', 'r11 (asm)')], 'popq %rbp', clear='nop')
    # the guard compared, as c2r's lines around a variadic function do it: 0 is left of it where the return is reached, and in no other shape
    def compares(what, want, sub='subq %gs:__ref_stack_chk_guard(%rip), %r11', jump='jne 1f', fail='call __stack_chk_fail', more=''):
        nonlocal st
        with open(d + '/guard.S', 'w') as f: f.write('\t.globl f\n\t.type f, @function\nf:\tsubq $24, %%rsp\n\tmovq 8(%%rsp), %%r11\n\t%s\n\t%s\n%s\txorl %%edx, %%edx\n\taddq $24, %%rsp\n\tjmp __x86_return_thunk\n1:\t%s\n' % (sub, jump, more, fail))
        subprocess.run(['as', '-o', d + '/guard.o', d + '/guard.S'], check=True); got = [(f, '%s (%s)' % (x, w)) for f, r in hardened.whole(d + '/guard.o')[0].items() for w, x in left(r)]
        ok = got == want; st |= not ok; print('%s   %s: %s' % ('ok  ' if ok else 'FAIL', what, '; '.join('%s leaves %s' % x for x in got) or 'nothing'))
    kept = [('f', 'r11 (asm)')]; compares('the guard compared by a difference', []); compares('another word taken off', kept, sub='subq %gs:other(%rip), %r11'); compares('a jump the other way', kept, jump='je 1f')
    compares('a jump to another call', kept, fail='call other'); compares('the register written again', kept, more='\tmovq 8(%rsp), %r11\n'); compares('the guard only compared', kept, sub='cmpq %gs:__ref_stack_chk_guard(%rip), %r11')
    pieces('the pieces %s' % ' '.join(sorted(ps)), None, text)
    pieces('a piece that forgets a register', 'its name says', text.replace('\txorl %r8d, %r8d\n', '')); pieces('one that clears another', 'its name says', text.replace('%edx', '%ebx'))
    pieces('one that ends elsewhere', 'ends by', text.replace('jmp __x86_return_thunk', 'jmp away'))
    # a linked image of these pieces: its own table of return sites, whole, without one, and none
    def linked(what, want, sites, body=text):
        nonlocal st
        s = body + '\t.text\n\t.globl __x86_return_thunk\n__x86_return_thunk: ret\n' + ('' if sites is None else '\t.section .return_sites, "a"\n' + ''.join('\t.long %s+%d-.\n' % x for x in sites))
        with open(d + '/image.S', 'w') as f: f.write(s)
        subprocess.run(['as', '-o', d + '/image.o', d + '/image.S'], check=True); subprocess.run(['ld', '-e', '0', '-o', d + '/image', d + '/image.o'], check=True)
        got, n = image(d + '/image'); ok = n == len(names) and ([w for _, w in got] == want); st |= not ok; print('%s   %s: %s' % ('ok  ' if ok else 'FAIL', what, '; '.join('%s %s' % x for x in got) or 'nothing'))
    names = sorted(ps | {hardened.PIECE + 'cx_dx_8_11'}); full = [(n, sum(3 if s.isdigit() else 2 for s in n[len(hardened.PIECE):].split('_'))) for n in names]
    linked('an image with the pieces', [], full); linked('one jump that no site lists', ['ends by a jump that .return_sites does not list'], full[1:]); linked('no table of sites', ['the kernel has no .return_sites'], None)
    linked('a piece that forgets a register, in the image', ['clears r11 rcx rdx'], [(n, o - 3 * ('_8_' in n)) for n, o in full], text.replace('\txorl %r8d, %r8d\n', ''))
    # what an object asks for is laid beside it, and nothing else
    with open(d + '/asks.S', 'w') as f: f.write('\tjmp %scx_dx_8_11\n' % hardened.PIECE)
    subprocess.run(['as', '-o', d + '/asks.o', d + '/asks.S'], check=True); laid = hardened.lay([d + '/asks.o'], d + '/laid.o')
    told('the pieces laid for an object, and for one that asks for none', [(hardened.PIECE + 'cx_dx_8_11', 'None')], [(' '.join(f for f, _ in hardened.lines(laid)[1]), str(hardened.lay([laid], d + '/none.o')))])
    print('harden: controls ' + ('failed' if st else 'ok'))
    return st


if __name__ == '__main__':
    a = sys.argv[1:]
    if a[:1] == ['controls']: sys.exit(controls())
    if a[:1] == ['beside'] and len(a) == 3:
        b = beside(a[1], a[2])
        for x in b: print('%s: %s' % x)
        sys.exit(any(not w.startswith(('leaves', 'unguarded')) for _, w in b))
    if a[:1] == ['image'] and len(a) == 2:
        b, n = image(a[1])
        for x in b: print('%s: %s' % x)
        print('harden: %d pieces in the image, each its registers and its return: %s' % (n, 'FAILED' if b else 'ok')); sys.exit(bool(b) or not n)
    if a[:1] == ['left'] and len(a) == 2:                 # (OBJECTS as bin/ladder's swap writes it: the unit, C's object, ours, ours with C's names, the print)
        rs = [l.rstrip('\n').split('\t') for l in open(a[1])]; at = os.environ.get('K1_REF', '')
        with cf.ProcessPoolExecutor(6, mp_context=multiprocessing.get_context('fork')) as p: got = list(p.map(left_of, rs, [at] * len(rs), chunksize=8))
        b = [(i, f, w) for r in got for i, f, w in r]
        for x in b: print('%s: %s %s' % x)
        print('harden: %d registers that gcc clears left behind a return in %d units%s' % (len(b), len(rs), '' if not b else ', above')); sys.exit(bool(b))
    if a[:1] == ['units'] and len(a) == 3:
        with served(): st = units(a[1], [l.rstrip('\n').split('\t') for l in open(a[2])])
        sys.exit(st)
    if a[:1] == ['try'] and len(a) in (3, 5):
        exe = out([REPO + '/bin/rust-sysroot', '--rustc']).strip()
        fl = open(a[4]).read().split('\n')[:-1] if len(a) == 5 else out([REPO + '/bin/rust-harden', '--flags']).split('\n')[:-1] + ['--sysroot', out([REPO + '/bin/rust-harden']).strip()]
        arm = hardened.OFFSET if any('aarch64' in x for x in fl) else None
        compile(runner(a[1], 'text', fl, exe), a[1], 'text', a[2], arm=arm); b = refuse(a[2])
        for x in b: print('%s: %s' % x)
        hardened.show(a[2], []); sys.exit(bool(b))
    print(__doc__); sys.exit(2)
