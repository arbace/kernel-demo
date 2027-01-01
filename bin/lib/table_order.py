#!/usr/bin/env python3
"""table_order.py IMAGE LIKE: the kernel's tables of options (__setup_start to __setup_end), of parameters (__start___param to __stop___param) and of early
consoles (__earlycon_table to its end, where there is one), and its tables of addresses of trace events, of system calls' data and of functions no probe may stand in, of IMAGE put into LIKE's order, in place. The entries of one unit stand there as its compiler wrote them down, and two compilers do not agree;
the kernel walks the tables, so the two images' walks would differ. Refused, status 1, unless both hold the same entries: each option with its
flag and its handler's name, each console by its two names with its setup function's name, each parameter with its operations', its permissions, level and flags, and its variable's name; each address by the name that stands
there (of a name that several have, the first for the first)."""
import struct, subprocess, sys

def load(p):
    raw, secs, at, named = bytearray(open(p, 'rb').read()), [], {}, {}
    for l in subprocess.check_output(['readelf', '-SW', p], text=True).splitlines():
        t = l.replace('[ ', '[').split()
        if len(t) > 7 and t[0].startswith('[') and t[2] == 'PROGBITS' and int(t[3], 16): secs.append((int(t[3], 16), int(t[4], 16), int(t[5], 16)))
    for l in subprocess.check_output(['readelf', '-sW', p], text=True).splitlines():
        t = l.split()
        if len(t) == 8 and t[0][:-1].isdigit():
            at[t[7]] = int(t[1], 16)
            if t[3] in ('FUNC', 'OBJECT'): named.setdefault(int(t[1], 16), []).append(t[7])
    return raw, at, named, lambda a: next(o + a - s for s, o, n in secs if s <= a < s + n)

def rows(image, first, last, size, read):
    raw, at, named, off = image
    out = []
    for a in range(at[first], at[last], size):
        o = off(a); e = bytes(raw[o:o + size]); name, plain, places = read(e)
        if isinstance(name, int): s = off(name); name = raw[s:raw.index(0, s)].decode()
        out.append((name, plain, [named.get(p, ['?']) if p else ['none'] for p in places], e))
    return off(at[first]), out

def option(e): s, f, early = struct.unpack('<QQi4x', e); return s, early, [f]
def parameter(e): s, mod, ops, perm, level, flags, arg = struct.unpack('<QQQHbB4xQ', e); return s, (mod, perm, level, flags), [ops, arg]
def console(e): return e[:16].split(b'\0')[0].decode(), e[16:144].split(b'\0')[0], [struct.unpack_from('<Q', e, 144)[0]]

def alike(f, g):
    """One name of F is one of G, a compiler's marks and the function Rust puts before a static's name aside."""
    return any(x == y or x.endswith('_' + y) or y.endswith('_' + x) or x.endswith(y) and x.startswith('_R') for x in (n.split('.')[0] for n in f) for y in (n.split('.')[0] for n in g))

A, B = load(sys.argv[1]), load(sys.argv[2])
TABLES = [('options', '__setup_start', '__setup_end', 24, option), ('parameters', '__start___param', '__stop___param', 40, parameter), ('early consoles', '__earlycon_table', '__earlycon_table_end', 152, console)]
for what, *table in TABLES:
    if table[0] not in A[1] and table[0] not in B[1]: continue
    o, mine = rows(A, *table); _, like = rows(B, *table)
    left, out = list(mine), []
    for name, plain, places, _ in like:
        l = [x for x in left if x[0] == name and x[1] == plain]
        if not l: sys.exit('table_order: %s: %r with %s is not in %s' % (what, name, plain, sys.argv[1]))
        if not all(map(alike, places, l[0][2])): sys.exit('table_order: %s: %r has %s, not %s' % (what, name, places, l[0][2]))
        left.remove(l[0]); out.append(l[0][3])
    if left: sys.exit('table_order: %s that %s has not: %s' % (what, sys.argv[2], [x[0] for x in left][:5]))
    A[0][o:o + len(b''.join(out))] = b''.join(out)
    print('table_order: %d %s, the same in both; %d stood elsewhere' % (len(out), what, sum(x[0] != y[0] for x, y in zip(mine, like))))
for what, first, last in ('trace events', '__start_ftrace_events', '__stop_ftrace_events'), ("system calls' data", '__start_syscalls_metadata', '__stop_syscalls_metadata'), ('functions without probes', '__start_kprobe_blacklist', '__stop_kprobe_blacklist'):
    if first not in A[1] and first not in B[1]: continue
    def names(image):
        raw, at, named, off = image; o = off(at[first]); e = struct.unpack_from('<%dQ' % ((at[last] - at[first]) // 8), raw, o)
        bare = {}                                     # (a place in assembly has no type)
        for x, p in at.items(): bare.setdefault(p, []).append(x)
        return o, e, [min(x.split('.')[0] for x in named.get(p) or bare.get(p, ['?%x' % p])) for p in e]
    (o, e, mine), (_, _, like) = names(A), names(B)
    if sorted(mine) != sorted(like): sys.exit('table_order: %s: not the same names: %s' % (what, sorted(set(mine) ^ set(like))[:5]))
    have = {}
    for n, p in zip(mine, e): have.setdefault(n, []).append(p)
    A[0][o:o + 8 * len(e)] = struct.pack('<%dQ' % len(e), *(have[n].pop(0) for n in like))
    print('table_order: %d %s, the same in both; %d stood elsewhere' % (len(e), what, sum(x != y for x, y in zip(mine, like))))
open(sys.argv[1], 'wb').write(A[0])
