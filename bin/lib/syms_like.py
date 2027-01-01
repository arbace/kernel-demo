"""syms_like.py OWN LIKE [by-address]: the list of symbols LIKE (lines ADDRESS TYPE NAME, sorted by address) with OWN's addresses, for the table that the C kernel
gets (bin/lib/relink.bash). The table keeps LIKE's names in LIKE's order, so its size and what a program reads of it, and tells of an address of the C
kernel what stands there. A name that stands several times is matched in order. The table must rise, and Rust orders a unit's functions in its own way:
the most names that rise together (a longest rising subsequence) get their addresses. Every other one, and one that OWN has not (the Rust units' own),
gets the address of the one before it, behind which it is not found by its address; one that LIKE has not is left out. Both are counted.
by-address: every name that OWN has gets its own address and the table is sorted by it, for a kernel that asks for the names of its system calls as it starts
(CONFIG_FTRACE_SYSCALLS): a wrong name there is a call without its trace events. The size is the same, the order OWN's, so a program that reads the whole table
reads another one. One that OWN has not stands behind the names at the last address with a plain one: kallsyms puts a weak name, and one with underscores in
front, behind the others. Python -I."""
import bisect
import collections
import sys


def read(p): return [l.split(None, 2) for l in open(p).read().splitlines()]


own, like = read(sys.argv[1]), read(sys.argv[2])
places = collections.defaultdict(collections.deque)
for a, _, n in own: places[n].append(int(a, 16))
at = [places[n].popleft() if places[n] else None for _, _, n in like]
ends, whose, before = [], [], [None] * len(at)  # the least end of a rising subsequence of each length
for i, a in enumerate(at):
    if a is None: continue
    k = bisect.bisect_right(ends, a)
    before[i] = whose[k - 1] if k else None
    ends[k:k + 1], whose[k:k + 1] = [a], [i]
rising, i = set(), whose[-1] if whose else None
while i is not None:
    rising.add(i)
    i = before[i]
last = min(at[i] for i in rising)
out = []
for i, (_, t, n) in enumerate(like):
    if sys.argv[3:] != ['by-address']:
        if i in rising: last = at[i]
        out.append((last, 0, t, n))
        continue
    if at[i] is not None and n[0] != '_' and t not in 'Ww': last = at[i]
    out.append((last, 1, t, n) if at[i] is None else (at[i], 0, t, n))
if sys.argv[3:]: out.sort(key=lambda e: e[:2])
for a, _, t, n in out: print('%016x %s %s' % (a, t, n))
lost = at.count(None)
print('syms_like: %d names, %d of them not in the C kernel, %d in another order there, %d of its own left out'
      % (len(like), lost, len(like) - lost - len(rising), sum(map(len, places.values()))), file=sys.stderr)
