#!/usr/bin/env python3
"""units_of.py VMLINUX ARCHIVE ROOT OUT: a line ADDRESS UNIT for each function of VMLINUX, by the symbol tables of the objects that it was linked from: ARCHIVE's
members, in their order, each under ROOT where it stands in ARCHIVE's own directory: ROOT may be another tree of the same objects. A local function is found by its
object's group in VMLINUX's table, one for each source file the object names (a unit in Rust with a part of it in C names two), a global one by its name, where a strong one goes before a weak one. ROOT/.joined, a line PATH OBJECT, names
an object that something of no unit was linked into (a trial's runtime, bin/lib/ladder.py), and what it was before. Status 1 when a function has no unit. (bin/compare with NATIVE=: Arbace's x86m compare --units)"""
import collections, os, struct, subprocess, sys


def symbols(f):  # (name, type, binding, section, value, size)
    b = open(f, 'rb').read()
    at, n = struct.unpack_from('<Q', b, 40)[0], struct.unpack_from('<H', b, 60)[0]
    sh = [struct.unpack_from('<IIQQQQIIQQ', b, at + 64 * i) for i in range(n)]
    for t in sh:
        if t[1] != 2: continue
        names, out = sh[t[6]][4], []
        for i in range(t[5] // 24):
            nm, info, _, sec, val, size = struct.unpack_from('<IBBHQQ', b, t[4] + 24 * i)
            out.append((b[names + nm:b.index(b'\0', names + nm)].decode(), info & 15, info >> 4, sec, val, size))
        return out
    return []


def main(image, archive, root, out):
    root, top = os.path.realpath(root), os.path.realpath(os.path.dirname(archive))
    objects = [os.path.join(root, os.path.relpath(x, top) if os.path.isabs(x) else x) for x in subprocess.run(['ar', 't', archive], capture_output=True, text=True, check=True).stdout.split()]
    groups, known, all_ = [], {}, symbols(image)
    for n, t, b, sec, val, size in all_:
        if t == 4: groups.append((n, []))
        elif t == 2 or t == 0 and sec and size == 0:
            if b == 0:
                if groups and t == 2: groups[-1][1].append((n, val))
            elif sec: known.setdefault(n, val)
    unit, weak, used, g, lost = {}, {}, set(), 0, []
    base = os.path.commonpath([os.path.dirname(o) for o in objects])
    joined = os.path.join(root, '.joined')
    alone = dict(l.rstrip('\n').split('\t') for l in open(joined)) if os.path.exists(joined) else {}
    for o in objects:
        s, u = symbols(alone.get(os.path.relpath(o, root), o)), os.path.relpath(o, base)[:-2]
        for n, t, b, sec, *_ in s:
            if t == 2 and b and sec and n in known:
                if b == 1: unit[known[n]] = u
                else: weak.setdefault(known[n], u)
        parts = [([], collections.Counter())]          # (source file, its local functions)
        for n, t, b, sec, *_ in s:
            if t == 4: parts.append(([n], collections.Counter()))
            elif t == 2 and b == 0 and sec: parts[-1][1][n] += 1
        for files, local in parts:
            if not local: continue
            for j in [*range(g, len(groups)), *range(g)]:
                if j in used: continue
                have = collections.Counter(n for n, _ in groups[j][1])
                if (not files or groups[j][0] in files) and have and not have - local and 2 * sum(have.values()) >= sum(local.values()):
                    for _, a in groups[j][1]: unit[a] = u
                    g = max(g, j + 1)
                    used.add(j)
                    break
            else: lost.append(u)
    for a, u in weak.items(): unit.setdefault(a, u)
    # (__pfx_NAME: the room that objtool names before each function, of no object and entered by nobody; one that NAME doesn't stand right behind counts as a function)
    at = {(x[0], x[4]) for x in all_ if x[1] in (0, 2) and x[3]}
    functions = {x[4] for x in all_ if x[1] == 2 and x[3] and not (x[0].startswith('__pfx_') and (x[0][6:], x[4] + x[5]) in at)}
    with open(out, 'w') as f: f.writelines(f'{a:x} {unit[a]}\n' for a in sorted(unit))
    without = functions - set(unit)
    print(f'units_of: {len(functions)} functions of {len(set(unit.values()))} units, {len(without)} without a unit, {len(lost)} objects not found' + (': ' + ' '.join(lost[:9]) if lost else ''))
    return 1 if without else 0


if __name__ == '__main__': sys.exit(main(*sys.argv[1:]))
