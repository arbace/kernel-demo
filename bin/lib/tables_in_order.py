#!/usr/bin/env python3
"""tables_in_order.py C.o OURS.o [OUT.o]: the entries of the tables that the linker gathers, in OURS put into the order they have in C.o.

rustc writes statics in the order of their mangled names, gcc by a rule of its own, so a unit's part of a table (__setup, trace events, early consoles, ...) has C's entries in another order. That can be seen (a trace event's
id), and it decides where the first of two that match is taken. Each entry of OURS is matched to one of C's by all it says: its bytes outside of relocations, and for each relocation its place, its type and what it points
to (a string by its text, else the C name of what stands there). Only if both have the same entries are they moved, each with its relocations, its symbols and what points to it through the section's own symbol. Both forms
are known: a section for each entry (rustc's own object) and one section with all of them (after `ld -r`, or a table whose entries are not marked). A table that is not alike stays as it is and is named. The mark "retain"
(SHF_GNU_RETAIN), which rustc gives such sections and gcc doesn't, is taken off: the linker keeps parts with and without it apart, and puts one behind the other.

ELF64, little endian, x86-64 and arm64. Relocation types are not interpreted but for one thing: in code of x86-64 a relative one's addend stands 4 to 8 bytes before the place it means.
A line a table: NAME, entries, how many stand elsewhere than in C, `moved`, `same` or why not. Status 0, or 1 when a table is not alike or could not be moved. Without OUT nothing is written."""
import collections, os, re, struct, sys

STEP = {'.init.setup': 24, '__param': 40, '_ftrace_events': 8, '_ftrace_eval_map': 8, '__syscalls_metadata': 8, '__bpf_raw_tp_map': 32, '__tracepoint_str': 8, '__trace_printk_fmt': 8, '_kprobe_blacklist': 8,
        '__earlycon_table': 152, '__dyndbg': 56,
        '__irqchip_of_table': 200, '__timer_of_table': 200, '__irqchip_acpi_probe_table': 32}                      # (arm64's: the drivers that a device tree or ACPI names)
BY_C = {'__dyndbg'}                                                                                          # (of a size that the configuration chooses, 56 bytes with jump labels and 40 without: as large as C's own entries)
RETAIN, X86, RELATIVE = 0x200000, 62, {2, 4, 9, 41, 42}


class Refused(Exception): pass


def plain(n):
    """A name as the C text has it: out of rustc's mangling, c2r's name for a function's own static, and the compilers' suffixes."""
    if m := re.match(r'_R(?:N[a-zA-Z])+C(?:s[0-9A-Za-z]*_)?(?=\d)', n):                                      # (crate and path, each with its length before it; the last is the name)
        i, last = m.end(), n
        while p := re.match(r'(?:s[0-9A-Za-z]*_)?([1-9]\d*)_?', n[i:]): i += p.end(); last = n[i:i + int(p[1])]; i += int(p[1])
        n = last
    n = re.sub(r'^c2r_rs_[0-9a-f]{8}_|^c2r_obj_[0-9a-f]{8}_', '', n)
    if m := re.match(r'c2r_static_\w+?__\d+q_(\w+)$', n): n = m[1]
    return re.sub(r'(\.(\d+|isra|constprop|part|cold|llvm|rust|c2r_weak))+$', '', n)


class Obj:
    def __init__(s, f):
        b = s.b = bytearray(open(f, 'rb').read())
        if b[:6] != b'\x7fELF\x02\x01' or struct.unpack_from('<H', b, 16)[0] != 1: raise Refused('%s: no relocatable ELF64 object, little endian' % f)
        s.machine, s.sho = struct.unpack_from('<H', b, 18)[0], struct.unpack_from('<Q', b, 40)[0]
        n, x = struct.unpack_from('<HH', b, 60)
        if n == 0: n = struct.unpack_from('<Q', b, s.sho + 32)[0]
        if x == 0xffff: x = struct.unpack_from('<I', b, s.sho + 40)[0]
        s.S = [list(struct.unpack_from('<IIQQQQIIQQ', b, s.sho + 64 * i)) for i in range(n)]
        s.N = [s.str(x, h[0]) for h in s.S]
        s.sy = next(i for i, h in enumerate(s.S) if h[1] == 2); h = s.S[s.sy]
        s.Y = [list(struct.unpack_from('<IBBHQQ', b, h[4] + 24 * i)) for i in range(h[5] // 24)]
        s.X = next((i for i, h in enumerate(s.S) if h[1] == 18), None)                                      # (the sections' numbers past 65,280 symbols can't hold)
        s.yn = [s.str(h[6], y[0]) for y in s.Y]
        s.R = {r[7]: i for i, r in enumerate(s.S) if r[1] == 4}
        s.at = collections.defaultdict(list)
        for i, y in enumerate(s.Y):
            if y[1] & 15 != 3 and 0 < s.sec(i) and s.yn[i] and not s.yn[i].startswith(('.L', '__pfx_', '__cfi_', '$')): s.at[s.sec(i), y[4]].append((not y[5], s.yn[i]))

    def size(s, name):
        """The size of an entry of the table: of a table of BY_C that of its variables here, when they all have one."""
        z = {y[5] for i, y in enumerate(s.Y) if y[1] & 15 == 1 and 0 < s.sec(i) and s.N[s.sec(i)] == name} if name in BY_C else ()
        return z.pop() if len(z) == 1 else STEP[name]

    def str(s, t, a): o = s.S[t][4] + a; return s.b[o:s.b.index(b'\0', o)].decode('latin1')

    def sec(s, y):
        n = s.Y[y][3]
        return struct.unpack_from('<I', s.b, s.S[s.X][4] + 4 * y)[0] if n == 0xffff else 0 if n >= 0xff00 else n

    def rel(s, t):
        if t not in s.R: return []
        h = s.S[s.R[t]]
        return [list(struct.unpack_from('<QQq', s.b, h[4] + 24 * i)) for i in range(h[5] // 24)]

    def what(s, y, a):
        """What symbol Y and addend A point to, in words that hold in both objects."""
        t = s.sec(y)
        if not t: return plain(s.yn[y]) + ('%+d' % a if a else '')
        h, v = s.S[t], s.Y[y][4] + a
        if not h[2] & 4 and h[1] == 1 and re.match(r'\.(init\.)?rodata|\.l?rodata|\.str', s.N[t]):
            o = h[4] + v; e = s.b.find(b'\0', o, h[4] + h[5]); w = bytes(s.b[o:e])
            if e >= o and all(c in (9, 10, 13, 1, 27) or 31 < c < 127 or c > 127 for c in w) and not any(o - h[4] <= r[0] < e - h[4] + 1 for r in s.rel(t)[:4096]): return '"%s"' % w.decode('latin1')
        n = sorted({(z, plain(x)) for z, x in s.at.get((t, v), ())})                                          # (one of no size stands there by chance)
        return n[0][1] if n else plain(s.yn[y]) + ('%+d' % a if a else '') if s.Y[y][1] & 15 != 3 else '%s+?' % re.sub(r'\..*', '', s.N[t][1:])

    def table(s, name, st=None):
        """[(section, place in it, what it says)] of the table's entries, in the order the linker would have them."""
        r, st = [], st or s.size(name)
        for t, h in enumerate(s.S):
            if s.N[t] != name or h[1] != 1 or not h[5]: continue
            if h[5] % st: raise Refused('%d bytes, no multiple of %d' % (h[5], st))
            at = collections.defaultdict(list)
            for o, i, a in s.rel(t): at[o // st].append((o % st, i & 0xffffffff, s.what(i >> 32, a)))
            r += [(t, k * st, (bytes(s.b[h[4] + k * st:h[4] + k * st + st]), tuple(sorted(at[k])))) for k in range(h[5] // st)]
        return r


def move(o, st, slots, src):
    """The entry that stands in slots[src[i]] goes to slots[i]."""
    secs = [t for t, _ in slots]; many = collections.Counter(secs)
    one = len(many) == 1
    if not one and (max(many.values()) > 1 or any(o.S[t][5] != st for t in many)): raise Refused('some entries stand alone and some together')
    new = {slots[j]: slots[i] for i, j in enumerate(src)}                                                    # (from where to where)
    def to(t, v): d = new.get((t, v // st * st)); return (d[0], d[1] + v % st) if d else (t, v)
    symsec = {o.sec(i): i for i, y in enumerate(o.Y) if y[1] & 15 == 3 and y[4] == 0}
    # what points here through the section's symbol, first: it needs the old places
    for t, r in o.R.items():
        code, h = o.S[t][2] & 4 and o.machine == X86, o.S[r]
        for k, (p, i, a) in enumerate(o.rel(t)):
            y = i >> 32
            if o.Y[y][1] & 15 != 3 or o.sec(y) not in many: continue
            q = [a + x for x in (4, 5, 6, 8)] if code and i & 0xffffffff in RELATIVE else [a]
            d = {(lambda n: (n[0], n[1] - x))(to(o.sec(y), x)) for x in q}
            if len(d) != 1 or min(q) < 0: raise Refused('%s+%#x points to a place between two entries' % (o.N[t], p))
            (u, by), = d
            if u not in symsec: raise Refused('a section has no symbol of its own')
            struct.pack_into('<QQq', o.b, h[4] + 24 * k, p, symsec[u] << 32 | i & 0xffffffff, a + by)
    for i, y in enumerate(o.Y):
        if y[1] & 15 == 3 or (t := o.sec(i)) not in many: continue
        u, v = to(t, y[4])
        if y[3] == 0xffff: struct.pack_into('<I', o.b, o.S[o.X][4] + 4 * i, u)
        else: y[3] = u
        y[4] = v; struct.pack_into('<IBBHQQ', o.b, o.S[o.sy][4] + 24 * i, *y)
    if one:
        h = o.S[secs[0]]; was = bytes(o.b[h[4]:h[4] + h[5]]); rel = o.rel(secs[0])
        for (_, a), (_, z) in new.items(): o.b[h[4] + z:h[4] + z + st] = was[a:a + st]
        for k, x in enumerate(sorted([to(secs[0], p)[1], i, a] for p, i, a in rel)): struct.pack_into('<QQq', o.b, o.S[o.R[secs[0]]][4] + 24 * k, *x)
        return
    # a section each: the headers change what they name, with their relocations
    old = {t: (list(o.S[t]), list(o.S[o.R[t]]) if t in o.R else None) for t in many}
    if len({x[1] is None for x in old.values()}) > 1: raise Refused('some entries have no relocation')
    for (a, _), (z, _) in new.items():
        for t, h, k in ((z, old[a][0], 0), (o.R.get(z), old[a][1], 1)):
            if h is None: continue
            o.S[t][4], o.S[t][5], o.S[t][8] = h[4], h[5], h[8]; struct.pack_into('<IIQQQQIIQQ', o.b, o.sho + 64 * t, *o.S[t])


def order(ref, ours, out=None, plant=None):
    """[(table, entries, elsewhere, verdict, detail)] of the object OURS against C's REF; OUT gets it with the tables in C's order."""
    c, o, r = Obj(ref), Obj(ours), []
    if c.machine != o.machine: raise Refused('two machines')
    for name in STEP:
        if name not in c.N and name not in o.N: continue
        n = d = 0
        try:
            st = c.size(name) if name in c.N else o.size(name); x, y = c.table(name, st), o.table(name, st); n = len(y); kx, ky = [e[2] for e in x], [e[2] for e in y]
            if collections.Counter(kx) != collections.Counter(ky):
                a, b = collections.Counter(kx) - collections.Counter(ky), collections.Counter(ky) - collections.Counter(kx)
                r.append((name, n, sum(p != q for p, q in zip(kx, ky)) + abs(len(kx) - len(ky)), 'not alike', '%d of C\'s %d not in ours, %d of ours not in C\'s; %s | %s' %
                          (sum(a.values()), len(kx), sum(b.values()), [[z[2] for z in e[1]] + [e[0].hex()] for e in list(a)[:1]], [[z[2] for z in e[1]] + [e[0].hex()] for e in list(b)[:1]]))); continue
            d = sum(p != q for p, q in zip(kx, ky)); twin = sum(v - 1 for v in collections.Counter(kx).values())
            if d:
                where = collections.defaultdict(list)
                for j, k in enumerate(ky): where[k].append(j)
                keep = bytes(o.b), [list(h) for h in o.S], [list(q) for q in o.Y]
                try: move(o, st, [e[:2] for e in y], [where[k].pop(0) for k in kx])
                except Refused: o.b, o.S, o.Y = bytearray(keep[0]), keep[1], keep[2]; raise
            r.append((name, n, d, 'moved' if d else 'same', '%d of them the same as another' % twin if twin else ''))
        except Refused as e: r.append((name, n, d, 'not moved', str(e)))
    for i, h in enumerate(o.S):
        if h[2] & RETAIN: h[2] &= ~RETAIN; struct.pack_into('<IIQQQQIIQQ', o.b, o.sho + 64 * i, *h)
    if out:
        with open(out + '.new', 'wb') as f: f.write(o.b)
        os.replace(out + '.new', out)
        # read again from what was written: the only word that counts
        again = Obj(out)
        for name, n, d, v, _ in r:
            if v in ('moved', 'same') and [e[2] for e in again.table(name, c.size(name))] != [e[2] for e in c.table(name)]: raise Refused('%s: %s is not in C\'s order after the move' % (out, name))
    return r


if __name__ == '__main__':
    if len(sys.argv) not in (3, 4): sys.exit(__doc__)
    try: r = order(*sys.argv[1:])
    except Refused as e: sys.exit('tables_in_order: refused: %s' % e)
    for x in r: print('\t'.join(map(str, x)))
    sys.exit(any(x[3] not in ('moved', 'same') for x in r))
