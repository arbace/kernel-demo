#!/usr/bin/env python3
"""The C types of a kernel unit for the generated harness (bin/lib/kh.py), read from the .BTF section gcc writes (-gbtf) beside the unit's
code: the prototypes, the structures' layouts, the enumerators. Tab is the table harness/gen/run.c loads: a type a line, its members
(a function's parameters, a structure's members, an enumeration's values) after, each with a hint: what its name and its neighbours say it is."""
import re, struct

INT, PTR, ARRAY, STRUCT, UNION, ENUM, FWD, TYPEDEF, VOLATILE, CONST, RESTRICT, FUNC, PROTO, VAR, DATASEC, FLOAT, DECL_TAG, TYPE_TAG, ENUM64 = range(1, 20)
NONE, HLEN, HBITS, HCONST, HRANGE, HFMT, HARGS, HZERO, HSTR, HREF, HOBJ, HTAG, HCHAIN, HALONE, HMASK, HBYTES, HOWN, HUP, HKIDS = range(19)

EMPTY = {'hlist_head', 'hlist_node', 'hlist_bl_head', 'hlist_bl_node', 'hlist_nulls_head', 'hlist_nulls_node', 'rb_root', 'rb_root_cached', 'rb_node', 'llist_head', 'llist_node',
         'callback_head', 'xarray', 'maple_tree', 'radix_tree_root', 'radix_tree_node', 'lockdep_map', 'lock_class_key'}
LOCKS = {'spinlock', 'raw_spinlock', 'qspinlock', 'qrwlock', 'rwlock_t', 'mutex', 'rw_semaphore', 'semaphore', 'wait_queue_head', 'swait_queue_head', 'completion', 'seqcount',
         'seqcount_spinlock', 'seqcount_raw_spinlock', 'seqlock_t', 'percpu_rw_semaphore', 'optimistic_spin_queue', 'rcu_segcblist', 'local_lock_t'}
COUNTS = {'refcount_struct', 'kref'}
LEN = re.compile(r'(?:^|_)(?:n|len|length|size|sz|count|cnt|num|nr|bytes|nbytes|nents|max|maxlen|buflen|bufsize|limit|bits|nbits|nints|nelem|nelems|elems|entries)$|^(?:n|nr)_|^(?:len|size)|(?:len|size|bytes)$')


class Btf:
    def __init__(self, raw):
        magic, _, _, hl, to, tl, so, sl = struct.unpack_from('<HBBIIIII', raw)
        if magic != 0xeb9f: raise SystemExit('kh: no BTF')
        self.s, t, p = raw[hl + so:hl + so + sl], raw[hl + to:hl + to + tl], 0
        self.t = [('', 0, 0, False, ())]      # name, kind, size or type, kflag, extra
        while p < len(t):
            name, info, x = struct.unpack_from('<III', t, p); p += 12
            kind, n, kf = info >> 24 & 31, info & 0xffff, info >> 31
            e = ()
            if kind == INT: e = struct.unpack_from('<I', t, p); p += 4
            elif kind == ARRAY: e = struct.unpack_from('<III', t, p); p += 12
            elif kind in (STRUCT, UNION): e = [(self.name(a), b, c) for a, b, c in struct.iter_unpack('<III', t[p:p + 12 * n])]; p += 12 * n
            elif kind == ENUM: e = [(self.name(a), b) for a, b in struct.iter_unpack('<Ii', t[p:p + 8 * n])]; p += 8 * n
            elif kind == PROTO: e = [(self.name(a), b) for a, b in struct.iter_unpack('<II', t[p:p + 8 * n])]; p += 8 * n
            elif kind == VAR or kind == DECL_TAG: e = struct.unpack_from('<I', t, p); p += 4
            elif kind == DATASEC: p += 12 * n
            elif kind == ENUM64: e = [(self.name(a), lo | hi << 32) for a, lo, hi in struct.iter_unpack('<III', t[p:p + 12 * n])]; p += 12 * n
            self.t.append((self.name(name), kind, x, bool(kf), e))
        self.funcs = {t[0]: t[2] for t in self.t if t[1] == FUNC}
        self.vars = {t[0]: t[2] for t in self.t if t[1] == VAR}

    def name(self, o): return self.s[o:self.s.index(b'\0', o)].decode()

    def strip(self, i):
        """(the type under its typedefs and qualifiers, const, the names passed)"""
        con, names = False, []
        while self.t[i][1] in (TYPEDEF, VOLATILE, CONST, RESTRICT, TYPE_TAG):
            con |= self.t[i][1] == CONST
            if self.t[i][1] == TYPEDEF: names.append(self.t[i][0])
            i = self.t[i][2]
        return i, con, names


class Tab:
    def __init__(self, btf, world):
        self.b, self.w = btf, world
        self.ids, self.rows, self.mem, self.todo = {}, [['v', 0, -1, 0, 0, 0, 0, 0, 0]], [], []

    def inside(self, words):
        """The structures that hold each structure by value, of those a text names (words): their places in the members' table; and those
        structures themselves, what an untyped word may point to."""
        hold, named = {}, []
        ups = {(s, r[1]) for (s, _), r in self.w.member.items() if r[0] == 'up'}       # an element of an array of such a structure
        for i, (name, k, size, kf, e) in enumerate(self.b.t):
            if k != STRUCT or name not in words and name not in {c for _, c in ups} or not 0 < size <= 65536 or name in EMPTY or name in LOCKS or name == 'list_head': continue
            named.append(i)
            todo = [(t, off & 0xffffff if kf else off, 0) for _, t, off in e]
            while todo:
                t, off, d = todo.pop()
                j = self.b.strip(t)[0]; n, kj, sj, kfj, ej = self.b.t[j]
                if kj == ARRAY:
                    y = self.b.strip(ej[0])[0]
                    if (self.b.t[y][0], name) in ups: hold.setdefault(y, []).extend((i, off // 8 + q * self.b.t[y][2]) for q in range(min(ej[2], 8)))
                if kj != STRUCT: continue
                if n: hold.setdefault(j, []).append((i, off // 8))
                if d < 2: todo += [(t2, off + (o2 & 0xffffff if kfj else o2), d + 1) for _, t2, o2 in ej]
        self.hold, self.named = hold, named[:60]

    def id(self, i, alias=''):
        i, _, names = self.b.strip(i)
        if i == 0: return 0
        if i not in self.ids:
            self.ids[i] = len(self.rows)
            self.rows.append(None)
            self.todo.append((i, names))
        return self.ids[i]

    def size(self, i):
        i, _, _ = self.b.strip(i)
        _, k, x, _, e = self.b.t[i]
        return 8 if k == PTR else e[2] * self.size(e[0]) if k == ARRAY else x if k in (INT, STRUCT, UNION, ENUM, ENUM64, FLOAT) else 0

    def finish(self):
        at = len(self.mem); self.mem += [None] * len(self.named)
        for j, i in enumerate(self.named): self.mem[at + j] = [0, 0, 0, self.id(i), 0, 0, 0]
        self.rows[0][4:6] = [at, len(self.named)]
        while self.todo:
            i, names = self.todo.pop()
            self.rows[self.ids[i]] = self.row(i, names)

    def row(self, i, names):
        name, k, x, kf, e = self.b.t[i]
        if k == INT:
            enc = e[0] >> 24
            return ['i', x, -1, 1 if enc & 4 or name == '_Bool' else 0, 0, 0, 0, int(bool(enc & 1)), 1 if name == 'char' else 0]
        if k in (ENUM, ENUM64):
            at = len(self.mem); self.mem += [[0, 0, 0, 0, 0, v, 0] for _, v in e[:200]]
            return ['e', x, -1, 0, at, len(e[:200]), 0, int(kf), 0]
        if k == PTR:
            _, con, _ = self.b.strip(x)
            return ['p', 8, self.id(x), 0, 0, 0, int(con), 0, 0]
        if k == ARRAY: return ['a', self.size(i), self.id(e[0]), e[2], 0, 0, 0, 0, 0]
        if k in (STRUCT, UNION):
            sem = 6 if any(s == name and r[0] == 'up' for (s, _), r in self.w.member.items()) else 4 if name == '__va_list_tag' else 1 if name == 'list_head' else 7 if name in ('hlist_node', 'hlist_bl_node') else 8 if name == 'qstr' else 9 if name == 'seq_file' else 2 if name in EMPTY else 3 if name in LOCKS or LOCKS & set(names) else 5 if name in ('page', 'folio', 'slab', 'ptdesc') and k == STRUCT else 0
            at, ms = len(self.mem), []
            for m, t, off in e:
                bits, off = (off >> 24, off & 0xffffff) if kf else (0, off)
                ms.append((m, t, off // 8, off % 8, bits))
            flex = bool(e) and self.b.t[self.b.strip(e[-1][1])[0]][1] == ARRAY and self.b.t[self.b.strip(e[-1][1])[0]][4][2] == 0
            self.mem += [None] * len(ms)
            hints = self.hints([(m[0], m[1]) for m in ms], None, name)
            for j, (m, t, off, bo, bits) in enumerate(ms): rule = self.w.member.get((name, m)); self.mem[at + j] = [off, bo, bits, self.as_(*rule[1:]) if rule and rule[0] == 'as' and self.has(rule[1]) else self.id(t)] + hints[j]
            h = self.hold.get(i, [])[:12]; hat = len(self.mem); self.mem += [None] * len(h)
            for j, (c, off) in enumerate(h): self.mem[hat + j] = [off, 0, 0, self.id(c), 0, 0, 0]
            return ['s', x, hat if h else -1, -1 if flex else 0, at, len(ms), len(h), int(k == UNION), sem]
        if k == PROTO:
            va = bool(e) and e[-1] == ('', 0)
            ps = e[:-1] if va else e
            return self.proto(x, ps, va, None)
        return ['x', 0, -1, 0, 0, 0, 0, 0, 0]

    def proto(self, ret, ps, va, who):
        at, off = len(self.mem), 0
        self.mem += [None] * len(ps)
        hints = self.hints(ps, who)
        for j, (_, t) in enumerate(ps):
            words = self.w.param.get((who, ps[j][0])) if who else None
            self.mem[at + j] = [off, 0, 0, self.as_(*words[1:]) if words and words[0] == 'as' else self.id(t)] + hints[j]
            off += max(8, (self.size(t) + 7) // 8 * 8)
        to = self.id(ret) or -1
        if who and self.w.param.get((who, 'return')) == ['sign']: self.rows.append(['i', 4, -1, 0, 0, 0, 0, 1, 10]); to = len(self.rows) - 1
        return ['f', off, to, -1 if va else 0, at, len(ps), 0, 0, 0]

    def place(self, name, member):
        """A structure of a name, and the place of a member of it (world.tsv, table)."""
        i = next((i for i, x in enumerate(self.b.t) if x[0] == name and x[1] == STRUCT), None)
        off = [o & 0xffffff if self.b.t[i][3] else o for m, _, o in self.b.t[i][4] if m == member] if i is not None else []
        if not off: raise SystemExit('kh: world.tsv: no %s.%s in this unit' % (name, member))
        return self.id(i), off[0] // 8

    def has(self, name): return any(x[0] == name and x[1] in (STRUCT, UNION) for x in self.b.t)

    def as_(self, name, stars='1'):
        """A pointer, or a pointer to one, to the structure of a name: what a parameter given as an untyped address really is."""
        i = 0 if name == 'void' else next((i for i, x in enumerate(self.b.t) if x[0] == name and x[1] in (STRUCT, UNION)), None)
        if i is None: raise SystemExit('kh: world.tsv: no structure %s in this unit' % name)
        j = self.id(i) if i else 0
        for _ in range(int(stars)): self.rows.append(['p', 8, j, 0, 0, 0, 0, 0, 0]); j = len(self.rows) - 1
        return j

    def func(self, i, who):
        """A function's own row (its parameters have names and rules of their own)."""
        _, k, ret, _, ps = self.b.t[self.b.t[i][2] if self.b.t[i][1] == FUNC else i]
        va = bool(ps) and ps[-1] == ('', 0)
        self.rows.append(None); j = len(self.rows) - 1
        self.rows[j] = self.proto(ret, ps[:-1] if va else ps, va, who)
        return j

    def hints(self, ms, who, struct=''):
        """[hint, a, b] of each of a structure's members or a function's parameters [(name, type)]."""
        r, buf, kinds = [], None, []
        for m, t in ms:
            i, _, names = self.b.strip(t)
            n, k, x, _, e = self.b.t[i]
            to = self.b.t[self.b.strip(x)[0]] if k == PTR else None
            kinds.append((k, n, names, to))
        for j, (m, t) in enumerate(ms):
            k, n, names, to = kinds[j]
            h = [NONE, 0, 0]
            rule = self.w.param.get((who, m)) if who else None
            rule = rule or self.w.member.get((struct, m)) or (self.w.name.get(m) if k in (INT, ENUM) else ['own'] if k == PTR and who and any(m == p and to[0] == s for _, s, p in self.w.owned) else None)
            if rule: h = self.rule(rule, [x[0] for x in ms])
            elif k == PTR and to[1] == INT and to[0] == 'char' and m in ('fmt', 'format') and who: h = [HFMT, 0, 0]
            elif k == PTR and to[1] == INT and to[0] == 'char' and m == 'page' and who: h = [HBYTES, 4096, 0]
            elif k == PTR and to[0] == '__va_list_tag' or n == '__va_list_tag' or 'va_list' in names: h = [HARGS, 0, 0]
            elif n in COUNTS or (set(names) & {'atomic_t', 'atomic_long_t'} and re.search(r'ref|usage|count|users', m)): h = [HREF, 0, 0]
            elif k == INT and self.size(t) > 1 and LEN.search(m):
                p = [q for q in range(j) if kinds[q][0] == PTR and kinds[q][3][1] not in (PROTO, FWD)] or [q for q in range(j + 1, len(ms)) if kinds[q][0] == PTR and kinds[q][3][1] not in (PROTO, FWD)][:1]
                if p:
                    q = p[-1]; to = kinds[q][3]
                    unit = 1 if to[1] in (0,) else self.size(self.b.strip(ms[q][1])[0] and self.b.t[self.b.strip(ms[q][1])[0]][2]) or 1
                    if re.search(r'bytes|size|len', m) and unit > 1 and to[1] == INT: unit = 1 if 'bytes' in m else unit
                    if 'bits' in m or to[1] == INT and unit == 8 and m in ('size', 'nbits', 'bits', 'len') and who: h = [HBITS, q, 1]
                    else: h = [HLEN, q, unit]
                    if to[1] in (STRUCT, UNION) and r[q:q + 1] and r[q][0] == NONE: r[q] = [NONE, 1, 0]      # so many of them
                    if to[1] in (STRUCT, UNION) and not re.search(r'^n|num|nr|nents|count|entries|elems', m): h = [NONE, 0, 0]
                elif not who:       # how many of an array beside it are in use
                    q = [self.b.t[self.b.strip(y)[0]][4][2] for _, y in ms if self.b.t[self.b.strip(y)[0]][1] == ARRAY and self.b.t[self.b.strip(y)[0]][4][2] > 1]
                    if len(q) == 1: h = [HRANGE, 0, q[0]]
            r.append(h)
        return r

    def rule(self, words, names):
        if words[0] == 'zero': return [HZERO, 0, 0]
        if words[0] == 'const': return [HCONST, int(words[1], 0), 0]
        if words[0] == 'range': return [HRANGE, int(words[1], 0), int(words[2], 0)]
        if words[0] in ('object', 'as'): return [NONE if words[1:2] == ['void'] else HOBJ, 0, 0]
        if words[0] == 'own': return [HOWN, 0, 0]
        if words[0] == 'up':
            i = next((i for i, x in enumerate(self.b.t) if x[0] == words[1] and x[1] == STRUCT), None)
            return [HUP, 0, self.id(i)] if i is not None else [NONE, 0, 0]
        if words[0] == 'kids':      # kids STRUCTURE MEMBER [PARENT MINE]: a list of these, linked by MEMBER; PARENT points back to the structure whose MINE the list is
            at = lambda s, m: next((off // 8 if not self.b.t[i][3] else (off & 0xffffff) // 8) for i, x in enumerate(self.b.t) if x[0] == s and x[1] == STRUCT for n, t, off in x[4] if n == m)
            i = next((i for i, x in enumerate(self.b.t) if x[0] == words[1] and x[1] == STRUCT), None)
            if i is None: return [NONE, 0, 0]
            return [HKIDS, self.id(i), at(words[1], words[2]) | (at(words[1], words[3]) if words[3:] else 0xffff) << 16 | (at(words[4], words[5]) if words[3:] else 0) << 32]
        if words[0] == 'chain': return [HCHAIN, 0, 0]
        if words[0] == 'alone': return [HALONE, 0, 0]
        if words[0] == 'bytes': return [HBYTES, int(words[1]), 0]
        if words[0] == 'mask': return [HMASK, int(words[1], 0) - (1 << 64 if int(words[1], 0) >> 63 else 0), 0]
        if words[0] == 'tag': return [HTAG, len(words) - 1, sum((int(x[0]) << 4 | int(x[2])) << 8 * k for k, x in enumerate(words[1:]))]
        if words[0] == 'length': return [HLEN, names.index(words[1]), int(words[2]) if words[2:] else 1]
        if words[0] == 'bits': return [HBITS, names.index(words[1]), 1]
        raise SystemExit('kh: world.tsv: no rule %s' % words[0])
