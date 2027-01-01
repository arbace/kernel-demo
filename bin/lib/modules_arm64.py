"""modules_arm64.py KIT OBJECTS KERNEL OUT --as AS --ld LD --panic FILE.S: arm64's modules (plan/MODULES-ALP.md) from units of ours: OUT/ko/NAME.ko, a flat folder, and OUT/modules.tsv.

KIT holds the parts of the C build's links (link/modules.tsv, module.lds, ready/, ko/: the module's own .mod.o by modpost, C) and OBJECTS our ID.o for each unit; a unit without one ends it. KERNEL is
the vmlinux whose table of versions is asked for a name that no module of C's asks. For each module, as Kbuild does it, but that modpost isn't here:
  1 the parts, and the module's own c2r-panic (FILE.S: what the language's checks call; the kernel has them for itself and exports none of Rust's names), to one object
  2 the .mod.o, whose __versions is written anew for the names that this module asks for: C's rows in C's order, then ours. A name with no version anywhere ends it
  3 the link by module.lds; C's .BTF put in, for it says the types, and ours are C's; .BTF_ids by name from C's module, which has them resolved
Python's standard library alone; no key, no signature."""
import argparse, collections, os, re, shutil, struct, subprocess, sys

E, S = '<16sHHIQQQIHHHHHH', '<IIQQQQIIQQ'


class Elf:
    def __init__(s, f):
        s.b = bytearray(open(f, 'rb').read()); s.h = list(struct.unpack_from(E, s.b)); so, n, si = s.h[6], s.h[12], s.h[13]
        s.H = [list(struct.unpack_from(S, s.b, so + 64 * i)) for i in range(n)]; s.si = si; st = s.data(si); s.N = [cstr(st, h[0]) for h in s.H]

    def data(s, i): h = s.H[i]; return b'' if h[1] == 8 else bytes(s.b[h[4]:h[4] + h[5]])

    def of(s, name): return s.N.index(name) if name in s.N else None

    def syms(s):
        r = []
        for i, h in enumerate(s.H):
            if h[1] == 2:
                t = s.data(h[6]); r += [(cstr(t, a), inf, x, v, z) for a, inf, o, x, v, z in struct.iter_unpack('<IBBHQQ', s.data(i))]
        return r

    def put(s, i, d):
        """Section i's bytes are D: in their place when they fit there, else behind all."""
        h = s.H[i]
        if len(d) > h[5]:
            while len(s.b) % max(8, h[8]): s.b.append(0)
            h[4] = len(s.b); s.b += d
        else: s.b[h[4]:h[4] + len(d)] = d
        h[5] = len(d)

    def add(s, name, like, d):
        """A section more at the table's end (no index moves)."""
        st = s.data(s.si); at = len(st); s.put(s.si, st + name.encode() + b'\0'); h = list(like); h[0], h[3], h[4], h[5], h[6], h[7] = at, 0, len(s.b), 0, 0, 0; s.H.append(h); s.N.append(name); s.put(len(s.H) - 1, d)

    def save(s, f):
        while len(s.b) % 8: s.b.append(0)
        s.h[6], s.h[12] = len(s.b), len(s.H); struct.pack_into(E, s.b, 0, *s.h)
        for h in s.H: s.b += struct.pack(S, *h)
        open(f, 'wb').write(s.b)


def cstr(t, o): return bytes(t[o:t.index(b'\0', o)]).decode()
asked = lambda e: {n for n, inf, x, *_ in e.syms() if x == 0 and n}
def rows(e):
    d = e.data(e.of('__versions')); return collections.OrderedDict((cstr(d, i + 8), struct.unpack_from('<Q', d, i)[0]) for i in range(0, len(d), 64))


def kernel_version(f, names):
    """The versions of NAMES by the kernel's own tables: the place of __ksymtab_NAME in its table is the place in __kcrctab."""
    e = Elf(f); at = {n: v for n, _, x, v, _ in e.syms() if x}; r = {}
    a, c = at['__start___ksymtab'], at['__start___kcrctab']
    i = next(i for i, h in enumerate(e.H) if h[3] and h[1] != 8 and h[3] <= c < h[3] + h[5])
    for n in names:
        if '__ksymtab_' + n in at: r[n] = struct.unpack_from('<I', e.b, e.H[i][4] + c - e.H[i][3] + (at['__ksymtab_' + n] - a) // 12 * 4)[0]
    return r


def main():
    p = argparse.ArgumentParser(); [p.add_argument(x) for x in ('kit', 'objects', 'kernel', 'out')]; [p.add_argument('--' + x, required=True) for x in ('as', 'ld', 'panic')]; p.add_argument('names', nargs='*'); a = p.parse_args()
    K, O, work, flat = a.kit + '/link/', a.objects + '/', a.out + '/work/', a.out + '/ko/'; [os.makedirs(d, exist_ok=True) for d in (work, flat)]; AS, LD = vars(a)['as'], a.ld
    mods = collections.OrderedDict()
    for l in list(open(K + 'modules.tsv'))[1:]:
        ko, n, kind, part, obj = l.rstrip('\n').split('\t')[:5]; mods.setdefault(ko, []).append((int(n), kind, part, obj))
    known = {}
    for ko in mods:
        for n, v in rows(Elf(K + 'ko/' + ko)).items():
            if known.setdefault(n, v) != v: sys.exit('modules_arm64: two versions of ' + n)
    # (the kernel's table is read rightly: it gives the versions that C's modules ask for)
    own = kernel_version(a.kernel, list(known)); bad = [n for n in own if own[n] != known[n]]
    if bad or len(own) < 1000: sys.exit('modules_arm64: %s gives other versions: %s' % (a.kernel, bad[:5]))
    run = lambda *c: subprocess.run(c, check=True, stdout=subprocess.DEVNULL); panics = {}; table = open(a.out + '/modules.tsv', 'w'); print('module\tunits of ours\tC\tpanics\tasked by ours alone\tasked by C alone\tbytes', file=table)
    for ko, ps in mods.items():
        name = os.path.basename(ko)[:-3]
        if a.names and name not in a.names: continue
        parts, ours = [], 0
        for _, kind, part, _ in sorted(ps):
            if kind == 'ready': parts.append(K + 'ready/' + part)
            elif os.path.exists(O + part + '.o'): parts.append(O + part + '.o'); ours += 1
            else: sys.exit('modules_arm64: no object of ours for ' + part)
        und, defd = set(), set()
        for f in parts: e = Elf(f); und |= asked(e); defd |= {n for n, inf, x, *_ in e.syms() if x and inf >> 4}
        core = tuple(sorted(n for n in und - defd if re.match('_R|_ZN', n)))
        if core:
            if core not in panics:
                f = '%spanic-%d' % (work, len(panics))
                with open(f + '.S', 'w') as s:
                    s.write(open(a.panic).read())
                    for n in core: s.write('\tc2r_%s %s\n' % ('none' if n.endswith('6option13unwrap_failed') else 'index' if n.endswith('9panicking18panic_bounds_check') else 'text' if n.endswith('9panicking5panic') else 'other', n))
                run(AS, '-EL', '-mabi=lp64', '-o', f + '.o', f + '.S'); panics[core] = f + '.o'
            parts.append(panics[core])
        one, mod = work + name + '.o', work + name + '.mod.o'
        run(LD, '-EL', '-maarch64elf', '-z', 'noexecstack', '--no-warn-rwx-segments', '-r', '-o', one, *parts)
        c, m = Elf(K + 'ko/' + ko), Elf(K + 'ready/' + ko[:-3] + '.mod.o'); u = (asked(Elf(one)) | asked(m)) - {n for n, inf, x, *_ in Elf(one).syms() if x and inf >> 4} - {n for n, inf, x, *_ in m.syms() if x and inf >> 4}
        cu = asked(c); v = rows(m); more = sorted(u - set(v)); miss = [n for n in more if n not in known]; known.update(kernel_version(a.kernel, miss) if miss else {})
        if [n for n in more if n not in known]: sys.exit('modules_arm64: %s asks for what the kernel does not export: %s' % (name, ' '.join(n for n in more if n not in known)))
        keep = [(n, x) for n, x in v.items() if n in u or n == 'module_layout'] + [(n, known[n]) for n in more]
        m.put(m.of('__versions'), b''.join(struct.pack('<Q56s', x, n.encode()) for n, x in keep)); m.save(mod)
        run(LD, '-r', '-EL', '-maarch64elf', '-z', 'noexecstack', '--no-warn-rwx-segments', '--build-id=sha1', '--force-group-allocation', '-T', K + 'module.lds', '-o', flat + name + '.ko', one, mod, K + 'ready/.module-common.o')
        r = Elf(flat + name + '.ko')
        if c.of('.BTF') is not None: r.add('.BTF', c.H[c.of('.BTF')], c.data(c.of('.BTF')))
        if (c.of('.BTF_ids') is None) != (r.of('.BTF_ids') is None): sys.exit('modules_arm64: %s: .BTF_ids in one alone' % name)
        if c.of('.BTF_ids') is not None:
            key = lambda n: re.sub(r'__\d+$', '', n); ids = lambda e: sorted((v, key(n), z) for n, inf, x, v, z in e.syms() if x == e.of('.BTF_ids') and n.startswith('__BTF_ID__')); x, y = ids(c), ids(r); cd, rd = c.data(c.of('.BTF_ids')), bytearray(r.data(r.of('.BTF_ids')))
            byname = {}
            for v0, n, z in x: byname.setdefault(n, cd[v0:v0 + (z or 4)])
            if sorted(n for _, n, _ in x) != sorted(n for _, n, _ in y): sys.exit('modules_arm64: %s: other names in .BTF_ids: %s' % (name, sorted({n for _, n, _ in x} ^ {n for _, n, _ in y})[:6]))
            for v0, n, z in y: rd[v0:v0 + len(byname[n])] = byname[n]
            if len(rd) != len(cd): sys.exit('modules_arm64: %s: .BTF_ids has %d bytes, C %d' % (name, len(rd), len(cd)))
            r.put(r.of('.BTF_ids'), bytes(rd))
        r.save(flat + name + '.ko'); print(name, ours, ' '.join(os.path.basename(p[2]) for p in ps if p[1] == 'ready') or '-', len(core), ' '.join(sorted(u - cu)) or '-', ' '.join(sorted(cu - u)) or '-', os.path.getsize(flat + name + '.ko'), sep='\t', file=table, flush=True)
        print('%s: %d units of ours, asks %d names, %d of them C does not' % (name, ours, len(u), len(u - cu)), flush=True)


if __name__ == '__main__': main()
