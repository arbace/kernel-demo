"""No return of a hardened kernel clears a result (plan/HARDENING.md): every function of the linked image that returns by one of the pieces (harden.turns), held to the type that gcc's C gave it.
  results_kept.py VMLINUX OBJECTS [--planted]   VMLINUX the hardened kernel, OBJECTS its list as bin/ladder writes it, K1_REF the build of the C's kernel. Status 1 with each fault told
  results_kept.py modules DIR REF [--planted]   the same of the modules DIR/*.ko (bin/ladder batch --to ko), each against its units' objects (DIR/objects.tsv, REF for a C object's path that isn't whole)
  results_kept.py controls                      the judge on lists and types made for it, each with one thing wrong
A piece that clears rax is right only where the C's function has no result; one that clears rdx only where the result is one register (8 bytes or less) or a place in memory (over 16: rax holds it).
The types are gcc's own, not c2r's text and not LLVM's IR, which the pieces were chosen by: .BTF of the C's kernel, which has one type for a name or none; for a name it lacks the DWARF of the C's object
of the unit. A function that neither knows is a fault. And the returns are read twice, from the image and from the objects that went into it: the two lists must be the same, and not empty.
--planted: one return more goes by a piece that clears rax, in a copy of the image, in a function that has a result: that must be told."""
import collections, concurrent.futures as cf, contextlib, multiprocessing, os, re, shutil, struct, subprocess, sys, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hardened
PIECE = hardened.PIECE


def section(v, name):
    m = re.search(r'\]\s+%s\s+\S+\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)' % re.escape(name), subprocess.run(['readelf', '-SW', v], capture_output=True, text=True, check=True).stdout)
    return m and tuple(int(x, 16) for x in m.groups())


def btf(d):
    """{function: the bytes of its result, 0 for none} of a .BTF section's bytes D (Documentation/bpf/btf.rst). A name with two types isn't in it."""
    magic, _, _, head, to, tl, so, sl = struct.unpack_from('<HBBIIIII', d)
    if magic != 0xeb9f: raise SystemExit('results: no .BTF')
    t, s, types, p = d[head + to:head + to + tl], d[head + so:head + so + sl], [(0, 0, 0)], 0
    while p < len(t):
        n, info, z = struct.unpack_from('<III', t, p); k, v = info >> 24 & 31, info & 0xffff; types.append((k, n, z))
        p += 12 + {1: 4, 3: 12, 4: 12 * v, 5: 12 * v, 6: 8 * v, 13: 8 * v, 14: 4, 15: 12 * v, 17: 4, 19: 12 * v}.get(k, 0)
    def size(i):
        while i:
            k, _, z = types[i]
            if k == 2: return 8                              # a pointer
            if k in (1, 4, 5, 6, 15, 16, 19): return z       # with a size of its own
            i = z                                            # typedef, volatile, const, restrict, a tag
        return 0
    r = collections.defaultdict(set)
    for k, n, z in types:
        if k == 12: r[s[n:s.index(b'\0', n)].decode()].add(size(types[z][2]))
    return {n: x.pop() for n, x in r.items() if len(x) == 1}


def dwarf(o):
    """The same of the C's object O, by its DWARF."""
    die, fs, cur = {}, [], None
    for l in subprocess.run(['readelf', '-wi', o], capture_output=True, text=True, errors='replace').stdout.splitlines():
        if m := re.match(r'\s*<[0-9a-f]+><([0-9a-f]+)>: Abbrev Number: \d+ \((\w+)\)', l): cur = die[int(m[1], 16)] = {'tag': m[2]}; fs += [cur] if m[2] == 'DW_TAG_subprogram' else []
        elif cur is not None and (m := re.match(r'\s*<[0-9a-f]+>\s+DW_AT_(name|type|byte_size)\s*: (?:\(alt[^)]*\) )?(.*)', l)):
            cur[m[1]] = m[2].rsplit(': ', 1)[-1].strip() if m[1] == 'name' else int(m[2].strip('<>\t ').split()[0], 0)
    def size(i):
        while i:
            d = die.get(i)
            if d is None: return None
            if d['tag'] == 'DW_TAG_pointer_type': return 8
            if 'byte_size' in d: return d['byte_size']
            i = d.get('type')
        return 0
    r = collections.defaultdict(set)
    for d in fs:
        if 'name' in d: r[d['name']].add(size(d.get('type')))
    return {n: x.pop() for n, x in r.items() if len(x) == 1 and None not in x}


def in_c(f):
    """The C's name: a body behind c2r's few lines is c2r_ra_NAME in rustc's object and NAME.c2r_ra in one with C's names and in the image (k3.helped)."""
    n = hardened.last(f); return hardened.body_of(n) or re.sub(r'(?<=.)\.c2r_ra$', '', n)


def returns(text):
    """[(function, piece)] in a disassembly's lines, one a return."""
    r, f = [], None
    for l in text:
        if l[:1] in '0123456789abcdef' and (m := re.match(r'[0-9a-f]+ <(.+)>:$', l)): f = f if m[1].startswith('.L') else m[1]
        elif PIECE in l and (m := re.search(r'\bjmp\b.*?\b(%s\w+)' % PIECE, l)): r.append((f, m[1]))
    return r


def of_image(v):
    p = subprocess.Popen([hardened.OBJDUMP, '-d', '--no-show-raw-insn', v], stdout=subprocess.PIPE, text=True); r = returns(p.stdout)
    if p.wait(): raise SystemExit('results: %s: not read' % v)
    return r


def of_object(o):
    r = []
    for f, c in hardened.lines(o)[1]: r += [(f, m[1]) for i in c if i[0] == 'jmp' and (m := re.match(r'(%s\w+)' % PIECE, i[2]))]
    return r


def judge(image, objects, types, others):
    """[what is wrong], and how many returns were held. IMAGE: [(function, piece)]; OBJECTS: [(unit, function, piece)]; TYPES: btf's; OTHERS(UNIT): dwarf's of its C object. Names of one place are one."""
    bad, a, b = [], collections.Counter(image), collections.Counter((f, p) for _, f, p in objects)
    if not image or not objects: return ['nothing to hold: %d returns by a piece in the image, %d in the objects' % (len(image), len(objects))], 0
    for (f, p), n in sorted((a - b).items()): bad.append('%s returns by %s %d times more in the image than in the objects' % (f, p, n))
    for (f, p), n in sorted((b - a).items()): bad.append('%s returns by %s %d times more in the objects than in the image' % (f, p, n))
    unit, known = {}, {}
    for u, f, p in objects: unit.setdefault((f, p), set()).add(u)
    for f, p in image:
        c = hardened.by_piece(('', '', p))
        if not c & {'rax', 'rdx'}: continue
        n, sizes = in_c(f), set()
        if n in types: sizes = {types[n]}
        else:
            for u in unit.get((f, p), ()):
                if u not in known: known[u] = others(u)
                sizes.add(known[u].get(n))
        if not sizes or None in sizes: bad.append('%s returns by %s, and gcc says nothing of its result' % (f, p))
        elif 'rax' in c and max(sizes): bad.append('%s returns by %s, which clears rax, and has a result of %d bytes' % (f, p, max(sizes)))
        elif 'rdx' in c and any(8 < z <= 16 for z in sizes): bad.append('%s returns by %s, which clears rdx, and has a result of two registers' % (f, p))
    return bad, len(image)


def one_name(rows, names):
    """The functions of ROWS by the first of the names of their place: a disassembly shows any of them."""
    return [r[:-2] + (min(names.get(r[-2], [r[-2]])), r[-1]) for r in rows]


def own_name(names, weak):
    """Of a place's NAMES in an object the one by which the image is asked: one that isn't WEAK, for another unit's function may have taken a weak one's place in the link."""
    return min(names, key=lambda n: (n in weak, n))


def row_of(r):
    also, weak = hardened.aliases(r[3]), {w[-1] for w in (l.split() for l in subprocess.run(['nm', r[3]], capture_output=True, text=True, check=True).stdout.splitlines()) if w[-2] in 'wW'}
    rows, fs = of_object(r[3]), [f for f, c in hardened.lines(r[3])[1] if c and not f.startswith('.L')]
    # (a weak function that another unit's took the place of: its code stays in the image without a name, behind the function before it)
    before = {f: fs[k - 1] for k, f in enumerate(fs) if k and also.get(f, {f}) <= weak and any(f == x for x, _ in rows)}
    return [(r[0], own_name(also.get(f, [f]), weak), p) for f, p in rows], before


def nameless(image, objects, before):
    """IMAGE with the returns of weak functions that lost their name in the link under it again: where the objects have one more of F and the image one more of the function BEFORE it, by the same piece."""
    a, b, image = collections.Counter(image), collections.Counter((f, p) for _, f, p in objects), list(image)
    for (f, p), n in sorted((b - a).items()):
        for _ in range(n):
            if f in before and (a - b)[(before[f], p)] > 0: image[image.index((before[f], p))] = (f, p); a = collections.Counter(image)
    return image


def plant(v, to, types):
    """V copied to TO with one plain return of a function that has a result sent to a piece that clears rax alone: the function."""
    syms = [l.split() for l in subprocess.run(['nm', v], capture_output=True, text=True, check=True).stdout.splitlines()]; at = {w[2]: int(w[0], 16) for w in syms if len(w) == 3}
    f = next(f for f in sorted(at) if f.startswith('numa_') and types.get(f) == 4)
    t = subprocess.run([hardened.OBJDUMP, '-d', '--no-show-raw-insn', '--disassemble-symbols=' + f, v], capture_output=True, text=True, check=True).stdout
    j = int(re.search(r'(?m)^\s*([0-9a-f]+):\s+jmp\s.*<__x86_return_thunk>', t)[1], 16)
    a, off = next((a, o) for a, o, n in ((int(m[1], 16), int(m[2], 16), int(m[3], 16)) for m in re.finditer(r'\]\s+\S+\s+PROGBITS\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)', subprocess.run(['readelf', '-SW', v], capture_output=True, text=True, check=True).stdout)) if a <= j < a + n)
    d = bytearray(open(v, 'rb').read()); i = off + j - a
    if d[i] == 0x2e: i += 1; j += 1               # (the prefix that the kernel's patching needs)
    if d[i] != 0xe9: raise SystemExit('results: planted: no jump with 32 bits at %x' % j)
    d[i + 1:i + 5] = struct.pack('<i', at[PIECE + 'ax'] - (j + 5))
    with open(to, 'wb') as o: o.write(d)
    return f


def main(v, listed, planted):
    rows, ref = [l.rstrip('\n').split('\t') for l in open(listed)], os.environ['K1_REF']
    c = ref + '/vmlinux'; _, off, size = section(c, '.BTF')
    with open(c, 'rb') as f: f.seek(off); types = btf(f.read(size))
    with cf.ProcessPoolExecutor(6, mp_context=multiprocessing.get_context('fork')) as p: got = list(p.map(row_of, rows, chunksize=8))
    objects, before = [x for y, _ in got for x in y], {f: g for _, y in got for f, g in y.items()}
    place = {r[0]: os.path.join(ref, r[1]) for r in rows}; at = collections.defaultdict(set)
    for w in (l.split() for l in subprocess.run(['nm', v], capture_output=True, text=True, check=True).stdout.splitlines()):
        if len(w) == 3 and w[1] in 'tTwW': at[w[0]].add(w[2])
    names = {n: ns for ns in at.values() if len(ns) > 1 for n in ns}; first = lambda f: min(names.get(f, [f])); objects, before = one_name(objects, names), {first(f): first(g) for f, g in before.items()}
    read = lambda x: nameless(one_name(of_image(x), names), objects, before)
    if planted:
        with tempfile.TemporaryDirectory() as d: f = plant(v, d + '/vmlinux', types); bad, n = judge(read(d + '/vmlinux'), objects, types, lambda u: dwarf(place[u]))
        ok = any(b.startswith(f + ' ') and 'clears rax, and has a result' in b for b in bad); print('results: planted in %s: %s' % (f, 'told' if ok else 'NOT TOLD: ' + str(bad[:4]))); return not ok
    bad, n = judge(read(v), objects, types, lambda u: dwarf(place[u]))
    for b in bad[:60]: print('results: ' + b)
    print('results: %d returns by a piece in the image, %d in %d objects, each held to the type of gcc\'s function: %s' % (n, len(objects), len(rows), '%d FAULTS' % len(bad) if bad else 'ok')); return bool(bad)


def plant_ko(ko, to, types):
    """KO copied to TO with one plain return of a function of TYPES that has a result sent to a piece that clears rax alone: its name, or None where KO has no such function or no such piece."""
    d = bytearray(open(ko, 'rb').read()); off, n, at = struct.unpack_from('<Q', d, 40)[0], *struct.unpack_from('<HH', d, 60)
    sec = [struct.unpack_from('<IIQQQQIIQQ', d, off + 64 * k) for k in range(n)]; tab = next(s for s in sec if s[1] == 2); names = sec[tab[6]][4]
    sym = [struct.unpack_from('<IBBHQQ', d, tab[4] + 24 * k) for k in range(tab[5] // 24)]; name = lambda s: d[names + s[0]:d.index(b'\0', names + s[0])].decode()
    piece = next((k for k, s in enumerate(sym) if name(s) == PIECE + 'ax'), None)
    if piece is None: return None
    for r in sec:
        if r[1] != 4: continue
        fs = sorted((s[4], s[4] + s[5], in_c(name(s))) for s in sym if s[1] & 15 == 2 and s[3] == r[7])
        for k in range(r[4], r[4] + r[5], 24):
            o, i, _ = struct.unpack_from('<QQq', d, k); f = next((x for a, b, x in fs if a <= o < b), None)
            if name(sym[i >> 32]) == '__x86_return_thunk' and types.get(f):
                struct.pack_into('<Q', d, k + 8, piece << 32 | i & 0xffffffff); open(to, 'wb').write(d); return f


def modules(d, ref, planted):
    """Each module by itself: a static function's name may stand in two. The types are the DWARF of the C's objects alone."""
    rows, bad, n, m = collections.defaultdict(list), [], 0, 0
    for l in open(d + '/objects.tsv'): r = l.rstrip('\n').split('\t'); rows[r.pop()].append(r)
    kos = {f[:-3] for f in os.listdir(d) if f.endswith('.ko') and not f.endswith('.g.ko')}
    if kos != set(rows) or not kos: bad.append('the modules are not those of the list: ' + (' '.join(sorted(kos ^ set(rows))) or 'none'))
    for k in sorted(kos & set(rows)):
        got = [row_of(r)[0] for r in rows[k]]; names = {}
        ko, place = '%s/%s.ko' % (d, k), {r[0]: os.path.join(ref, r[1]) for r in rows[k]}; names = hardened.aliases(ko); objects = one_name([x for y in got for x in y], names)
        with tempfile.TemporaryDirectory() as t:
            if planted:
                types = {f: z for r in rows[k] for f, z in dwarf(place[r[0]]).items()}; f = plant_ko(ko, t + '/x.ko', types)
                if not f: continue
                b, _ = judge(one_name(of_object(t + '/x.ko'), names), objects, {}, lambda u: dwarf(place[u]))
                ok = any('clears rax' in x or 'more in the image' in x for x in b) and any(f in x for x in b); print('results: planted in %s of %s: %s' % (f, k, 'told' if ok else 'NOT TOLD: ' + str(b[:4]))); return not ok
        image = one_name(of_object(ko), names)
        if not image and not objects: continue                # (a small module may have no return by a piece; not all of them)
        b, c = judge(image, objects, {}, lambda u: dwarf(place[u])); bad += ['%s: %s' % (k, x) for x in b]; n += c; m += 1
    if planted: print('results: planted: no module takes it'); return True
    if not n: bad.append('nothing to hold: no return by a piece in any module')
    for b in bad[:60]: print('results: ' + b)
    print('results: %d returns by a piece in %d of %d modules, each held to the type of gcc\'s function: %s' % (n, m, len(kos), '%d FAULTS' % len(bad) if bad else 'ok')); return bool(bad)


def controls():
    st = 0
    types, other = {'none': 0, 'int': 4, 'two': 16, 'place': 24}, {'u': {'own': 0, 'own_int': 8}}
    ax, dx, di = PIECE + 'ax', PIECE + 'dx', PIECE + 'di'; good = [('none', ax), ('int', dx), ('int', di), ('place', dx), ('two', di), ('own.isra.0', ax)]
    def row(what, want, image, objects=None, others=other.get):
        nonlocal st
        bad, n = judge(image, [('u', f, p) for f, p in (image if objects is None else objects)], types, others); ok = (not bad and n == len(image)) if want is None else len(bad) == 1 and want in bad[0]
        st |= not ok; print('%s   %s: %s' % ('ok  ' if ok else 'FAIL', what, '; '.join(bad) or '%d held' % n))
    row('all right', None, good); row('an int cleared', 'clears rax, and has a result of 4', good + [('int', ax)]); row('a place in memory cleared', 'clears rax, and has a result of 24', good + [('place', ax)])
    row('two registers, the second cleared', 'a result of two registers', good + [('two', dx)]); row('an int that only the unit\'s own object knows', 'clears rax, and has a result of 8', good + [('own_int', ax)])
    row('a function that gcc says nothing of', 'says nothing', good + [('else', ax)]); row('one more in the image', 'more in the image', good, good[1:]); row('one more in the objects', 'more in the objects', good[1:], good)
    row('the body behind a return address, by both its names', None, good + [('c2r_ra_int', dx), ('int.c2r_ra', dx), ('own_int.c2r_ra', dx)]); row('such a body that clears an int', 'int.c2r_ra returns by %s, which clears rax, and has a result of 4' % ax, good + [('int.c2r_ra', ax)])
    row('such a body of a function that gcc says nothing of', 'says nothing', good + [('else.c2r_ra', ax)])
    row('nothing in either', 'nothing to hold', [], [])
    ok = own_name({'a', 'b'}, {'a'}) == 'b' and own_name({'b', 'a'}, {'a', 'b'}) == 'a'; st |= not ok; print('%s   a place with a weak name' % ('ok  ' if ok else 'FAIL'))
    got = [nameless([('g', ax), ('g', ax)], [('u', 'g', ax), ('u', 'weak', ax)], b) for b in ({'weak': 'g'}, {})]; ok = [sorted(x) for x in got] == [[('g', ax), ('weak', ax)], [('g', ax)] * 2]
    st |= not ok; print('%s   a weak function without its name' % ('ok  ' if ok else 'FAIL'))
    with tempfile.TemporaryDirectory() if shutil.which('gcc') and shutil.which('readelf') else contextlib.nullcontext() as d:           # gcc's two ways to say a type, on one text
      if not d: print('skip   the DWARF of a text: no gcc and readelf here')
      else:
        open(d + '/t.c', 'w').write('typedef struct { long a, b, c; } three; struct two { long a; int b; }; typedef const int ci;\nvoid none(void) {} ci i(void) { return 1; } char *p(void) { return 0; } three t(void) { three x = {1}; return x; }\n'
                                    'struct two w(void) { struct two x = {1}; return x; } static __attribute__((noinline)) _Bool b(int x) { return x; } int c(int x) { return b(x); }\n')
        subprocess.run(['gcc', '-g', '-O2', '-c', '-o', d + '/t.o', d + '/t.c'], check=True); got = dwarf(d + '/t.o'); want = dict(none=0, i=4, p=8, t=24, w=16, b=1, c=4)
        ok = got == want; st |= not ok; print('%s   the DWARF of a text: %s' % ('ok  ' if ok else 'FAIL', got))
    s = b'\0int\0f\0g\0t\0h\0h\0'; at = lambda n: s.index(b'\0' + n + b'\0') + 1; T = lambda n, k, z, v=0, more=b'': struct.pack('<III', n, k << 24 | v, z) + more
    t = T(at(b'int'), 1, 4, 0, b'\0' * 4) + T(at(b't'), 8, 1) + T(0, 13, 2) + T(0, 13, 0, 1, b'\0' * 8) + T(at(b'f'), 12, 3) + T(at(b'g'), 12, 4) + T(at(b'h'), 12, 3) + T(at(b'h'), 12, 4)
    got = btf(struct.pack('<HBBIIIII', 0xeb9f, 1, 0, 24, 0, len(t), len(t), len(s)) + t + s); ok = got == {'f': 4, 'g': 0}; st |= not ok; print('%s   a .BTF: %s' % ('ok  ' if ok else 'FAIL', got))
    print('results: controls ' + ('failed' if st else 'ok')); return st


if __name__ == '__main__':
    a = sys.argv[1:]
    if a == ['controls']: sys.exit(controls())
    if a[:1] == ['modules'] and len(a) in (3, 4) and a[3:] in ([], ['--planted']): sys.exit(modules(a[1], a[2], len(a) == 4))
    if len(a) in (2, 3) and a[2:] in ([], ['--planted']): sys.exit(main(a[0], a[1], len(a) == 3))
    print(__doc__); sys.exit(2)
