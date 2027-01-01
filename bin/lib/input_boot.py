"""input_boot.py boot|controls|entered WORK (bin/ref-input): the boots with a keyboard and a mouse, their records and their judge.

The judge is judge_boot's, line by line, with one thing more, for the lines `input: NAME as /devices/platform/i8042/serioN/input/inputM`. Both
devices are first probed by a thread of the kernel's own while the kernel starts and frees its memory, so before the program's first line these
lines stand at another place at each boot, and which attempt M counts is another too. So: those before the program's first line are taken out and
put, sorted, just before it; M is masked in every one, after a check that no M comes twice. A line lost, added, or of another device still
fails, and so does its place once the program runs. The records of two boots must also agree in the script and in what the monitor says of the
keyboard and the mouse at the end (:ps2). Python's standard library alone; run with -I."""
import hashlib, os, re, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import judge_boot as J

R = lambda *p: os.path.join(J.REPO, *p)
CMDLINE = 'console=ttyS0 rdinit=/init initramfs_async=0'
SOURCES = ('init/init.c', 'init/input.c', 'init/mkcpio.py', 'bin/initramfs-input')
LINE = re.compile(rb'(input: .* as /devices/platform/i8042/serio\d/input/input)(\d+)$')
FIRST = b'arbace input: '
sha = lambda b: hashlib.sha256(b).hexdigest()
field = lambda s, k: re.search(r':ps2 \{[^}]*:%s ("[^"]*"|\d+)' % k, s.boot)


class Side(J.Side):
    def __init__(self, path, text=None, label=None):
        super().__init__(path, text=text, label=label)
        self.bad = self.clock_problems()
        first = next((i for i, l in enumerate(self.lines) if l.startswith(FIRST)), len(self.lines))
        rows, early, seen = [], [], set()
        for i, l in enumerate(self.lines):
            m = LINE.match(l)
            if m:
                if m.group(2) in seen: self.bad.append((i + 1, 'line %d on %s: a second input device %s' % (i + 1, self.label, m.group(2).decode())))
                seen.add(m.group(2))
                l = m.group(1) + b'<M>'
                if i < first: early.append(l); continue
            rows.append((l, self.times[i]))
        at = next((i for i, (l, _) in enumerate(rows) if l.startswith(FIRST)), len(rows))
        before = max([t for _, t in rows[:at] if t is not None], default=0)
        rows[at:at] = [(l, before) for l in sorted(early)]
        self.lines, self.times = [l for l, _ in rows], [t for _, t in rows]


def judge(ref, res, classes, out=print):
    ok, summary, first = J.judge(ref, res, classes, out=out)
    more = [p for s in (ref, res) for p in s.bad]
    for k in 'script-sha256', 'given', 'unattended', 'left', 'lights', 'rate', 'resolution':
        a, b = (field(s, k) for s in (ref, res))
        if (a and a.group(1)) != (b and b.group(1)): more.append((0, 'the record\'s :ps2 %s is %s, the reference\'s %s' % (k, b and b.group(1), a and a.group(1))))
    for _, p in more: out('  ' + p)
    return ok and not more, summary + (' and %d of the devices' % len(more) if more else ''), first


def machine(work, script): return ['-irq', '-initrd', work + '/input/init/initramfs.cpio'] + (['-ps2', script] if script else [])


def boot(work):
    build, dest, tmp = work + '/b3/a/out/arch/x86/boot/bzImage', R('ref/input'), R('.tmp/input')
    os.makedirs(dest, exist_ok=True); os.makedirs(tmp, exist_ok=True)
    text = open(R('init/input.ps2')).read()
    assert text.count('type hello\n') == 1
    open(tmp + '/key.ps2', 'w').write(text.replace('type hello\n', 'type jello\n'))
    image, vmm = open(build, 'rb').read(), subprocess.run([R('bin/kdvmm'), '--build'], capture_output=True, text=True, check=True).stdout.split(None, 1)[1].strip()
    if sha(image) != re.search(r':bzImage \{:bytes \d+ :sha256 "(\w+)"', open(R('ref/build-b3.edn')).read()).group(1): sys.exit('ref-input: the store\'s bzImage is not ref/build-b3.edn\'s')
    for name, script in [('boot-%d' % k, R('init/input.ps2')) for k in range(1, int(os.environ.get('BOOTS', '3')) + 1)] + [('key-1', tmp + '/key.ps2'), ('none-1', None)]:
        r = subprocess.run([R('bin/kdvmm'), '-mem', '128', '-cmdline', CMDLINE] + machine(work, script) + [build], capture_output=True)
        err = r.stderr.decode()
        m = re.search(r'^kdvmm: ([^;]*); elapsed_ns (\d+);(?: ps2 given (\d+) unattended (\d+) left (\d+) lights (\d+) rate (\d+) resolution (\d+);)? exits map\[(.*)\]$', err, re.M)
        if r.returncode or not m or m[1] != 'system halted': sys.exit('ref-input: %s: the VMM exited %d: %s' % (name, r.returncode, err))
        t = r.stdout
        open(dest + '/%s.txt' % name, 'wb').write(t)
        host = next(l for l in open('/proc/cpuinfo') if l.startswith('model name')).split(': ')[1].strip()
        with open(dest + '/%s.edn' % name, 'w') as f:
            f.write(';; The record of a boot with a keyboard and a mouse (bin/ref-input boot): the VMM\'s run of the build ref/build-b3.edn.\n')
            f.write('{:tree "a" :boot %s :build "ref/build-b3.edn" :transcript "ref/input/%s.txt"\n :bzImage-sha256 "%s"\n' % (name.split('-')[1], name, sha(image)))
            f.write(' :vmm {:source "vmm/" :build "%s"}\n :cmdline "%s" :mem-mib 128\n' % (vmm, CMDLINE))
            f.write(' :irq true :initrd {:source "init/" :source-sha256 "%s"\n          :archive-sha256 "%s"\n          :program-sha256 "%s"}\n' % (
                sha(b''.join(open(R(p), 'rb').read() for p in SOURCES)), *(sha(open(work + '/input/init/' + p, 'rb').read()) for p in ('initramfs.cpio', 'init'))))
            if script: f.write(' :ps2 {:script-sha256 "%s" :given %s :unattended %s :left %s :lights %s :rate %s :resolution %s}\n' % (sha(open(script, 'rb').read()), *m.groups()[2:8]))
            f.write(' :stop "%s" :elapsed-ns %s :exits {%s}\n :lines %d :bytes %d :sha256 "%s"\n' % (m[1], m[2], re.sub(r'(\d+):(\d+)', r'\1 \2', m[9]), t.count(b'\n'), len(t), sha(t)))
            f.write(' :host {:cpu "%s" :kernel "%s"}}\n' % (host, os.uname().release))
        print('ref-input: %s: %d lines; %s' % (name, t.count(b'\n'), err.strip()))


def controls():
    names = sorted(n[:-4] for n in os.listdir(R('ref/input')) if n.endswith('.edn'))
    good, src, b3 = [], sha(b''.join(open(R(p), 'rb').read() for p in SOURCES)), re.search(r':bzImage \{:bytes \d+ :sha256 "(\w+)"', open(R('ref/build-b3.edn')).read()).group(1)
    for n in names:                                                  # each record against its transcript, this init/ and B3's build
        t, e = open(R('ref/input', n + '.txt'), 'rb').read(), open(R('ref/input', n + '.edn')).read()
        good.append(sha(t) == J.edn_field(e, 'sha256') and t.count(b'\n') == J.edn_field(e, 'lines', 'num') and J.edn_field(e, 'source-sha256') == src
                    and J.edn_field(e, 'bzImage-sha256') == b3 and (not n.startswith('boot-') or J.edn_field(e, 'script-sha256') == sha(open(R('init/input.ps2'), 'rb').read())))
        print('%s: the record %s: its transcript, the program and the script of this checkout, B3\'s kernel' % ('ok' if good[-1] else 'WRONG', n))
    ref, a2 = Side(R('ref/input/boot-1.txt')), R('ref/input/boot-2.txt')
    classes, d = J.classes_of(ref), open(a2, 'rb').read()

    def row(name, want, res, expect=None):
        ok, summary, first = judge(ref, res, classes, out=lambda s: None)
        fine = ok == want and (expect is None or first is not None and expect in first[1])
        good.append(fine)
        print('%s: %s: %s (must %s)%s: %s' % ('ok' if fine else 'WRONG', name, 'passes' if ok else 'fails', 'pass' if want else 'fail', '; first difference at line %d: %r' % (first[0], first[1][:100]) if first else '', summary))

    def changed(name, old, new, expect=None):
        if d.count(old) != 1: sys.exit('ref-input controls: %r occurs %d times' % (old, d.count(old)))
        row('control ' + name, False, Side(a2, text=d.replace(old, new), label='changed'), expect)

    for n in names:
        if n.startswith('boot-') and n != 'boot-1': row('the reference, ' + n, True, Side(R('ref/input', n + '.txt')))
    row('control one key of the script changed (j for h)', False, Side(R('ref/input/key-1.txt')), 'read bytes 6:jello')
    row('control a machine without keyboard and mouse', False, Side(R('ref/input/none-1.txt')), 'i8042: ')
    changed('a letter lost', b'read bytes 6:again', b'read bytes 6:agan')
    changed('the mouse\'s interrupts, one less', b'mouse 21\r\n', b'mouse 20\r\n', 'interrupts of the mouse 20')
    m = [x for x in re.finditer(rb'\[[^]\r\n]*\] input: [^\r\n]*/input(\d+)\r\n', d)]
    row('control the mouse\'s first line lost', False, Side(a2, text=d.replace(next(x for x in m if b'serio1' in x[0])[0], b''), label='changed'))
    row('control an input device\'s number twice', False, Side(a2, text=d[:m[-1].start(1)] + m[-2][1] + d[m[-1].end(1):], label='changed'))
    late = m[-1][0]
    row('control a device\'s line at another place while the program runs', False, Side(a2, text=d.replace(late, b'').replace(b'arbace input: the end\r\n', late + b'arbace input: the end\r\n'), label='changed'))
    other = Side(a2, label='another record')
    other.boot = re.sub(r':unattended \d+', ':unattended 1', other.boot)
    row('control an event that nobody took, in the record', False, other)
    row('control the end missing', False, Side(a2, text=d[:d.index(b'arbace input: the end\r\n')], label='cut'))
    print('ref-input controls: %d of %d checks as they must be' % (sum(good), len(good)))
    return 0 if all(good) else 1


def entered(work):
    import collections, k3_exec
    dest = R('.tmp/input/exec'); os.makedirs(os.path.dirname(dest), exist_ok=True)
    k3_exec.main(work + '/b3/a/out', dest, 1, ((CMDLINE, machine(work, R('init/input.ps2'))),))
    n, ran = collections.Counter(), collections.Counter()
    for l in open(dest + '.tsv'):
        u, _, _, _, run, *_ = l.split('\t')
        if u.startswith('drivers/input/'): n[u] += 1; ran[u] += int(run) > 0
    with open(R('.tmp/input/entered.tsv'), 'w') as f:
        for u in sorted(n): f.write('%s\t%d\t%d\n' % (u, n[u], ran[u])); print('%s: %d of %d functions' % (u, ran[u], n[u]))
    print('ref-input: %d of %d units under drivers/input entered' % (sum(v > 0 for v in ran.values()), len(n)))


if __name__ == '__main__': sys.exit({'boot': boot, 'entered': entered, 'controls': lambda _: controls()}[sys.argv[1]](sys.argv[2]))
