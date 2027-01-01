"""Whose code each function of a rung's units is, read out of the build (bin/lib/k3.py's rung, at every build; plan/K3.md).

A unit's object is two parts joined: rustc's object of c2r's Rust, and gcc's of the unit's shim (the inline assembly, each statement or
whole function that holds one). Every function of both parts is looked for in vmlinux by its name and its bytes, the fields the link
fills aside. A function is then rustc's or gcc's by the part it came from. What is not in the image must be a weak function with a
strong definition elsewhere; anything else is an error. A jump of a static branch that objtool makes a nop at the link (a kernel
with IBT, Alpine's, has that step run on vmlinux.o alone) is still a jump in the part: the image must have the nop there. A function of the reference's object that is whole in the shim is C in this
image, and named.
"""
import os, re, subprocess

NOP = {0xeb: b'\x66\x90', 0xe9: b'\x0f\x1f\x44\0\0'}      # what objtool's jump_label step writes over a jump of 2 and of 5 bytes
FIELD = {'R_X86_64_64': 8, 'R_X86_64_PC64': 8}      # the other relocations here fill 4 bytes


def out(cmd): return subprocess.run(cmd, check=True, capture_output=True, text=True).stdout


class Elf:
    def __init__(self, path):
        self.path, self.bytes, self.secs, self.funcs, self.rel = path, open(path, 'rb').read(), {}, [], {}
        for l in out(['readelf', '-SW', path]).splitlines():
            m = re.match(r'\s*\[\s*(\d+)\]\s+(\S*)\s+([A-Z_]+)\s+([0-9a-f]{16})\s+([0-9a-f]+)\s+([0-9a-f]+)', l)
            if m: self.secs[int(m[1])] = (m[2], int(m[4], 16), int(m[5], 16), int(m[6], 16))
        for l in out(['readelf', '-sW', path]).splitlines():
            p = l.split()
            if len(p) == 8 and p[3] == 'FUNC' and p[6].isdigit() and int(p[2], 0): self.funcs.append((p[7], int(p[1], 16), int(p[2], 0), p[4], int(p[6])))

    def code(self, f):
        """The function's bytes."""
        _, at, n, _, s = f
        _, addr, off, _ = self.secs[s]
        return self.bytes[off + at - addr:off + at - addr + n]

    def fields(self):
        """{section: [(offset, bytes the link fills)]} of an object."""
        r, sec = {}, None
        names = {v[0]: k for k, v in self.secs.items()}
        for l in out(['readelf', '-rW', self.path]).splitlines():
            m = re.match(r"Relocation section '\.rela(\S+)'", l)
            if m: sec = names.get(m[1]); continue
            p = l.split()
            if len(p) > 2 and re.fullmatch(r'[0-9a-f]{16}', p[0]) and sec is not None: r.setdefault(sec, []).append((int(p[0], 16), FIELD.get(p[2], 4)))
        return r

    def nops(self):
        """{(section, offset): the bytes} of the jumps of an object that objtool's jump_label step is still to write over: an entry of
        __jump_table (code, target, key; 16 bytes) whose key's addend has the bit 2, as objtool reads it, and whose code is a jump yet."""
        r, sec, rel = {}, None, {}
        syms = [(int(p[1], 16), p[6]) for p in (l.split() for l in out(['readelf', '-sW', self.path]).splitlines()) if len(p) > 6 and re.fullmatch(r'\d+:', p[0])]
        for l in out(['readelf', '-rW', self.path]).splitlines():
            m = re.match(r"Relocation section '\.rela(\S+)'", l)
            if m: sec = m[1]; continue
            m = re.match(r'([0-9a-f]{16})\s+([0-9a-f]{8})[0-9a-f]{8} .* ([+-]) ([0-9a-f]+)$', l) if sec == '__jump_table' else None
            if m: rel[int(m[1], 16)] = (int(m[2], 16), int(m[4], 16) * (1 if m[3] == '+' else -1))
        for at, (sym, add) in rel.items():
            if at % 16 or not rel.get(at + 8, (0, 0))[1] & 2: continue
            v, s = syms[sym]
            _, addr, off, _ = self.secs[int(s)]
            n = NOP.get(self.bytes[off + v - addr + add])
            if n: r[int(s), v + add] = n
        return r


def origin(vmlinux, refobj, parts, pi, whole):
    """One unit: {'rustc': [...], 'gcc': [...], 'replaced': [...], 'whole': [...], 'bytes': (rustc's, gcc's)}. parts: {'rustc': object,
    'gcc': the shim's or None}; pi: Kbuild's prefix; whole: the functions c2r gave whole to the shim (the print's record)."""
    r = {'rustc': [], 'gcc': [], 'replaced': [], 'whole': [], 'bytes': {'rustc': 0, 'gcc': 0}}
    have = {re.sub(r'\..*', '', f[0]) for f in refobj.funcs}
    for who, o in parts.items():
        if not o: continue
        fields, nops = o.fields(), o.nops()
        for f in o.funcs:
            name, at, n, bind, s = f
            code, keep = bytearray(o.code(f)), bytearray(b'\1' * n)
            for a, w in fields.get(s, ()):
                for k in range(max(a, at), min(a + w, at + n)): keep[k - at] = 0
            for (t, a), b in nops.items():
                if t == s and at <= a < at + n: code[a - at:a - at + len(b)] = b
            same = lambda c: len(c) == n and all(not k or x == y for k, x, y in zip(keep, code, c))
            cand = vmlinux.named.get(pi + name, ())
            if any(same(vmlinux.code(c)) for c in cand):
                r[who].append(name); r['bytes'][who] += n
                # (gcc's parts and clones of a function, NAME.cold, NAME.part.0, are the function's: named once)
                m = re.fullmatch(r'(?:c2r_\w+?_[0-9a-f]{8}_)?(\w+)(?:\..*)?', name)
                if who == 'gcc' and m and m[1] in whole and m[1] in have and m[1] not in r['whole']: r['whole'].append(m[1])
            elif bind == 'WEAK' and cand: r['replaced'].append(name)
            else: raise SystemExit('k3 origin: %s of %s is not in the image with its bytes' % (name, o.path))
    return r


def image(path):
    v = Elf(path)
    v.named = {}
    for f in v.funcs: v.named.setdefault(f[0], []).append(f)
    return v
