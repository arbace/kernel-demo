#!/usr/bin/env python3
"""The executed set (K3-Q5; plan/K3.md): which functions and basic blocks of a kernel its boot runs.

  python3 -I bin/lib/k3_exec.py BUILD OUT [N]    N boots (default 3) of BUILD's bzImage under kdvmm -trace; OUT.tsv (a function a line), OUT.blocks (a block a line)

A block starts at a function's symbol, at a direct jump's target and after a jump, a conditional jump or a return (padding skipped).
A switch's jump table is not read: its targets follow a jump, so they are starts already. Not watched: a start within bytes the kernel
itself rewrites (.altinstructions, the static call sites and trampolines); the block's next instruction outside them is watched
instead, and a block with none is counted `unwatched`, never as not run. The runs are joined: a block one boot ran is run.
A function belongs to the unit (vmlinux.a's member) that defines it: a global by the unit's symbols, a local by the ELF FILE symbol it
follows. bin/run-k3 exec is the front.
"""
import bisect, collections, os, re, struct, subprocess, sys
REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TEXT = ('.text', '.init.text', '.exit.text')


def out(cmd):
    return subprocess.run(cmd, capture_output=True, text=True, check=True).stdout


def letters(unit): return re.sub('[-.]', '_', unit)


class Image:
    def __init__(self, build):
        self.elf = build + '/vmlinux.unstripped'
        if os.path.getsize(self.elf) > 1 << 28: self.elf = build + '/vmlinux'     # with debugging sections and relocations: the same addresses and symbols in half the size
        self.bytes = open(self.elf, 'rb').read()
        self.secs = {}
        for l in out(['readelf', '-SW', self.elf]).splitlines():
            m = re.match(r'\s*\[\s*\d+\]\s+(\S+)\s+(\S+)\s+([0-9a-f]{16})\s+([0-9a-f]+)\s+([0-9a-f]+)', l)
            if m: self.secs[m[1]] = (int(m[3], 16), int(m[4], 16), int(m[5], 16), m[2])
        self.members = [os.path.relpath(m, build) if m.startswith('/') else m for m in out(['ar', 't', build + '/vmlinux.a']).split()]
        self.symbols(build)

    def at(self, a, n):
        for v, o, s, t in self.secs.values():
            if t != 'NOBITS' and v and v <= a < v + s: return self.bytes[o + a - v:o + a - v + n]
        raise SystemExit('k3 exec: %x in no section' % a)

    def symbols(self, build):
        glob, loc = {}, {}
        for m in self.members:
            for l in out(['nm', '-S', os.path.join(build, m)]).splitlines():
                p = l.split()
                if p[-2] in 'tT' and len(p) == 4: loc.setdefault(m, set()).add((p[3], int(p[1], 16)))
                if p[-2] in 'TW' and len(p) > 2: glob.setdefault(p[-1], []).append((p[-2] != 'T', m))
        self.funcs, self.sym, files, tramp = {}, {}, [], set()
        for l in out(['readelf', '-sW', self.elf]).splitlines():
            p = l.split()
            if len(p) < 8 or not p[0][:-1].isdigit(): continue
            if p[3] == 'FILE': files.append((p[7], [])); continue
            a, name, size = int(p[1], 16), p[7], int(p[2], 0)
            self.sym[name] = a
            if not self.text(a): continue
            if name.startswith('__pfx_'): continue       # the padding before a function, which objtool names (CONFIG_PREFIX_SYMBOLS)
            if name.startswith('__SCT__'): tramp.add(a)
            # a function; or an assembler label that a unit (not the linker's script) makes global
            elif p[4] == 'LOCAL' and p[3] == 'FUNC': files[-1][1].append((name, size, a))
            elif p[4] != 'LOCAL' and name in glob: self.add(a, name, size, sorted(glob[name])[0][1])
        # (a crate's name has a _ for a unit's - and dot: dma-buf's own functions are dma_buf's in the FILE symbol)
        names, rust = [(re.sub(r'(\.pi)?\.o$', '', m), m) for m in self.members], {}
        for n, m in names: rust.setdefault(letters(n), m)
        rust.update(reversed(names))
        # a FILE symbol holds a base name alone: of the members of that name, the one that defines most of the locals after it
        for f, ls in files:
            stem = f.rsplit('.', 1)[0]
            c = [(len({(n, s) for n, s, _ in ls} & loc.get(m, set())), m) for m in self.members if re.sub(r'(\.pi)?\.o$', '', os.path.basename(m)) == stem]
            c.sort(reverse=True)
            unit = c[0][1] if c and c[0][0] and (len(c) == 1 or c[0][0] > c[1][0]) else None
            # a unit in Rust: rustc's object and the shim's name the whole unit in their FILE symbols
            r = re.match(r'([\w.-]+?)(?:\.[0-9a-f]+-cgu\.\d+|\.o\.shim\.c)$', f)
            if r: unit = rust.get(r[1].replace('__', '/')) or rust.get(letters(r[1].replace('__', '/')))
            for n, s, a in ls: self.add(a, n, s, unit)
        for a in tramp: self.funcs.pop(a, None)

    def add(self, a, name, size, unit):
        if a not in self.funcs or size > self.funcs[a][1]: self.funcs[a] = (name, size, unit)

    def text(self, a): return any(s in self.secs and self.secs[s][0] <= a < self.secs[s][0] + self.secs[s][2] for s in TEXT)

    def patched(self):
        """[start, end) of every run of text the kernel rewrites, sorted."""
        r = []
        v, o, s, _ = self.secs['.altinstructions']
        for i in range(0, s, 14):
            off, _, _, n, _ = struct.unpack_from('<iiIBB', self.bytes, o + i)
            r.append((v + i + off, v + i + off + n))
        a, z = self.sym.get('__start_static_call_sites'), self.sym.get('__stop_static_call_sites')
        for x in range(a or 0, z or 0, 8):
            t = x + struct.unpack('<i', self.at(x, 4))[0]
            r.append((t, t + 5))
        # Alpine's configuration (hardening, jump labels): the sites of return thunks, retpolines and call thunks, each a jump or a call; the ENDBR
        # of a function whose address nobody takes, which is sealed; a static key's jump or no-op
        for sec, n in ('.return_sites', 5), ('.retpoline_sites', 6), ('.call_sites', 5), ('.ibt_endbr_seal', 4), ('.smp_locks', 1):
            if sec not in self.secs: continue
            v, o, s, _ = self.secs[sec]
            for i in range(0, s, 4):
                t = v + i + struct.unpack_from('<i', self.bytes, o + i)[0]
                r.append((t, t + n))
        a, z = self.sym.get('__start___jump_table'), self.sym.get('__stop___jump_table')
        for x in range(a or 0, z or 0, 16):
            t = x + struct.unpack('<i', self.at(x, 4))[0]
            r.append((t, t + 5))
        return sorted(r)

    def blocks(self):
        """{start: (function's address, watched address or None)}"""
        ins, order = {}, []
        for l in out(['objdump', '-d', '--no-show-raw-insn'] + [x for s in TEXT if s in self.secs for x in ('-j', s)] + [self.elf]).splitlines():
            m = re.match(r'\s*([0-9a-f]+):\s+(.*)', l)
            if m: a = int(m[1], 16); ins[a] = m[2].split('#')[0].strip(); order.append(a)
        fa, marks = sorted(self.funcs), sorted({a for a in self.sym.values() if self.text(a)})
        def fn(a):
            i = bisect.bisect_right(fa, a) - 1
            f = fa[i]
            # an assembler function of no size ends at the next symbol (a static call's trampoline, whose bytes the kernel verifies)
            return f if i >= 0 and (a < f + self.funcs[f][1] or self.funcs[f][1] == 0 and bisect.bisect_right(marks, f) == bisect.bisect_right(marks, a)) else None
        pad = lambda t: re.match(r'(int3|nop|xchg\s+%ax,%ax|(data16 |cs )+nop)', t)
        start = {a for a in fa if a in ins}
        for i, a in enumerate(order):
            t = ins[a]
            m = re.match(r'(?:notrack |bnd )?(j\w+|ret\w*|loop\w*|iretq|sysretq)\b\s*(\S*)', t)
            if not m: continue
            if re.fullmatch(r'[0-9a-f]+', m[2] or 'x') and int(m[2], 16) in ins: start.add(int(m[2], 16))
            j = i + 1
            while j < len(order) and pad(ins[order[j]]): j += 1
            if j < len(order) and fn(order[j]) == fn(a): start.add(order[j])
        pat = self.patched()
        ps = [p[0] for p in pat]
        idx = {a: i for i, a in enumerate(order)}
        def hit(a):
            i = bisect.bisect_right(ps, a) - 1
            return any(pat[k][0] <= a < pat[k][1] for k in range(max(0, i - 6), i + 1))
        r = {}
        for a in start:
            f = fn(a)
            if f is None: continue
            i, w = idx[a], a
            while hit(w):
                stop = re.match(r'(j|ret|iret)', ins[w])
                i += 1
                w = order[i] if i < len(order) else None
                if stop or w is None or w in start: w = None; break
            r[a] = (f, w)
        return r


def main(build, dest, n, lines=(('console=ttyS0 ignore_loglevel', ()),)):
    im = Image(build)
    bl = im.blocks()
    lst = dest + '.list'
    watched = sorted({w for _, w in bl.values() if w})
    with open(lst, 'w') as f:
        f.write('%x\n' % im.sym['startup_64'])
        for a in watched: f.write('%x %s\n' % (a, im.at(a, 1).hex()))
    hits, lost, order = collections.Counter(), set(), []
    n *= len(lines)
    for k in range(1, n + 1):
        cmdline, more = lines[(k - 1) % len(lines)]
        h, t = '%s.%d.hits' % (dest, k), '%s.%d.txt' % (dest, k)
        with open(t, 'wb') as o:
            r = subprocess.run([REPO + '/bin/kdvmm', '-mem', '128', '-timeout', '60s', '-cmdline', cmdline, '-trace', lst, '-hits', h, *more, build + '/arch/x86/boot/bzImage'],
                               stdout=o, stderr=subprocess.PIPE, text=True)
        if r.returncode: raise SystemExit('k3 exec: boot %d: %s' % (k, r.stderr.strip()))
        L = open(h).read().split('\n')
        if L[-2] != 'end': raise SystemExit('k3 exec: boot %d: %s' % (k, r.stderr.strip()))
        hs = [int(x, 16) for x in L if re.fullmatch(r'[0-9a-f]{16}', x)]
        hits.update(hs); order = order or hs
        lost |= {int(x.split()[1], 16) for x in L if x.startswith('lost')}
        print('k3 exec: boot %d: %d of %d watched blocks run, %d lines, %s' % (k, len(hs), len(watched), open(t, 'rb').read().count(b'\n'), r.stderr.strip()[:140]))
    init = im.secs['.init.text']
    lost = {a for a in lost if not init[0] <= a < init[0] + init[2] and a not in hits}   # .init.text is freed, and used again
    first = {a: i for i, a in enumerate(order)}
    F = {f: dict(name=im.funcs[f][0], unit=im.funcs[f][2], blocks=0, run=0, unw=0, first=None) for f in im.funcs}
    for a, (f, w) in bl.items():
        e = F[f]
        e['blocks'] += 1
        if w is None or w in lost: e['unw'] += 1
        elif w in hits:
            e['run'] += 1
            if w in first: e['first'] = min(first[w], e['first'] if e['first'] is not None else 1 << 60)
    with open(dest + '.tsv', 'w') as f:
        for a in sorted(F): e = F[a]; f.write('%s\t%s\t%x\t%d\t%d\t%d\t%s\n' % (e['unit'], e['name'], a, e['blocks'], e['run'], e['unw'], '' if e['first'] is None else e['first']))
    with open(dest + '.blocks', 'w') as f:
        for a in sorted(bl):
            fa, w = bl[a]; e = F[fa]
            f.write('%s\t%s\t%x\t%s\n' % (e['unit'], e['name'], a - fa, '?' if w is None or w in lost else int(w in hits)))
    some = sum(1 for a in hits if hits[a] < n)
    print('k3 exec: %d functions, %d run; %d blocks, %d run, %d unwatched; %d blocks run in some boots only (%d command lines); %d lost; functions of no unit: %d' % (
        len(F), sum(e['run'] > 0 for e in F.values()), len(bl), sum(e['run'] for e in F.values()), sum(e['unw'] for e in F.values()), some, len(lines), len(lost), sum(e['unit'] is None for e in F.values())))


if __name__ == '__main__': main(sys.argv[1], sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 3)
