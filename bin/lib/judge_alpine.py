"""judge_alpine.py KVM.txt X86M.txt | --controls KVM.txt X86M.txt: the boot of Alpine's own kernel on Arbace's x86-64 machine against the same
under KVM (bin/emulate-alpine). The console has two writers, and where one's text falls into the other's, even within a line, is a matter of time: so
the kernel's lines, known by their time stamps, are compared in their order, and what the programs wrote in its order, byte for byte, but
  numbers  the clock's offset, the audit's start: the number alone is left out, and must be one;
  threads  what a thread of the kernel prints beside the boot's own: the same lines, wherever they stand.
Seven boots under KVM differ from one another in just this. Exit 0 when nothing else differs. --controls: a kernel's line changed, missing, one more, two
exchanged, and a character of a program's must each fail."""
import re
import sys

NUMBERS = [('the offset of the clock at its start', r'^(kvm-clock: using sched offset of )\d+( cycles)$'),
           ('the time of the first audit record', r'^(audit: type=2000 audit\()\d+\.\d{3}(:1\): .*)$')]
THREADS = [('the unpacking of the archive, a worker', r'^(Unpacking initramfs\.\.\.|Freeing initrd memory: \d+K)$'), ('the audit thread', r'^audit: type=2000 ')]


def read(path):
    """the kernel's lines, its threads' lines, the programs' text"""
    text = open(path, encoding='utf-8', errors='surrogateescape').read().replace('\r', '')
    lines, threads = [], []

    def one(m):
        l = m[1]
        for _, p in NUMBERS:
            l = re.sub(p, r'\1N\2', l)
        (threads if any(re.match(p, l) for _, p in THREADS) else lines).append(l)
        return ''
    rest = re.sub(r'\[ *\d+\.\d{6}\] ([^\n]*)\n', one, text)
    return lines, sorted(threads), re.sub(r'\x1b\[[0-9;]*[a-zA-Z]', '', rest).split('\n')


def judge(a, b, say):
    for what, x, y in zip(('the kernel\'s line', 'a thread\'s line', 'the programs\' line'), a, b):
        for i in range(max(len(x), len(y))):
            p, q = (l[i] if i < len(l) else None for l in (x, y))
            if p != q:
                say(f'FAIL: {what} {i + 1}: under KVM {p!r}, here {q!r}')
                return False
    say(f'pass: {len(a[0])} lines of the kernel and {len(a[2]) - 1} of the programs, the same in the same order; {len(a[1])} lines of threads the same, wherever they stand ('
        + '; '.join(n for n, _ in THREADS) + '); a number left out in 2 (' + '; '.join(n for n, _ in NUMBERS) + ')')
    return True


def main(args):
    controls = args[:1] == ['--controls']
    a, b = (read(p) for p in args[controls:])
    ok = judge(a, b, print)
    if controls:
        k, t, u = b
        i = next(i for i in range(len(k) // 2, len(k)) if k[i] != k[i + 1])
        j = len(u) // 2
        for name, c in [('a line of the kernel changed', (k[:i] + [k[i] + '.'] + k[i + 1:], t, u)), ('one missing', (k[:i] + k[i + 1:], t, u)), ('one more', (k[:i] + ['x'] + k[i:], t, u)),
                        ('two exchanged', (k[:i] + [k[i + 1], k[i]] + k[i + 2:], t, u)), ('a thread\'s line missing', (k, t[1:], u)), ('a character of a program\'s', (k, t, u[:j] + [u[j] + 'x'] + u[j + 1:]))]:
            if judge(a, c, lambda s: None):
                print(f'FAIL: the control passes: {name}')
                ok = False
            else:
                print(f'ok: fails as it must: {name}')
    return 0 if ok else 1


sys.exit(main(sys.argv[1:]))
