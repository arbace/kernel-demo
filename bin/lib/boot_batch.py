#!/usr/bin/env python3
"""bin/boot-batch's boots (its header says what they are): bin/lib/entries.py's way of counting, with the functions of one batch alone. Python -I."""
import bisect, hashlib, os, re, shutil, subprocess, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import k3_exec
from checks import own

REPO, WORK = k3_exec.REPO, os.environ['KERNEL_DEMO_WORK']
# {reference: {boot: (its record, the archive, the disk)}}
BOOTS = {
    'alp': {n: ('ref/alp/' + n, 'alp/units/initramfs.cpio', 'alp/units/%s.img' % d) for n, d in (('units', 'disk'), ('acpi', 'disk'), ('modules', 'ext4'), ('more', 'ext4'))},
    'b4': {n: ('ref/reach/' + n, 'reach/%s/initramfs.cpio' % n, 'reach/%s/disk.img' % n) for n in ('calls', 'line', 'oom', 'remount')}}
for r in BOOTS: BOOTS[r]['wide'] = ('ref/wide/' + r, 'wide/%s.cpio' % r, 'wide/disk.img')      # one program for both (plan/WIDE.md)


def die(s): sys.exit('boot-batch: ' + s)


def sha(p):
    h = hashlib.sha256()
    with open(p, 'rb') as f:
        for b in iter(lambda: f.read(1 << 20), b''): h.update(b)
    return h.hexdigest()


def field(t, k):
    m = re.search(r':%s (?:"([^"]*)"|([^\s})]+))' % k, t)
    return m and (m[1] if m[1] is not None else m[2])


class Linked(k3_exec.Image):
    """The image from vmlinux alone, without its objects: which unit a function is of, the batch's own record says."""
    def __init__(self, vmlinux, wanted):
        self.elf, self.bytes, self.secs, self.sym = vmlinux, open(vmlinux, 'rb').read(), {}, {}
        for l in k3_exec.out(['readelf', '-SW', vmlinux]).splitlines():
            m = re.match(r'\s*\[\s*\d+\]\s+(\S+)\s+(\S+)\s+([0-9a-f]{16})\s+([0-9a-f]+)\s+([0-9a-f]+)', l)
            if m: self.secs[m[1]] = (int(m[3], 16), int(m[4], 16), int(m[5], 16), m[2])
        units = {u for u, _, _ in wanted}
        crates = {k3_exec.letters(u): u for u in units}      # (a crate's name has a _ for a unit's -)
        at, unit = {}, None      # (a function's address by its unit, where the FILE symbol before it names one, its name and its size)
        for l in k3_exec.out(['readelf', '-sW', vmlinux]).splitlines():
            p = l.split()
            if len(p) > 6 and p[3] == 'FILE':
                m = re.match(r'([\w.-]+?)(?:\.[0-9a-f]+-cgu\.\d+|\.o\.shim\.c)$', p[7] if len(p) > 7 else '')
                unit = m and (m[1] if m[1] in units else crates.get(m[1], m[1]))
            if len(p) < 8 or not p[0][:-1].isdigit() or p[3] == 'FILE': continue
            a, size = int(p[1], 16), int(p[2], 0)
            self.sym[p[7]] = a
            if p[3] == 'FUNC' and self.text(a): at.setdefault((unit if p[4] == 'LOCAL' else None, own(p[7]), size), set()).add(a)
        self.at_of = {}
        for u, n, size in wanted:
            a = set(at.get((u, own(n), size)) or at.get((None, own(n), size), ()))
            if len(a) != 1: die('%s of %s, %d bytes, is at %d addresses of %s: not this image\'s record?' % (n, u, size, len(a), vmlinux))
            self.at_of[u, n, size] = a.pop()

    def places(self, fns):
        """{(A, SIZE): where to stop for the function at A}: its first instruction that the kernel does not rewrite, in the run of code that begins there; None without one."""
        runs = self.patched()
        longest, at, ask = max((e - s for s, e in runs), default=0), {}, {}
        for a, size in fns:
            near = [(s, e) for s, e in runs[bisect.bisect_left(runs, (a - longest,)):bisect.bisect_left(runs, (a + size,))] if e > a]
            if any(s <= a < e for s, e in near): at[a, size] = None; ask.setdefault(a, []).append((size, near))
            else: at[a, size] = a      # (the first instruction itself, as nearly always: nothing to disassemble)
        # the others by one reading of the image's code, not a disassembler's start for each: Alpine's has thousands
        if not ask: return at
        open_ = []
        p = subprocess.Popen(['objdump', '-d', '--no-show-raw-insn', self.elf], stdout=subprocess.PIPE, text=True)
        for l in p.stdout:
            x, _, code = l.partition(':')
            try: x = int(x, 16)
            except ValueError: continue
            open_ += [(x, size, near) for size, near in ask.get(x, ())]
            for f in open_[:]:
                a, size, near = f
                if x >= a + size: open_.remove(f)
                elif not any(s <= x < e for s, e in near): at[a, size] = x; open_.remove(f)
                elif re.match(r'(j|ret|iret)', code.strip()): open_.remove(f)
        if p.wait(): die('objdump -d %s: status %d' % (self.elf, p.returncode))
        return at


def batch(name):
    lad, res = os.environ['LADDER'] + '/rungs/' + name, os.environ['RESULTS']
    rec = '%s/build-%s.edn' % (res, name)
    for p in (lad + '/bzImage', lad + '/vmlinux', rec, '%s/%s.entered.tsv' % (res, name)):
        if not os.path.exists(p): die('no %s (bin/ladder batch %s, or LADDER and RESULTS)' % (p, name))
    t = open(rec, encoding='utf-8').read()
    for f in 'bzImage', 'vmlinux':
        if sha(lad + '/' + f) != re.search(r':%s \{[^}]*?:sha256 "(\w+)"' % f, t)[1]: die('%s/%s is not the image of %s' % (lad, f, rec))
    ref = field(t, 'reference').split('/')[-3]
    if ref not in BOOTS: die('%s stands in %s, which has no such boots (those of %s have)' % (name, ref, ', '.join(BOOTS)))
    rows = [l.rstrip('\n').split('\t') for l in open('%s/%s.entered.tsv' % (res, name)) if l[0] != ';']
    return lad, os.path.abspath(rec), ref, rows


def judge(ref, txt):
    p = subprocess.run([REPO + '/bin/judge-boot', '%s/%s.txt' % (REPO, ref), txt], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors='replace')
    return p.returncode, p.stdout


def run(name, which, lad, rec, ref, lst, d):
    """One boot: its record beside its transcript, D/WHICH.*; ([what is wrong], the addresses entered)."""
    want, archive, disk = BOOTS[ref][which]
    r, o, img = open('%s/%s.edn' % (REPO, want), encoding='utf-8').read(), d + '/' + which, lad + '/bzImage'
    archive, disk = WORK + '/' + archive, WORK + '/' + disk
    for p, k in (archive, 'archive-sha256'), (disk, 'image-sha256'):
        if not os.path.exists(p) or sha(p) != field(r, k): die('%s is not what %s.edn records (bin/%s)' % (p, want, 'boot-wide ' + ref if which == 'wide' else 'boot-units' if ref == 'alp' else 'boot-reach'))
    for x in '.txt', '.edn', '.hits', '.err', '.after.img', '.said':
        if os.path.exists(o + x): os.unlink(o + x)
    opts = ['-irq'] * (':irq true' in r) + ['-rtc'] * (':rtc true' in r) + (['-acpi', field(r, 'acpi')] if field(r, 'acpi') else [])
    t0 = time.time_ns()
    with open(o + '.txt', 'wb') as f:
        p = subprocess.run([REPO + '/bin/kdvmm', '-timeout', '120s', '-mem', field(r, 'mem-mib'), '-cmdline', field(r, 'cmdline'), *opts, '-initrd', archive, '-disk', disk,
                            '-disk-out', o + '.after.img', '-trace', lst, '-hits', o + '.hits', img], stdout=f, stderr=subprocess.PIPE, text=True)
    open(o + '.err', 'w').write(p.stderr)
    bad = []
    stop = (re.search(r'^kdvmm: ([^;]*);', p.stderr, re.M) or [0, 'none'])[1]
    if p.returncode or stop != field(r, 'stop'): bad.append('the machine stopped with: %s; the C kernel\'s with: %s' % (p.stderr.strip()[-300:], field(r, 'stop')))
    clean = 'none'
    if os.path.exists(o + '.after.img'):
        k = subprocess.run(['e2fsck', '-fn', o + '.after.img'], capture_output=True, text=True)
        clean = 'clean, by e2fsck -fn' if k.returncode == 0 else 'NOT clean, by e2fsck -fn'
        os.unlink(o + '.after.img')
    if clean != field(r, 'after'): bad.append('the disk after the boot: ' + clean)
    t = open(o + '.txt', 'rb').read()
    cpu = [l.split(':', 1)[1].strip() for l in open('/proc/cpuinfo') if l.startswith('model name')][0]
    vmm = subprocess.run([REPO + '/bin/kdvmm', '--build'], capture_output=True, text=True, check=True).stdout.split()
    n = (re.search(r'elapsed_ns (\d+);', p.stderr) or [0, '0'])[1]
    new = {'build': rec, 'transcript': which + '.txt', 'bzImage-sha256': sha(img), 'started': '%d.%09d' % divmod(t0, 10**9), 'after': clean, 'stop': stop, 'cpu': cpu, 'kernel': os.uname().release}
    r = re.sub(r'^;;.*', ';; bin/boot-batch\'s boot %s of the batch %s.' % (which, name), r, count=1)
    r = re.sub(r':vmm \{[^}]*\}', lambda _: ':vmm {:source "vmm/" :build "%s"}' % ' '.join(vmm[1:]), r)
    for k, v in new.items(): r = re.sub(r':%s "[^"]*"' % k, lambda _: ':%s "%s"' % (k, v), r, count=1)
    r = re.sub(r':elapsed-ns \d+', ':elapsed-ns ' + n, r)
    r = re.sub(r':lines \d+ :bytes \d+ :sha256 "\w+"', ':lines %d :bytes %d :sha256 "%s"' % (t.count(b'\n'), len(t), hashlib.sha256(t).hexdigest()), r)
    open(o + '.edn', 'w', encoding='utf-8').write(r)
    pin(d)
    code, said = judge(want, o + '.txt')
    open(o + '.said', 'w').write(said)
    print(said.rstrip(), flush=True)
    if code: bad.append('the judge refuses its lines (%s.said)' % o)
    L = open(o + '.hits').read().split('\n') if os.path.exists(o + '.hits') else []
    if L[-2:] != ['end', '']: bad.append('the count is not whole')
    return bad, {int(x, 16) for x in L if re.fullmatch('[0-9a-f]{16}', x)}


def pin(d):
    if not os.path.lexists(d + '/pin'): os.symlink(REPO + '/pin', d + '/pin')


def table(d, ref, rows, new, image):
    """D/entered.tsv with the boots of NEW, {boot: {(unit, function, size)}}, put in; the earlier ones stay when they are of the same image."""
    f, old = d + '/entered.tsv', {}
    if os.path.exists(f) and image in open(f).readline():
        L = [l.rstrip('\n').split('\t') for l in open(f) if l[0] != ';']
        for l in L[1:]: old[tuple(l[:4])] = dict(zip(L[0][4:], l[4:]))
    names, out = list(BOOTS[ref]), []
    for u, n, kind, size, e in rows:
        o = old.get((u, n, kind, size), {})
        out.append([u, n, kind, size, e] + [('.' if n == '-' else 'entered' if (u, n, int(size)) in new[b] else '-') if b in new else o.get(b, '.') for b in names])
    with open(f, 'w') as g:
        g.write(';; bin/boot-batch: a function of the batch\'s units, rust or c (the shim\'s), its bytes, whether the ladder\'s boot and each of these enters it; of the image %s\n' % image)
        g.write('\t'.join(['unit', 'function', 'in', 'bytes', 'ladder'] + names) + '\n')
        for r in out: g.write('\t'.join(r) + '\n')
    rust = [r for r in out if r[2] == 'rust']
    hit = lambda i: sum(r[i] == 'entered' for r in rust)
    left = [r for r in rust if 'entered' not in r[4:]]
    print('entered: of %d functions in Rust the ladder\'s boot %d; %s; any of them %d' % (len(rust), hit(4), ', '.join('%s %s' % (b, hit(5 + i) if any(r[5 + i] != '.' for r in out) else 'not run')
                                                                                                                         for i, b in enumerate(names)), len(rust) - len(left)))
    for u in sorted({r[0] for r in left}): print('left: %s: %s' % (u, ' '.join(r[1] for r in left if r[0] == u)))


def controls(name, d):
    """What must be refused: a change in D's transcripts; the C kernel's build record for the batch's image."""
    _, _, ref, _ = batch(name)
    t, bad = d + '/controls', 0
    os.makedirs(t, exist_ok=True); pin(t)

    def told(what, passes, ok):
        nonlocal bad
        bad += passes != ok
        print('%s: %s: %s' % ('ok' if passes == ok else 'WRONG', what, 'passes' if passes else 'refused'))
    for b, (want, _, _) in BOOTS[ref].items():
        if not os.path.exists('%s/%s.txt' % (d, b)): die('no %s/%s.txt: run the boots first' % (d, b))
        text, edn = open('%s/%s.txt' % (d, b), 'rb').read(), open('%s/%s.edn' % (d, b), encoding='utf-8').read()
        lines = text.split(b'\n')
        # the last line of the program's own with a number: its last number one more, the line lost
        i = max(i for i, l in enumerate(lines) if re.match(rb'(?!\[ *\d)[ -~]*\d[^\d]*$', l))
        other = re.sub(rb'\d+(?=[^\d]*$)', lambda m: b'%d' % (int(m[0]) + 1), lines[i])
        # what the kernel says when it refuses a copy (mm/usercopy.c, usercopy_abort), after the kernel's own line in the middle: a unit whose Rust checks a copy that gcc's object doesn't must not be able to say it unseen
        k = [j for j, l in enumerate(lines) if re.match(rb'\[ *\d+\.\d{6}\] ', l)]; k = k[len(k) // 2]; stamp = lines[k][:lines[k].index(b']') + 2]
        copy = lambda way: b'\n'.join(lines[:k + 1] + [stamp + b'usercopy: Kernel memory ' + way + b' process stack (offset 0, size 4)!\r'] + lines[k + 1:])
        for what, x in (('as it is', text), ('one more in "%s"' % lines[i].decode('latin-1').strip()[-60:], b'\n'.join(lines[:i] + [other] + lines[i + 1:])), ('that line lost', b'\n'.join(lines[:i] + lines[i + 1:])),
                        ('a copy to a user refused by the kernel', copy(b'exposure attempt detected from')), ('a copy from a user refused', copy(b'overwrite attempt detected to'))):
            open('%s/%s.txt' % (t, b), 'wb').write(x); open('%s/%s.edn' % (t, b), 'w', encoding='utf-8').write(edn)
            told('%s: %s' % (b, what), judge(want, '%s/%s.txt' % (t, b))[0] == 0, x is text)
    r = open('%s/ref/build-%s.edn' % (REPO, ref), encoding='utf-8').read()
    r = r if ':reference' in r else re.sub(r'(?m)^\{', '{:reference "work/0/%s/a/out" ' % ref, r, count=1)
    open('%s/build-%s.edn' % (t, name), 'w', encoding='utf-8').write(r)
    open('%s/%s.entered.tsv' % (t, name), 'w').close()
    was, os.environ['RESULTS'] = os.environ['RESULTS'], t
    try: batch(name); passes = True
    except SystemExit as e: passes = 'is not the image of' not in str(e)
    os.environ['RESULTS'] = was
    told('the C kernel\'s build record for this image', passes, False)
    return bad


def record(name):
    """The boots of a batch as records: LADDER/boots/NAME into RESULTS/boots/NAME, when each of the reference's boots is there, of the batch's image, and judged as the C kernel's again."""
    lad, rec, ref, _ = batch(name)
    d, to = '%s/boots/%s' % (os.environ['LADDER'], name), '%s/boots/%s' % (os.path.abspath(os.environ['RESULTS']), name)
    if sha(lad + '/bzImage') not in open(d + '/entered.tsv').readline(): die('%s/entered.tsv is of another image' % d)
    os.makedirs(to, exist_ok=True)
    for b in BOOTS[ref]:
        t = open('%s/%s.edn' % (d, b), encoding='utf-8').read()
        if field(t, 'bzImage-sha256') != sha(lad + '/bzImage'): die('%s/%s.edn is of another image' % (d, b))
        t = t.replace('"%s"' % rec, '"%s"' % os.path.relpath(rec, REPO)).replace(':transcript "%s.txt"' % b, ':transcript "%s"' % os.path.relpath('%s/%s.txt' % (to, b), REPO))
        shutil.copyfile('%s/%s.txt' % (d, b), '%s/%s.txt' % (to, b)); open('%s/%s.edn' % (to, b), 'w', encoding='utf-8').write(t)
        code, said = judge(BOOTS[ref][b][0], '%s/%s.txt' % (to, b))
        print(said.strip())
        if code: shutil.rmtree(to); die('the judge refuses %s' % b)
    shutil.copyfile(d + '/entered.tsv', to + '/entered.tsv')


def main(a):
    if a[0] == '--record':
        if len(a) != 2: die('--record NAME')
        return record(a[1])
    if a[0] == '--controls':
        if len(a) != 2: die('--controls NAME')
        sys.exit(1 if controls(a[1], '%s/boots/%s' % (os.environ['LADDER'], a[1])) else 0)
    name, a = a[0], a[1:]
    d = '%s/boots/%s' % (os.environ['LADDER'], name)
    if a[:1] == ['--out']: d, a = os.path.abspath(a[1]), a[2:]
    lad, rec, ref, rows = batch(name)
    for b in a:
        if b not in BOOTS[ref]: die('no boot %s of %s; there are %s' % (b, ref, ' '.join(BOOTS[ref])))
    os.makedirs(d, exist_ok=True)
    keys = [(u, n, int(s)) for u, n, _, s, _ in rows if n != '-']
    im = Linked(lad + '/vmlinux', keys)
    at = im.places({(im.at_of[k], k[2]) for k in keys})
    watch = {k: at[im.at_of[k], k[2]] for k in keys}
    blind = [k for k in keys if watch[k] is None]
    if blind: print('boot-batch: no place to stop at in %s: counted as not entered' % ' '.join(k[1] for k in blind))
    watch = {k: w for k, w in watch.items() if w is not None}
    with open(d + '/list', 'w') as f:
        f.write('%x\n' % im.sym['startup_64'])
        for x in sorted(set(watch.values())): f.write('%x %s\n' % (x, im.at(x, 1).hex()))
    del im
    new, wrong = {}, 0
    for b in a or BOOTS[ref]:
        bad, ran = run(name, b, lad, rec, ref, d + '/list', d)
        for x in bad: print('WRONG: %s: %s: %s' % (name, b, x), flush=True)
        wrong += bool(bad)
        new[b] = {k for k, w in watch.items() if w in ran}
    table(d, ref, rows, new, sha(lad + '/bzImage'))
    print('boot-batch: %s: %d of %d boots as the C kernel\'s' % (name, len(new) - wrong, len(new)))
    sys.exit(1 if wrong else 0)


if __name__ == '__main__': main(sys.argv[1:])
