"""bin/native-held: its header says what is asked and what isn't."""
import hashlib, lzma, os, re, sys, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import k3_origin as g


def main(repo, name, link, objs, *more):
    made = [more[i + 1] for i, a in enumerate(more) if a == '--link-made']
    rec = open('%s/results/k3/build-%s.edn' % (repo, name), encoding='utf-8').read()
    ids = re.findall(r'"([^"]+)"', re.search(r':native \[([^\]]*)\]', rec)[1])
    given = sorted(os.path.relpath(os.path.join(d, f)[:-3], objs) for d, _, fs in os.walk(objs) for f in fs if f.endswith('.o.by'))
    v = g.Elf(link + '/vmlinux'); v.named = {}
    for f in v.funcs: v.named.setdefault(f[0], []).append(f)
    boot = link + '/arch/x86/boot/'
    image, vbin = open(boot + 'bzImage', 'rb').read(), open(boot + 'compressed/vmlinux.bin', 'rb').read()
    note = lambda p: dict(l.rstrip('\n').split('\t', 1) for l in open('%s/%s.by' % (objs, p)) if '\t' in l)
    digest = lambda f: hashlib.sha256(open(f, 'rb').read()).hexdigest()

    def loaded(e):          # the bytes of each loaded section of an object, by its name
        r = {}
        for l in g.out(['readelf', '-SW', e]).splitlines():
            m = re.match(r'\s*\[\s*\d+\]\s+(\S+)\s+PROGBITS\s+[0-9a-f]{16}\s+([0-9a-f]+)\s+([0-9a-f]+)\s+\S+\s+(\S*[A]\S*)\s', l)
            if m: r.setdefault(m[1], []).append((int(m[2], 16), int(m[3], 16)))
        b = open(e, 'rb').read()
        return {k: [b[o:o + n] for o, n in x] for k, x in r.items()}

    def held(p, late=False):          # what is wrong with the unit's object; late: as if one with another byte in a function had come to both places, its note with it, after the link
        bad = []
        if digest('%s/%s' % (objs, p)) != note(p)['object']: bad.append('the digest is not the note\'s')
        a, b = loaded('%s/%s' % (objs, p)), loaded('%s/%s' % (link, p))
        bad += ['section %s is another in the link' % s for s in a if a[s] != b.get(s)]
        i = ids_of.get(p)
        if i:
            o = g.Elf('%s/%s' % (objs, p))
            if late:
                f = max(o.funcs, key=lambda f: f[2]); fill = {a + k for a, n in o.fields().get(f[4], ()) for k in range(n)}
                at = next(x for x in range(f[1] + f[2] // 2, f[1] + f[2]) if x not in fill); _, addr, off, _ = o.secs[f[4]]; x = bytearray(o.bytes); x[off + at - addr] ^= 1; o.bytes = bytes(x)
            try: count[0] += len(g.origin(v, o, {'rustc': o}, '__pi_' if i.startswith('arch__x86__boot__startup__') else '', set())['rustc'])
            except SystemExit as e: bad.append(str(e).split(': ', 1)[-1].split(' of ')[0] + ' is not in vmlinux with its bytes')
        return bad

    def where(z): return min((i, m) for m in (b'\xfd7zXZ\0', b'\x1f\x8b\x08') for i in [z.find(m)] if i >= 0)

    def payload(z):
        try: i, m = where(z)
        except ValueError: return ['bzImage has no payload of xz or gzip']
        try: t = lzma.LZMADecompressor().decompress(z[i:]) if m[0] == 0xfd else zlib.decompressobj(31).decompress(z[i:])
        except (lzma.LZMAError, zlib.error): return ['the payload does not unpack']
        return [] if t == vbin else ['the payload is not vmlinux.bin']

    ids_of, count = {p: i for p in given for i in [re.sub(r'(\.pi)?\.o$', '', p).replace('/', '__')] if i in ids}, [0]
    if '--fault' in more:
        p = next(p for p in given if p in ids_of and p not in made and g.Elf('%s/%s' % (objs, p)).funcs); x, i = held(p, True), where(image)[0] + (len(image) - where(image)[0]) // 2
        y = payload(image[:i] + bytes([image[i] ^ 1]) + image[i + 1:])
        print('fault 1, %s with another byte in a function: %s' % (p, x[0] if x else 'NOT FOUND')); print('fault 2, a byte of the payload turned: %s' % (y[0] if y else 'NOT FOUND'))
        return 0 if x and y else 1
    bad = [(p, w) for p in given if p not in made for w in held(p)] + [('bzImage', w) for w in payload(image)]
    bad += [('vmlinux.bin', s + ' is not vmlinux\'s') for s, b in loaded(link + '/vmlinux').items() if s in ('.text', '.rodata') and b[0] not in vbin]
    for p, w in bad[:20]: print('%s: %s' % (p, w))
    print('native-held: %s: %d objects given, %d compiled by the build itself, %d in vmlinux with %d functions, %d wrong' % (name, len(given), len(made), len([p for p in given if p in ids_of and p not in made]), count[0], len(bad)))
    return 1 if bad else 0


sys.exit(main(*sys.argv[1:]))
