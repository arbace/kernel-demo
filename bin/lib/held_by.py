#!/usr/bin/env python3
"""held_by.py OUT.sig OUT.txt KH-DIR UNITS.tsv|RUST-DIR SYSTEM.MAP: for each function of a compared kernel's units that has a signature, what judged its Rust; to stdout, a line a function.
OUT.sig and OUT.txt are bin/compare's; KH-DIR holds UNIT/functions.tsv of the generated harness (bin/run-kh, plan/KHARNESS.md), UNITS.tsv its record with
the digests, or RUST-DIR the texts themselves that this run of it judged.

by: `boot`, the boot entered it in both kernels and its calls were judged; `harness`, the harness holds it, called with drawn inputs, in this very text of the unit; `both`;
`earlier print`, the harness holds it in another text of the same unit, which says nothing sure of this one; `neither`. A function that differs in either is `differs`.
A function without a signature (Rust's own convention: a helper of the printer's) and one that two units define are left out and counted. The static functions
(by the C kernel's SYSTEM.MAP) of two units are only counted, with `-` for their name. `held` is of the blocks the drawn inputs reached: the last column."""
import collections, hashlib, os, re, sys

sig, txt, kh, record, smap = sys.argv[1:6]
exported = {p[2] for p in map(str.split, open(smap)) if p[1].isupper()}
UNNAMED = ('lib__vsprintf', 'arch__x86__kernel__e820')
units, shared, bare = {}, set(), 0
for l in open(sig):
    p = l.split()
    if p[:2] == ['#', 'unit']: cur = units[p[2]] = (p[3], [])
    elif p[:2] == ['#', 'also']: shared.add(p[2])
    elif len(p) > 1: cur[1].append(p[0])
    else: bare += 1
boot = {m[1]: (int(m[2]), int(m[3])) for m in re.finditer(r'(?m)^of (\S+): (\d+) calls, \d+ bytes stored, (\d+) differences', open(txt).read())}
if os.path.isdir(record): judged = {f[:-3]: (None, hashlib.sha256(open(os.path.join(record, f), 'rb').read()).hexdigest()) for f in os.listdir(record) if f.endswith('.rs')}
else: judged = {x[0]: (int(x[1]), x[-1]) for x in (l.rstrip('\n').split('\t') for l in open(record) if not l.startswith(';;'))}
total = collections.Counter()
print('unit\tfunction\tby\tcalls_in_boot\tharness\tharness_calls\tRust_blocks_run')
for u, (sha, fns) in units.items():
    f, h = os.path.join(kh, u, 'functions.tsv'), {}
    if u in judged and os.path.exists(f):
        h = {x[0]: x for x in (l.rstrip('\n').split('\t') for l in open(f) if not l.startswith(';;'))}
        if judged[u][0] not in (None, len(h)): sys.exit('held_by: %s: %d functions, and %d in the record: another run' % (f, len(h), judged[u][0]))
    this = bool(h) and judged[u][1] == sha
    for n in fns:
        if n in shared: continue
        b, x = boot.get(n), h.get(n) or h.get(n.removeprefix('__pi_'))   # the prefix the build gives code that runs before the kernel stands at its address
        held = x is not None and x[2].startswith('held')
        by = 'differs' if b and b[1] or this and x and x[2] == 'DIFFERS' else 'both' if b and held and this else 'boot' if b else 'harness' if held and this else 'earlier print' if held else 'neither'
        total[by] += 1
        print('\t'.join([u, '-' if u in UNNAMED and n not in exported else n, by, str(b[0] if b else 0), (x[2] if this else x[2] + ', an earlier print') if x else '-', x[3] if x else '-', '%s of %s' % (x[9], x[8]) if x else '-']))
print('held_by: %d functions: %s; left out: %d without a signature, %d of two units' % (sum(total.values()), ', '.join('%d %s' % (v, k) for k, v in total.most_common()), bare, len(shared)), file=sys.stderr)
