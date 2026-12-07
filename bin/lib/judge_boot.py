"""The boot judge (bin/judge-boot): a transcript against the reference, byte for byte but test/classes-k0.edn's classes,
each classed line's masked numbers checked against its own source (KDS6 (a)). Python's standard library alone; run with -I.

A transcript is judged with its boot record (the .edn beside it: the stop, elapsed-ns, the host) and the build record that
boot record names (:build: the banner, the symbols). The judge fails (exit 1) on:
  - a boot that did not stop at the panic's end marker, or a last line that is not the marker;
  - a different number of lines;
  - an unclassed line that differs by one byte;
  - a classed line whose text with its numbers masked differs, or whose number disagrees with its own source, on either side;
  - a "Linux version" line that is not its build record's banner.
"""
import os
import re
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


def clj_str(s):
    return s.replace('\\\\', '\0').replace('\\"', '"').replace('\0', '\\')


def read_classes(path):
    classes = []
    for line in open(path, encoding='utf-8'):
        if not line.startswith('{:id'):
            continue
        cid = re.match(r'\{:id :([\w-]+)', line).group(1)
        rule = re.search(r':rule :([\w-]+)', line).group(1)
        pat = clj_str(re.search(r':pattern "((?:[^"\\]|\\.)*)"', line).group(1))
        classes.append((cid, rule, re.compile(pat)))
    return classes


def edn_field(text, key, kind='str'):
    if kind == 'str':
        m = re.search(r':%s "((?:[^"\\]|\\.)*)"' % re.escape(key), text)
        return clj_str(m.group(1)) if m else None
    m = re.search(r':%s (\d+)' % re.escape(key), text)
    return int(m.group(1)) if m else None


class Side:
    """One transcript with its boot record and build record."""

    def __init__(self, txt_path, text=None, boot_edn=None, label=None):
        self.label = label or os.path.relpath(txt_path, REPO)
        self.data = text if text is not None else open(txt_path, 'rb').read()
        edn_path = boot_edn or re.sub(r'\.txt$', '.edn', txt_path)
        self.boot = open(edn_path, encoding='utf-8').read()
        root = os.path.dirname(os.path.abspath(edn_path))  # the repository (or copy) that holds the record
        while root != '/' and not os.path.exists(os.path.join(root, 'pin', 'linux.edn')):
            root = os.path.dirname(root)
        self.build = open(os.path.join(root, edn_field(self.boot, 'build')), encoding='utf-8').read()
        self.syms = {k: int(v, 16) for k, v in re.findall(r'"(\w+)" "([0-9a-f]{16})"', self.build)}
        self.host = re.search(r':host \{[^}]*\}', self.boot).group(0)
        self.elapsed = edn_field(self.boot, 'elapsed-ns', 'num')
        self.lines = self.data.split(b'\r\n')
        if self.lines and self.lines[-1] == b'':
            self.lines.pop()


def page_align(x):
    return (x + 4095) & ~4095


def expected_memory(s):
    """mem_init_print_info's numbers from the image's symbols (mm/mm_init.c), in KiB."""
    y = s.syms
    code = y['_etext'] - y['_stext']
    data = y['_edata'] - y['_sdata']
    ro = y['__end_rodata'] - y['__start_rodata']
    bss = y['__bss_stop'] - y['__bss_start']
    initd = y['__init_end'] - y['__init_begin']
    initc = y['_einittext'] - y['_sinittext']

    def adj(start, end, size, pos, a):
        return size - a if y[start] <= y[pos] < y[end] and size > a else size
    initd = adj('__init_begin', '__init_end', initd, '_sinittext', initc)
    code = adj('_stext', '_etext', code, '_sinittext', initc)
    data = adj('_sdata', '_edata', data, '__init_begin', initd)
    code = adj('_stext', '_etext', code, '__start_rodata', ro)
    data = adj('_sdata', '_edata', data, '__start_rodata', ro)
    return {'code': code // 1024, 'rwdata': data // 1024, 'rodata': ro // 1024, 'init': (initd + initc) // 1024,
            'bss': bss // 1024}


def expected_freeing(s, what):
    y = s.syms
    if what == 'initmem':
        b, e = y['__init_begin'], y['__init_end']
    elif what == 'text/rodata gap':
        b, e = page_align(y['_etext']), page_align(y['__start_rodata'])
    else:
        b, e = page_align(y['__end_rodata']), y['_sdata']
    return (e & ~4095) - page_align(b) >> 10


def check_source(side, rule, m, line):
    """The masked numbers of one classed line against their own source; returns a list of problems."""
    g = {k: v for k, v in m.groupdict().items()}
    bad = []
    if rule == 'clock':
        n = int(g['offset'])
        if not (0 < n < (side.elapsed or 0)):
            bad.append('sched offset %d not within (0, elapsed-ns %s)' % (n, side.elapsed))
    elif rule == 'symbol':
        want = side.syms.get('kvm_guest_apic_eoi_write')
        if int(g['addr'], 16) != want:
            bad.append('address 0x%s is not kvm_guest_apic_eoi_write (%x)' % (g['addr'], want or 0))
    elif rule == 'memory':
        exp = expected_memory(side)
        for k, v in exp.items():
            if int(g[k]) != v:
                bad.append('%sK %s, the image says %dK' % (g[k], k, v))
        total = int(re.search(rb'K/(\d+)K available', line).group(1))
        if int(g['avail']) + int(g['reserved']) > total:
            bad.append('available %s + reserved %s > total %d' % (g['avail'], g['reserved'], total))
    elif rule == 'freeing':
        v = expected_freeing(side, g['what'])
        if int(g['kib']) != v:
            bad.append('%s %sK, the image says %dK' % (g['what'], g['kib'], v))
    elif rule == 'write-protect':
        v = (side.syms['__end_rodata_hpage_align'] - (side.syms['_text'] & ~4095)) >> 10
        if int(g['kib']) != v:
            bad.append('%sk, the image says %dk' % (g['kib'], v))
    return bad


def masked(m, line):
    """The line with its named groups replaced by <NAME>, but a group named what (a name, not a number)."""
    out, pos = [], 0
    for name in sorted(m.re.groupindex, key=lambda n: m.start(n)):
        if name == 'what' or m.start(name) < 0:
            continue
        out.append(line[pos:m.start(name)])
        out.append('<%s>' % name)
        pos = m.end(name)
    out.append(line[pos:])
    return ''.join(out)


def classify(classes, line):
    for cid, rule, pat in classes:
        m = pat.match(line)
        if m:
            return cid, rule, m
    return None


def judge(ref, res, classes, out=print):
    """Returns (ok, summary, first_difference_line_or_None)."""
    problems, first = [], None
    equal = classed = 0
    for side in (ref, res):
        st = edn_field(side.boot, 'stop')
        if st != 'panic end marker':
            problems.append('%s: the boot stopped at %r, not the panic end marker' % (side.label, st))
        if not side.lines or not side.lines[-1].startswith(b'---[ end Kernel panic'):
            problems.append('%s: the last line is not the panic end marker' % side.label)
        banner = edn_field(side.build, 'banner')
        for ln in side.lines:
            if ln.startswith(b'Linux version ') and ln.decode('latin-1') != banner:
                problems.append('%s: the banner is not its build record\'s' % side.label)
    if len(ref.lines) != len(res.lines):
        problems.append('%d lines, the reference %d' % (len(res.lines), len(ref.lines)))
    same_host = ref.host == res.host
    for i, (a, b) in enumerate(zip(ref.lines, res.lines), 1):
        sa, sb = a.decode('latin-1'), b.decode('latin-1')
        ca = classify(classes, sa)
        if ca is None or (ca[1] == 'same-host' and same_host):
            if a == b:
                equal += 1
                continue
            problems.append('line %d differs: %r, the reference %r' % (i, sb, sa))
            first = first or (i, sb)
            continue
        cid, rule, ma = ca
        classed += 1
        if rule == 'same-host':
            out('  line %d: class :%s, masked (the hosts differ)' % (i, cid))
            continue
        mb = ca[2].re.match(sb)
        if mb is None or masked(ma, sa) != masked(mb, sb):
            problems.append('line %d (class :%s) differs beyond its numbers: %r, the reference %r' % (i, cid, sb, sa))
            first = first or (i, sb)
            continue
        for side, m, ln in ((ref, ma, a), (res, mb, b)):
            for p in check_source(side, rule, m, ln):
                problems.append('line %d (class :%s) on %s: %s' % (i, cid, side.label, p))
                first = first or (i, sb)
    n = len(ref.lines)
    summary = '%s against %s: %d of %d lines byte for byte, %d in classes (each checked against its source), %d problems' % (
        res.label, ref.label, equal, n, classed, len(problems))
    for p in problems[:20]:
        out('  ' + p)
    return not problems, summary, first


def main(argv):
    classes = read_classes(os.path.join(REPO, 'test/classes-k0.edn'))
    if argv[:1] == ['--controls']:
        return controls(classes)
    if argv[:1] == ['--records']:
        return records()
    if len(argv) != 2:
        print('usage: judge-boot [--controls | REF.txt RESULT.txt]', file=sys.stderr)
        return 2
    ok, summary, _ = judge(Side(argv[0]), Side(argv[1]), classes)
    print(('judge-boot: pass: ' if ok else 'judge-boot: FAIL: ') + summary)
    return 0 if ok else 1


def records():
    """The committed records against the pins and each other: every build record names the kernel's pin, the fragment's
    and the toolchain pin's current digests; every boot record's transcript is the committed file (lines, bytes, SHA-256),
    names its build record, and its bzImage is that build's."""
    import glob
    import hashlib
    R = lambda p: os.path.join(REPO, p)
    sha = lambda p: hashlib.sha256(open(R(p), 'rb').read()).hexdigest()
    pin = open(R('pin/linux.edn')).read()
    problems, n = [], 0
    builds = ['ref/build-k0.edn'] + sorted(os.path.relpath(p, REPO) for p in glob.glob(R('ref/k0/build-*.edn')))
    for b in builds:
        t = open(R(b)).read()
        n += 1
        for what, want, got in (
                ('the kernel pin', edn_field(pin, 'sha256'), re.search(r':kernel \{[^}]*:sha256 "(\w+)"', t).group(1)),
                ('the fragment', sha('plan/k0.config'), edn_field(t, 'fragment-sha256')),
                ('the toolchain pin', sha('pin/toolchain.edn'), edn_field(t, 'pin-sha256'))):
            if want != got:
                problems.append('%s: %s digest %s, now %s' % (b, what, got[:16], want[:16]))
    boots = ['ref/boot-k0.edn'] + sorted(os.path.relpath(p, REPO) for p in glob.glob(R('ref/k0/boot-*.edn')))
    for e in boots:
        t = open(R(e)).read()
        n += 1
        txt, b = edn_field(t, 'transcript'), edn_field(t, 'build')
        d = open(R(txt), 'rb').read()
        if hashlib.sha256(d).hexdigest() != edn_field(t, 'sha256') or len(d) != edn_field(t, 'bytes', 'num') \
                or d.count(b'\n') != edn_field(t, 'lines', 'num'):
            problems.append('%s: %s is not the transcript it records' % (e, txt))
        bz = re.search(r':bzImage \{:bytes \d+ :sha256 "(\w+)"', open(R(b)).read()).group(1)
        if bz != edn_field(t, 'bzImage-sha256'):
            problems.append('%s: its bzImage is not %s\'s' % (e, b))
        if edn_field(t, 'stop') != 'panic end marker':
            problems.append('%s: stopped at %r' % (e, edn_field(t, 'stop')))
    for p in problems:
        print('  ' + p)
    print('judge-boot --records: %d of %d records agree with the pins and their transcripts (%d builds, %d boots)' % (
        n - len(set(p.split(':')[0] for p in problems)), n, len(builds), len(boots)))
    return 0 if not problems else 1


def controls(classes):
    R = lambda p: os.path.join(REPO, p)
    ref = Side(R('ref/boot-k0.txt'))
    a2 = R('ref/k0/boot-a-2.txt')
    rows, bad = [], 0
    quiet = lambda s: None

    def row(name, want_pass, res, expect_line=None):
        nonlocal bad
        ok, summary, first = judge(ref, res, classes, out=quiet)
        good = ok == want_pass
        note = ''
        if good and expect_line is not None:
            good = first is not None and expect_line in first[1]
            note = '; first difference at line %s: %r' % (first[0], first[1]) if first else '; no difference found'
        if not good:
            bad += 1
        verdict = ('passes' if ok else 'fails')
        print('%s: %s: %s (must %s)%s: %s' % ('ok' if good else 'WRONG', name, verdict, 'pass' if want_pass else 'fail',
                                             note, summary))
        rows.append(good)

    def copy_with(label, old, new):
        d = open(a2, 'rb').read()
        if d.count(old) != 1:
            raise SystemExit('controls: %r occurs %d times in %s' % (old, d.count(old), a2))
        return Side(a2, text=d.replace(old, new), label=label)

    # the positives: the reference's second boot, and the build at another path
    row('the reference, boot 2', True, Side(a2))
    row('the reference built at another path (tree b), boot 1', True, Side(R('ref/k0/boot-b-1.txt')))
    # the negative controls
    for name, path, line in (
            ('control crossed: plan/k0.config with one line changed (CONFIG_PRINTK_TIME=y)', 'ref/k0/boot-crossed-1.txt', None),
            ('control mutant: init/main.c\'s "Run %s as init process" -> "Ran ..."', 'ref/k0/boot-mutant-1.txt',
             'Ran /sbin/init as init process')):
        if not os.path.exists(R(path)):
            bad += 1
            rows.append(False)
            print('NOT RECORDED: %s: %s is absent (bin/ref-k0 controls)' % (name, path))
            continue
        row(name, False, Side(R(path)), expect_line=line)
    row('control tampered: one byte of an unclassed line (ttyS0 -> ttys0 in the Kernel command line)', False,
        copy_with('tampered', b'Kernel command line: console=ttyS0', b'Kernel command line: console=ttys0'))
    a2d = open(a2, 'rb').read()
    code = re.search(rb'\((\d+)K kernel code', a2d).group(1)
    row('control masked size: the Memory line\'s kernel code %sK -> %dK' % (code.decode(), int(code) + 1), False,
        copy_with('size-mutant', b'(' + code + b'K kernel code', b'(%dK kernel code' % (int(code) + 1)))
    off = re.search(rb'sched offset of (\d+) cycles', a2d).group(1)
    el = Side(a2).elapsed
    row('control masked clock: the sched offset -> elapsed-ns + 1', False,
        copy_with('clock-mutant', b'offset of ' + off + b' cycles', b'offset of %d cycles' % (el + 1)))
    addr = re.search(rb'replaced with 0x([0-9a-f]+)\(\)', a2d).group(1)
    row('control masked address: the eoi address + 0x10', False,
        copy_with('address-mutant', b'0x' + addr + b'()', b'0x%x()' % (int(addr, 16) + 0x10)))
    # the build's reproducibility: tree b's vmlinux and bzImage are tree a's
    ba, bb = open(R('ref/build-k0.edn')).read(), open(R('ref/k0/build-b.edn')).read()
    sha = lambda t, k: re.search(r':%s \{:bytes \d+ :sha256 "(\w+)"' % k, t).group(1)
    for k in ('vmlinux', 'bzImage'):
        good = sha(ba, k) == sha(bb, k)
        bad += 0 if good else 1
        print('%s: %s of tree b (another path) equal to tree a\'s: %s' % ('ok' if good else 'WRONG', k, sha(bb, k)[:16]))
        rows.append(good)
    print('judge-boot --controls: %d of %d checks as they must be' % (sum(rows), len(rows)))
    return 0 if bad == 0 else 1


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
