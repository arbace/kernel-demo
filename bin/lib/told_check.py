#!/usr/bin/env python3
"""told_check.py OUT.txt C-IMAGE IMAGE [TABLE [REFERENCE]]: the rows that a comparison only tells (bin/compare's OUT.txt, "told alone, and not known:"), sorted by cause, and each row that TABLE
(plan/compare-told.tsv) explains, or is to explain, held against both images' symbols and code: what the table's reason claims must be so for every row of the kind, not for one.
Prints a line a kind: its rows, how often they came, how many hold, how many don't, and those that no check here speaks of. Status 1 when a row that TABLE knows doesn't hold.
What is checked, by kind:
  the same string    every string of c2r's in IMAGE and every __func__ of the C kernel's lies in .rodata; no writable section of either has a string without a name that the other hasn't
  an empty string    c2r has an empty string of that name
  several names      `one`: the name stands once in each image, or as far into it as only one of its places reaches; `several`: as many in each, in the same sections and of the same sizes
  single             no symbol of that name in the C kernel, and no instruction of IMAGE reads it
  helper             the helper's code stores nothing and calls nothing, in both
  copy               one image alone has the function under a name that a compiler added to
  endless            a thread's end, its sleep at the halt, the halt itself: the numbers of the calls inside each other agree, and what comes once comes once
  ended elsewhere    as many of each call of the one chain
  chosen             plan/compare-ways.tsv has the function, or it is memcmp or strlen, whose work a compiler knows
  raised             a function raises what it raises as often as each other of its caller's, by the rows of one count
Of the others no check here speaks: their reasons were read in the kernel's source and in both images, and the last line says how many such rows the table has.
OUT.txt is a comparison made without the table (bin/compare with the reference "none", or a table that lacks them), for a row that the table has is not printed.
"""
import collections, os, re, struct, subprocess, sys


class Image:
    def __init__(self, path):
        self.path, self.b = path, open(path, 'rb').read()
        b = self.b
        at, n, names = struct.unpack_from('<Q', b, 40)[0], *struct.unpack_from('<HH', b, 60)
        sh = [struct.unpack_from('<IIQQQQIIQQ', b, at + 64 * i) for i in range(n)]
        text = lambda o: b[o:b.index(b'\0', o)].decode('latin1')
        self.secs = [(text(sh[names][4] + s[0]),) + s[1:] for s in sh]
        self.by, self.sized = collections.defaultdict(list), []
        for s in self.secs:
            if s[1] != 2: continue
            for i in range(s[5] // 24):
                nm, info, _, sec, v, size = struct.unpack_from('<IBBHQQ', b, s[4] + 24 * i)
                if nm and 0 < sec < 0xff00:
                    name = text(self.secs[s[6]][4] + nm)
                    self.by[re.sub(r'^\.L(?=c2r_)', '', name)].append((v, size, info & 15, self.secs[sec][0]))
                    if size: self.sized.append((v, v + size))
        self.sized.sort()

    def bytes(self, a, n):
        s = next(s for s in self.secs if s[2] & 2 and s[3] <= a < s[3] + s[5])
        return b'\0' * n if s[1] == 8 else self.b[s[4] + a - s[3]:s[4] + a - s[3] + n]

    def loose(self):  # the strings without a name in what can be written, but .rodata, which is sealed when the kernel has started
        out = collections.Counter()
        for s in self.secs:
            if s[0] not in ('.data', '.init.data'): continue
            cur, end = s[3], s[3] + s[5]
            for a, e in self.sized + [(end, end)]:
                if a > end or e < s[3]: continue
                if a > cur: out.update(re.findall(rb'[\t\n\x01-\x07 -~]{4,}\0', self.bytes(cur, a - cur)))
                cur = max(cur, e)
        return out

    def code(self, wanted, places):  # the instructions of some functions, and those that name one of the places
        fn, body, uses = None, collections.defaultdict(list), collections.defaultdict(list)
        with subprocess.Popen(['objdump', '-d', '--no-show-raw-insn', self.path], stdout=subprocess.PIPE, text=True) as p:
            for l in p.stdout:
                m = re.match(r'[0-9a-f]{16} <(.*)>:', l)
                if m: fn = m[1]; continue
                if fn in wanted: body[fn].append(l.split('\t', 1)[-1].strip())
                for sign, h in re.findall(r'(-?)0x([0-9a-f]{8})\(', l) + [('', h) for h in re.findall(r'\bf{8}([0-9a-f]{8})\b', l)] if places else []:
                    a = (-int(h, 16) if sign else int(h, 16)) & 0xffffffff
                    for name, lo, size in places:
                        if lo <= a < lo + size: uses[name].append(l.split('\t', 1)[-1].strip())
        return body, uses


def main(out, cpath, path, table=None, ref=None):
    rows, times = [], collections.Counter()
    for l in open(out):
        if l.startswith('told alone, and not known: '):
            row, n = l.rstrip('\n').split(': ', 1)[1].rsplit('|', 1)
            rows.append(row); times[row] = int(n)
    known = [] if not table else [tuple(l.rstrip('\n').split('\t')[2:4])[0] for l in open(table) if l[0] != '#' and l.split('\t')[1] == 'told' and ref in (None, l.split('\t')[0])]
    ways = {'memcmp', 'strlen'} | {l.split('\t')[0] for l in open(os.path.dirname(os.path.abspath(__file__)) + '/../../plan/compare-ways.tsv') if l[0] != '#'}
    knows = lambda r: any(r == k or k.endswith('*') and r.startswith(k[:-1]) for k in known)
    c, r = Image(cpath), Image(path)
    single = [x[7:] for x in rows if x.startswith('single|')]
    helpers = {x[7:].split()[0] for x in rows if x.startswith('helper|')}
    body, uses = r.code(helpers, [(n, r.by[n][0][0] & 0xffffffff, r.by[n][0][1]) for n in single if len(r.by[n]) == 1])
    other, _ = c.code(helpers, [])
    pure = lambda b: b and not any(re.match(r'call|(?!cmp|test|lea|(data16 |cs )*nop|push|prefetch|j)\S.*\((%[^)]*|,[^)]*)\)$', i) for i in b)
    reads = lambda n: [i for i in uses[n] if not re.match(r'mov[a-z]* +[^ ]+,-?0x[0-9a-f]+\(%\w+\)', i)]
    strings = all(s[3] == '.rodata' for i in (c, r) for n, l in i.by.items() if re.match(r'c2r_str_|__func__', n) for s in l) and c.loose() == r.loose()
    count = lambda kind, name: times['%s|%s' % (kind, name)]
    chain = {k: {n: count(k, n) for n in ('ret_from_fork', 'call_usermodehelper_exec_async', 'do_exit', 'do_task_dead', '__schedule', 'schedule', 'schedule_idle', 'kthread', 'kthreadd', 'kernel_init')} for k in ('endless', 'ended elsewhere')}
    e, d = chain['endless'], chain['ended elsewhere']
    sums = e['ret_from_fork'] == e['call_usermodehelper_exec_async'] + e['kthread'] + e['kthreadd'] + e['kernel_init'] and e['do_exit'] == e['do_task_dead'] and e['__schedule'] == e['do_task_dead'] + e['schedule'] + e['schedule_idle']
    same = len({v for v in d.values() if v}) <= 1
    mains = ('rescuer_thread', 'worker_thread', 'kswapd', 'kthread_worker_fn', 'devtmpfsd', 'oom_reaper', 'smpboot_thread_fn', 'nbcon_kthread_func')  # what a kernel thread runs until the halt
    once = ('__x64_sys_reboot', 'do_syscall_64', 'kernel_halt', 'machine_halt', 'native_machine_halt', 'stop_this_cpu',  # the program's last call
            'x86_64_start_kernel', 'x86_64_start_reservations', 'start_kernel', 'cpu_startup_entry', 'schedule_idle', 'kthreadd', 'schedule_preempt_disabled',  # the first thread, which becomes the idle one, and the threads' maker
            'kernel_init', 'panic', '_printk', 'nbcon_atomic_flush_pending', 'univ8250_console_write_atomic', 'serial8250_console_write', 'io_serial_out')  # a panic's last line, in which the text ends
    threads = sum(count('endless', n) for n in mains) <= e['kthread'] and count('endless', 'schedule_timeout') <= e['schedule']

    raised = [n for x, n in times.items() if x.startswith('raised|')]

    def look(x):  # (the kind, whether the claim holds: None where nothing here says)
        kind, name = x.split('|', 1)
        if kind == 'alike':
            how, name = name.split(': ', 1)
            if how == 'the same string there':
                m = re.search(r'(c2r_str_\d+)(?:\+0x([0-9a-f]+))?$', name)
                return how, strings and (not m or any(s[1] > int(m[2] or '0', 16) for s in r.by[m[1]]))
            if how == 'an empty string there':
                m = re.search(r'(c2r_str_\d+)$', name)
                return how + (', of c2r\'s' if m else ', without a name in both'), any(r.bytes(s[0], 1) == b'\0' for s in r.by[m[1]]) if m else None
            n, _, o = name.partition('+0x'); o = int(o or '0', 16)
            a, b = [[s for s in i.by[n] if len(i.by[n]) == 1 or s[1] > o] for i in (c, r)]
            if len(a) == len(b) == 1: return 'a name for several things: one place', a[0][3] == b[0][3]
            return 'a name for several things: several places', None
        if kind == 'single': return kind, not c.by[name] and len(r.by[name]) == 1 and not reads(name)
        if kind == 'helper': h = name.split()[0]; return kind, bool(pure(body[h]) and pure(other[h]))
        if kind == 'endless': return kind, times[x] == 1 if name in once else threads if name in mains + ('schedule_timeout',) else sums if name in e else None
        if kind == 'ended elsewhere': return kind, same
        if kind == 'chosen': return kind, name.split()[0] in ways
        if kind == 'raised': return kind, times[x] in (min(raised), 3 * min(raised))
        m = re.match(r"N calls in the (first|second) of a compiler's copy of (\w+),", name)
        if m:
            i, j = (c, r) if m[1] == 'first' else (r, c)
            has = lambda i: any(n.startswith(m[2] + '.') and not n.endswith('.cold') for n in i.by)
            return "a compiler's copy", has(i) and not has(j)
        return kind, None

    kinds, bad, read = collections.defaultdict(lambda: [0, 0, 0, 0, 0, 0, None]), 0, 0
    for x in rows:
        k, ok = look(x); s = kinds[k]
        s[0] += 1; s[1] += times[x]; s[2 if ok else 4 if ok is None else 3] += 1; s[5] += knows(x); s[6] = s[6] or x
        read += knows(x) and ok is None
        if knows(x) and ok is False:
            bad += 1; print('told_check: the table knows it, and it does not hold: ' + x)
    print('rows\ttimes\thold\tdo not\tno check\tin the table\tkind\tone of them')
    for k, s in sorted(kinds.items(), key=lambda t: -t[1][0]): print('\t'.join(map(str, s[:6] + [k, s[6][:110]])))
    print('told_check: %d rows, %d in the table, %d of these do not hold, %d by their reason alone' % (len(rows), sum(map(knows, rows)), bad, read))
    return int(bad > 0)


if __name__ == '__main__': sys.exit(main(*sys.argv[1:]))
