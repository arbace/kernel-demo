#!/usr/bin/env python3
"""entered.py OUT.tsv NAME=BUILD=EXECUTED[=REFERENCE]...: how many functions of each unit a boot enters, the boots of several references side by side.

BUILD is a reference's build tree (C alone), EXECUTED what `bin/emulate NAME - OUT.txt --executed EXECUTED` wrote: every instruction the
boot ran; or bin/lib/entries.py: the functions' entries alone. With REFERENCE, the kernel's name, NAME is another
boot of it, which bin/compare does not know: one column behind the others, the functions it enters, and at the end those that any boot enters. A function is entered when its first instruction ran; one that the compiler inlined everywhere is no function of the image. The
unit of a function is k3_exec's. A function's part that the compiler split off (.cold, .part.N) is no function of its own; a specialised copy
(.isra.N, .constprop.N) is its function. `global`: those a unit gives to others, which have C's calling convention in Rust too, so that bin/compare
can judge them there; a static one Rust may inline. A unit of the first reference that another has not is `-` there. Python -I."""
import collections, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import k3_exec

HIGH = 0xffffffff80000000


def boot(build, executed):
    """{unit: {function: (global?, entered?)}} of a reference's C units; and the functions of no known unit."""
    im = k3_exec.Image(build)
    ran = {int(l.split()[0], 16) for l in open(executed)}
    ran |= {a + HIGH for a in ran if a < 1 << 30}     # the first instructions run where the kernel was loaded
    kinds, units, lost = {}, collections.defaultdict(dict), []
    for l in k3_exec.out(['readelf', '-sW', im.elf]).splitlines():
        p = l.split()
        if len(p) >= 8 and p[3] == 'FUNC' and p[4] != 'LOCAL': kinds[int(p[1], 16)] = True
    for m in im.members: units[m]
    for a, (name, size, unit) in im.funcs.items():
        base, _, mark = name.partition('.')
        if mark.startswith(('cold', 'part')): continue
        if unit is None: lost.append(name); continue
        g, e = units[unit].get(base, (False, False))
        units[unit][base] = (g or kinds.get(a, False), e or a in ran)
    return units, lost


def main(out, *refs):
    names, more, got = [], [], {}
    for r in refs:
        n, build, ex, *kernel = r.split('=')
        kernel = (kernel or [n])[0]
        src = {l.split('\t')[1]: l[0] for l in open(k3_exec.REPO + '/ref/units-%s.tsv' % kernel) if l[0] in 'CS'}
        us, lost = boot(build, ex)
        t = {}
        for o, fs in us.items():
            u = o.replace('.pi.o', '.o')[:-2] + '.c'
            u = u if u in src else '@out/' + u
            if src.get(u) == 'C': t[u] = fs
        missing = [u for u, k in src.items() if k == 'C' and u not in t]
        if missing: sys.exit('entered: %s: units of ref/units-%s.tsv that vmlinux.a has not: %s' % (n, kernel, missing[:5]))
        (more if kernel != n or r.count('=') > 2 else names).append(n); got[n] = t
        if lost: print('entered: %s: %d functions of no one unit (a name two units share): %s' % (n, len(lost), ' '.join(sorted(lost)[:6])))
    first, count = names[0], lambda fs, w: sum(1 for v in fs.values() if all(v[i] for i in w))
    with open(out, 'w') as f:
        f.write('# bin/reach: for each C unit of %s, in each reference: its functions in the image, those the boot enters, and of these the global ones; the boot that\n# enters most; the functions some of these enters; then, a boot a column, those that each other boot enters, and those that any does. From the C kernels alone, run by Arbace\'s x86-64 machine or bin/kdvmm.\n' % first)
        f.write('unit\t' + '\t'.join('%s\t%s_entered\t%s_global' % (n, n, n) for n in names) + '\tmost\tany' + ''.join('\t' + n for n in more) + ('\tall' if more else '') + '\n')
        for u in got[first]:
            row, best, some = [], [], set()
            for n in names:
                fs = got[n].get(u)
                row += ['-'] * 3 if fs is None else [len(fs), count(fs, (1,)), count(fs, (0, 1))]
                best.append(0 if fs is None else count(fs, (1,)))
                some |= {k for k, v in (fs or {}).items() if v[1]}
            last, whole = [], set(some)
            for n in more:
                fs = got[n].get(u)
                last.append('-' if fs is None else count(fs, (1,)))
                whole |= {k for k, v in (fs or {}).items() if v[1]}
            f.write('\t'.join(map(str, [u] + row + [names[best.index(max(best))] if max(best) else '-', len(some)] + last + ([len(whole)] if more else []))) + '\n')
    base = list(got[first])
    for n in names + more:
        here = [got[n][u] for u in base if u in got[n]]
        print('entered: %s: of %s\'s %d units %d, with %d functions, %d entered (%d global), in %d units; units of its own: %d, with %d functions, %d entered'
              % (n, first, len(base), len(here), sum(map(len, here)), sum(count(x, (1,)) for x in here), sum(count(x, (0, 1)) for x in here), sum(1 for x in here if count(x, (1,))),
                 len(got[n]) - len(here), sum(len(v) for u, v in got[n].items() if u not in got[first]), sum(count(v, (1,)) for u, v in got[n].items() if u not in got[first])))
    seen = [u for u in base if any(count(got[n].get(u, {}), (1,)) for n in names + more)]
    code = [u for u in base if got[first][u]]
    print('entered: %d of the %d units with a function are entered in some boot; in none: %d; without any function: %d' % (len(seen), len(code), len([u for u in code if u not in seen]), len(base) - len(code)))


if __name__ == '__main__': main(*sys.argv[1:])
