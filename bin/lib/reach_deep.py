#!/usr/bin/env python3
"""reach_deep.py FUNCTIONS.json NEVER.tsv OUT.tsv WHAT START.asm.. [--not OTHER.tsv]: which Rust functions that no boot had entered the starts of init/deep enter. python3 -I.
FUNCTIONS.json: [[unit, function, line], address] of each Rust function of the image; NEVER.tsv: unit, function, line of those no boot, program or machine entered before; START.asm: the addresses of
the instructions that QEMU translated (MEASURE=1 bin/boot-deep run t1|t2), ended by `end`. OUT: WHAT as a comment, then unit, function, line of each that is entered now and stands not in OTHER.
A function counts as entered when its first instruction was translated: a start that ran it. A start without its last line is refused."""
import json, re, sys
a = sys.argv[1:]; other = None
if '--not' in a: i = a.index('--not'); other = a[i + 1]; del a[i:i + 2]
if len(a) < 5: sys.exit(__doc__)
rows = lambda p: {tuple(l.rstrip('\n').split('\t')[:2]) + (int(l.split('\t')[2]),) for l in open(p) if l.strip() and l[0] != ';'}
at, never, new = json.load(open(a[0])), rows(a[1]), set()
for f in a[4:]:
    s = open(f).read().split('\n')
    if s[-2:] != ['end', '']: sys.exit('reach_deep: %s has no end: the start was cut off' % f)
    h = {int(x, 16) for x in s if re.fullmatch('[0-9a-f]+', x)}; n = {tuple(k) for k, x in at if x in h} & never
    print('%s: %d, %d of them first here' % (f.rsplit('/', 1)[-1], len(n), len(n - new))); new |= n
if other: new -= rows(other)
units = lambda s: len({k[0] for k in s})
open(a[2], 'w').write('; %s: unit, function, line\n' % a[3] + ''.join('%s\t%s\t%d\n' % k for k in sorted(new)))
print('never entered before: %d; entered now: %d in %d units; still never: %d' % (len(never), len(new), units(new), len(never - new)))
