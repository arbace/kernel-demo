# judge.py A B [C...]: two transcripts of the seventh program from the same table, record by record. A row in which two boots of one kernel differ (A against each C...) says nothing and is dropped.
# Of the others: "a name" is what comes of functions whose names in the kernel's own table are not C's (a function that cannot be found, a template that cannot); "a tag" is the tag of a function in a program: the kernel takes it when the
# helpers' calls are distances in its own text and the maps' addresses are in, so it differs from build to build (not the tag of the whole program, which is taken before). Everything else is a difference.
import re, sys, collections
def read(f):
    rows, rest, part = {}, [], ''
    for l in open(f, errors='replace'):
        m = re.match(r'(\d+) (.*?): (.*)$', l)
        if m and part: rows[int(m[1])] = (part, m[2], m[3])
        else:
            rest.append(l); m = re.match(r'init: part ([^,:]*), \d+$', l); part = m[1] if m else part
    return rows, rest
A, B, *C = map(read, sys.argv[1:]); names, tags, bad = [], [], []; bare = lambda r: re.sub(r' tags [0-9a-f]{16}', '', r[2])
loose = {i for c in C for i in A[0] if i not in c[0] or bare(c[0][i]) != bare(A[0][i])}        # the rest of a row whose tags alone differ is still compared
for i in sorted(A[0].keys() | B[0].keys()):
    a, b = A[0].get(i), B[0].get(i)
    if a == b or i in loose: continue
    if a and b and (b[2].replace(' (no template by that name)', '') == a[2] or a[0] == 'entries' and b[2].startswith('no -2,')): names.append(i)
    elif a and b and bare(a) == bare(b): tags.append(i)
    else: bad.append((i, a, b))
print('%d rows, %d dropped (two boots of one kernel differ), %d by a name, %d by a tag, %d different; the other lines %s' % (len(A[0]), len(loose), len(names), len(tags), len(bad), 'the same' if A[1] == B[1] else 'DIFFER'))
if loose: print('dropped:', ' '.join('%d (%s)' % (i, A[0][i][1]) for i in sorted(loose))[:1500])
for i, a, b in bad[:40]: print(i, a and a[:2], '\n  ', a and a[2][:300], '\n  ', b and b[2][:300])
sys.exit(bool(bad) or A[1] != B[1])
