#!/usr/bin/env python3
"""judge_programs.py A B | --controls: what a program of ours printed as process 1, on C's kernel (A) and on another (B), line by line.
Three things differ between two starts of the C kernel itself, each read in its source, and only these pass:
- the checksum of the answer to a ping of one hop (the message IP_CHECKSUM, 0/23, in the line `one hop:`). It is a sum of 32 bits over the ping's own IP header, whose identification is drawn at random
  (net/ipv4/route.c, __ip_select_ident) and cancels out against that header's checksum: folded to 16 bits the sum is the same in each start. The folded sums are compared;
- the order of the rows of /proc/net/raw6: a raw socket's place is a hash with a number drawn for each network namespace (net/core/net_namespace.c, hash_mix). The rows are compared, not their order;
- `** N printk messages dropped **`, a line the kernel puts anywhere, into the middle of one of ours too, when the console is behind its log. They are taken out and counted; the counts are told, not compared."""
import re, sys

LOST = re.compile(r'\*\* \d+ printk messages dropped \*\*\r?\n')
SUM = re.compile(r'(?<=; 0/23 4 )([0-9a-f]{4})([0-9a-f]{4})(?=;)')


def fold(m):
    x = sum(int.from_bytes(bytes.fromhex(p), 'little') for p in m.groups())
    while x >> 16: x = (x & 0xffff) + (x >> 16)
    return 'folded %04x' % x


def lines(t):
    t, lost = LOST.subn('', t); out, rows = [], None
    for l in t.replace('\r', '').split('\n'):
        if rows is not None and not l.startswith('   '): out += sorted(rows); rows = None      # (its header has four blanks and `sl`: sorted with the rows, on both sides)
        if rows is not None: rows.append(l); continue
        if l == '/proc/net/raw6': rows = []
        out.append(SUM.sub(fold, l) if l.startswith('one hop: ') else l)
    return out + sorted(rows or []), lost


def judge(a, b):
    """The places that differ, and the two counts of lines the kernel lost."""
    (x, n), (y, m) = lines(a), lines(b)
    d = [(i + 1, p, q) for i, (p, q) in enumerate(zip(x, y)) if p != q]
    if len(x) != len(y): d.append((min(len(x), len(y)) + 1, '%d lines' % len(x), '%d lines' % len(y)))
    return d, n, m


def controls():
    base = ('init: begins\none hop: 16 flags 0x2000; 1/29 16; 0/23 4 7ad68529; 0/11 32 71\nanswered: 8; 0/23 4 7ad68529; 0/11 3\n/proc/net/raw6\n    sl  local\n   00:00FD 7\n   00:003A 7\n'
            '/proc/net/udp6\n    sl  local\n   01:0001 7\n   01:0002 7\nlong lines: 6000 1\ninit: ends\n')
    r = lambda a, b: base.replace(a, b, 1)
    rows = [('another identification', r('7ad68529; 0/11 32', 'be1441eb; 0/11 32'), 0), ('raw6 in another order', r('   00:00FD 7\n   00:003A 7', '   00:003A 7\n   00:00FD 7'), 0),
            ('the kernel lost messages in our line', r('6000 1\n', '6000 1** 25 printk messages dropped **\n\n'), 0), ('and on a line of their own', r('long', '** 3 printk messages dropped **\nlong'), 0),
            ('a payload with another byte', r('7ad68529; 0/11 32', '7ad68629; 0/11 32'), 1), ("another message's checksum", base.replace('answered: 8; 0/23 4 7ad68529', 'answered: 8; 0/23 4 be1441eb'), 1),
            ('a row less in raw6', r('   00:003A 7\n', ''), 1), ('another row in raw6', r('00:003A 7', '00:003A 8'), 1), ('udp6 in another order', r('   01:0001 7\n   01:0002 7', '   01:0002 7\n   01:0001 7'), 1),
            ('a line of ours less', r('long lines: 6000 1\n', ''), 1), ('a copy to a user refused by the kernel', r('long', 'usercopy: Kernel memory exposure attempt detected from process stack (offset 0, size 4)!\nlong'), 1),
            ('and one from a user, within our line', r('6000 1\n', '6000 1usercopy: Kernel memory overwrite attempt detected to process stack (offset 0, size 4)!\n\n'), 1)]
    bad = 0
    for w, t, want in rows:
        got = bool(judge(base, t)[0]); bad += got != bool(want); print('judge-programs: %s: %s: %s' % ('ok' if got == bool(want) else 'WRONG', w, 'refused' if got else 'passes'))
    return 1 if bad else 0


if __name__ == '__main__':
    if sys.argv[1:] == ['--controls']: sys.exit(controls())
    d, n, m = judge(*(open(f, errors='replace').read() for f in sys.argv[1:3]))
    for i, p, q in d[:20]: print('line %d\n< %s\n> %s' % (i, p[:200], q[:200]))
    print('judge-programs: %s: %d places differ; messages the kernel dropped: %d and %d lines' % ('NOT THE SAME' if d else 'the same', len(d), n, m)); sys.exit(1 if d else 0)
