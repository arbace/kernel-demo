"""The tables that objtool makes of a linked x86-64 kernel's instructions, held against the instructions themselves: .return_sites, .retpoline_sites, .call_sites and .ibt_endbr_seal (a row is 4 bytes,
the distance from itself). bin/lib/rows.py compares the tables of single objects; these four exist in the linked kernel alone.

  image_rows.py VMLINUX             the counts, and what is wrong; status 1 if anything is
  image_rows.py --controls VMLINUX  the same with a fault planted into what was read, one at a time: each must be told

Wrong is: a return or an indirect call through the kernel's thunk that has no row; a row that names no such instruction; a return by a conditional jump (the kernel patches five bytes from the row's
place, a jump without a condition); a call outside .init.text without a row, but for static calls (tables of their own) and the calls that the return thunks themselves make; an indirect call by a
register or memory in a function that isn't assembly's (BARE); a function whose endbr is sealed though its address stands in data or in an instruction's operand (the kprobes' blacklist apart, which
calls nobody). Needs readelf and objdump, about a minute a kernel. Python's standard library alone; run with -I."""
import collections, re, struct, subprocess, sys

TABLES = '.return_sites', '.retpoline_sites', '.call_sites', '.ibt_endbr_seal'
SELF = {'srso_safe_ret', 'srso_alias_safe_ret'}
# assembly's and the thunks' own indirect jumps, the same names in gcc's kernel and the Rust's (2026-12-29, alp/a and alp-11h)
BARE = re.compile(r'__x86_indirect_|\.altinstr_replacement$|(exc_handler|vc_boot_ghcb|ibt_selftest|wakeup_long64|asm_acpi_mp_play_dead|__pi_sme_encrypt_execute|relocate_kernel|identity_mapped|pvh_start_xen|(common_)?startup_64)$')


def read(v):
    """(the tables' rows, {address: (operation, target, function, section)}, [(section, address, bytes)] of data, {address: instructions that name it}, the kprobes' blacklist's bounds)"""
    sec = {}
    for l in subprocess.run(['readelf', '-SW', v], capture_output=True, text=True, check=True).stdout.split('\n'):
        if m := re.match(r'\s*\[\s*\d+\]\s+(\S+)\s+PROGBITS\s+([0-9a-f]{16})\s+([0-9a-f]+)\s+([0-9a-f]+)\s+\S+\s+(\w*)', l): sec[m[1]] = [int(m[i], 16) for i in (2, 3, 4)] + [m[5]]
    f = open(v, 'rb'); T, data = {}, []
    def get(n): f.seek(sec[n][1]); return f.read(sec[n][2])
    for t in TABLES:
        if t not in sec or not sec[t][2] or sec[t][2] % 4: sys.exit('image_rows: %s: no %s, or no table of 4 bytes a row' % (v, t))
        T[t] = [sec[t][0] + 4 * i + x for i, (x,) in enumerate(struct.iter_unpack('<i', get(t)))]
    for n, x in sec.items():
        if 'A' in x[3] and ('X' not in x[3] or n == '.data') and n not in TABLES: data.append((n, x[0], get(n)))
    black = [0, 0]
    for l in subprocess.run(['nm', v], capture_output=True, text=True, check=True).stdout.split('\n'):
        for i, n in enumerate(('__start_kprobe_blacklist', '__stop_kprobe_blacklist')):
            if l.endswith(' ' + n): black[i] = int(l.split()[0], 16)
    I, names, fn, cur = {}, collections.defaultdict(list), None, None
    p = subprocess.Popen(['objdump', '-d', '-w', '--no-show-raw-insn', v], stdout=subprocess.PIPE, text=True, bufsize=1 << 20)
    for l in p.stdout:
        if m := re.match(r'[0-9a-f]{16} <(.*)>:$', l): fn = m[1]; continue
        if l.startswith('Disassembly of section '): cur = l.split()[-1].rstrip(':'); continue
        q = l.split('\t')
        if len(q) < 2 or not q[0].strip(): continue
        a = int(q[0].strip().rstrip(':'), 16); x = re.sub(r'^(?:(?:cs|ds|es|bnd|notrack) )+', '', q[1].strip()).split(None, 1)
        if not x: continue
        m, r = x[0], x[1] if len(x) > 1 else ''
        if m == 'endbr64' or m[:3] == 'ret': I[a] = ('endbr' if m[0] == 'e' else 'ret', '', fn, cur)
        elif m[0] == 'j' or m == 'call':
            if r[:1] == '*': I[a] = ('*', r, fn, cur)
            elif (g := re.search(r'<(?:__pi_)?([^>+]+)>$', r.strip())) and (m == 'call' or g[1].startswith(('__x86_return_thunk', '__x86_indirect_', '__return_clear_'))): I[a] = (m, g[1], fn, cur)
        else:
            for y in re.findall(r'0x([0-9a-f]{16})\b|# ([0-9a-f]{16})\b', r): names[int(y[0] or y[1], 16)].append(a)
    if p.wait(): sys.exit('image_rows: objdump fails')
    return T, I, data, names, black


def table(i):
    """The table that an instruction's row stands in"""
    m, t = i[:2]
    return '.return_sites' if t == '__x86_return_thunk' else '.retpoline_sites' if t.startswith('__x86_indirect_') and m != '*' else '.call_sites' if m == 'call' else '.ibt_endbr_seal' if m == 'endbr' else None


def wrong(T, I, data, names, black):
    """([what is wrong, a line each], the counts)"""
    out, n, S = [], collections.Counter(), {t: set(x) for t, x in T.items()}
    for t, x in T.items():
        n[t] = len(x)
        if len(x) != len(S[t]): out.append('%s: a row twice: %d' % (t, len(x) - len(S[t])))
        for a in x:
            if a not in I or table(I[a]) != t: out.append('%s: a row names %x: %s' % (t, a, ' '.join(I[a]) if a in I else 'no such instruction'))
    for a, i in I.items():
        m, t, f, s = i; k = table(i)
        if k in ('.return_sites', '.retpoline_sites') and a not in S[k]: out.append('%s: no row for %x: %s' % (k, a, ' '.join(i)))
        if k == '.return_sites' and m != 'jmp': out.append('a return by a jump with a condition: %x: %s' % (a, ' '.join(i)))
        if k == '.call_sites' and a not in S[k]:
            if s == '.init.text': n['calls without a row in .init.text'] += 1
            elif t.startswith('__SCT__'): n['static calls'] += 1
            elif t not in SELF: out.append('.call_sites: no row for %x: %s' % (a, ' '.join(i)))
        if k == '.ibt_endbr_seal' and a not in S[k]: n['endbr that stay'] += 1
        if m == '*' and 'pv_ops' in t: n['calls through pv_ops'] += 1
        elif m == '*' and not BARE.match(f) and s != '.data': out.append('an indirect call or jump without a thunk: %x: %s' % (a, ' '.join(i)))
        if m == 'ret': n['returns without a thunk, assembly\'s and the thunks\' own'] += 1
        if t.startswith('__return_clear_'): n['returns by a piece'] += 1
    E, held = S['.ibt_endbr_seal'], collections.Counter()
    for s, at, b in data:
        for o in 0, 4:
            for k, (x,) in enumerate(struct.iter_unpack('<Q', b[o:len(b) - (len(b) - o) % 8])):
                if x in E:
                    if black[0] <= at + o + 8 * k < black[1]: n['sealed, in the kprobes\' blacklist'] += 1
                    else: out.append('sealed, and its address stands in %s at %x: %s' % (s, at + o + 8 * k, I[x][2]))
    for x in E & set(names): out.append('sealed, and its address is an operand at %x: %s' % (names[x][0], I[x][2] if x in I else '%x' % x))
    return out, n


def main(a):
    if len(a) == 1 and a[0][:2] != '--':
        out, n = wrong(*read(a[0]))
        for k, v in n.items(): print('%7d %s' % (v, k))
        for l in out[:50]: print('WRONG', l)
        print('image_rows: %d wrong' % len(out)); return 1 if out else 0
    if len(a) != 2 or a[0] != '--controls': sys.exit(__doc__)
    T, I, data, names, black = R = read(a[1]); bad = 0; before = set(wrong(*R)[0])
    def say(what, need, *r):
        nonlocal bad
        new = [l for l in wrong(*r)[0] if l not in before]; ok = len(new) == 1 and need in new[0]; bad += not ok; print('%s: %s: %s' % ('ok' if ok else 'WRONG', what, new[:2]))
    for t in TABLES[:3]: say(t + ': a row taken out', t + ': no row for', {**T, t: T[t][1:]}, I, data, names, black)
    for t in TABLES: say(t + ': a row more, beside its instruction', t + ': a row names', {**T, t: T[t] + [T[t][0] + 1]}, I, data, names, black)
    r = T['.return_sites'][0]; say('a return by a jump with a condition', 'with a condition', T, {**I, r: ('je',) + I[r][1:]}, data, names, black)
    e = T['.ibt_endbr_seal'][0]; say('the address of a sealed function in data', 'its address stands in', T, I, data + [('.planted', 8, struct.pack('<Q', e))], names, black)
    say('the address of a sealed function in an instruction', 'is an operand', T, I, data, {**names, e: [r]}, black)
    c = T['.retpoline_sites'][0]; say('an indirect call without a thunk', 'without a thunk', {**T, '.retpoline_sites': T['.retpoline_sites'][1:]}, {**I, c: ('*', '*%rax', I[c][2], I[c][3])}, data, names, black)
    return 1 if bad else 0


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
