# programs.py OUT SEED N: the table of programs. OUT the blob init reads; to the output a line a record. The answers are not here: what C's kernel says is what a kernel is held to.
import sys, struct, random
from os.path import dirname, abspath, join
sys.path.insert(0, dirname(abspath(__file__)))
from asm import *
from bases import *
from walks import walk
out, seed, N = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]); R = random.Random(seed)
parts = []; ident = [0]; listing = []
def part(name, flags=0): parts.append([name, flags, []])
def rec(kind, name, type=0, ins=b'', rels=(), funcs=(), lines=(), data=b'', keep=0, flags=0, attach=0, btf=0):
    ident[0] += 1; data += b'\0' * (-len(data) % 8) if kind != 1 else b''
    b = ins + b''.join(struct.pack('<HH44s', i, k, n.encode()) for i, k, n in rels) + b''.join(struct.pack('<II', *f) for f in funcs) + b''.join(struct.pack('<IIII', *l) for l in lines) + data; n = len(data); b += b'\0' * (-len(b) % 8)
    h = struct.pack('<IBBHIIIIHHHHI24s', 60 + 4 + len(b), kind, keep, len(ins) // 8, type, flags, attach, btf, len(rels), len(funcs), len(lines), ident[0], n, name.encode()[:23]) 
    parts[-1][2].append(h + b'\0' * (64 - len(h)) + b); listing.append('%d %s %s' % (ident[0], parts[-1][0], name))
def prog(p, name=None, run=1): p.done(); k = p.k; rec(0, name or p.name, p.type, p.bytes(), p.rels, p.funcs, p.lines, data=b''.join(struct.pack('<IIII', *c) for c in getattr(p, 'core', ())), keep=k.get('run', 1) if run else 0, flags=k.get('flags', 0), attach=k.get('attach', 0), btf=k.get('btf', 0))
def raw(name, cmd, attr, keep=0, size=0, only=0, page=b''): rec(2, name, cmd, data=attr + (b'\0' * (128 - len(attr)) + page if page else b''), keep=keep, flags=size, attach=only)
CONST = [0, 1, 2, 3, 7, 8, 15, 16, 31, 32, 63, 64, 127, 128, 255, 256, 4095, 65535, 65536, 0x7ffffffe, 0x7fffffff, -0x80000000, -0x7fffffff, -1, -2, -8, -64, -128, -255, -65536]

# one thing wrong: an instruction gone, twice, changed in one field
def wrong(p, R):
    q = p.copy(); n = len(q.ins)
    for _ in range(20):
        i = R.randrange(n); x = q.ins[i]; c = x[0]; cl = c & 7; k = R.randrange(14)
        if k == 0:                                                        # gone; jumps over it are a step shorter
            if c == 0x18 or c == 0 or n < 3: continue
            for a, y in enumerate(q.ins):
                if y[0] & 7 in (5, 6) and y[0] & 0xf0 not in (0x80, 0x90):
                    t = a + 1 + y[3]
                    if a < i < t: y[3] -= 1
                    elif t <= i < a: y[3] += 1
                elif (y[0] == 0x85 and y[2] == 1) or (y[0] == 0x18 and y[2] == 4):
                    t = a + 1 + y[4]
                    if a < i < t: y[4] -= 1
                    elif t <= i < a: y[4] += 1
            del q.ins[i]; q.rels = [(a - (a > i and a != 0xffff), k_, m) for a, k_, m in q.rels if a != i]; q.funcs = [(a - (a > i), t) for a, t in q.funcs]; return q, 'without %d' % i
        if k in (1, 2) and cl in (0, 4, 5, 6, 7, 2): x[4] = x[4] + R.choice([-1, 1]) if k == 1 else R.choice(CONST); return q, 'constant %d' % i
        if k in (3, 4) and cl in (1, 2, 3): x[3] += R.choice([-1, 1, -4, 4, -8, 8] if k == 3 else [-512, 64, 512, 2, -2, 60, 32767]); return q, 'place %d' % i
        if k == 5 and cl in (1, 2, 3): x[0] ^= R.choice([8, 16, 24]); return q, 'width %d' % i
        if k == 6: x[1] = R.randrange(11); return q, 'to %d' % i
        if k == 7 and (cl in (1, 3) or c & 8): x[2] = R.randrange(11); return q, 'from %d' % i
        if k == 8 and cl in (5, 6) and c & 0xf0 not in (0x80, 0x90, 0): x[0] = c & 0x0f | R.choice(list(JOP.values())); return q, 'compare %d' % i
        if k == 9 and cl in (5, 6) and c & 0xf0 not in (0x80, 0x90): x[3] += R.choice([-1, 1, 2, -2, 30, -30]); return q, 'jump %d' % i
        if k == 10 and cl in (4, 5, 6, 7): x[0] ^= 3 if cl in (4, 7) else 3 if c & 0xf0 not in (0x80, 0x90) else 0; return q, 'half %d' % i
        if k == 11 and cl in (4, 7): x[0] = c & 0x0f | R.choice(list(OP.values())); return q, 'operation %d' % i
        if k == 12 and R.random() < .3: x[0] = R.randrange(256); return q, 'code %d' % i
        if k == 13 and i + 1 < n and c not in (0x18, 0) and q.ins[i + 1][0] not in (0x18, 0) and not any(a in (i, i + 1) for a, _, _ in q.rels): q.ins[i], q.ins[i + 1] = q.ins[i + 1], q.ins[i]; return q, 'order %d' % i
    return q, 'nothing'

part('maps', 2); rec(1, 'types of the maps', data=types_a.bytes(), keep=160)
for m in maps: raw(*m)
part('whole'); B = bases()
for p in B: prog(p)
part('one wrong'); spoiled = []
def quick(p): return not p.name.startswith(('loop', 'rounds', 'each', 'counted', 'packet 3 5', 'packet 6 5'))       # without the right to look at the kernel no walk is cut short, and a loop is walked until memory ends
for p in B:
    for i in range(max(3, N // 60)): q, w = wrong(p, R); v = (q, (p.name[:10] + ' ' + w)[:23]); prog(*v, run=0); quick(p) and spoiled.append(v)

# one unknown number, one compare: what is known of it on both ways
def narrow(op, w, K, how):
    p = Prog('%s%d %x %d' % (op, w, K & 0xffffffff, how)); a = p.label(); p.mov('r9', 'r1').map('r1', 100).st('r10', -4, 1, 4).mov('r2', 'r10').alu('add', 'r2', -4).call(1); z = p.label(); p.j('eq', 'r0', 0, z).ld('r7', 'r0', 0)
    if how == 1: p.alu('and_', 'r7', 0xff0)
    if how == 2: p.alu('arsh', 'r7', 40)
    if how == 3: p.mov('r7', 'r7', 32)
    if how == 4: p.alu('rsh', 'r7', 20).alu('sub', 'r7', 77)
    if how >= 5: p.ld('r8', 'r0', 8); p.alu('and_', 'r8', 63 if how == 5 else 0x7fffffff).alu('add', 'r8', K); p.j(op, 'r7', 'r8', a, w)
    else: p.j(op, 'r7', K, a, w)
    p.mov('r1', 'r7').alu('add', 'r1', 3).mov('r0', 1).exit().at(a).mov('r2', 'r7').alu('lsh', 'r2', 1, 32).mov('r0', 2).exit().at(z).ret(0); return p
part('compares')
for op in JOP:
    for w in (64, 32):
        for how in range(7):
            for K in R.sample(CONST, max(1, N // 300)) if how < 5 else R.sample(CONST, 1): prog(narrow(op, w, K, how), run=0)

# two numbers in ranges, one operation
def ranged(p, r, how, R):
    a = R.choice(CONST); b = R.choice([1, 3, 0xff, 0x3f0, 0xffff, 0x7fffffff, 0xffffffff])
    if how == 0: return
    if how == 1: p.alu('and_', r, b)
    if how == 2: p.alu('and_', r, b).alu('add', r, a)
    if how == 3: p.alu('arsh', r, R.choice([1, 8, 33, 48, 56, 63]))
    if how == 4: p.mov(r, r, 32)
    if how == 5: p.mov(r, r, R.choice([32, 64]), R.choice([8, 16, 32]))
    if how == 6: p.mov(r, R.choice(CONST))
    if how == 7: l = p.label(); p.j(R.choice(['sgt', 'gt', 'slt', 'lt']), r, a, l, R.choice([32, 64])).j(R.choice(['sgt', 'gt', 'slt', 'lt']), r, R.choice(CONST), l, R.choice([32, 64])).mov(r, R.choice(CONST)).at(l)
part('operations')
for op in OP:
    for w in (64, 32):
        for i in range(max(3, N // 40)):
            p = Prog('%s%d %d' % (op.strip('_'), w, i)); z = p.label(); p.map('r1', 100).st('r10', -4, 2, 4).mov('r2', 'r10').alu('add', 'r2', -4).call(1).j('eq', 'r0', 0, z).ld('r7', 'r0', 0).ld('r8', 'r0', 8)
            ranged(p, 'r7', R.randrange(8), R); ranged(p, 'r8', R.randrange(8), R)
            if op == 'end': p.raw(R.choice([0xd4, 0xdc, 0xd7]), 7, 0, 0, R.choice([16, 32, 64]))
            elif op == 'neg': p.alu(op, 'r7', 0, w)
            else: p.alu(op, 'r7', R.choice(['r8', 'r8', R.choice(CONST)]) if op not in ('lsh', 'rsh', 'arsh') else R.choice(['r8', R.randrange(w)]), w, R.choice([0, 0, 1]) if op in ('div', 'mod') else R.choice([0, 0, 8, 16]) if op == 'mov' else 0)
            y = p.label(); p.mov('r6', 'r7').j(R.choice(list(JOP)), 'r7', R.choice(['r8', R.choice(CONST)]), y, R.choice([32, 64])).alu('add', 'r7', 1).at(y).mov('r0', 'r7').alu('rsh', 'r0', 32).alu('xor', 'r0', 'r7').alu('add', 'r0', 'r6').exit().at(z).ret(0); prog(p)

part('walks')
for i in range(N): p = walk('walk %d' % i, R); prog(p)
part('walks, one wrong')
for i in range(N): p = walk('wrong %d' % i, R, loops=i % 3 == 0); q, w = wrong(p, R); v = (q, ('w%d ' % i + w)[:23]); prog(*v, run=0); i % 3 and spoiled.append(v)

# every call a program may ask of the kernel, by its number, with what may fit
def asks(p, R, first):
    for r in range(1, 6):
        d = 'r%d' % r; k = R.choice(['ctx', 'stack', 'num', 'num', 'map', 'zero', 'val', 'size']) if r > 1 or not first else first
        if k == 'ctx': p.mov(d, 'r6')
        elif k == 'stack': p.mov(d, 'r10').alu('add', d, R.choice([-8, -16, -32, -64]))
        elif k == 'num': p.mov(d, R.choice(CONST))
        elif k == 'size': p.mov(d, R.choice([1, 4, 8, 16, 32]))
        elif k == 'map': p.map(d, R.choice([100, 101, 104, 105, 107, 108, 109, 110, 111, 112, 113, 114, 115, 118, 123]))
        elif k == 'zero': p.mov(d, 0)
        elif k == 'val': p.mapval(d, 120, R.choice([0, 8, 48]))
TYPES = [1, 3, 5, 6, 2, 7, 8, 13, 16, 17, 14, 21, 22, 29, 30, 31, 32, 9, 18, 23, 25]; ATTACH = {18: 10, 8: 0, 9: 2, 25: 21, 30: 36, 32: 45, 22: 17, 29: 27, 31: 0}
def stack(p):
    p.mov('r6', 'r1')
    for o in range(-64, 0, 8): p.st('r10', o, 0)
part('helpers')
for n in range(0, 214):
    for i in range(max(2, N // 150)): t = R.choice(TYPES[:7] if i else TYPES[:2]); p = Prog('helper %d type %d' % (n, t), t, run=0, attach=ATTACH.get(t, 0)); stack(p); asks(p, R, R.choice([None, 'ctx', 'map', 'stack'])); p.call(n).ret(0); prog(p)
part('contexts')
for i in range(N):
    t = R.choice(TYPES + [4, 10, 11, 12, 15, 19, 20, 24]); p = Prog('type %d' % t, t, run=0, attach=ATTACH.get(t, 0)); o = R.choice(range(0, 200, 4)) if R.random() < .8 else R.randrange(-8, 260); n = R.choice([4, 4, 4, 8, 8, 1, 2]); p.name += ' at %d for %d' % (o, n)
    k = R.randrange(5)
    if k < 3: p.ld('r7', 'r1', o, n)
    elif k == 3: p.mov('r7', R.choice([0, 1, 77])).st('r1', o, 'r7', n)
    else: p.mov('r2', 'r1').alu('add', 'r2', R.choice([4, 8, o])).ld('r7', 'r2', 0, n)
    p.ret(R.choice([0, 1])); prog(p)
KF = 'bpf_task_acquire bpf_task_release bpf_task_from_pid bpf_rcu_read_lock bpf_rcu_read_unlock bpf_preempt_disable bpf_preempt_enable bpf_local_irq_save bpf_local_irq_restore bpf_cpumask_create bpf_cpumask_release bpf_cpumask_first bpf_cpumask_set_cpu bpf_iter_num_new bpf_iter_num_next bpf_iter_num_destroy bpf_iter_bits_new bpf_iter_bits_next bpf_iter_task_new bpf_dynptr_from_skb bpf_dynptr_from_xdp bpf_dynptr_slice bpf_dynptr_slice_rdwr bpf_dynptr_adjust bpf_dynptr_clone bpf_dynptr_size bpf_dynptr_is_null bpf_obj_new_impl bpf_obj_drop_impl bpf_list_push_front_impl bpf_list_pop_front bpf_rbtree_add_impl bpf_rbtree_first bpf_rbtree_remove bpf_refcount_acquire_impl bpf_cgroup_acquire bpf_cgroup_from_id bpf_cast_to_kern_ctx bpf_rdonly_cast bpf_throw bpf_wq_init bpf_wq_start bpf_strcmp bpf_strlen bpf_res_spin_lock bpf_res_spin_unlock bpf_map_sum_elem_count bpf_arena_alloc_pages bpf_skb_get_hash bpf_copy_from_user_str bpf_no_such_name'.split()
part('kernel functions')
for f in KF:
    for i in range(max(2, N // 100)): t = R.choice([3, 3, 1, 6, 5, 31, 26, 29][:8]); a = 23 if t == 26 else ATTACH.get(t, 0); p = Prog(f[4:22], t, run=0, attach=a, flags=16 if t == 31 else 0); (t in (26, 29)) and p.rels.append((0xffff, 12 if t == 29 else 8, 'bpf_lsm_file_open' if t == 29 else 'btf_trace_sched_switch')); stack(p); asks(p, R, R.choice([None, 'ctx', 'stack', 'num'])); p.kfunc(f).mov('r7', 'r0', 32); R.random() < .4 and p.mov('r1', 'r0').kfunc(R.choice(KF)); p.ret(0); prog(p)

ENT = 'futex_wait_setup futex_hash_allocate handle_futex_death ep_done_scan do_epoll_wait ep_poll_callback ep_clear_and_put ptrace_stop do_sigaltstack do_signal_stop prepare_signal complete_signal unix_accept unix_create1 unix_autobind unix_listen finish_task_switch __set_task_cpu select_task_rq bpf_link_release map_check_btf bpf_check bpf_map_free ksys_read vfs_read vfs_write bpf_prog_load do_check_insn check_mem_reg tcp_sendmsg ip_rcv __x64_sys_read do_nanosleep hrtimer_start_range_ns security_file_open bpf_lsm_file_open bpf_lsm_mmap_file bpf_lsm_socket_connect should_fail_bio tmigr_active_up _inline_copy_to_user trace_contention_begin trace_contention_end __netlink_sendskb sysctl_err format_decode arg_merge_offsets arg_or_none arg_track_join fill_from_stack __arm64_exit_to_kernel_mode'.split()
TP = 'sched_switch sched_wakeup sched_pi_setprio sched_process_wait tcp_send_reset signal_deliver sys_enter timer_start hrtimer_start irq_handler_entry kfree_skb softirq_entry'.split()
part('entries')
for f in ENT if seed == 1 else []:
    for a in (24, 25, 26): p = Prog('%d %s' % (a, f), 26, run=2, attach=a); p.rels.append((0xffff, 12, f)); p.ld('r6', 'r1', 0).ld('r7', 'r1', 8).ret(0); prog(p)
    if f.startswith('bpf_lsm') or f.startswith('security'):
        for a in range(4): p = Prog('lsm %s' % f, 29, run=2, attach=27); p.rels.append((0xffff, 12, f)); p.ld('r6', 'r1', 8 * a).ld('r7', 'r6', 8).ret(0); prog(p)
for f in TP if seed == 1 else []:
    for a in range(5): p = Prog('tp %d %s' % (a, f), 26, run=2, attach=23); p.rels.append((0xffff, 8, 'btf_trace_' + f)); p.ld('r6', 'r1', 8 * a).ld('r7', 'r6', 16, 4).ret(0); prog(p)
def blob(R):
    t = Types(); i = t.int('int', 4, 1); u = t.int('u64', 8); c = t.int('char', 1, R.choice([0, 2, 1])); a = t.array(c, i, 16); s = t.struct('node', 32, [('next', 6, 0), ('name', a, 64), ('x', i, 192)]); t.ptr(5); td = t.of(8, s, 'node_t'); cn = t.of(10, td); v = t.of(9, cn); r = t.of(11, 6)
    e = t.enum('colour', [('RED', 0), ('GREEN', 1), ('BLUE', -1)], flag=1); e6 = t.enum64('wide', [('BIG', 1 << 40), ('SMALL', 1)]); f = t.fwd('later', R.choice([0, 1])); un = t.struct('either', 8, [('a', i, 0), ('b', u, 0)], 5); bf = t.struct('bits', 16, [('p', i, 3 << 24 | 0), ('q', i, 7 << 24 | 3), ('', un, 64)], flag=1)
    pr = t.proto(i, [('n', t.ptr(cn)), ('k', u)]); fn = t.func('walk', pr, R.choice([0, 1, 1, 0, 2])); va = t.var('counter', u, R.choice([0, 1])); t.sec('.data', 8, [(va, 0, 8)]); t.float('double', 8); t.tag('mine', s, R.choice([-1, 1])); t.tag('arg', fn, 0); tt = t.of(18, s, 'kept'); t.ptr(tt); t.struct('last', R.choice([64, 64, 72, 48]), [('u', un, 0), ('v', v, 64), ('w', a, 320)]); return t
part('types')
for i in range(N // 2):
    t = blob(R); b = t.bytes(); name = 'types %d' % i
    if i:
        b = bytearray(b); k = R.randrange(5)
        if k < 3 and i % 8: j = R.randrange(len(t.t)); at = 24 + sum(len(x) for x in t.t[:j]); w = at + R.randrange(len(t.t[j]) // 4) * 4; old = struct.unpack_from('<I', b, w)[0]; new = R.choice([old + 1, old - 1, 0, old ^ 1 << R.randrange(32), R.randrange(40), old ^ (R.randrange(32) << 24), 0xffffffff]) & 0xffffffff; struct.pack_into('<I', b, w, new); name += ' %d.%d' % (j + 1, (w - at) // 4)
        elif k == 3 or i % 8 == 0: w = R.randrange(24); b[w] = R.choice([b[w] ^ 1 << R.randrange(8), b[w] + 1 & 255, 0]); name += ' head %d' % w
        elif k == 4: w = R.randrange(24 + sum(map(len, t.t)), len(b)); b[w] = R.choice([0, 32, 46, 200]); name += ' string'
    rec(1, name, data=bytes(b))

part('commands')
def attr(*w): return struct.pack('<%dI' % len(w), *[x & 0xffffffff for x in w])
S = 0x50000000                                                          # the high word of a place in the page
for i in range(N): t = R.randrange(35); raw('map type %d' % t, 0, attr(t, R.choice([4, 4, 4, 8, 0, 1, 512, 16]), R.choice([4, 8, 64, 0, 1, 12, 4096]), R.choice([1, 4, 4096, 0, 100]), R.choice([0, 0, 0, 1, 1 << R.randrange(20), 1, 1024]), R.choice([0, 0, 100, 101, 105]), 0, 0, 0, 0, 0, 0, R.choice([0, 0, 160]), R.choice([0, 1, 5]), R.choice([0, 1, 5, 9]), 0, R.choice([0, 0, 3]), 0), only=1)
for i in range(N):
    m = R.choice([100, 101, 102, 103, 104, 105, 106, 107, 109, 110, 111, 113, 116, 117, 118, 119, 122, 124, 160, 7]); c = R.choice([1, 2, 3, 4, 21, 22, 24, 25, 26, 27]); k = R.choice([0, 4, 8, 12, 256, 0x9000])
    if c == 22 and m in (100, 101, 102): m = 7
    if c < 24: raw('command %d map %d' % (c, m), c, attr(m, 0, k, S, R.choice([1024, 4096, 0x8000]), S, R.choice([0, 0, 1, 2, 4, 3, 8]), 0))
    else: raw('command %d map %d' % (c, m), c, attr(R.choice([0, 16]), S if R.random() < .5 else 0, 0x8800, S, 0, S, 0x8000 if c < 26 else 2048, S, R.choice([1, 2, 4, 9]), m, R.choice([0, 0, 1, 4]), 0, R.choice([0, 0, 1]), 0))
for c in range(0, 42):
    for i in range(2):
        if c not in (11, 12, 13, 14, 15, 19, 20, 23, 31, 32, 5): raw('command %d' % c, c, attr(*[R.choice([0, 0, 0, 1, 4, 100, 160]) for _ in range(20)]), only=1)

# tail calls: one program that calls itself until it was entered K times (33 calls are allowed), a chain of forty, programs in a function of a program, another type's program in the same array
def count(p, add=1): p.mapval('r7', 120, 0).ld('r8', 'r7', 0).alu('add', 'r8', add).st('r7', 0, 'r8'); return p
def zeroed(p): p.mapval('r7', 120, 0).st('r7', 0, 0); return p
def put(slot, fd): raw('put %d at %d' % (fd, slot), 2, attr(128, 0, 0, S, 8, S, 0, 0), page=struct.pack('<III', slot, 0, fd))
def caller(slot, t=3, **k): p = Prog('call %d' % slot, t, **k); return zeroed(p.mov('r6', 'r1')).mov('r1', 'r6').map('r2', 128).mov('r3', slot).call(12).mapval('r7', 120, 0).ld('r0', 'r7', 0).alu('add', 'r0', 100000).exit()
def chains():
    raw('array of 48 programs', 0, attr(3, 4, 4, 48), keep=128, only=1)
    for i, K in enumerate([1, 2, 32, 33, 34, 35, 99]):
        p = Prog('itself %d' % K, 3); z = p.label(); count(p.mov('r6', 'r1')).j('ge', 'r8', K, z).mov('r1', 'r6').map('r2', 128).mov('r3', i).call(12).mov('r0', 'r8').alu('add', 'r0', 1000).exit().at(z).mov('r0', 'r8').exit(); p.k['run'] = 180 + i; prog(p); put(i, 180 + i); prog(caller(i))
    for i in range(38): p = Prog('chain %d' % i, 3, run=200 + i); count(p.mov('r6', 'r1'), i + 1).mov('r1', 'r6').map('r2', 128).mov('r3', 9 + i).call(12).mov('r0', 'r8').alu('add', 'r0', 5000).exit(); prog(p); put(8 + i, 200 + i)
    for i in (8, 11, 12, 13, 14, 45, 46, 47, 48): prog(caller(i))
    p = Prog('from a function', 3, run=190, btf=160); f = 'f'; p.funcs = [(0, MAIN), ('f', SUBS)]; p.mov('r6', 'r1').sub(f).mov('r1', 'r6').sub(f).mapval('r7', 120, 0).ld('r0', 'r7', 0).exit().at(f); count(p.mov('r6', 'r1')).mov('r1', 'r6').map('r2', 128).mov('r3', 7).call(12).ret(0); prog(p); put(7, 190); prog(caller(7))
    p = Prog('known index only', 3); p.map('r2', 128).mov('r3', 12).call(12).ret(7); prog(p); raw('taken out', 3, attr(128, 0, 0, S, 0, 0, 0, 0), page=struct.pack('<I', 12)); prog(caller(11)); prog(caller(12))
    for t, k in ((6, {}), (1, {}), (4, {}), (8, {}), (6, dict(flags=32)), (3, dict(btf=160))):
        p = caller(8, t, **k); p.name = 'by type %d' % t; t == 8 and p.ins.insert(len(p.ins) - 1, [0x57, 0, 0, 0, 1]); prog(p); q = Prog('type %d alone' % t, t, run=191, **k).ret(1); prog(q); put(6, 191)
    raw('another array', 0, attr(3, 4, 4, 4), keep=129, only=1); q = Prog('xdp alone', 6, run=192).ret(2); prog(q); raw('put 192', 2, attr(129, 0, 0, S, 8, S, 0, 0), page=struct.pack('<III', 0, 0, 192)); raw('put 180', 2, attr(129, 0, 0, S, 8, S, 0, 0), page=struct.pack('<III', 1, 0, 180))
    for t in (3, 6): prog(Prog('of the first %d' % t, t).map('r2', 129).mov('r3', 0).call(12).ret(5))
def long(most): # the kernel takes every jump to the next instruction out by itself, and every blinded constant in: the square of the length
    for n in (4095, 4096, 4097, 9000, 40000):
        for k in range(3):
            if n > most or k == 1 and n > 4097: continue
            p = Prog('%d long, %d' % (n, k), 1); p.mov('r0', 1)
            if k == 1: p.raw(0x06, 0, 0, 0, n - 4); p.mov('r0', 5)
            while len(p.ins) < n - 2: i = len(p.ins); p.alu(['add', 'xor', 'mul', 'sub', 'or_'][i % 5] if k != 1 else 'add', 'r0', R.getrandbits(31) if k < 2 else 'r0', 64 if i % 3 else 32)
            if k == 1: p.ins[2:n - 2] = [[0x05, 0, 0, 0, 0]] * (n - 4); p.ins[1] = [0xa5, 0, 0, 0, 0]
            p.ins = p.ins[:n - 2]; p.alu('and_', 'r0', 0xffff).exit(); prog(p)
    for n in (2, 64, 254, 255, 256, 257):
        p = Prog('%d functions' % n, 3); [p.sub('f%d' % i) for i in range(1, n)]; p.ret(3); [p.at('f%d' % i).mov('r0', i).exit() for i in range(1, n)]; prog(p)
def lines():
    p = Prog('the clock in a function', 3, btf=160); p.funcs = [(0, MAIN), ('f', SUBS)]; p.sub('f').mov('r0', 0).exit().at('f').call(5).mov('r0', 0).exit(); prog(p)
    ty = [f for f in B if f.lines][0]; base = ty.done().copy()
    for i in range(max(12, N // 10)):
        q = base.copy(); q.lines = [list(x) for x in q.lines]; q.funcs = [list(x) for x in q.funcs]; k = R.randrange(8)
        if i:
            if k < 4: x = R.choice(q.lines); x[R.randrange(4)] = R.choice([0, 1, 2, 3, 4, 5, 6, 7, 40, 5000, 1 << 31])
            elif k == 4: q.lines.append(list(R.choice(q.lines)))
            elif k == 5: q.lines += [[n, 1, 1, n << 10] for n in range(4, 6)]
            elif k == 6: x = R.choice(q.funcs); x[R.randrange(2)] = R.choice(range(0, 60))
            else: q.funcs = q.funcs[:1] if R.random() < .5 else q.funcs + [[5, 9]]
        prog(q, 'lines %d' % i)
part('chains'); chains()
exec(open(join(dirname(abspath(__file__)), 'things.py')).read())
part('long'); long(40000)
part('lines'); lines()
part('blinded: whole', 12)
for p in B: quick(p) and prog(p)
part('blinded: chains', 8); chains()
part('blinded: long', 8); long(4097)
part('blinded: walks', 12)
for i in range(N // 2): prog(walk('walk %d' % i, R, loops=False))
part('strict: whole', 4)
for p in B: quick(p) and prog(p)
part('strict: one wrong', 4)
for q in spoiled: prog(*q)
part('strict: walks', 4)
for i in range(N): prog(walk('walk %d' % i, R, loops=False))
part('another user: whole', 1)
for p in B:
    if p.type in (1, 8): prog(p)
part('another user: walks', 1)
for i in range(N): p = walk('walk %d' % i, R, plain=True); (p, w) = wrong(p, R) if i % 3 == 0 else (p, ''); prog(p, ('u%d ' % i + w)[:23])
part('another user: operations', 1)
for op in OP:
    for i in range(max(2, N // 100)):
        w = R.choice([64, 32]); p = Prog('%s%d %d' % (op.strip('_'), w, i)); z = p.label(); p.map('r1', 100).st('r10', -4, 2, 4).mov('r2', 'r10').alu('add', 'r2', -4).call(1).j('eq', 'r0', 0, z).ld('r7', 'r0', 0).mov('r8', 'r0'); ranged(p, 'r7', R.choice([1, 2, 7, 1, 6]), R)
        if op not in ('neg', 'end'): p.alu(op, R.choice(['r7', 'r8']), R.choice(['r7', 'r8', 'r10', 7]), w)
        p.alu('and_', 'r7', 31).alu('add', 'r8', 'r7').ld('r0', 'r8', 0, R.choice([1, 8])).alu('and_', 'r0', 1).exit().at(z).ret(0); prog(p)
with open(out, 'wb') as f:
    for n, fl, r in parts: b = b''.join(r); f.write(struct.pack('<II16sII', 0x54524150, len(r), n.encode()[:15], fl, len(b)) + b)
print('\n'.join(listing))
