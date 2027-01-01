"""ko_ref.py REF OUT IN.cpio NEW.cpio BUILD.edn: REF.txt and REF.edn copied to OUT.txt and OUT.edn, with the numbers that follow from the initial RAM disk's size said for NEW's: it lies at the
memory's end, whole pages, the node's data below it, and it is counted reserved and freed. Each of the lines must stand once in REF.txt with the numbers of IN's size, or this ends 1; every other line is REF's.
Nothing else of the transcript is forgiven. Python's standard library alone; run with -I."""
import os, re, sys

ref, out, a, b, build = sys.argv[1:]
pages = lambda f: -(-os.path.getsize(f) // 4096)
d, t = pages(b) - pages(a), open(ref + '.txt', encoding='latin-1', newline='').read()


def put(rx, *to):
    global t
    m = list(re.finditer(rx, t))
    if len(m) != 1: sys.exit('ko_ref: %d lines of %s.txt are %s' % (len(m), ref, rx))
    s = m[0][0]
    for g, f in sorted(enumerate(to, 1), reverse=True): i, j = m[0].start(g) - m[0].start(), m[0].end(g) - m[0].start(); s = s[:i] + f(m[0][g]) + s[j:]
    t = t[:m[0].start()] + s + t[m[0].end():]


low = lambda x: '%x' % (int(x, 16) - d * 4096)
end = int(re.search(r'RAMDISK: \[mem 0x[0-9a-f]+-0x([0-9a-f]+)\]', t)[1], 16) + 1
if int(re.search(r'RAMDISK: \[mem 0x([0-9a-f]+)', t)[1], 16) != end - pages(a) * 4096: sys.exit('ko_ref: %s is not of the size that %s.txt says' % (a, ref))
put(r'RAMDISK: \[mem 0x([0-9a-f]+)-', low)
put(r'NODE_DATA\(0\) allocated \[mem 0x([0-9a-f]+)-0x([0-9a-f]+)\]', low, low)
put(r'Memory: (\d+)K\/.*, (\d+)K reserved', lambda x: str(int(x) - 4 * d), lambda x: str(int(x) + 4 * d))
put(r'Freeing initrd memory: (\d+)K', lambda x: str(int(x) + 4 * d))
open(out + '.txt', 'w', encoding='latin-1', newline='').write(t)
e = open(ref + '.edn').read()
open(out + '.edn', 'w').write(re.sub(r':build "[^"]*" :transcript "[^"]*"', lambda _: ':build "%s" :transcript "%s.txt"' % (build, os.path.basename(out)), e, count=1))
print('ko_ref: the archive is %+d pages' % d)
