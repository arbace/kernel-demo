# things.py: what the kernel keeps for a program beside judging it: links, control groups, what a descriptor's file says, maps printed through their types, lists and trees, relocations, iterators. Read by programs.py. Ours.
def path(name, cmd, p, rest, **k): raw(name, cmd, attr(0, S, *rest), page=p.encode() + b'\0' * 64, **k)
def text_of(name, p): rec(3, name, data=p.encode() + b'\0')
def said_by(name, fd): rec(3, name, attach=fd)
def opened(name, p, fd, how=0): rec(4, name, data=p.encode() + b'\0', flags=how, keep=fd)
def pages(name, fd, size, rights): rec(5, name, type=fd, flags=size, attach=rights)
def of_fd(fd): text_of('of %d' % fd, '/proc/self/fdinfo/%d' % fd); raw('info of %d' % fd, 15, attr(fd, 256, 0, S))
def keep(p, fd): p.k['run'] = fd; prog(p); return fd
Q = lambda fd, t, fl=0, n=16: raw('query %d' % t, 16, attr(fd, t, fl, 0, 0, S, n, 0, 0x100, S, 0x200, S, 0x300, S, 0, 0))

part('links')
opened('the group', '/sys/fs/cgroup/a', 250); opened('the group in it', '/sys/fs/cgroup/a/b', 251)
for i in range(6): keep(Prog('packets of a group %d' % i, 8).ret(1 if i != 3 else 0), 180 + i)
keep(Prog('others', 9, attach=2).ret(1), 186); keep(Prog('no group', 1).ret(1), 187)
for i in range(max(40, N // 3)):
    g = R.choice([250, 250, 251]); t = R.choice([0, 0, 0, 1, 2]); f = R.choice([180, 181, 182, 183, 184, 185, 186, 187]); fl = R.choice([0, 0, 1, 2, 2, 2, 2, 4, 6, 6, 10, 18, 34, 64, 66])
    k = R.randrange(10)
    if k < 6: raw('put in %d' % fl, 8, attr(g, f, t, fl, R.choice([0, 180, 181]) if fl & 4 else 0, R.choice([0, 180, 182]) if fl & 0x38 else 0))
    elif k < 9: raw('taken from', 9, attr(g, f if k < 8 else 0, t, 0))
    else: raw('bound %d' % f, 35, attr(f, R.choice([100, 101, 120, 9]), 0))
    if i % 2: Q(g, t, i & 1); Q(251, t, 1, R.choice([0, 1, 2, 16]))
for i, (f, g, t, fl) in enumerate([(180, 250, 0, 0), (181, 250, 0, 0), (182, 251, 0, 0), (183, 251, 1, 0), (186, 250, 2, 0), (187, 250, 0, 0), (180, 250, 0, 7), (180, 9, 0, 0), (180, 250, 40, 0)]): raw('link %d' % i, 28, attr(f, g, t, fl, 0, 0, 0, 0), keep=200 + i, only=1)
for i in range(5): of_fd(200 + i)
for f in (184, 186, 9): raw('another program', 29, attr(200, f, 0, 0)); raw('another if', 29, attr(201, f, 4, 181)); raw('another if not', 29, attr(201, f, 4, 185)); Q(250, 0)
raw('a link by number', 30, attr(1), only=1); [raw('next link', 31, attr(i, 0, 0)) for i in range(0, 8)]; [raw('next of %d' % c, c, attr(i, 0, 0)) for c in (11, 12, 23) for i in (0, 1, 30, 1 << 30)]
for c in (13, 14, 19): [raw('by number %d' % c, c, attr(i, 0, 0), only=1) for i in (0, 1, 2, 5, 1 << 30)]
raw('parted', 34, attr(200)); of_fd(200); raw('parted twice', 34, attr(200)); raw('parted, no link', 34, attr(180)); Q(250, 0); path('kept by name', 6, '/sys/fs/bpf/link', (201, 0)); path('by its name', 7, '/sys/fs/bpf/link', (0, 0), keep=209, only=1); of_fd(209)
for i, (t, at, n) in enumerate([(17, 0, 'sched_switch'), (17, 0, 'sys_enter'), (24, 0, 'sched_process_exit'), (17, 0, 'no_such'), (17, 0, '')]):
    keep(Prog('raw point %d' % i, t).ld('r0', 'r1', 0).ret(0), 190 + i); raw('entered %d' % i, 17, attr(0, S, 190 + i, 0, 77, 0), page=n.encode() + b'\0', keep=210 + i, only=1)
    if i < 3: of_fd(210 + i); raw('whose', 20, attr(0x7e57b1d0, 210 + i, 0, 64, 0, S)); raw('whose, short', 20, attr(0x7e57b1d0, 210 + i, 0, 4, 0, S))
raw('whose, no such', 20, attr(0x7e57b1d0, 180, 0, 64, 0, S)); raw('whose, no process', 20, attr(1 << 29, 210, 0, 64, 0, S))
raw('counted', 32, attr(0), keep=215, only=1); raw('counted by', 32, attr(1), only=1); of_fd(180)
for i, n in enumerate(['bpf_map', 'bpf_prog', 'bpf_link', 'task', 'bpf_map_elem', 'ksym']):
    p = Prog('steps of %s' % n, 26, attach=28); p.rels.append((0xffff, 12, 'bpf_iter_' + n)); p.st('r10', -8, 0).mov('r6', 'r1').ld('r7', 'r1', 0)
    p.map('r1', 125).ld('r1', 'r6', 0).ld('r1', 'r1', 0).mov('r2', 'r10').alu('add', 'r2', -8).mov('r3', 8).call(127).ret(0); keep(p, 196 + i % 4)
    raw('link of steps', 28, attr(196 + i % 4, 0, 28, 0, 0x400 if i == 4 else 0, S if i == 4 else 0, 4 if i == 4 else 0, 0), keep=220 + i, only=1, page=b'\0' * 1024 + struct.pack('<I', 101)); of_fd(220 + i)
    raw('steps', 33, attr(220 + i, 0), keep=230 + i, only=1); n in ('bpf_map', 'bpf_map_elem') and said_by('walked', 230 + i)

# maps printed through their types
part('printed')
T = Types(); I32 = T.int('int', 4, 1); U8 = T.int('u8', 1); U16 = T.int('u16', 2); W32 = T.int('u32', 4); W64 = T.int('u64', 8); S64 = T.int('s64', 8, 1); BOOL = T.int('bool', 1, 4); CH = T.int('char', 1, 2); I128 = T.int('i128', 16, 1); U128 = T.int('u128', 16); FL = T.float('float', 4); DB = T.float('double', 8)
E32 = T.enum('colour', [('RED', 0), ('GREEN', 1), ('BLUE', 2), ('NONE', -1)], flag=1); E64 = T.enum64('large', [('LA', 5), ('LB', 1 << 40 | 3)]); E8 = T.enum('tiny', [('T0', 0), ('T1', 1)], 1); TD = T.of(8, W64, 'number'); VO = T.of(9, W32); CO = T.of(10, VO); PT = T.ptr(I32); A3 = T.array(W32, I32, 3); AC = T.array(CH, I32, 8); A0 = T.array(W32, I32, 0); AA = T.array(A3, I32, 2)
IN = T.struct('inner', 8, [('a', U16, 0), ('b', U8, 16), ('c', W32, 32)]); UN = T.struct('either', 8, [('w', W64, 0), ('d', IN, 0), ('h', U16, 0)], kind=5); BF = T.struct('bits', 8, [('x', W32, 3 << 24 | 0), ('y', W32, 7 << 24 | 3), ('z', I32, 11 << 24 | 10), ('e', E32, 2 << 24 | 21), ('q', W64, 33 << 24 | 23)], flag=1)
AN = T.struct('', 8, [('n1', W32, 0), ('n2', W32, 32)]); FW = T.fwd('unknown'); PF = T.ptr(FW); PTF = T.ptr(T.proto(I32, [('a', I32)])); EMPTY = T.struct('empty', 0, []); BO = T.struct('odd_bits', 12, [('p', T.int('u5', 4, 0, 5, 3), 0), ('r', T.int('s4', 4, 1, 4), 32), ('t', T.int('b1', 4, 4, 1), 64)])
KEYS = T.struct('key', 8, [('a', W32, 0), ('b', U16, 32), ('c', U16, 48)]); ALL = T.struct('everything', 136, [('i', I32, 0), ('e', E32, 32), ('l', E64, 64), ('p', PT, 128), ('s', AC, 192), ('m', AA, 256), ('u', UN, 448), ('b', BF, 512), ('', AN, 576), ('o', BOOL, 640), ('t', E8, 648), ('h', U16, 656), ('v', CO, 672), ('n', TD, 704), ('g', PTF, 768), ('f', FL, 832), ('k', PF, 896), ('w', I128, 960)]); SECV = T.var('counted', W64); SECB = T.var('named', IN, 0); SEC = T.sec('.data', 16, [(SECV, 0, 8), (SECB, 8, 8)])
rec(1, 'types', data=T.bytes(), keep=161)
PV = [('int', I32, 4), ('u8', U8, 1), ('s64', S64, 8), ('bool', BOOL, 1), ('char', CH, 1), ('i128', I128, 16), ('u128', U128, 16), ('enum', E32, 4), ('enum64', E64, 8), ('enum1', E8, 1), ('typedef', TD, 8), ('const', CO, 4), ('ptr', PT, 8), ('array', A3, 12), ('text', AC, 8), ('of arrays', AA, 24), ('inner', IN, 8), ('union', UN, 8), ('bits', BF, 8), ('odd', BO, 12), ('all', ALL, 136), ('section', SEC, 16), ('float', FL, 4), ('double', DB, 8), ('wrong size', IN, 12), ('proto', PTF - 1, 8), ('empty', EMPTY, 0), ('forward', FW, 8)]
for i, (n, t, z) in enumerate(PV * 2):
    ty = 2 if i < len(PV) else R.choice([1, 5, 6, 9, 11, 10]); kt, ks = (W32 if t == SEC else I32, 4) if ty == 2 else R.choice([(KEYS, 8), (E32, 4), (W64, 8), (BF, 8)]); vals = R.randbytes(1024) if i % 3 else bytes(range(1, 256)) * 4
    raw('map %s' % n, 0, attr(ty, ks, z, 1 if t == SEC else 3, R.choice([0, 1]) if ty == 11 else 64 if ty in (1, 5, 9, 10) else 0, 0, 0, 0, 0, 0, 0, 0, 161, 0 if t == SEC else kt, t), keep=162, only=1)
    for k in range(3): raw('put', 2, attr(162, 0, 0, S, 256, S, 0, 0), page=(struct.pack('<IHH', k, k * 7, 9) if ks == 8 else struct.pack('<I', k)).ljust(256, b'\0') + vals[k * 100:k * 100 + 512])
    path('kept', 6, '/sys/fs/bpf/m%d' % i, (162, 0)); text_of('read', '/sys/fs/bpf/m%d' % i)
of_fd(161); of_fd(162); of_fd(100); of_fd(105); path('no place', 6, '/sys/fs/bpf/no/such', (162, 0)); path('no name', 7, '/sys/fs/bpf/none', (0, 0)); path('read only', 7, '/sys/fs/bpf/m2', (0, 8), keep=163, only=1); of_fd(163)
raw('may be mapped', 0, attr(2, 4, 8, 512, 1024), keep=164, only=1); raw('may not', 0, attr(2, 4, 8, 512, 0), keep=165, only=1); raw('one page more', 0, attr(2, 4, 8, 513, 1024 | 128), keep=166, only=1)
for fd in (164, 165, 166, 163, 105, 161): [pages('pages %d %d' % (fd, r), fd, z, r) for z, r in ((4096, 3), (4096, 1), (8192, 3), (12288, 1))]
raw('frozen', 22, attr(164)); pages('frozen', 164, 4096, 3); pages('frozen', 164, 4096, 1)
# types of the kernel's own, printed by the helper into a value; and texts by a form
raw('large', 0, attr(2, 4, 16384, 1), keep=167, only=1); raw('zeroes', 0, attr(2, 4, 16384, 1), keep=168, only=1); raw('put', 2, attr(167, 0, 0, S, 256, S, 0, 0), page=bytes(256) + bytes(i * 37 & 255 for i in range(16384)))
raw('forms', 0, attr(2, 4, 64, 1, 128), keep=169, only=1); FORMS = ['%d %u %x', '%lld %llu %llx', '%c%c %s', '%5d|%-9x|%04x', '%hd %hhu %li', '%%', '%q', '%d %d %d %d', '%pI4 %pI6 %d', '%', 'none', '%s', '%.3d', '%1', '%zu', '\x80']
for i, n in enumerate(['list_head', 'bpf_insn', 'iphdr', 'timespec64', 'sk_buff', 'task_struct', 'net_device', 'bpf_prog', 'page', 'sock', 'inode', 'pt_regs', 'user_pt_regs', 'tcp_sock', 'bpf_reg_state', 'cpumask', 'file', 'cred', 'bpf_map']):
    for fl in (4, 5, 6, 12, 15):                                           # a pointer always as it is: its hash is another one at every boot
        for m in (167, 168):
            p = Prog('%s %d' % (n, fl), 3); z = p.label(); p.mapval('r1', m, 0).st('r10', -24, 'r1').rels.append((len(p.ins), 4, n)); p.mov('r6', 0).st('r10', -16, 'r6', 4).st('r10', -12, 0, 4).mapval('r1', 167, 8192).mov('r2', 8000).mov('r3', 'r10').alu('add', 'r3', -24).mov('r4', 16).mov('r5', fl).call(149).mov('r6', 'r0').mapval('r1', 167, 8192).mov('r2', 0).mov('r7', 0)
            l = p.label(); p.at(l).ld('r3', 'r1', 0).alu('mul', 'r2', 31).alu('add', 'r2', 'r3').alu('add', 'r1', 8).alu('add', 'r7', 1).j('lt', 'r7', 1000, l).alu('xor', 'r6', 'r2').mov('r0', 'r6').exit(); prog(p)
            if fl == 12: raw('its text', 1, attr(167, 0, 0, S, 256, S, 0, 0), page=bytes(16))
for i, f in enumerate(FORMS):
    raw('forms %d' % i, 0, attr(2, 4, 64, 1, 128), keep=169, only=1); raw('put', 2, attr(169, 0, 0, S, 256, S, 0, 0), page=bytes(256) + f.encode('latin1').ljust(64, b'\0'))
    for froz in (0, 1):
        froz and raw('frozen', 22, attr(169))
        for n in (0, 8, 24, 32): p = Prog('form %d %d' % (i, n), 3); [p.st('r10', -8 * j, 0x41 + j * 77777) for j in range(1, 5)]; p.mapval('r1', 167, 0).mov('r2', 60).mapval('r3', 169, 0).mov('r4', 'r10').alu('add', 'r4', -32).mov('r5', n).call(165).mov('r6', 'r0').mapval('r1', 167, 0).ld('r0', 'r1', 0).ld('r2', 'r1', 8).alu('xor', 'r0', 'r2').alu('add', 'r0', 'r6').exit(); prog(p)

# programs that may call bpf(2) themselves
part('system calls')
def text_on(p, at, w): b = w.encode() + b'\0'; b += bytes(-len(b) % 8); [p.big('r1', struct.unpack_from('<q', b, i)[0]).st('r10', at + i, 'r1') for i in range(0, len(b), 8)]; return len(w) + 1
for i, (w, fl) in enumerate([('bpf_map_lookup_elem', 0), ('no_such_symbol', 0), ('vfs_read', 0), ('vfs_read', 1), ('bpf_map_put', 0)]):
    p = Prog('symbol %s' % w, 31, flags=16); n = text_on(p, -64, w); p.st('r10', -8, 0).mov('r1', 'r10').alu('add', 'r1', -64).mov('r2', n).mov('r3', fl).mov('r4', 'r10').alu('add', 'r4', -8).call(179).exit(); prog(p)
for w, k in (('task_struct', 4), ('int', 1), ('sk_buff', 5), ('no_such', 4)): p = Prog('type %s' % w, 31, flags=16); n = text_on(p, -64, w); p.mov('r1', 'r10').alu('add', 'r1', -64).mov('r2', n).mov('r3', k).mov('r4', 0).call(167).exit(); prog(p)
for c, a in ((0, (2, 4, 8, 4)), (0, (99, 4, 8, 4)), (12, (0, 0, 0)), (22, (100,)), (5, (1, 2)), (15, (100, 0))): p = Prog('call %d' % c, 31, flags=16); [p.st('r10', -64 + 4 * j, a[j] if j < len(a) else 0, 4) for j in range(16)]; l = p.label(); p.mov('r1', c).mov('r2', 'r10').alu('add', 'r2', -64).mov('r3', 64).call(166).j('sle', 'r0', 0, l).mov('r1', 'r0').call(168).alu('add', 'r0', 500).at(l).exit(); prog(p)
for sz in (8, 64, 72): p = Prog('its context %d' % sz, 31, flags=16); p.ld('r2', 'r1', sz - 8).st('r1', 0, 'r2').ret(9); prog(p)

# lists, trees, counted things: types of the program's own with the kernel's in them
def graph(R, i):
    G = Types(); I = G.int('int', 4, 1); L8 = G.int('u64', 8); L4 = G.int('u32', 4); o = lambda n: G.array(L8, I, n)
    LK = G.struct('bpf_spin_lock', 4, [('val', L4, 0)]); LH = G.struct('bpf_list_head', 16, [('__opaque', o(2), 0)]); LN = G.struct('bpf_list_node', 24, [('__opaque', o(3), 0)]); RR = G.struct('bpf_rb_root', 16, [('__opaque', o(2), 0)]); RN = G.struct('bpf_rb_node', 32, [('__opaque', o(4), 0)]); RC = G.struct('bpf_refcount', 4, [('__opaque', G.array(L4, I, 1), 0)])
    N1 = G.struct('node_data', 80, [('x', L8, 0), ('l', LN, 64), ('r', RN, 256), ('c', RC, 512), ('y', L4, 544), ('z', L8, 576)]); V = G.struct('holds', 40, [('k', LK, 0), ('n', L4, 32), ('h', LH, 64), ('t', RR, 192)])
    s = [['contains:node_data:l', V, 2], ['contains:node_data:r', V, 3]]; bad = R.randrange(12) if i else 99
    if bad < 6: s[R.randrange(2)][0] = R.choice(['contains:node_data:r', 'contains:node_data:l', 'contains:node_data:x', 'contains:none:l', 'contains:', 'contains:node_data', 'contain:node_data:l'])
    if bad == 6: s.pop()
    if bad == 7: s[0][2] = 1
    if bad == 8: G.struct('holds_twice', 48, [('k', LK, 0), ('h', LH, 64), ('l', LN, 192)])
    [G.tag(*x) for x in s]; NP = G.ptr(RN); MN = G.func('main', G.proto(I, [('c', G.ptr(0))])); LS = G.func('less', G.proto(I, [('a', NP), ('b', NP)])); return G, N1, V, MN, LS
part('lists and trees')
for i in range(max(14, N // 20)):
    G, N1, V, MN, LS = graph(R, i); rec(1, 'graph types %d' % i, data=G.bytes(), keep=170); raw('holds', 0, attr(2, 4, 40, 1, 0, 0, 0, 0, 0, 0, 0, 0, 170, 1, V), keep=171, only=1)
    B2 = []
    for imp in ('_impl', ''):
        def new(p, z): p.big('r1', N1).mov('r2', 0).kfunc('bpf_obj_new' + imp).j('eq', 'r0', 0, z); return p
        def lock(p): return p.mapval('r1', 171, 0).call(93)
        def free(p): return p.mapval('r1', 171, 0).call(94)
        def drop(p, r): return p.mov('r1', r).mov('r2', 0).kfunc('bpf_obj_drop' + imp)
        P = lambda n, *f: B2.append(Prog(n + imp, 3, btf=170)) or B2[-1]
        p = P('new and gone'); z = p.label(); new(p, z).mov('r6', 'r0').st('r6', 0, 7).ld('r7', 'r6', 72); drop(p, 'r6').mov('r0', 'r7').exit().at(z).ret(1)
        for w in ('front', 'back'):
            p = P('in a list, ' + w); z = p.label(); e = p.label(); new(p, z).mov('r6', 'r0').st('r6', 0, 41); lock(p).mapval('r1', 171, 8).mov('r2', 'r6').alu('add', 'r2', 8).mov('r3', 0).mov('r4', 0).kfunc('bpf_list_push_%s%s' % (w, imp)); p.mapval('r1', 171, 8).kfunc('bpf_list_pop_front').mov('r7', 'r0'); free(p).j('eq', 'r7', 0, e).alu('add', 'r7', -8).ld('r8', 'r7', 0); drop(p, 'r7').mov('r0', 'r8').exit().at(e).ret(2).at(z).ret(1)
        p = P('in a tree'); z = p.label(); e = p.label(); f = 'f'; new(p, z).mov('r6', 'r0').st('r6', 0, 5); lock(p).mapval('r1', 171, 24).mov('r2', 'r6').alu('add', 'r2', 32).fnptr('r3', f).mov('r4', 0).mov('r5', 0).kfunc('bpf_rbtree_add' + imp); p.mapval('r1', 171, 24).kfunc('bpf_rbtree_first').j('eq', 'r0', 0, e).mapval('r1', 171, 24).mov('r2', 'r0').kfunc('bpf_rbtree_remove').mov('r7', 'r0'); free(p); q = p.label(); p.j('eq', 'r7', 0, q).alu('add', 'r7', -32).ld('r8', 'r7', 0); drop(p, 'r7').mov('r0', 'r8').exit().at(q).ret(3).at(e); free(p).ret(2).at(z).ret(1).at(f).ld('r1', 'r1', -32).ld('r2', 'r2', -32).mov('r0', 1); q = p.label(); p.j('lt', 'r1', 'r2', q).mov('r0', 0).at(q).exit(); p.funcs = [(0, MN), ('f', LS)]
        p = P('counted'); z = p.label(); e = p.label(); new(p, z).mov('r6', 'r0').mov('r1', 'r6').mov('r2', 0).kfunc('bpf_refcount_acquire' + imp).mov('r7', 'r0'); drop(p, 'r6').j('eq', 'r7', 0, e); drop(p, 'r7').ret(4).at(e).ret(5).at(z).ret(1)
    for p in B2 if i < 3 else R.sample(B2, 3):
        if not p.funcs: p.funcs = [(0, MN)]
        p.done(); prog(p)
        for _ in range(12 if i < 2 else 2): q, w = wrong(p, R); prog(q, '%s %s' % (p.name[:14], w))

# relocations: the program's own small pictures of the kernel's types
part('relocations')
C = Types(); I = C.int('int', 4, 1); U = C.int('unsigned int', 4); UL = C.int('long unsigned int', 8); CC = C.int('char', 1); VP = C.ptr(0); acc = {}
def small(n, m, z=64, kind=4): return C.struct(n, z, m, kind=kind)
LHF = C.fwd('list_head'); TS = small('task_struct', [('pid', I, 0), ('tgid', I, 32), ('comm', C.array(CC, I, 16), 64), ('no_such', I, 192), ('real_parent', C.ptr(C.fwd('task_struct')), 256)]); TS2 = small('task_struct___two', [('pid', UL, 0), ('flags', U, 64)]); SKB = small('sk_buff', [('len', U, 0), ('mark', U, 32), ('protocol', C.int('short unsigned int', 2), 64)]); NONE = small('no_such_type', [('a', I, 0)]); LST = small('list_head', [('next', VP, 0), ('prev', VP, 64)], 16)
EN = C.enum('bpf_prog_type', [('BPF_PROG_TYPE_XDP', 1), ('NO_SUCH', 3)]); TDF = C.of(8, UL, 'size_t'); LOC = small('local', [('in', TS, 0), ('u', C.struct('', 8, [('a', I, 0), ('b', UL, 0)], kind=5), 512)], 80); FN = C.func('main', C.proto(I, [('c', VP)])); PATHS = [C.name(x) for x in ('0:0', '0:1', '0:2', '0:3', '0:4', '0', '1', '0:2:3', '0:9', '0:1:1', 'x', '0:0:0', '2:1', '0:2:99')]
FIELD = {TS: [(0, 4, 1), (4, 4, 1), (8, 16, 0), (24, 4, 1), (32, 8, 0)], TS2: [(0, 8, 0), (8, 4, 0)], SKB: [(0, 4, 0), (4, 4, 0), (8, 2, 0)], LST: [(0, 8, 0), (8, 8, 0)], NONE: [(0, 4, 1)]}
def here(t, a, k):                                                      # what the instruction holds by the program's own picture: the kernel wants it there before it puts its own
    f = FIELD.get(t, []); i = PATHS.index(a)
    if k < 6: return ([f[i][0], f[i][1], 1, f[i][2], 64 - 8 * f[i][1], 64 - 8 * f[i][1]][k]) if i < len(f) and i < 5 else 0
    return {6: t, 7: t, 9: {TS: 64, TS2: 64, SKB: 64, NONE: 64, LST: 16, LOC: 80, EN: 4, TDF: 8, I: 4}[t], 11: {5: 1, 6: 3}.get(i, 0)}.get(k, 1)
rec(1, 'pictures', data=C.bytes(), keep=172)
for i in range(max(60, N // 2)):
    t = R.choice([TS, TS, TS, TS2, SKB, SKB, NONE, LST, EN, TDF, LOC, I]); k = R.choice([0, 0, 0, 1, 2, 2, 3, 4, 5]) if t not in (EN, TDF, I) and R.random() < .8 else R.randrange(6, 14); a = R.choice(PATHS[:3] if k < 6 and R.random() < .7 else PATHS); h = R.randrange(7); a = a if k < 6 or k in (10, 11) else PATHS[5]; v = here(t, a, k) if R.random() < .93 else 99
    p = Prog('kind %d of %d' % (k, t), 1, btf=172); p.funcs = [(0, FN)]; p.mov('r6', 'r1').st('r10', -8, 0)
    if h == 1: p.big('r0', v)
    elif h == 2: p.ld('r0', 'r10', v, 4)
    elif h == 3: p.st('r10', v, 0, 4)
    elif h == 4: p.alu('add', 'r10' if R.random() < .1 else 'r6', v)
    else: p.mov('r0', v)
    p.core = [(16 if R.random() < .95 else R.choice([8, 12, 24, 400]), t if k != 12 or R.random() < .8 else 0, a, k)]; p.mov('r0', 'r0' if h not in (3, 4) else 3).exit(); prog(p)

# the kernel's own tables of functions, and a function in the place of another program's
part('tables of functions')
for i in range(24):
    for off in (None, 0, 8):
        p = Prog('congestion %d' % i, 27, attach=i, run=0); p.rels.append((0xffff, 4, R.choice(['tcp_congestion_ops', 'tcp_congestion_ops', 'tcp_congestion_ops', 'Qdisc_ops', 'list_head']))); p.mov('r6', 'r1')
        if off is not None: p.ld('r1', 'r1', off)
        if off == 0: p.ld('r2', 'r1', R.choice([0, 16, 100]), 4)
        prog(p.ret(0))
b = [x for x in B if x.name == 'global'][0].copy(); b.k['run'] = 173; prog(b)
for f in (MAIN, SUBS, SUBG, CTXG, MEMG, 1, 9999):
    for t in (MAIN, SUBS, SUBG, CTXG, MEMG):
        p = Prog('in place of %d' % f, 28, attach=173, btf=160, run=0); p.rels.append((0xfffe, f, '')); p.funcs = [(0, t)]; prog(p.ret(0))
