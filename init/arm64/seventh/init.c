/* A seventh process 1, for an arm64 kernel or an x86-64 one: a table of small BPF programs (programs.py writes it), each given to the kernel's verifier with its whole log asked for. A line
   says the answer, the log's lines and digest, the last thing the log said before its statistics, and those; for a program let in, its rewritten form's digest and what it did
   when run. A list in /dump: the log of these in full. Any other process than 1 says so and ends. */
#include "base.h"
#include <linux/bpf.h>
#include <linux/btf.h>
#include <stddef.h>
#define STEPS 20000
#define LIMIT 420000 /* ms for one part */
struct part { u32 magic, count; char name[16]; u32 flags, bytes; };                                  /* flags: 1 as another user, 2 in process 1 itself, 8 with the JIT's constants blinded (bpf_jit_harden 2), 4 without the right to look at the kernel (CAP_PERFMON, CAP_SYS_ADMIN) */
struct rec { u32 size; u8 kind, keep; u16 insns; u32 type, flags, attach, btf; u16 rels, funcs, lines, id; u32 data; char name[24]; u32 pad; }; /* then insns, rels, funcs, lines, data */
struct rel { u16 insn, kind; char name[44]; };                                                       /* a name of the kernel's own types: kind 12 a function, 4 a structure */
static u8 *table, *kernel; static u64 table_n, kernel_n; static u32 dumps[4096]; static int dumps_n;
static char *lg; enum { LOG = 8 << 20 }; static u8 scratch[1 << 16] __attribute__((aligned(4096)));
static long bpf(int cmd, void *a, u64 n) { return sys(bpf, cmd, a, n); }
static u8 *whole(const char *p, u64 *n) {
  long f = file(p, 0), k; if (f < 0) { s(p); tell(" is not there", f); return 0; } u64 cap = 24 << 20; u8 *b = map(cap, 3); *n = 0; while (*n < cap && (k = sys(read, f, b + *n, cap - *n)) > 0) *n += k; sys(close, f); return b;
}
static u64 digest(const void *p, u64 n) { const u8 *b = p; u64 h = 0xcbf29ce484222325; while (n--) h = (h ^ *b++) * 0x100000001b3; return h; }
static void hex16(u64 v) { for (int i = 60; i >= 0; i -= 4) put("0123456789abcdef"[v >> i & 15]); }

/* the number of a named type of the kernel's */
static struct { char name[44]; int kind, id; } known[512]; static int known_n;
static int id_of(int kind, const char *name) {
  for (int i = 0; i < known_n; i++) if (known[i].kind == kind && same(known[i].name, name, length(name) + 1)) return known[i].id;
  if (!kernel) return 0; struct btf_header *h = (void *)kernel; u8 *t = kernel + h->hdr_len + h->type_off, *z = t + h->type_len; const char *str = (char *)kernel + h->hdr_len + h->str_off; int id = 1, found = 0; u64 n = length(name) + 1;
  for (; t < z; id++) { struct btf_type *y = (void *)t; int k = BTF_INFO_KIND(y->info), v = BTF_INFO_VLEN(y->info); if (k == kind && str[y->name_off] == *name && same(str + y->name_off, name, n)) { found = id; break; }
    static const u8 each[32] = { [4] = 12, [5] = 12, [6] = 8, [13] = 8, [15] = 12, [19] = 12 }, once[32] = { [1] = 4, [3] = 12, [14] = 4, [17] = 4 }; t += sizeof *y + each[k] * v + once[k]; }
  if (known_n < 512) { u64 i; for (i = 0; i < n; i++) known[known_n].name[i] = name[i]; known[known_n].kind = kind; known[known_n++].id = found; } return found;
}

/* the log: the line of the time taken goes, and an address of the kernel's in a loaded constant */
struct said { long lines, other; u64 digest, bytes; char *last, *stats; };
static struct said sort_out(char *b) {
  struct said r = { 0 }; char *in = b, *out = b, *before = 0;
  while (*in) { char *e = in; while (*e && *e != '\n') e++; u64 n = e - in; char *at = out;
    if (n > 18 && same(in, "verification time ", 18)) { in = e + !!*e; continue; }
    if (n > 38 && same(in, "Cannot find btf of tracepoint template", 38)) { r.other++; in = e + !!*e; continue; } /* said apart: it speaks of a name in the kernel's own table */
    for (char *p = in; p < e;) { if (e - p > 18 && same(p, "verification time ", 18)) { p = e; } else if (e - p > 27 && same(p, "(18) r", 6) && same(p + (p[7] == '0' ? 8 : 7), " = 0xffff", 9)) { for (int i = p[7] == '0' ? 17 : 16; i > 0; i--) *out++ = *p++; while (p < e && (*p >= '0' && *p <= '9' || *p >= 'a' && *p <= 'f')) p++; *out++ = '*'; } else *out++ = *p++; }
    if (n > 10 && same(at, "processed ", 10)) r.stats = at; else if (!r.stats && n && !(n > 11 && same(at, "stack depth", 11)) && !(n > 8 && same(at, "subprog ", 8))) before = at;
    *out++ = '\n'; r.lines++; in = e + !!*e; }
  *out = 0; r.bytes = out - b; r.digest = digest(b, r.bytes); r.last = before; return r;
}
static void words(const char *p, int most) { while (p && *p && *p != '\n' && most--) put(*p++); }
static int asked(u32 id) { for (int i = 0; i < dumps_n; i++) if (dumps[i] == id) return 1; return 0; }
static void dump(u32 id, char *b, u64 n) { if (!asked(id)) return; s("---- the log of "); num(id); end(); for (u64 i = 0; i < n;) { long k = sys(write, 1, b + i, n - i > 4096 ? 4096 : n - i); if (k <= 0) break; i += k; } s("---- its end"); end(); }

static u8 packet[2048], got[4096]; static struct __sk_buff skb, skb_out;
static void clean_maps(void) {
  static const u32 of[] = { 100, 101, 102, 103, 120, 107, 108 }; for (int j = 0; j < 7; j++) for (u32 m = of[j], k = 0; k < 4; k++) { u64 key = k; u64 v[8 * 8]; for (int i = 0; i < 64; i++) v[i] = 0x0706050403020100UL * (k + 1) + i * 0x1111; union bpf_attr a; memset(&a, 0, sizeof a); a.map_fd = m; a.key = L(&key); a.value = L(v); bpf(BPF_MAP_UPDATE_ELEM, &a, sizeof a); }
}
static void maps_now(void) { u64 h = 0; static const u32 of[] = { 100, 101, 120 }; for (int j = 0; j < 3; j++) for (u32 m = of[j], k = 0; k < 4; k++) { u64 key = k; static u64 v[64]; union bpf_attr a; memset(&a, 0, sizeof a); memset(v, 0, 64); a.map_fd = m; a.key = L(&key); a.value = L(v); long r = bpf(BPF_MAP_LOOKUP_ELEM, &a, sizeof a); h = h * 31 + digest(v, 64) + r; } s(" maps "); hex16(h); }
static void run_it(struct rec *r, long fd) {
  u32 t = r->type; union bpf_attr a;
  if (t == BPF_PROG_TYPE_SOCKET_FILTER) { int p[2]; long e; sys(socketpair, 1, 2, 0, p); int f = fd; e = sys(setsockopt, p[1], 1, 50, &f, 4); long w = sys(write, p[0], packet, 200), n = w > 0 ? sys(recvfrom, p[1], got, sizeof got, 0x40, 0, 0) : 0; s("; as a filter "); num(e); put(' '); num(w); put(' '); num(n); sys(close, p[0]); sys(close, p[1]); }
  memset(&a, 0, sizeof a); a.test.prog_fd = fd; a.test.repeat = 2; int net = t == 3 || t == 4 || t == 8 || t == 1 || t == 10 || t == 11 || t == 12, xdp = t == 6, sysc = t == 31 || t == 17;
  if (net || xdp) { a.test.data_in = L(packet); a.test.data_size_in = 256; a.test.data_out = L(got); a.test.data_size_out = sizeof got; memset(got, 0, 512); }
  if (net) { memset(&skb, 0, sizeof skb); memset(&skb_out, 0, sizeof skb); skb.mark = 0x55; skb.priority = 6; for (int i = 0; i < 5; i++) skb.cb[i] = 0x01010101 * i; a.test.ctx_in = L(&skb); a.test.ctx_size_in = sizeof skb; a.test.ctx_out = L(&skb_out); a.test.ctx_size_out = sizeof skb_out; }
  static u64 c[8]; if (sysc) { for (int i = 0; i < 8; i++) c[i] = 0x1122334455667788UL * i; a.test.ctx_in = L(c); a.test.ctx_size_in = 64; a.test.repeat = 0; }
  if (!net && !xdp && !sysc) return;
  long e = bpf(BPF_PROG_TEST_RUN, &a, sizeof a); s("; run "); num(e); put(' '); hex(a.test.retval); if (net || xdp) { put(' '); num(a.test.data_size_out); put(' '); hex16(digest(got, 512)); } if (net) { put(' '); hex16(digest(&skb_out, sizeof skb_out)); } if (sysc) { put(' '); hex16(digest(c, sizeof c)); }
}
static void one(struct rec *r) {
  u8 *p = (u8 *)(r + 1); struct bpf_insn *in = (void *)p; struct rel *rl = (void *)(p + 8 * r->insns); u8 *fi = (u8 *)(rl + r->rels), *li = fi + 8 * r->funcs, *data = li + 16 * r->lines; union bpf_attr a; memset(&a, 0, sizeof a);
  num(r->id); put(' '); s(r->name); s(": "); long fd;
  if (r->kind == 0) {
    int lost = 0; for (int i = 0; i < r->rels; i++) { if (rl[i].insn == 0xfffe) { a.attach_btf_id = rl[i].kind; continue; } int id = id_of(rl[i].kind, rl[i].name); lost += !id; if (rl[i].insn == 0xffff) a.attach_btf_id = id; else in[rl[i].insn].imm = id; } if (lost) s("(a name not known) ");
    a.prog_type = r->type; a.insn_cnt = r->insns; a.insns = L(in); a.license = L("GPL"); a.log_level = 6; a.log_size = LOG; a.log_buf = L(lg); a.prog_flags = r->flags; a.expected_attach_type = r->attach; a.prog_name[0] = 'p'; lg[0] = 0;
    if (r->type == 28) a.attach_prog_fd = r->attach, a.expected_attach_type = 0; /* a function in the place of another program's */
    if (r->data) a.core_relos = L(data), a.core_relo_cnt = r->data / 16, a.core_relo_rec_size = 16;
    if (r->btf) { a.prog_btf_fd = r->btf; if (r->funcs) a.func_info_rec_size = 8, a.func_info = L(fi), a.func_info_cnt = r->funcs; if (r->lines) a.line_info_rec_size = 16, a.line_info = L(li), a.line_info_cnt = r->lines; }
    /* first the statistics alone: a program walked for long (a million steps at most) is not asked for every step in words, which would take minutes */
    a.log_level = 4; fd = bpf(BPF_PROG_LOAD, &a, sizeof a); long first = fd < 0 ? fd : 0, steps = 0; for (char *q = lg; *q; q++) if (same(q, "processed ", 10)) { for (q += 10; *q >= '0' && *q <= '9'; q++) steps = steps * 10 + *q - '0'; break; }
    if (steps <= STEPS) { if (fd >= 0) sys(close, fd); a.log_level = 6; lg[0] = 0; fd = bpf(BPF_PROG_LOAD, &a, sizeof a); if ((fd < 0 ? fd : 0) != first) s("(another answer without the log: "), num(first), s(") "); }
    struct said w = sort_out(lg); s(fd < 0 ? "no " : "yes "); num(fd < 0 ? fd : 0); s(", log "); num(w.lines); put(' '); hex16(w.digest);
    if (w.other) s(" (no template by that name)"); if (fd < 0) s(" | "), words(w.last, 150); s(" | "); words(w.stats, 200);
    if (fd >= 0) { static u8 x[1 << 18]; struct bpf_prog_info i; memset(&i, 0, sizeof i); i.xlated_prog_insns = L(x); i.xlated_prog_len = sizeof x; memset(&a, 0, sizeof a); a.info.bpf_fd = fd; a.info.info_len = sizeof i; a.info.info = L(&i); long e = bpf(BPF_OBJ_GET_INFO_BY_FD, &a, sizeof a);
      s(" | info "); num(e); if (!e) { put(' '); num(i.xlated_prog_len); put(' '); if (i.xlated_prog_insns) { struct bpf_insn *y = (void *)x; for (u32 k = 0; k + 1 < i.xlated_prog_len / 8; k++) if (y[k].code == 0x18) { if (!y[k].src_reg && (u32)y[k + 1].imm >> 16 == 0xffff) y[k].imm = y[k + 1].imm = 0; k++; } hex16(digest(x, i.xlated_prog_len)); } /* no address of the kernel's */ put(' '); hex16(*(u64 *)i.tag); put(' '); num(i.verified_insns); put(' '); num(i.nr_map_ids); }
      if (r->btf && !e) { static u8 fi[8 * 300], ln[16 * 300], tg[8 * 300]; struct bpf_prog_info i2; memset(&i2, 0, sizeof i2); i2.nr_func_info = i2.nr_line_info = i2.nr_prog_tags = 300; i2.func_info_rec_size = 8; i2.line_info_rec_size = 16; i2.func_info = L(fi); i2.line_info = L(ln); i2.prog_tags = L(tg); a.info.info_len = sizeof i2; a.info.info = L(&i2);
        s("; types "); num(bpf(BPF_OBJ_GET_INFO_BY_FD, &a, sizeof a)); u32 nf = i2.nr_func_info, nl = i2.nr_line_info, nt = i2.nr_prog_tags; put(' '); num(nf); put(' '); num(nl); put(' '); num(nt); put(' '); num(i2.nr_jited_line_info); put(' '); num(i2.nr_jited_ksyms); put(' '); hex16(digest(fi, 8 * (nf < 300 ? nf : 300))); put(' '); hex16(digest(ln, 16 * (nl < 300 ? nl : 300))); s(" tags "); hex16(digest(tg, 8 * (nt < 300 ? nt : 300))); }
      if (r->keep >= 160) { long d = sys(dup3, fd, r->keep, 0); s("; kept "); num(d); }
      else if (r->keep == 2) { memset(&a, 0, sizeof a); a.raw_tracepoint.prog_fd = fd; long l = bpf(BPF_RAW_TRACEPOINT_OPEN, &a, sizeof a); s("; attached "); num(l < 0 ? l : 0); if (l >= 0) sys(close, l); }
      else if (r->keep) { clean_maps(); run_it(r, fd); maps_now(); } sys(close, fd); }
    end(); dump(r->id, lg, w.bytes);
  } else if (r->kind == 1) {
    a.btf = L(data); a.btf_size = r->data; a.btf_log_buf = L(lg); a.btf_log_size = LOG; a.btf_log_level = 2; a.btf_flags = r->flags; lg[0] = 0; fd = bpf(BPF_BTF_LOAD, &a, sizeof a); struct said w = sort_out(lg); s(fd < 0 ? "no " : "yes "); num(fd < 0 ? fd : 0); s(", log "); num(w.lines); put(' '); hex16(w.digest); if (fd < 0) s(" | "), words(w.last, 150);
    if (fd >= 0) { static u8 x[1 << 16]; struct bpf_btf_info i; memset(&i, 0, sizeof i); i.btf = L(x); i.btf_size = sizeof x; memset(&a, 0, sizeof a); a.info.bpf_fd = fd; a.info.info_len = sizeof i; a.info.info = L(&i); long e = bpf(BPF_OBJ_GET_INFO_BY_FD, &a, sizeof a); s(" | info "); num(e); put(' '); num(i.btf_size); put(' '); hex16(digest(x, i.btf_size < sizeof x ? i.btf_size : sizeof x));
      if (r->keep) sys(dup3, fd, r->keep, 0); sys(close, fd); }
    end(); dump(r->id, lg, w.bytes);
  } else if (r->kind == 3) {                                   /* what a file (or the open file ATTACH) says */
    long f = r->attach ? r->attach : file((char *)data, 0), n = f, k; if (f >= 0) { for (n = 0; n < LOG - 1 && (k = sys(read, f, lg + n, LOG - 1 - n)) > 0;) n += k; if (!n && k < 0) n = k; if (!r->attach) sys(close, f); }
    num(n); if (n > 0) { put(' '); hex16(digest(lg, n)); } end(); if (n > 0) dump(r->id, lg, n);
  } else if (r->kind == 4) { long f = file((char *)data, r->flags); num(f < 0 ? f : 0); if (f >= 0) { sys(dup3, f, r->keep, 0); sys(close, f); } end(); /* a file kept open */
  } else if (r->kind == 5) {                                   /* TYPE's pages in our own, FLAGS bytes, ATTACH the rights; and what may be waited for there */
    long m = sys(mmap, 0, r->flags, r->attach, 1, r->type, 0); struct { int fd; short want, is; } w = { r->type, 5, 0 }; long t[2] = { 0, 0 };
    if (m < 0 && m > -4096) num(m); else { put('0'); u64 *q = (void *)m; if (r->attach & 2) for (u32 i = 0; i < r->flags / 8; i++) q[i] = i * 3 + 1; put(' '); if (r->attach & 1) hex16(digest(q, r->flags)); if (r->attach & 2) for (u32 i = 0; i < r->flags / 8; i++) q[i] = 0; }
    s("; polled "); num(sys(ppoll, &w, 1, t, 0, 8)); put(' '); num(w.is); end();
  } else {                                                    /* any other command: its attributes as they stand, 0x5000000000000000 + N the place N of a page of ours; with KEEP the descriptor it gives has that number */
    static u8 b[256] __attribute__((aligned(8))); memset(b, 0, sizeof b); u32 n = r->data < 128 ? r->data : 128; memcpy(b, data, n); for (int i = 0; i < 65536; i++) scratch[i] = i < 32768 ? i * 5 >> (i & 3) : 0; for (int i = 0; i < 64; i++) ((u32 *)scratch)[i] = i & 3; if (r->data > 128) memcpy(scratch, data + 128, r->data - 128); /* what follows the attributes stands first in the page */
    for (u32 i = 0; i + 8 <= n; i += 8) { u64 *v = (u64 *)(b + i); if (*v >> 16 == 0x500000000000) *v = L(scratch) + (*v & 0xffff); }
    for (int i = 0; i < 64; i++) if (((u32 *)b)[i] == 0x7e57b1d0) ((u32 *)b)[i] = sys(getpid);
    fd = bpf(r->type, b, r->flags ? r->flags : n); if (r->attach) { s(fd < 0 ? "no " : "yes "); num(fd < 0 ? fd : 0); if (fd >= 0) { if (r->keep) sys(dup3, fd, r->keep, 0); if (fd < 90) sys(close, fd); } } else { num(fd); put(' '); hex16(digest(scratch, sizeof scratch)); for (int i = 0; i < 32; i++) { u64 *v = (u64 *)b + i; if (*v >= (u64)scratch && *v < (u64)scratch + sizeof scratch) *v = 0x500000000000 << 16 | *v - (u64)scratch; } for (int i = 0; i < 64; i++) if (((u32 *)b)[i] == (u32)sys(getpid)) ((u32 *)b)[i] = 0; put(' '); hex16(digest(b, sizeof b)); } end(); dump(r->id, (char *)scratch, sizeof scratch);
  }
}
static u8 *part_at; static struct part *now;
static void go_through(void) { u8 *p = (u8 *)(now + 1); for (u32 i = 0; i < now->count; i++) { struct rec *r = (void *)p; one(r); p += r->size; } }
static void part_child(void) {
  if (now->flags & 8) tell("blinding", say("/proc/sys/net/core/bpf_jit_harden", "2"));
  if (now->flags & 1) { long e = sys(setgroups, 0, 0), f = sys(setresgid, 65534, 65534, 65534), g = sys(setresuid, 65534, 65534, 65534); tell("as another user", e, f, g); }
  if (now->flags & 4) { u32 head[2] = { 0x20080522, 0 }, set[6]; u64 all = (1UL << 41) - 1 & ~(1UL << 21 | 1UL << 38); set[0] = set[1] = all; set[3] = set[4] = all >> 32; set[2] = set[5] = 0; tell("without two rights", sys(capset, head, set)); }
  go_through();
}
__attribute__((used)) void start(long *sp) {
  if (sys(getpid) != 1) { s("init: not process 1, nothing done"); end(); sys(exit_group, 2); for (;;) ; }
  sys(syslog, 8, 0, 1); /* the kernel's own words stay in its log */
  s("init: begins, process 1"); end(); sys(mkdirat, -100, "/proc", 0755); sys(mkdirat, -100, "/sys", 0755); tell("init: /proc, /sys, /sys/fs/bpf, /sys/fs/cgroup", sys(mount, "proc", "/proc", "proc", 0, 0), sys(mount, "sysfs", "/sys", "sysfs", 0, 0), sys(mount, "bpf", "/sys/fs/bpf", "bpf", 0, 0), sys(mount, "cgroup2", "/sys/fs/cgroup", "cgroup2", 0, 0)); sys(mkdirat, -100, "/sys/fs/cgroup/a", 0755); sys(mkdirat, -100, "/sys/fs/cgroup/a/b", 0755);
  u64 cpu = 1; sys(sched_setaffinity, 0, 8, &cpu); u64 lim[2] = { -1, -1 }; sys(prlimit64, 0, 8, lim, 0);
  s("init: bpf_jit_enable "); long n = read_all("/proc/sys/net/core/bpf_jit_enable"); words(text, 20); s(", bpf_jit_harden "); read_all("/proc/sys/net/core/bpf_jit_harden"); words(text, 20); s(", unprivileged_bpf_disabled "); read_all("/proc/sys/kernel/unprivileged_bpf_disabled"); words(text, 20); end();
  tell("init: interpreter asked for; addresses hidden; let others load", say("/proc/sys/net/core/bpf_jit_enable", "0"), say("/proc/sys/kernel/kptr_restrict", "2"), say("/proc/sys/kernel/unprivileged_bpf_disabled", "0"));
  table = whole("/table", &table_n); kernel = whole("/sys/kernel/btf/vmlinux", &kernel_n); lg = map(LOG, 3); tell("init: the kernel's types, bytes", kernel_n); long f = file("/dump", 0); if (f >= 0) { long k = sys(read, f, dumps, sizeof dumps); dumps_n = k > 0 ? k / 4 : 0; }
  for (int i = 0; i < 2048; i++) packet[i] = i * 7 + (i >> 8); static const u8 head[] = { 2, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 2, 8, 0, 0x45, 0, 0, 242, 0, 1, 0, 0, 64, 17, 0, 0, 10, 0, 0, 1, 10, 0, 0, 2, 0x12, 0x34, 0, 53, 0, 222, 0, 0 }; memcpy(packet, head, sizeof head);
  for (u8 *p = table; p && p < table + table_n;) {
    now = (void *)p; if (now->magic != 0x54524150) { s("init: the table is not whole"); end(); break; } p += sizeof *now + now->bytes; s("init: part "); s(now->name); s(", "); num(now->count); end();
    if (now->flags & 2) { go_through(); continue; }
    int st = 0; long got = 0, c = child(part_child), came = c > 0 && UNTIL((got = sys(wait4, c, &st, 0x40000001, 0)) != 0, LIMIT); if (c > 0 && !came) { sys(kill, c, 9); sys(wait4, c, &st, 0x40000000, 0); }
    s("init: part "); s(now->name); if (c < 0) s(" not started, "), num(c); else if (!came) s(": NOT THROUGH in its time, ended"); else if (st) s(": ENDED BADLY, "), how(st); else s(": through"); end(); if (now->flags & 8) say("/proc/sys/net/core/bpf_jit_harden", "0");
  }
  n = sys(syslog, 3, text, sizeof text - 1); text[n > 0 ? n : 0] = 0; tell("init: the kernel's complaints of itself in its log's end", L(times("WARNING: ") + times("BUG: ") + times("Internal error") + times("Unable to handle")));
  s("init: ends"); end(); long r = sys(reboot, 0xfee1dead, 672274793, 0x4321fedc, 0); tell("init: power off refused", r); sys(exit_group, 1); for (;;) ;
}
