"""The judge of arm64's 38 modules (bin/judge-arm64-modules; ref/arm64-modules/): a boot with the modules from Rust against the same boot with C's, line for line and in order but
  taint      no key signs the ones from Rust: `(E)` and taint 8192 from the first module on, and there, once, the kernel's line on it. With C's the same comes later, where the program loads one of
             C's own without a signature. Nothing else may taint
  size       a module's bytes in memory: another number of whole pages
  boot       figures of the start: free memory and the archive's size, the clock, audit's times
  order      two printers share the line (the kernel, the program): lines may stand up to 12 places away, and a line of the kernel's may stand inside one of the program's.
             Two lines have no place: the word on md_ten, and the one on the archive's memory, which a worker of the kernel says when it is done
  md_ten     the kernel's word that md_ten is read-only comes once or twice, with C's modules too
Whatever stays is a fault. --controls: what must be refused."""
import collections, os, re, sys
REF = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), 'ref/arm64-modules')
BOOTS = {'c-ic1': "C's kernel, one processor", 'c-ic2': 'the same again', 'c-smp2': "C's kernel, two processors", 'r-ic': 'm2n, one processor', 'r-smp2': 'm2n, two processors'}
FIG = [(r'^\[ *\d+\.\d+\] ', ''), (r'^Memory: .*', 'Memory:'), (r'^Freeing initrd memory: \d+K', 'Freeing initrd memory'), (r'setting system clock to .*', 'setting system clock'), (r'audit\([\d.:]+\)', 'audit(T)')]
KEY, MD = re.compile(r'kernel: dummy: module verification .*'), re.compile(r'kernel: md_update_sb: .* md_ten')      # (the two lines above, by how they begin and whose they are)


def lines(f): return open(f, errors='replace', newline='').read().replace('\r', '').split('\n')


def plain(L):
    out, n = [], 0
    for l in L:
        for a, b in FIG: l = re.sub(a, b, l)
        if KEY.fullmatch(l): n += 1; continue
        l = re.sub(r'Live \(E\), taint E,', 'Live, taint ,', l); l = re.sub(r'taint 8192 \(E\)', 'taint 0', l)
        if m := re.match(r'(   \S+ )(\d+)( \d+ \S+ Live)', l): l = m[1] + ('PAGES' if int(m[2]) % 4096 == 0 else m[2]) + l[m.end(2):]
        if MD.fullmatch(l) and l in out: continue
        out.append(l)
    return out, n


def judge(c, r):
    """What differs outside the classes."""
    (a, _), (b, keys) = plain(c), plain(r); bad = [] if keys == 1 else ['the line on the missing key comes %d times' % keys]
    if (n := sum(bool(re.match(r'   \S+ \d+ \d+ \S+ Live, taint ,', l)) for l in r)): bad.append('%d lines of a module that has a signature: not ours' % n)
    if not any('init: ends' in l for l in b): bad.append("the program's end is missing")
    x, y = collections.Counter(a), collections.Counter(b); less, more = list((x - y).elements()), list((y - x).elements())
    # (one printer's line inside the other's: the letters are the same, and whole lines of the one side stand in the other's)
    if less and more and sorted(''.join(less)) == sorted(''.join(more)) and (all(any(l in m for m in more) for l in less if l) or all(any(m in l for l in less) for m in more if m)): less = more = []
    bad += ['- ' + l for l in less] + ['+ ' + l for l in more]
    if not less and not more:
        at = collections.defaultdict(list); [at[l].append(i) for i, l in enumerate(b)]; seen = collections.Counter()
        for i, l in enumerate(a):
            if MD.fullmatch(l) or l == 'Freeing initrd memory': continue
            if l in at and seen[l] < len(at[l]):
                if abs(at[l][seen[l]] - i) > 12: bad.append('%d places away: %s' % (at[l][seen[l]] - i, l))
                seen[l] += 1
    return bad


def main(args):
    T = {(s, n): lines('%s/%s/%s.txt' % (REF, s, n)) for s in ('c', 'rust') for n in BOOTS}; fail = 0
    mods = [l.split('\t') for l in open(REF + '/modules.tsv') if l[0] != '#'][1:]
    for n, what in BOOTS.items():
        bad = judge(T['c', n], T['rust', n]); fail |= bool(bad); through = sum(': through' in l for l in T['rust', n])
        gone = [m[0] for m in mods if not any(re.match(r'   %s \d+ \d+ \S+ Live \(E\)' % m[0], l) for l in T['rust', n])]
        print('%s (%s): %d lines, %d parts through, %d of %d modules seen loaded, %s' % (n, what, len(T['rust', n]), through, len(mods) - len(gone), len(mods), '%d differ: FAIL' % len(bad) if bad else "C's lines but the classes: pass")); print(''.join('    %s\n' % l[:200] for l in bad[:20]), end='')
        if gone: print('    never listed: ' + ' '.join(gone)); fail = 1
    if args == ['--controls']:
        c, r = T['c', 'c-ic1'], T['rust', 'c-ic1']; i = next(k for k, l in enumerate(r) if ': through' in l); j = next(k for k, l in enumerate(r) if re.match(r'   ext4 \d+ ', l))
        for what, z in (('a line changed', r[:i] + [r[i] + '1'] + r[i + 1:]), ('a line left out', r[:i] + r[i + 1:]), ('a line more', r[:i] + ['rust: an empty Option'] + r[i:]), ('cut short', r[:len(r) // 2]), ('a line 40 places on', r[:i] + r[i + 1:i + 41] + [r[i]] + r[i + 41:]),
                        ('a size of no whole pages', r[:j] + [re.sub(r'^(   ext4 )\d+', r'\g<1>4097', r[j])] + r[j + 1:]), ('another taint', [l.replace('taint 8192 (E)', 'taint 8704 (WE)') for l in r]), ('the key asked for twice', r[:i] + [l for l in r if KEY.fullmatch(l)] + r[i:]), ("C's modules in place of ours", c)):
            f = judge(c, z); fail |= not f; print('  %s refused: %s' % ('ok  ' if f else 'FAIL', what))
    print('judge-arm64-modules: %s' % ('FAIL' if fail else 'as it must be')); return fail


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
