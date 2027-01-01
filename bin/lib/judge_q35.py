#!/usr/bin/env python3
"""judge_q35.py A B [-q] | --either C1 C2 OURS | --records DIR: two starts' whole transcripts, the kernel's lines and the program's, held against each other. Every differing line is told in one of these ways:
 clock  equal but for a time the kernel took (audit's stamp, `Marking stable`, a calibration)     size  equal but for the sizes of the image's own parts (Memory:, Freeing unused kernel image)
 number an input device's number, or an interrupt's, given in the order in which drivers that start side by side come to it: C's own two starts on two processors differ in it
 place  where UEFI put what it loaded and what it left free, which goes with the kernel's size (the map's lines, its tables, the initrd)
 letter a SCSI disk's letter, given as its driver, which starts for all disks at once, comes to them: the lines name its address too
 chance a ping's checksum, whose identification is drawn
 driver a disk's line by the generic driver, which comes before or after the disk's own driver is bound: the kernel writes `scsi` or `sd` before the address (C's own starts do both; that the driver came is a line of its own)
 moved  the same line at another place       only  a line of one side alone: a difference, printed. The exit status is 1 when there is an `only`. """
import re, sys, difflib, collections
CLOCK = [(re.compile(p), r) for p, r in ((r'^(\x1b\S*)?audit: (.*)audit\([\d.]+:', r'audit: \2audit(T:'), (r'^(sched_clock: Marking stable) .*', r'\1 T'), (r'(Detected|tsc: Refined TSC clocksource calibration:) [\d.]+ MHz', r'\1 T MHz'),
        (r'(\d+)\.(\d\d) BogoMIPS( \(lpj=\d+\))?', 'T BogoMIPS'), (r'(tsc|clocksource: tsc\S*): mask: (\S+) max_cycles: \S+, max_idle_ns: \d+ ns', r'\1: mask: \2 T'), (r'(setting system clock to) .*', r'\1 T'), (r'(quirk_\w+\+0x0/)0x[0-9a-f]+ took \d+ usecs', r'\1S took T'), (r'(sr \d+:\d+:\d+:\d+: \[sr\d\] tag#)\d+ ', r'\1N '), (r'^(raid6: .* ) *\d+ MB/s', r'\1 T MB/s'), (r'^(   \S+ *: ) *\d+ MB/sec', r'\1 T MB/sec'))]
SIZE = [(re.compile(r'\b\d+K( |/|\b)'), r'NK\1')]
PING = re.compile(r'(?<=; 0/23 4 )([0-9a-f]{4})([0-9a-f]{4})(?=;)')
def fold(m):
    v = sum(int.from_bytes(bytes.fromhex(p), 'little') for p in m.groups())
    while v >> 16: v = (v & 0xffff) + (v >> 16)
    return 'folded %04x' % v
def cls(l):
    k = None
    for p, r in CLOCK:
        m = p.sub(r, l)
        if m != l: l, k = m, 'clock'
    m = re.sub(r'\binput\d+(?=$|[ /])', 'inputN', l)     # the kernel's line, /sys/class/input and /proc/bus/input/devices alike
    if m != l: l, k = m, 'number'
    m = re.sub(r'\bsd[a-z](?=\d*\b)', 'sdX', l)
    if m != l: l, k = m, 'letter'
    if l.startswith('one hop: '): m = PING.sub(fold, l); l, k = (m, 'chance') if m != l else (l, k)     # (as judge_programs.py has it: the identification is drawn; folded to 16 bits the sum is the same)
    m = re.sub(r'(scsi|s[dr])(?= [\d:]+: Attached scsi generic )', 'scsi', l)
    if m != l: l, k = m, 'driver'
    if re.match(r'Built \d zonelists, ', l): l, k = re.sub(r'\d+$', 'N', l), 'size'
    m = re.sub(r'(?<=/msi_irqs: )[\d ]+$', lambda v: '%d of them' % len(v[0].split()), re.sub(r'(?<=\birq )\d+|(?<=/irq: )\d+$', 'N', l))
    if m != l: l, k = m, 'number'
    if re.match(r'(efi: (mem\d+: |SMBIOS=)|RAMDISK: |e820: register RAM buffer resource )', l): m = re.sub(r'0x[0-9a-f]+|\b[0-9a-f]{8,16}\b|\(\d+MB\)', 'H', l); l, k = m, 'place'
    if re.match(r'(Memory: |Freeing unused kernel image )', l): l, k = SIZE[0][0].sub(SIZE[0][1], l), 'size'
    return l, k
def text(f):
    "The lines from the kernel's first on: before it stands the firmware's, whose last line the kernel's early console cuts where the clock has it."
    t = open(f, errors='replace').read().replace('\r', ''); m = re.search(r'Booting from ROM[.\n]*(\x1b\S*?\x1b\[2J)(\x1b\[0m\.*)?', t); t = t[m.end():] if m else t
    return re.sub(r'(?m)(?<=[^\n\]])(?=s[rd] \d+:\d+:\d+:\d+: \[s| (sd[a-z]|vd[a-z]|nvme\dn\d): \1p?\d|Freeing unused kernel image)', '\n', t).split('\n')      # a kernel's line about a disk that came while the program's own went out: two lines, and told as moved
SLOW = re.compile(r'(kernel: )?(\s*$|calibrate_delay_direct\(\) (dropping|failed)|Probably due to long platform interrupts|tsc: Fast TSC calibration (failed|using PIT)|tsc: Unable to calibrate against PIT|tsc: (HPET/PMTIMER|PIT) calibration|clocksource: Watchdog .* read timed out|pci \S+: quirk_\w+\+0x0/S took T|APIC (calibration not consistent|delta adjusted))')
def glued(x, y):
    """Lines X of one side and Y of the other, where a kernel's message came out in the middle of the program's line: each of Y taken out of X's text run together, the longest first, again and again, so that what stood around it closes up.
    What is left of X (whole lines, or the pieces) and of Y. Nothing is dropped: every character of a line that goes is one of the other side's."""
    s = [(c, i) for i, l in enumerate(x) for c in l]; y = sorted(y, key=len, reverse=True); n = 0; go = True
    while go:
        go = False
        for l in y:
            j = ''.join(c for c, _ in s).find(l) if len(l) > 3 else -1
            if j >= 0: del s[j:j + len(l)]; y.remove(l); n += 1; go = True; break
    left = {}
    for c, i in s: left[i] = left.get(i, '') + c
    return [l for l in left.values() if not re.match(r"(kernel: )?\s*$", l)], [l for l in y if not re.match(r'(kernel: )?\s*$', l)], n
def judge(a, b):
    x, y = text(a), text(b); X, Y = [cls(l) for l in x], [cls(l) for l in y]; n = collections.Counter(); only = []
    for t, i, j, k, m in difflib.SequenceMatcher(None, [l for l, _ in X], [l for l, _ in Y], autojunk=False).get_opcodes():
        if t == 'equal': n.update(X[i + d][1] for d in range(j - i) if x[i + d] != y[k + d])
        else: only += [('<', i + d + 1, X[i + d][0]) for d in range(j - i)] + [('>', k + d + 1, Y[k + d][0]) for d in range(m - k)]
    l, r = (collections.Counter(t for s, _, t in only if s == z) for z in '<>'); both = l & r; n['moved'] = sum(both.values()); out = []
    for z in '<>':
        c = both.copy()
        for s, i, t in only:
            if s != z or not t.strip(): continue
            if c[t] > 0: c[t] -= 1
            else: out.append((s, i, t))
    l, r_, g = glued([t for s, _, t in out if s == '<'], [t for s, _, t in out if s == '>']); r_, l, h = glued(r_, l); n['moved'] += g + h; k = len(out); slow = lambda v: [t for t in v if not SLOW.match(t)]; n['clock'] += len(l + r_) - len(slow(l + r_)); out = [('<', 0, t) for t in slow(l)] + [('>', 0, t) for t in slow(r_)]
    n['only'] = len(out); return n, out, len(x)
def either(*fs):
    "The lines of ours that neither of C's starts has, those that both have and ours hasn't, wherever they stand, and how many pieces were put together again."
    a, b, c = (collections.Counter(cls(l)[0] for l in text(f)) for f in fs); x, y = ([l for l in v.elements() if l.strip() and not SLOW.match(l)] for v in (c - (a | b), (a & b) - c)); x, y, g = glued(x, y); y, x, h = glued(y, x)
    for d in (a - c, b - c):      # a line that only one of C's starts has whole, and ours in pieces
        if x: z = glued(x, list(d.elements())); x = z[0]; g += z[2]
    for d in (a, b) if x or y else ():      # (ours is C's one start, line for line and piece for piece: a piece that the other start has as well was taken out above, and what it had been cut from stayed)
        p, q = ([l for l in v.elements() if l.strip() and not SLOW.match(l)] for v in (c - d, d - c)); p, q, n = glued(p, q); q, p, m = glued(q, p)
        if not p and not q: return [], [], n + m
    return x, y, g + h
if __name__ == '__main__':
    if sys.argv[1] == '--records':     # DIR/KERNEL/MACHINE-SMP.txt against DIR/c/MACHINE-SMP-c1.txt (and -c2); then one of them altered in five ways, each to be refused
        import os, tempfile
        import hashlib
        d, bad, n, no = sys.argv[2], 0, 0, []; sums = dict(re.findall(r'"(\S+\.txt)" "([0-9a-f]{64})"', open(os.path.join(d, 'q35.edn')).read())); there = {os.path.join(k, f) for k in os.listdir(d) if os.path.isdir(os.path.join(d, k)) for f in os.listdir(os.path.join(d, k))}
        for f in sorted(there | set(sums)):
            if f not in there or hashlib.sha256(open(os.path.join(d, f), 'rb').read()).hexdigest() != sums.get(f): bad = 1; print('NOT AS q35.edn SAYS', f)
        def verdict(m, f): c = [os.path.join(d, 'c', '%s-%s.txt' % (m, k)) for k in ('c1', 'c2')]; c = [p for p in c if os.path.exists(p)]; x, y, _ = either(c[0], c[-1], f); return x, y
        for k in sorted(os.listdir(d)):
            if k == 'c' or not os.path.isdir(os.path.join(d, k)): continue
            for f in sorted(os.listdir(os.path.join(d, k))):
                x, y = verdict(f[:-4], os.path.join(d, k, f)); n += 1
                if x or y or not re.search('(?m)^init: ends$', '\n'.join(text(os.path.join(d, k, f)))): bad = 1; no.append(f); print('REFUSED', k, f, x[:3], y[:3])
            t = open(os.path.join(d, k, 'drivers-2.txt'), errors='replace').read().replace('\r', ''); usb = next(l for l in t.split('\n') if l.startswith('usb ') and 'SerialNumber' in l) + '\n'
            for what, a, b in (('a sum changed', 'a sum: 1048576 2591811072', 'a sum: 1048576 2591811073'), ('a module refused', 'module nvme.ko: in', 'module nvme.ko: -2'), ('a letter lost where two lines run together', 'module usb-storausb', 'module usb-stoausb'), ('a line out', usb, ''), ('a line twice', usb, usb + usb)):
                if a not in t and what.endswith('run together'): continue      # (which two lines run together is the start's own)
                assert a in t, a
                with tempfile.NamedTemporaryFile('w', suffix='.txt') as g:
                    g.write(t.replace(a, b, 1)); g.flush(); x, y = verdict('drivers-2', g.name); print('%s: %s: %s' % (k, what, 'refused' if x or y else 'NOT FOUND')); bad |= not (x or y)
        print('%d of %d records equal to C\'s beyond the classes%s' % (n - len(no), n, ', NOT all as it must be' if bad else '')); sys.exit(bad)
    if sys.argv[1] == '--either':      # --either C1 C2 OURS: the lines of ours that neither of C's starts has, and those that both have and ours hasn't, wherever they stand
        x, y, g = either(*sys.argv[2:5])
        print('in neither of C\'s starts: %d; missing that both have: %d; put together again: %d' % (len(x), len(y), g)); [print('  > ' + l[:220]) for l in x[:20]]; [print('  < ' + l[:220]) for l in y[:20]]; sys.exit(1 if x or y else 0)
    n, out, k = judge(sys.argv[1], sys.argv[2]); print('%d lines: clock %d, size %d, number %d, letter %d, place %d, chance %d, driver %d, moved %d, only %d' % (k, n['clock'], n['size'], n['number'], n['letter'], n['place'], n['chance'], n['driver'], n['moved'], n['only']))
    if '-q' not in sys.argv:
        for s, i, t in out[:60]: print('  %s %d %s' % (s, i, t[:220]))
    sys.exit(1 if n['only'] else 0)
