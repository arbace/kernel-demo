"""The judge of arm64's boots (bin/judge-arm64): a transcript against the C kernel's of the same program and machine, byte for byte and in order but
test/classes-arm64.edn's classes, each checked by its rule. Python's standard library alone; run with -I."""
import calendar
import difflib
import hashlib
import os
import re
import sys
import time

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import judge_boot as J  # noqa: E402

REF = os.path.join(REPO, 'ref/arm64')
CLASSES = J.read_classes(os.path.join(REPO, 'test/classes-arm64.edn'))
WITHIN = re.compile(r'(Freeing unused kernel memory: \d+K|Run /init as init process)$')  # printed while the program already prints
BESIDE = ('beside', 'pid', 'cpu', 'seccomp', 'registers', 'pstate')  # the rules of the kernel's lines while the program prints
FAR = 4  # so many of the program's lines may such a line stand from its place in C's transcript;
FAR_OWN = 7  # with a kernel whose link is its own: m1's boot with the third program on gic2 needs it, for one line (plan/ARM64.md)
STEPS = tuple(4 * 63 * n for n in (1, 2, 4))  # KiB: what the processor's own list of free pages takes at once, its batch being 63 pages (/proc/zoneinfo; plan/ARM64.md)
COUNTED = ('gic2', 'max')  # the machines whose time is counted in instructions: no clock differs there


def table(name):
    rows = [l.rstrip('\n').split('\t') for l in open(os.path.join(REF, name), encoding='utf-8') if l.strip() and l[0] != '#']
    return [dict(zip(rows[0], r)) for r in rows[1:]]


KERNELS = {r['kernel']: r for r in table('kernels.tsv')}
BOOTS = {(r['kernel'], r['program'], r['machine']): r for r in table('boots.tsv')}
UNITS = table('units.tsv')


def lines_of(kernel, program, machine):
    return open(os.path.join(REF, kernel, program + '-' + machine + '.txt'), encoding='utf-8', newline='\n').read().replace('\r\n', '\n').splitlines()


def classed(line):
    for _, rule, pat in CLASSES:
        m = pat.match(line)
        if m: return rule, m
    return None, None


def the_kernels(text): return WITHIN.match(text) or classed(text)[0] in BESIDE


def apart(ls):
    """The console has two writers: a kernel's line may fall between a line of the program's and that line's end. It is taken out where it stands so: behind text, an empty line after it, or after further whole lines of the kernel's."""
    out, i, begun = [], 0, False
    while i < len(ls):
        begun = begun or ls[i].startswith('init: begins')
        e = i + 1
        while begun and e < len(ls) and ls[e] and the_kernels(ls[e]): e += 1
        n = next((n for n in range(1, len(ls[i])) if the_kernels(ls[i][n:])), 0) if begun and ls[e:e + 1] == [''] and not the_kernels(ls[i]) else 0
        out += [ls[i][:n], ls[i][n:], *ls[i + 1:e]] if n else [ls[i]]; i = e + 1 if n else i + 1
    return out


def last_name(symbol):
    """gic_handle_irq of _RNvCs..._NNcrateNNgic_handle_irq; None when it is no such symbol."""
    m = re.match(r'_RNvCs[0-9A-Za-z]+_', symbol)
    rest, name = symbol[m.end():] if m else '', None
    while rest:
        n = re.match(r'(\d+)_?', rest)
        if not n or len(rest) < n.end() + int(n.group(1)): return None
        name, rest = rest[n.end():n.end() + int(n.group(1))], rest[n.end() + int(n.group(1)):]
    return name


def masked(m):
    """The line with its class's numbers taken out."""
    t = m.string
    for a, b in sorted((m.span(n) for n in m.re.groupindex), reverse=True): t = t[:a] + '#' + t[b:]
    return t


def stack_of(ls):
    """The one stack pointer of the falls in LS, or None."""
    sps = {l[5:] for l in ls if l.startswith('sp : ')}
    sp = int(sps.pop(), 16) if len(sps) == 1 else 0
    return sp if 0xffffc0000000 <= sp < 1 << 48 and sp % 16 == 0 else None


def table_page(kernel, machine):
    """KiB that a kernel with a link of its own may have less, by where it ends. What the kernel maps behind itself (the stacks of its first threads, 32 KiB each, 15 and more by the line "Memory:") goes into the 2 MiB
    that its own end lies in, as far as there is room; past that it needs one page more for a table. On gic2 the page may come from the processor's own list, which the line doesn't count (plan/ARM64.md; C's own kernel with its end moved: ref/arm64/memory-end.tsv)."""
    if KERNELS[kernel]['link'] != 'own' or -int(KERNELS[kernel]['size_kib']) % 2048 >= 480: return (0,)
    return (0, 4) if machine == 'gic2' else (4,)


def holds(rule, c, r, kernel, program, machine, stacks):
    """Whether the result's match R of a class may stand where the C kernel's match C does. The order of the processes' numbers is held in judge()."""
    k = {n: int(KERNELS[kernel][n]) for n in ('size_kib', 'rodata_kib')}
    more = k['size_kib'] - int(KERNELS['c']['size_kib'])
    own = KERNELS[kernel]['link'] == 'own'
    counted = machine.split('-again')[0] in COUNTED
    boot = BOOTS[kernel, program, machine]
    at = lambda: calendar.timegm(time.strptime(boot['utc'] if boot['clock'] == 'host' else boot['clock'], '%Y-%m-%dT%H:%M'))
    if rule == 'registers':
        if None in stacks: return False
        near = lambda m, sp: re.sub('[0-9a-f]{16}', lambda x: 'sp%+d' % (int(x.group(), 16) - sp) if abs(int(x.group(), 16) - sp) < 4096 else x.group(), m.string)
        return near(c, stacks[0]) == near(r, stacks[1])
    if masked(c) != masked(r): return False
    if rule in ('beside', 'pid'): return True
    if rule == 'cpu': return int(r['cpu']) < (2 if machine.endswith('smp2') else 1)
    if rule == 'pstate':
        v, w = int(c['v'], 16), int(r['v'], 16)
        words = ''.join(x if w >> 31 - i & 1 else x.lower() for i, x in enumerate('NZCV')) + ' daif -PAN -UAO -TCO -DIT %sSSBS BTYPE=--' % ('+' if w >> 12 & 1 else '-')
        return r['flags'] == words and v ^ w in ((0, 1 << 12) if machine == 'gic2-smp2' or own and machine == 'gic2' else (0,))
    if rule == 'seccomp':
        base = calendar.timegm((2026, 12, 23, 12, 0, 0))
        return r['n'] == c['n'] and (0 < float(r['t']) - base < 60 if counted else abs(float(r['t']) - at()) <= 300)
    if rule == 'memory':
        less = int(c['avail']) - int(r['avail'])
        return all(r[n] == KERNELS[kernel][n + '_kib'] for n in ('code', 'rwdata', 'rodata', 'init', 'bss')) and int(r['reserved']) - int(c['reserved']) == more and more - less in [s - p for p in table_page(kernel, machine) for s in ((0, 248, -248) if machine == 'gic2-smp2' else (0, *STEPS, *(-n for n in STEPS)) if own and machine == 'gic2' else (0,))]
    if rule == 'percpu': return r['s'] == KERNELS[kernel]['percpu'] and int(r['s']) + int(r['d']) == int(c['s']) + int(c['d'])
    if rule == 'pages':
        return r['what'] == c['what'] and int(r['pages']) == ((128 << 10 if r['what'] == 'non-PLT' else 2 << 20) - k['size_kib']) // 4
    if rule == 'irq-gic':
        rust = machine.startswith('gic2') and any(  # GICv3 has a driver of its own, which stays C
            u['kernel'] == kernel and u['unit'] == 'drivers/irqchip/irq-gic.c' for u in UNITS)
        return (last_name(r['name']) or own and r['name'] if rust else r['name']) == c['name']
    if counted and not own: return r.string == c.string
    if rule == 'audit': return 0 < float(r['t']) < 60
    if rule == 'rtc':
        if counted: return r.string == c.string
        return calendar.timegm(time.strptime(r['iso'], '%Y-%m-%dT%H:%M:%S')) == int(r['epoch']) and abs(int(r['epoch']) - at()) <= 300
    return False


def streams(ls):
    """A transcript as the kernel's lines, each with how many of the program's stand before it, and the program's lines; the lines of class :place left out."""
    kern, prog, begun = [], [], False
    for l in ls:
        begun = begun or l.startswith('init: begins')
        rule = classed(l)[0]
        if rule == 'place': continue
        if begun and rule not in BESIDE: prog.append(l)
        else: kern.append((l, len(prog)))
    return kern, prog


def apart_in(a, b):
    """The lines that differ between two runs of lines, as pairs."""
    if len(a) == len(b): return [(x, y) for x, y in zip(a, b) if x != y]
    out = []
    for op, i, j, k, l in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
        if op != 'equal': out += [(x, '') for x in a[i:j]] + [('', y) for y in b[k:l]]
    return out


def judge(kernel, program, machine, result=None, ref=None):
    """The differences outside the classes, each (the C kernel's line, the result's): '' where there is none."""
    ref = lines_of('c', program, machine.split('-again')[0]) if ref is None else ref
    result = lines_of(kernel, program, machine) if result is None else result
    ref, result = apart(ref), apart(result)
    freed = lambda l, k: l.replace(' %sK' % KERNELS[k]['init_kib'], ' its own') if l.startswith('Freeing unused') else l
    place = lambda ls, k: sorted(freed(l, k) for l in ls if classed(l)[0] == 'place')
    pc, pr = place(ref, 'c'), place(result, kernel)
    diffs = [(l, '') for l in pc if pc.count(l) > pr.count(l)] + [('', l) for l in pr if pr.count(l) > pc.count(l)]
    (kc, prog_c), (kr, prog_r) = streams(ref), streams(result)
    a, b = [l for l, _ in kc], [l for l, _ in kr]
    if len(a) != len(b): diffs += apart_in(a, b)
    else:
        stacks, pids, times = (stack_of(a), stack_of(b)), [], []
        for (x, i), (y, j) in zip(kc, kr):
            (rx, mx), (ry, my) = classed(x), classed(y)
            if not (holds(rx, mx, my, kernel, program, machine, stacks) if rx and rx == ry else x == y): diffs.append((x, y)); continue
            if abs(i - j) > (FAR_OWN if KERNELS[kernel]['link'] == 'own' else FAR): diffs.append(('%s  [%d of the program\'s lines before it]' % (x, i), '%s  [%d]' % (y, j)))
            if rx and 'pid' in mx.re.groupindex: pids.append((int(mx['pid']), int(my['pid']), x, y))
            if rx == 'seccomp': times.append((float(my['t']), x, y))
        sign = lambda n: (n > 0) - (n < 0)
        diffs += [(x, y) for m, n, x, y in pids if abs(m - n) > 16]
        diffs += [(x, y) for (m, n, _, _), (o, p, x, y) in zip(pids, pids[1:]) if sign(o - m) != sign(p - n)]
        diffs += [(x, y) for (t, _, _), (u, x, y) in zip(times, times[1:]) if u < t]
    return diffs + apart_in(prog_c, prog_r)


def sha(path):
    return hashlib.sha256(open(path, 'rb').read()).hexdigest()


LINKED = {'image', 'map', 'vmlinux'}


def linkers(rows):
    """What is wrong in the lines of linkers.tsv (GNU ld and Arbace's linker over the same objects): they are held to one another, to the kernels' own table and to what the table's head says."""
    bad, lds = [] if rows else ['linkers.tsv: no line'], {}
    for r in rows:
        def no(what): bad.append('linkers.tsv: %s, %s: %s' % (r['link'], r['linked_by'], what))
        if any(not re.fullmatch('[0-9a-f]{64}', r[a + b]) for a in ('ld_', 'own_') for b in LINKED): no('not a digest'); continue
        if r['ld_image'] != r['own_image'] or r['ld_map'] != r['own_map']: no('another Image or System.map')
        same = r['ld_vmlinux'] == r['own_vmlinux']
        if same != (r['sections'] == r['equal']) or same != (r['differ'] == '-'): no('vmlinux and its sections say otherwise')
        if r['linked_by'] == 'there' and not same: no('another vmlinux from the same files')
        # where a file or two were others: names alone differ, and ld makes this vmlinux from those files
        if not same and (r['differ'].split() not in (['.symtab'], ['.symtab', '.strtab']) or int(r['sections']) - int(r['equal']) != len(r['differ'].split()) or r['ld_with_its_files'] != r['own_vmlinux']):
            no('a difference that its files do not explain')
        first = lds.setdefault(r['link'], r)
        if any(r[x] != first[x] for x in ('ld_image', 'ld_map')) or r['ld_vmlinux'] not in (first['ld_vmlinux'], first['ld_with_its_files']): no("another file of ld's than in its other lines")
        if int(r['in_rust']) + int(r['in_c']) != 2138: no('not 2,138 C units')
        if r['kernel'] == '-': continue
        k = KERNELS.get(r['kernel'])
        if not k: no('no such kernel'); continue
        if [r['ld_image'], r['image_bytes']] != [k['image_sha256'], k['image_bytes']]: no('not the Image of kernels.tsv')
        if int(r['in_rust']) != (int(k['units']) + 24 if k['link'] == 'own' else int(k['units'])): no('another number of units in Rust than kernels.tsv (nVHE has 24 more)')
    return bad


def second(rows):
    """What is wrong in second-judge.tsv, the counts of a judge that isn't here: each total is the sum of its parts without the vDSO, the findings are as many as their rows, and the kernel that was read is kernels.tsv's m2h."""
    bad, N = [], ('functions', 'signed', 'unsigned', 'guard', 'returns', 'tail', 'findings')
    for who in 'Rust', 'C':
        P = [r for r in rows if r['kind'] == 'part' and r['whose'] == who]; T = [r for r in P if r['of'] == 'total']
        for x in N:
            if len(T) != 1 or int(T[0][x]) != sum(int(r[x]) for r in P if r['of'] not in ('total', 'vDSO')): bad.append('second-judge.tsv: %s, %s: the total is not the sum of the parts' % (who, x))
        if len(T) == 1 and int(T[0]['findings']) != sum(r['kind'] == 'finding' and r['whose'] == who for r in rows): bad.append('second-judge.tsv: %s: another number of findings than their rows' % who)
    if [r['text'] for r in rows if r['kind'] == 'kernel' and r['of'] == 'Image'] != [KERNELS['m2h']['image_sha256']]: bad.append("second-judge.tsv: not the Image of kernels.tsv's m2h")
    return bad


def records():
    bad = linkers(table('linkers.tsv')) + second(table('second-judge.tsv'))
    for (k, p, m), r in BOOTS.items():
        f = os.path.join(REF, k, p + '-' + m + '.txt')
        if sha(f) != r['sha256']: bad.append('%s: not the digest of boots.tsv' % f)
        if len(open(f, 'rb').read().splitlines()) != int(r['lines']): bad.append('%s: not %s lines' % (f, r['lines']))
        if k not in KERNELS: bad.append('%s: no such kernel' % k)
    there = {(d, *f[:-4].split('-', 1)) for d in os.listdir(REF) if os.path.isdir(os.path.join(REF, d)) for f in os.listdir(os.path.join(REF, d))}
    if there != set(BOOTS): bad.append('transcripts and boots.tsv differ: %s' % sorted(there ^ set(BOOTS)))
    entered = table('entered.tsv')
    for k, r in KERNELS.items():
        us = [u for u in UNITS if u['kernel'] == k]
        if len(us) != int(r['units']): bad.append('%s: %d units in units.tsv, not %s' % (k, len(us), r['units']))
        for u in us:
            fs = [e for e in entered if e['kernel'] == k and e['unit'] == u['unit']]
            if u['functions'] != '-' and \
                    [str(len(fs))] + [str(sum(e[c] == 'yes' for e in fs)) if u[c] != '-' else '-' for c in ('second', 'all', 'max')] != [u[c] for c in ('functions', 'second', 'all', 'max')]:
                bad.append('%s %s: entered.tsv has another count' % (k, u['unit']))
    for r in table('program.tsv'):
        f = os.path.join(REPO, 'init/arm64', r['program'], r['file'])
        if r['here'] == 'yes' and sha(f) != r['sha256']: bad.append('%s: not the digest of program.tsv' % f)
    for b in bad: print('  ' + b)
    print('judge-arm64 --records: %d transcripts, %d kernels, %d units, %d links by both linkers: %s' % (len(BOOTS), len(KERNELS), len(UNITS), len(table('linkers.tsv')), 'FAIL' if bad else 'agree'))
    return bool(bad)


def controls():
    done = []

    def check(what, ok): done.append(ok); print('  %s %s' % ('ok  ' if ok else 'FAIL', what))

    def refused(what, kernel, program, machine, result): check('refused: ' + what, bool(judge(kernel, program, machine, result)))
    for (k, p, m), r in BOOTS.items():
        if r['must'] != 'pass': continue
        d = judge(k, p, m); check('passes: %s, the %s program on %s, %s lines' % (k, p, m, r['lines']), not d)
        for x in d: print('       C:    %s\n       here: %s' % x)
    for p, n in (('second', 2), ('fourth', 1)):
        told = [(r['c'], r['here']) for r in table('foretold.tsv') if r['program'] == p]
        check('refused: the planted fault, the %s program, with exactly the %d foretold' % (p, n), judge('planted', p, 'gic2') == told and len(told) == n)
    d = [y for _, y in judge('fifteen', 'second', 'gic2')]
    check('refused: fifteen units, 9 BUGs at one place', d.count('kernel BUG at mm/usercopy.c:102!') == 9)
    # the table of the two linkers: a line changed is told, and by that line's name
    def linked(what, link, by, **new):
        rows = table('linkers.tsv'); hit = [r for r in rows if (r['link'], r['linked_by']) == (link, by)]
        for r in hit: r.update(new)
        got = linkers(rows); check('refused: the two linkers: ' + what, hit and got and all(g.startswith('linkers.tsv: %s, ' % link) for g in got))
    linked('another Image', 'm2', 'there', own_image='0' * 64)
    linked("both Images another than the kernel's", 'a64-boot', 'there', ld_image='0' * 64, own_image='0' * 64)
    linked('another vmlinux, its sections said equal', 'a64-boot-26', 'there', own_vmlinux='0' * 64)
    linked('a section more that differs', 'm2', 'here', equal='45', differ='.text .symtab .strtab')
    linked("ld's vmlinux from this host's files is another", 'm1', 'here', ld_with_its_files='0' * 64)
    linked("ld's vmlinux another than in the link's other lines", 'm2n', 'there', ld_vmlinux='0' * 64, own_vmlinux='0' * 64)
    first = [r for r in table('linkers.tsv') if r['link'] == 'm2h-first'][0]['ld_image']
    linked("the Image of m2h's first link for the recorded one", 'm2h', 'here', ld_image=first, own_image=first)
    linked('one unit fewer in Rust', 'm1', 'there', in_rust='1717', in_c='421')
    for what, hit, new in ('one guard fewer in a part', lambda r: r['of'] == 'kernel proper', {'guard': '9653'}), ('a finding left out', lambda r: r['kind'] == 'finding', {'kind': 'unjudged'}), ('another kernel', lambda r: r['of'] == 'Image', {'text': '0' * 64}):
        rows = table('second-judge.tsv'); next(r for r in rows if hit(r)).update(new); check('refused: the second judge: ' + what, bool(second(rows)))
    refused("another machine's transcript (GICv3 for GICv2)", 'six', 'second', 'gic2', lines_of('six', 'second', 'gic3'))
    refused('another machine, two processors for one', 'twentytwo', 'second', 'gic2', lines_of('twentytwo', 'second', 'gic2-smp2'))
    refused("another machine's transcript of the third program", 'twentytwo', 'third', 'gic2', lines_of('twentytwo', 'third', 'gic3'))
    refused("the twenty-two units' transcript as the six units'", 'six', 'second', 'gic2', lines_of('twentytwo', 'second', 'gic2'))

    def changed(what, old, new, program='second', machine='gic2', nth=0, of=1):
        ls = lines_of('twentytwo', program, machine)
        hits = [i for i, l in enumerate(ls) if re.search(old, l)]
        if len(hits) != of: return check('%d lines to change, not %d: %s' % (len(hits), of, what), False)
        i = hits[nth]; new = [] if new is None else [re.sub(old, new, ls[i])] if isinstance(new, str) else new(ls[i])
        refused(what, 'twentytwo', program, machine, ls[:i] + new + ls[i + 1:])

    def moved(what, old, by, program='second', machine='gic2'):
        ls = lines_of('twentytwo', program, machine); i = [i for i, l in enumerate(ls) if re.search(old, l)][0]
        l = ls.pop(i); refused(what, 'twentytwo', program, machine, ls[:i + by] + [l] + ls[i + by:])
    changed("a number of the program's", r'^two signals caught: 0', 'two signals caught: 1')
    changed("a line of the program's left out", r'^the action read back', None)
    changed('a warning more', r'^init: part futexes$', lambda l: [l, 'WARNING: kernel/futex/core.c:1 at futex_wake'])
    changed('a line of a thread twice', r'^Initialise system trusted keyrings', lambda l: [l, l])
    changed('a line of a thread left out', r'^Freeing initrd memory', None)
    changed("a kernel's line within a line of the program's, no empty line after it", r'^actions refused: ', lambda l: [l + 'Run /init as init process'])
    changed('read-only data 4 KiB larger', r'9276K rodata', '9280K rodata')
    changed('4 KiB more reserved', r'62100K reserved', '62104K reserved')
    changed('4 KiB less available', r'981804K/', '981800K/')
    changed('one page less for modules', r'^23424 pages', '23423 pages')
    changed('another interrupt handler', r'14gic_handle_irq$', '14gic_handle_fiq')
    changed('another time where time is counted', r'audit\(0\.020', 'audit(0.021')
    changed('a clock whose two forms differ', r'\(1798296262\)', '(1798296263)', machine='gic2-smp2')
    changed('a clock of another day', r'2026-12-26T14:44:22 UTC \(1798296262\)', '2026-12-25T14:44:22 UTC (1798209862)', machine='gic2-smp2')
    moved("two lines of the program's changed over", r'^no time at all: -11$', 1)
    # the kernel's lines while the third program prints
    third = lambda what, old, new, machine='gic2', nth=0, of=1: changed('the third program: ' + what, old, new, 'third', machine, nth, of)
    third("a number of the program's", r'^told not to: 11$', 'told not to: 7')
    third('a warning more', r'^told not to: 11$', lambda l: ['WARNING: arch/arm64/kernel/process.c:1 at __switch_to', l])
    third('a fall left out, its first line', r'^init\[447\]: unhandled', None)
    third('a fall of another kind', r'undefined instruction in init\[e6c', 'undefined instruction in init[e70')
    third('one stack pointer other than the rest', r'^sp : 0000ffffe14df2b0', 'sp : 0000ffffe14df2c0', nth=1, of=4)
    third('a register at another distance from the stack', r'^x29: 0000ffffe14df2d0', 'x29: 0000ffffe14df2e0', nth=0, of=4)
    third('another register changed', r'x8 : 0000000000000086', 'x8 : 0000000000000087', nth=2, of=4)
    third('the bit SSBS on one processor', r'^pstate: 20000000 \(nzCv daif -PAN -UAO -TCO -DIT -SSBS', 'pstate: 20001000 (nzCv daif -PAN -UAO -TCO -DIT +SSBS')
    third('a bit of pstate that its words do not say', r'^pstate: 20000000', 'pstate: 20001000', 'gic2-smp2')
    third('another bit of pstate', r'^pstate: 20000000 \(nzCv', 'pstate: 60000000 (nZCv', 'gic2-smp2')
    third('a processor that the machine has not', r'^CPU: 0 UID: 0 PID: 447 ', 'CPU: 1 UID: 0 PID: 447 ')
    third("a process's number that falls where C's rises", r'^init\[447\]', 'init[445]')
    third('a number far from C\'s', r'^process 459 ', 'process 4590 ', 'gic2-smp2')
    third('a process last on a processor that the machine has not', r'^(process 459 .*) cpu1$', r'\1 cpu2', 'gic2-smp2')
    third("a filter's log with another call", r'(audit\(\d+\.\d+:2\).*) syscall=173', r'\1 syscall=172')
    third("a filter's log with another count", r'(audit\(\d+\.\d+):3\)', r'\1:4)')
    third("a filter's log at another day", r'audit\(1798296661(\.\d+:3)\)', r'audit(1798210261\1)', 'gic2-smp2')
    moved("the third program: a line of the kernel's far from its place", r'^Enabled cp15_barrier support', 8, 'third')
    fourth = lambda what, old, new, machine='gic2', nth=0, of=1: changed('the fourth program: ' + what, old, new, 'fourth', machine, nth, of)
    fourth("a number of the program's", r'^an owner dies, then his heir: over; .*: 3 11 11$', lambda l: [l[:-2] + '10'])
    fourth("a line of the program's left out", r'^  over; in the order: 4 30 20 10$', None)
    fourth('a number, two processors, GICv3', r'^two that wake each other a hundred thousand times: .*: 2 0$', lambda l: [l[:-1] + '1'], 'gic3-smp2')
    fourth('a register set of a later processor one byte longer', r'^one that streams: ', lambda l: [l + '1'], 'max')
    fourth("the host's clock where the machine has one of its own", r'2026-12-23T12:00:11 UTC \(1798027211\)', '2026-12-26T16:17:11 UTC (1798301831)', 'gic2-smp2')
    moved("the fourth program: a line of the kernel's far from its place", r'^sysrq: Show backtrace', FAR + 2, 'fourth')
    fourth("a line of the kernel's among the program's left out", r'^sysrq: Show backtrace', None); fourth("a line of the kernel's among the program's twice", r'^sysrq: Show backtrace', lambda l: [l, l])
    for m in ('gic2', 'max'):  # the program's line beside it before it or after it: the C kernel shows both orders on max
        ls = lines_of('c', 'fourth', m); i = ls.index('sysrq: Show backtrace of all active CPUs'); j = i - 1 if ls[i - 1].startswith('every processor asked') else i + 1; ls[i], ls[j] = ls[j], ls[i]
        check("passes: the kernel's line and the program's beside it changed over, the fourth program on %s" % m, not judge('c', 'fourth', m, ls))
    fourth('the first files of another size', r'^Freeing initrd memory: 124K', 'Freeing initrd memory: 156K')
    # a kernel whose link is its own
    for k in (k for k, r in KERNELS.items() if r['link'] == 'own'):
        ls = lines_of(k, 'second', 'gic2'); z = KERNELS[k]
        for what, old, new in (("a number of the program's", '^two signals caught: 0', 'two signals caught: 1'), ('4 KiB more of code', r'\(%sK kernel code' % z['code_kib'], '(%dK kernel code' % (int(z['code_kib']) + 4)),
                               ("C's size of what is freed", '^Freeing unused kernel memory: .*', 'Freeing unused kernel memory: 2176K'), ("another size of a processor's variables", ' s%s ' % z['percpu'], ' s%d ' % (int(z['percpu']) + 8)),
                               ('4 KiB less reserved', r'(\d+)K reserved', lambda m: '%dK reserved' % (int(m[1]) - 4)), ('one page less for modules', r'^(\d+) pages in range for non', lambda m: '%d pages in range for non' % (int(m[1]) - 1))):
            hit = [i for i, l in enumerate(ls) if re.search(old, l)]
            if len(hit) != 1: check('%s: one line to change, not %d: %s' % (k, len(hit), what), False); continue
            refused('%s: %s' % (k, what), k, 'second', 'gic2', ls[:hit[0]] + [re.sub(old, new, ls[hit[0]])] + ls[hit[0] + 1:])
        ls = lines_of(k, 'second', 'gic2'); i = [i for i, l in enumerate(ls) if l.startswith('Memory: ')][0]
        size = lambda l: [int(n) for n in re.match(r'Memory: (\d+)K/.* (\d+)K reserved', l).groups()]
        (avail, held), (told, own) = [size(next(l for l in x if l.startswith('Memory: '))) for x in (lines_of('c', 'second', 'gic2'), ls)]; plain = avail - (own - held)  # what the sizes alone explain
        page = 4 in table_page(k, 'gic2'); steps = {0, *STEPS, *(-n for n in STEPS)}
        for by, must in [(0, True)] + [(s * n, True) for n in STEPS for s in (1, -1)] + [(s * n, False) for n in (4, 248, 256, 3 * 252, 1004, 1012, 2016) for s in (1, -1)]:
            must = must or page and by + 4 in steps; said = judge(k, 'second', 'gic2', ls[:i] + [re.sub(r'^Memory: \d+', 'Memory: %d' % (plain + by), ls[i])] + ls[i + 1:]); check('%s: %+d KiB available: %s' % (k, by, 'a whole step, agrees' if must else 'refused'), (not said) == must)
        ls = lines_of(k, 'second', 'gic3'); i = [i for i, l in enumerate(ls) if l.startswith('Memory: ')][0]
        for by in (4, -4): refused('%s: %+d KiB available on gic3' % (k, by), k, 'second', 'gic3', ls[:i] + [re.sub(r'^Memory: (\d+)', lambda m: 'Memory: %d' % (int(m[1]) + by), ls[i])] + ls[i + 1:])
        for machine, must in (('gic2', True), ('gic3', False)):
            ls = lines_of(k, 'third', machine); i = [i for i, l in enumerate(ls) if l.startswith('pstate: 2000')][0]; bit = lambda l: l.replace('20000000', '20001000').replace('-SSBS', '+SSBS') if '-SSBS' in l else l.replace('20001000', '20000000').replace('+SSBS', '-SSBS'); now = [*ls[:i], bit(ls[i]), *ls[i + 1:]]
            check('%s: %s: the bit SSBS turned on %s' % ('passes' if must else 'refused', k, machine), (not judge(k, 'third', machine, now)) == must)
            refused('%s: another bit of pstate on %s' % (k, machine), k, 'third', machine, [*ls[:i], ls[i].replace(': 2', ': 6').replace('nzCv', 'nZCv'), *ls[i + 1:]])
        ls = lines_of(k, 'third', 'gic2'); place = lambda x: [n for l, n in streams(apart(x))[0] if l == 'Enabled cp15_barrier support'][0]
        i = ls.index('Enabled cp15_barrier support'); l = ls.pop(i); there = place(lines_of('c', 'third', 'gic2'))
        for far, must in ((FAR_OWN, True), (FAR_OWN + 1, False)):  # before its place in C's transcript
            j = next(j for j in range(len(ls)) if place(ls[:j] + [l] + ls[j:]) == there - far)
            check('%s: a line of the kernel\'s %d lines from its place: %s' % ('passes' if must else 'refused', far, k), bool(judge(k, 'third', 'gic2', ls[:j] + [l] + ls[j:])) != must)
        ls = lines_of(k, 'third', 'gic2-smp2'); within = [i for i, l in enumerate(ls) if re.search('.pstate: ', l) and ls[i + 1] and '' in ls[i + 1:i + 4]]
        for i in within[:1]:
            j = ls.index('', i); refused(k + ": a line of the program's before the end of one that a kernel's line broke", k, 'third', 'gic2-smp2', ls[:j] + ['another line'] + ls[j:])
            refused(k + ': a line that a kernel\'s broke, without its end', k, 'third', 'gic2-smp2', ls[:j] + ls[j + 1:])
    changed('244 KiB more available than the size tells, two processors', r'982324K/', '982320K/', 'fourth', 'gic2-smp2')
    fourth('248 KiB more available, one processor', r'981744K/', '981992K/')
    refused("a later processor's transcript as a plain one's", 'twentytwo', 'fourth', 'gic2', lines_of('twentytwo', 'fourth', 'max'))
    # the programs as ordinary ones on a real arm64 processor under Alpine's own C kernel
    real = [l for l in open(os.path.join(REF, 'real-second.txt'), encoding='utf-8').read().splitlines()]
    heads = ['signals', 'faults', 'futexes', 'polls', 'sockets', 'ends']
    ours = [l for l in lines_of('c', 'second', 'gic2') if not l.startswith('init: ') and not WITHIN.match(l)]
    n = ours.index('two signals caught: 0 0 101'); real = [l for l in real if l not in heads]
    d = [(x, y) for x, y in zip(ours[n:n + len(real)], real) if x != y]
    check('a real processor under C, the second program: %d lines, one other than the emulator (a crooked stack)' % len(real),
          d == [('a crooked stack: signal, code: 0 0', 'a crooked stack: signal, code: 7 1')])
    marks = table('real-third.tsv'); same = [r['line'] for r in marks if r['mark'] == '=']
    for m in ('gic2', 'gic3'):
        d = [x for x, _ in apart_in([r['line'] for r in marks], streams(apart(lines_of('c', 'third', m)))[1]) if x in same]
        check('a real processor under C, the third program against %s: %d lines that no processor should change, 4 other than the emulator' % (m, len(same)),
              [x.split(':')[0] for x in d] == ['PMUSERENR_EL0', 'stxr at 13', 'a load by a stack pointer off by 8', 'memory never both written and run'])
    print('judge-arm64 --controls: %d of %d as they must be' % (sum(done), len(done)))
    return not all(done)


def main(a):
    if a == ['--records']: return records()
    if a == ['--controls']: return controls()
    if len(a) != 3 or tuple(a) not in BOOTS or BOOTS[tuple(a)]['must'] == 'reference':
        print('usage: bin/judge-arm64 KERNEL PROGRAM MACHINE | --records | --controls; the first one of:\n  ' + '\n  '.join(' '.join(b) for b, r in BOOTS.items() if r['must'] != 'reference'), file=sys.stderr); return 2
    d = judge(*a)
    for x in d: print('  C:    %s\n  here: %s' % x)
    print('judge-arm64 %s: %s' % (' '.join(a), '%d lines differ outside the classes: refused' % len(d) if d else 'every line as in C but the classes: pass'))
    return bool(d)


sys.exit(int(main(sys.argv[1:])))
