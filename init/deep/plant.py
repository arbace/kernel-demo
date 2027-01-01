#!/usr/bin/env python3
"""plant.py SEED N FUNCTIONS.json NEW.tsv VMLINUX MAP OUT SET=START.asm..: N places drawn by the seed among the Rust functions that only init/deep's program enters (NEW.tsv, bin/lib/reach_deep.py), each an
instruction that a start did translate. Every third is a number raised by one, the others a condition turned round. OUT/NN/what: the place in the file, the bytes there and those to put there, unit, function,
the kind, the instruction, its place in the function, and SET, the first of the starts that reaches it: the one to repeat with the fault. python3 -I; needs readelf and objdump. Nothing is written into VMLINUX."""
import bisect, json, os, random, re, subprocess, sys
if len(sys.argv) < 9: sys.exit(__doc__)
seed, n, fns, new, V, smap, out = int(sys.argv[1]), int(sys.argv[2]), *sys.argv[3:8]
say = lambda *c: subprocess.run(c, capture_output=True, text=True, check=True).stdout
hits = [(a.split('=', 1)[0], {int(l, 16) for l in open(a.split('=', 1)[1]) if re.fullmatch('[0-9a-f]{8,16}', l.strip())}) for a in sys.argv[8:]]
have = {(u, f, int(k)) for u, f, k in (l.rstrip('\n').split('\t') for l in open(new) if l[0] != ';')}
pool = sorted((tuple(k), x) for k, x in json.load(open(fns)) if x is not None and tuple(k) in have and any(x in h for _, h in hits)); print(len(pool), 'functions to draw from')
S = [l.split() for l in say('readelf', '-SW', V).replace('[ ', '[').splitlines() if ' PROGBITS ' in l]; S = [(int(s[3], 16), int(s[4], 16), int(s[5], 16)) for s in S]
off = lambda a: next(o + a - b for b, o, z in S if b <= a < b + z)
A = sorted(int(l.split()[0], 16) for l in open(smap) if l.split()[1] in 'tT'); r = random.Random(seed); r.shuffle(pool); k = 0; B = open(V, 'rb')
for key, x in pool:
    if k == n: break
    end = A[bisect.bisect_right(A, x)]; I = [(int(m[1], 16), m[2]) for l in say('objdump', '-d', '--no-show-raw-insn', f'--start-address={x}', f'--stop-address={end}', V).splitlines() if (m := re.match(r'\s*([0-9a-f]+):\s+(.*)', l))]
    kind = 'number' if k % 3 == 2 else 'condition'; c = []
    for j, (a, t) in enumerate(I[:-1]):
        s = next((s for s, h in hits if a in h), None)
        if s is None: continue
        L = I[j + 1][0] - a; B.seek(off(a)); b = B.read(L)
        if kind == 'condition':
            if L == 2 and 0x70 <= b[0] <= 0x7f: c.append((a, t, b, bytes([b[0] ^ 1, b[1]]), s))
            elif L == 6 and b[0] == 0x0f and 0x80 <= b[1] <= 0x8f: c.append((a, t, b, bytes([0x0f, b[1] ^ 1]) + b[2:], s))
        elif (m := re.match(r'(mov[lqwb]?|movabs|cmp[lqwb]|and[lqwb]?|or[lqwb]?)\s+\$0x([0-9a-f]+),', t)) and int(m[2], 16) < 0x7f:
            v = int(m[2], 16); p = [q for q in (L - 1, L - 4, L - 8, L - 2) if 0 < q < L and b[q] == v and not any(b[q + 1:])]
            if p: c.append((a, t, b, b[:p[0]] + bytes([v + 1]) + b[p[0] + 1:], s))
    if not c: continue
    a, t, b, nb, s = r.choice(c); k += 1; d = '%s/%02d' % (out, k); os.makedirs(d, exist_ok=True); w = f'{off(a)}\t{b.hex()}\t{nb.hex()}\t{key[0]}\t{key[1]}\t{kind}\t{t}\t+{a - x:#x}\t{s}'; open(d + '/what', 'w').write(w + '\n'); print('%02d' % k, w)
