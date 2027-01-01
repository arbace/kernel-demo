/* The net's trace points while the other parts run in silence: each in a buffer of its own, counted by perf, and with a program of ours on it. Told: the shape of each one's first words (numbers and addresses as #), and whether each way saw it. Ours. */
#include "net.h"
#include "insn.h"
#include <linux/perf_event.h>
#define PARTS_ X(tcp4) X(options4) X(datagrams) X(queues) X(neighbours) X(mptcp) X(pings) X(losses) X(tests) X(sockets) X(stacked) X(simulated)
#define X(n) void n(void);
PARTS_
#undef X
static const char *const group[] = { "net", "sock", "tcp", "udp", "qdisc", "neigh", "fib", "fib6", "bridge", "napi", "skb", "page_pool", "icmp", "netlink", "mptcp", "handshake", "devlink", "xdp", "bpf_test_run" };
static struct { char name[48]; const char *g; long id, perf[2], prog; } e[256]; static int n_; static int cpus;
static char p_[200]; static const char *join(const char *a, const char *b, const char *c, const char *d, const char *f) { const char *w[] = { a, b, c, d, f }; int i = 0; for (int k = 0; k < 5; k++) for (const char *x = w[k]; x && *x && i < 199;) p_[i++] = *x++; p_[i] = 0; return p_; }
#define T_ "/sys/kernel/tracing/"
static void find(void) { static char d[32768]; for (u64 k = 0; k < sizeof group / sizeof *group; k++) { long f = file(join(T_ "events/", group[k], 0, 0, 0), 0200000), r; int first = n_; if (f < 0) continue; while ((r = sys(getdents64, f, d, sizeof d)) > 0) for (long i = 0; i < r;) { struct { u64 ino, off; u16 len; u8 type; char name[]; } *x = (void *)(d + i); if (x->name[0] != '.' && x->type != 8 && !is(x->name, "enable") && !is(x->name, "filter") && n_ < 256) { u64 l = length(x->name); if (l < 48) { int j = n_++; for (; j > first; j--) { const char *a = e[j - 1].name, *b = x->name; while (*a && *a == *b) a++, b++; if ((u8)*a <= (u8)*b) break; e[j] = e[j - 1]; } memset(&e[j], 0, sizeof e[j]); memcpy(e[j].name, x->name, l); e[j].g = group[k]; } } i += x->len; } sys(close, f); } }
static void traffic(void) { void (*const f[])(void) = {
#define X(n) n,
  PARTS_ };
#undef X
  silent = 1; for (u64 k = 0; k < sizeof f / sizeof *f; k++) { long p = child(f[k]); int st; if (p > 0 && !UNTIL(sys(wait4, p, &st, 0x40000001, 0) != 0, 25000)) { sys(kill, p, KILL); UNTIL(sys(wait4, p, &st, 0x40000001, 0) != 0, 3000); } } silent = 0; }
static int numeral(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || c == 'x' || c == ':' || c == '.'; }
/* the words of one line without what varies: a run of digits, letters to f, colons and dots that has a digit in it is a #, a place in the code is a @ */
static void shape(const char *l) { int start_ = at; while (*l && *l != '\n' && at < 3900) { if (*l == '+' && l[1] == '0' && l[2] == 'x') { while (at > start_ && line[at - 1] != ' ' && line[at - 1] != '=' && line[at - 1] != ':') at--; put('@'); while (*l && *l != ' ' && *l != '\n') l++; continue; } int letter = at > start_ && ((line[at - 1] >= 'a' && line[at - 1] <= 'z') || line[at - 1] == '_'); if (numeral(*l) && !letter) { const char *q = l; int d = 0; while (numeral(*q)) d |= *q >= '0' && *q <= '9', q++; if (d) { put('#'); l = q; continue; } } put(*l++); } }
void traced(void) {
  for (int i = 0; i < 2; i++) { u64 m = 0; sys(sched_getaffinity, 0, 8, &m); cpus = m & 2 ? 2 : 1; } find(); tell("trace points", n_); long bad = 0, bad2 = 0, bad3 = 0;
  for (int i = 0; i < n_; i++) { char d[120]; memcpy(d, join(T_ "instances/", e[i].name, 0, 0, 0), 120); if (sys(mkdirat, -100, d, 0755) < 0) { bad++; continue; } say(join(d, "/buffer_size_kb", 0, 0, 0), "16"); say(join(d, "/options/overwrite", 0, 0, 0), "0"); if (say(join(d, "/events/", e[i].g, "/", e[i].name), "") < -9999) bad++; char q[200]; memcpy(q, join(d, "/events/", e[i].g, "/", e[i].name), 200); if (say(join(q, "/enable", 0, 0, 0), "1") < 0) bad++; if (read_all(join(q, "/id", 0, 0, 0)) > 0) for (char *c = text; *c >= '0' && *c <= '9'; c++) e[i].id = e[i].id * 10 + *c - '0'; }
  tell("  buffers refused", bad); traffic();
  for (int i = 0; i < n_; i++) { char d[120]; memcpy(d, join(T_ "instances/", e[i].name, 0, 0, 0), 120); say(join(d, "/events/enable", 0, 0, 0), "0"); s("  "); s(e[i].g); put(' '); long r = read_all(join(d, "/trace", 0, 0, 0)); char *l = 0; if (r > 0) for (char *c = text; *c; c++) if ((c == text || c[-1] == '\n') && *c != '#') { l = c; break; } if (!l) { s(e[i].name); s(": none"); } else { while (*l && *l != ']') l++; while (*l && !(l[0] == ':' && l[1] == ' ')) l++; shape(l + (*l ? 2 : 0)); } end(); sys(unlinkat, -100, d, 0x200); }
  for (int i = 0; i < n_; i++) for (int c = 0; c < cpus; c++) { struct perf_event_attr a; memset(&a, 0, sizeof a); a.type = PERF_TYPE_TRACEPOINT; a.size = sizeof a; a.config = e[i].id; a.sample_period = 1; a.sample_type = PERF_SAMPLE_RAW; e[i].perf[c] = sys(perf_event_open, &a, -1, c, -1, 0); if (e[i].perf[c] < 0) bad2++; }
  long m = a_map("counts", BPF_MAP_TYPE_ARRAY, 4, 8, 256); for (int i = 0; i < n_; i++) { I c[] = { N_(0x62, 10, 0, -4, i), MOV(2, 10), ADDI(2, -4), MAP(1, m), DO(map_lookup_elem), JEQ(0, 0, 2), SETI(1, 1), N_(0xdb, 0, 1, 0, 0), RET(0) }; ZERO; at_.prog_type = BPF_PROG_TYPE_RAW_TRACEPOINT; at_.insns = (u64)c; at_.insn_cnt = sizeof c / sizeof *c; at_.license = (u64)"GPL"; long p = bpf(BPF_PROG_LOAD); ZERO; at_.raw_tracepoint.name = (u64)e[i].name; at_.raw_tracepoint.prog_fd = p; e[i].prog = bpf(BPF_RAW_TRACEPOINT_OPEN); if (e[i].prog < 0) bad3++; sys(close, p); }
  tell("counted by perf, by a program: refused", bad2, bad3); traffic();
  for (int i = 0; i < n_; i++) { u64 v = 0, w = 0, r = 0; for (int c = 0; c < cpus; c++) if (e[i].perf[c] >= 0) sys(read, e[i].perf[c], &v, 8), w += v, sys(close, e[i].perf[c]); u32 k = i; get_(m, &k, &r); if (e[i].prog >= 0) sys(close, e[i].prog); s("  "); s(e[i].name); tell("", w > 0, r > 0, e[i].prog < 0 ? e[i].prog : 0); }
}
