#!/usr/bin/env python3
"""bin/boot-speed's starts and its table (its header says what they are). python3 -I."""
import glob, hashlib, json, os, re, statistics, subprocess, sys
REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CMDLINE = 'console=ttyS0 rdinit=/init initramfs_async=0 panic=-1'
MORE = ' ' + os.environ['SPEED_WORDS'] if os.environ.get('SPEED_WORDS') else ''


def boot(d, n, vmm, kernels):
    ks = [k.split('=', 1) for k in kernels]
    for f in glob.glob(d + '/*.txt'): os.remove(f)
    json.dump({'kernels': [[k, hashlib.sha256(open(p, 'rb').read()).hexdigest()] for k, p in ks], 'init': hashlib.sha256(open(d + '/init', 'rb').read()).hexdigest()}, open(d + '/made.json', 'w'))
    for i in range(n):
        for k, p in ks[i % len(ks):] + ks[:i % len(ks)]:          # (each round another one goes first)
            with open('%s/%s.%d.txt' % (d, k, i), 'wb') as o:
                subprocess.run([vmm, '-mem', '768', '-timeout', '240s', '-cmdline', CMDLINE + MORE, '-rtc', '-irq', '-initrd', d + '/cpio', p], stdout=o, stderr=subprocess.DEVNULL)


def told(f):
    t = open(f, errors='replace').read().replace('\r', '')
    if 'speed: the end' not in t: raise SystemExit('speed: %s did not come to its end: %s' % (f, t[-300:]))
    if m := re.search(r'(?m)^.*(cut here|WARNING:|BUG:|Oops|Kernel panic).*', t): raise SystemExit('speed: %s: the kernel complains: %s' % (f, m[0]))
    return {m[1]: int(m[2]) for m in re.finditer(r'(?m)^speed: (.+?) least (\d+)\s+middle \d+', t)}


def judge(d, rec):
    made = json.load(open(d + '/made.json')); ks = [k for k, _ in made['kernels']]
    s = {k: [told(f) for f in sorted(glob.glob('%s/%s.[0-9]*.txt' % (d, k)))] for k in ks}
    out = ['load\t' + '\t'.join(ks)]
    for l in s[ks[0]][0]:
        base = statistics.median(x[l] for x in s[ks[0]])
        out.append(l + '\t' + '\t'.join('%.2f (%.2f to %.2f)' % tuple(g([x[l] for x in s[k]]) / base for g in (statistics.median, min, max)) for k in ks))
    print('\n'.join(out))
    if rec:
        os.makedirs(REPO + '/results/speed', exist_ok=True)
        with open('%s/results/speed/%s.tsv' % (REPO, rec), 'w') as f:
            f.write(''.join(';; %s\n' % x for x in ['bin/boot-speed: the shortest round of each load, the middle one of %d starts, beside the first kernel\'s; in brackets the least and the most of its own starts' % len(s[ks[0]])]
                            + ['%s: bzImage %s' % tuple(k) for k in made['kernels']] + ['init %s' % made['init']]) + '\n'.join(out) + '\n')


if __name__ == '__main__':
    if sys.argv[1] == 'boot': boot(sys.argv[2], int(sys.argv[3]), sys.argv[4], sys.argv[5:])
    else: judge(sys.argv[2], sys.argv[3] if len(sys.argv) > 3 else '')
