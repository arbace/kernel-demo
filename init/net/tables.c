/* Packet filters' tables (nftables) where the kernel lets them hook: refusals, logs, queues, bounds, news; and the built-in parts they call. Ours. */
#include "net.h"
#include <linux/netfilter.h>
#include <linux/netfilter/nfnetlink.h>
#include <linux/netfilter/nf_tables.h>
#include <linux/netfilter/nfnetlink_queue.h>
#include <linux/netfilter/nfnetlink_log.h>
static struct nl n, ev;
static struct { u8 b[32768]; int n; } b;                    /* a batch */
static void add(const struct nl *q) { struct nlmsghdr *m = (void *)q->b; m->nlmsg_len = q->n; m->nlmsg_seq = n.seq; memcpy(b.b + b.n, q->b, q->n); b.n += (q->n + 3) & ~3; }
static void edge(int type) { struct nfgenmsg g = { 0, 0, swap2(NFNL_SUBSYS_NFTABLES) }; nl_head(&n, type, 0, &g, 4); add(&n); }
static void open_(void) { b.n = 0; n.seq++; edge(NFNL_MSG_BATCH_BEGIN); }
static void put_(int fam, int type, int flags, const char *sp) { struct nfgenmsg g = { fam, 0, 0 }; nl_head(&n, NFNL_SUBSYS_NFTABLES << 8 | type, flags | NLM_F_ACK, &g, 4); nl_spec(&n, sp); add(&n); }
/* sent; each refusal by its place in the batch */
static long shut(const char *w) { edge(NFNL_MSG_BATCH_END); long r = sys(sendto, n.fd, b.b, b.n, 0, 0, 0), bad = 0, ok = 0; static u8 in[65536]; s(w); s(":"); if (r < 0) num(r); while ((r = sys(recvfrom, n.fd, in, sizeof in, DONTWAIT, 0, 0)) > 0) for (long i = 0; i + 16 <= r;) { struct nlmsghdr *m = (void *)(in + i); if (m->nlmsg_len < 16) break; if (m->nlmsg_type == NLMSG_ERROR) { int e = *(int *)(m + 1); if (e) bad++, put(' '), num(e); else ok++; } i += (m->nlmsg_len + 3) & ~3; } s(" done "); num(ok); end(); return bad; }
static long one(const char *w, int fam, int type, int flags, const char *sp) { struct nfgenmsg g = { fam, 0, 0 }; return nl_say(&n, w, NFNL_SUBSYS_NFTABLES << 8 | type, flags, &g, 4, sp); }
static long sub(const char *w, int subsys, int type, int fam, int res, const char *sp) { struct nfgenmsg g = { fam, 0, swap2(res) }; return nl_say(&n, w, subsys << 8 | type, 0, &g, 4, sp); }
#define ADD (NLM_F_CREATE | NLM_F_EXCL)
#define APP (NLM_F_CREATE | NLM_F_APPEND)
static long ear, mouth; static int fam_;
static void word(const char *w, int port, int len) { addr_t to = fam_ == INET ? a4(127, 0, 0, 1, port) : a6(0, 1, port); long r = send_to(mouth, big, len, 0, &to); long a = sys(recvfrom, ear, got, 9000, DONTWAIT, 0, 0); s(w); s(": "); num(r); put(' '); num(a); int e = get(mouth, 1, SO_ERROR); put(' '); num(e); end(); }
static void table(int fam, const char *sp, const char *w) { fam_ = fam; char c[700]; open_(); put_(fam, NFT_MSG_NEWTABLE, NLM_F_CREATE, "1s:t"); put_(fam, NFT_MSG_NEWCHAIN, NLM_F_CREATE, "1s:t 3s:in 4{ 1W:1 2W:0 } 7s:filter"); put_(fam, NFT_MSG_NEWRULE, APP, sp); shut(w); }
static void bare(int fam) { open_(); put_(fam, NFT_MSG_DELTABLE, 0, "1s:t"); shut("  gone"); }
/* the port of the word: 7601 */
#define UDPPORT "1{ 1s:meta 2{ 1W:1 2W:16 } } 1{ 1s:cmp 2{ 1W:1 2W:0 3{ 1x:11 } } } 1{ 1s:payload 2{ 1W:1 2W:2 3W:2 4W:2 } } 1{ 1s:cmp 2{ 1W:1 2W:0 3{ 1x:1db1 } } } "
#define TCPPORT "1{ 1s:meta 2{ 1W:1 2W:16 } } 1{ 1s:cmp 2{ 1W:1 2W:0 3{ 1x:06 } } } 1{ 1s:payload 2{ 1W:1 2W:2 3W:2 4W:2 } } 1{ 1s:cmp 2{ 1W:1 2W:0 3{ 1x:1db1 } } } "
#define RULE "1s:t 2s:in 4{ "
static void but_port(char *l) { s("  "); int c = 0; char was = ' '; for (; *l; was = *l++) { if (*l != ' ' && was == ' ') c++; if (c != 2) put(*l); } end(); }
void tables(void) {
  unshared(); nl_open(&n, NETLINK_NETFILTER); nl_open(&ev, NETLINK_NETFILTER); for (int i = 1; i < 10; i++) set(ev.fd, 270, NETLINK_ADD_MEMBERSHIP, i); nl_deep = "9{"; 
  for (int f = INET; f <= INET6; f += INET6 - INET) { s(f == INET ? "four" : "six"); end(); fam_ = f; ear = bound(f, DGRAM, 0, f == INET ? a4(127, 0, 0, 1, 7601) : a6(0, 1, 7601)); mouth = sock(f, DGRAM, 0); set(mouth, f == INET ? 0 : 41, f == INET ? 11 : 25, 1); int F = f == INET ? 2 : 10;
    word("nothing yet", 7601, 40);
    table(F, RULE UDPPORT "1{ 1s:counter } 1{ 1s:immediate 2{ 1W:0 2{ 2{ 1W:0 } } } } }", "dropped"); word("  a word", 7601, 40); one("  read", F, NFT_MSG_GETRULE, NLM_F_DUMP, ""); one("  chains", F, NFT_MSG_GETCHAIN, NLM_F_DUMP, ""); one("  tables", F, NFT_MSG_GETTABLE, NLM_F_DUMP, ""); bare(F); nl_events(&ev, "  news");
    table(F, RULE UDPPORT "1{ 1s:reject 2{ 1W:0 2b:3 } } }", "refused with a word"); word("  a word", 7601, 40); nap(5); word("  the next", 7601, 40); bare(F); word("  free", 7601, 40);
    table(F, RULE TCPPORT "1{ 1s:reject 2{ 1W:1 2b:0 } } }", "refused with a reset"); { addr_t a = f == INET ? a4(127, 0, 0, 1, 7601) : a6(0, 1, 7601); long l = bound(f, STREAM, 0, a); sys(listen, l, 1); long c = sock(f, STREAM, 0); tell("  a stream", sys(connect, c, &a, size_of(&a))); sys(close, c); sys(close, l); } bare(F);
    /* logs: to the kernel's log, to a listener */
    path_(f == INET ? "/proc/sys/net/netfilter/nf_log/2" : "/proc/sys/net/netfilter/nf_log/10", f == INET ? "nf_log_ipv4" : "nf_log_ipv6"); shown(f == INET ? "/proc/sys/net/netfilter/nf_log/2" : "/proc/sys/net/netfilter/nf_log/10"); shown("/proc/net/netfilter/nf_log"); quiet("/proc/sys/net/netfilter/nf_log_all_netns", "1"); table(F, RULE UDPPORT "1{ 1s:log 2{ 2s:word- 5W:4 6W:15 } } }", "logged"); word("  a word", 7601, 40); bare(F);
    { sub("a listener", NFNL_SUBSYS_ULOG, NFULNL_MSG_CONFIG, F, 5, "1b:3"); sub("  bound", NFNL_SUBSYS_ULOG, NFULNL_MSG_CONFIG, F, 5, "1b:1"); sub("  whole packets", NFNL_SUBSYS_ULOG, NFULNL_MSG_CONFIG, F, 5, "2x:0000ffff0200"); table(F, RULE UDPPORT "1{ 1s:log 2{ 1H:5 2s:word- } } }", "logged to it"); word("  a word", 7601, 40); nap(1100); static u8 in[9000]; long r = sys(recvfrom, n.fd, in, sizeof in, DONTWAIT, 0, 0); tell("  it hears", r); shown("/proc/net/netfilter/nfnetlink_log"); bare(F); sub("  unbound", NFNL_SUBSYS_ULOG, NFULNL_MSG_CONFIG, F, 5, "1b:2"); path_(f == INET ? "/proc/sys/net/netfilter/nf_log/2" : "/proc/sys/net/netfilter/nf_log/10", "NONE"); path_(f == INET ? "/proc/sys/net/netfilter/nf_log/2" : "/proc/sys/net/netfilter/nf_log/10", "nothing"); }
    /* a queue: a listener that says yes, then no, then nothing */
    { static struct nl k; nl_open(&k, NETLINK_NETFILTER); struct nl keep = n; n = k; sub("a queue", NFNL_SUBSYS_QUEUE, NFQNL_MSG_CONFIG, F, 3, "1x:0100000a"); sub("  whole packets", NFNL_SUBSYS_QUEUE, NFQNL_MSG_CONFIG, F, 3, "2x:0000ffff02"); sub("  three at most", NFNL_SUBSYS_QUEUE, NFQNL_MSG_CONFIG, F, 3, "3W:3"); k = n; n = keep; table(F, RULE UDPPORT "1{ 1s:queue 2{ 1H:3 } } }", "queued");
      for (int v = 0; v < 7; v++) { addr_t to = f == INET ? a4(127, 0, 0, 1, 7601) : a6(0, 1, 7601); long r = send_to(mouth, big, v == 2 ? 3000 : 40, 0, &to), a = sys(recvfrom, ear, got, 9000, DONTWAIT, 0, 0); static u8 in[9000]; if (v == 3 || v == 4) { tell("  waits", r, a); continue; } long h = sys(recvfrom, k.fd, in, sizeof in, DONTWAIT, 0, 0); u32 id = 0; for (long j = 20; j + 4 <= h;) { struct nlattr *t = (void *)(in + j); if (t->nla_len < 4) break; if ((t->nla_type & 0x3fff) == NFQA_PACKET_HDR) id = *(u32 *)(t + 1); j += (t->nla_len + 3) & ~3; } struct nfgenmsg g = { F, 0, swap2(3) }; nl_head(&k, NFNL_SUBSYS_QUEUE << 8 | (v == 5 ? NFQNL_MSG_VERDICT_BATCH : NFQNL_MSG_VERDICT), 0, &g, 4); struct { u32 v, id; } vd = { swap4(v == 1 ? 0 : v == 6 ? 4 : 1), id }; nl_put(&k, NFQA_VERDICT_HDR, &vd, 8); if (v == 2) nl_put(&k, NFQA_PAYLOAD, in, 0); nl_quiet = 1; long q = nl_ask(&k, 0); nl_quiet = 0; nap(10); long c = sys(recvfrom, ear, got, 9000, DONTWAIT, 0, 0); s("  a word "); num(r); put(' '); num(a); s(" heard "); num(h); s(" said "); num(q); s(" came "); num(c); end(); while (sys(recvfrom, ear, got, 9000, DONTWAIT, 0, 0) > 0) ; }
      word("  one more", 7601, 40); word("  one more", 7601, 40); word("  one more", 7601, 40); lines("/proc/net/netfilter/nfnetlink_queue", but_port); bare(F); sys(close, k.fd); word("  nobody", 7601, 40); }
    table(F, RULE UDPPORT "1{ 1s:limit 2{ 1Q:1 2Q:3600 3W:0 4W:0 } } 1{ 1s:immediate 2{ 1W:0 2{ 2{ 1W:0 } } } } }", "one in an hour dropped"); word("  a word", 7601, 40); word("  a second", 7601, 40); bare(F); while (sys(recvfrom, ear, got, 9000, DONTWAIT, 0, 0) > 0) ;
    /* a trace, a change of what goes by (routed again), a hook by a type */
    { open_(); put_(F, NFT_MSG_NEWTABLE, NLM_F_CREATE, "1s:t"); put_(F, NFT_MSG_NEWCHAIN, NLM_F_CREATE, "1s:t 3s:in 4{ 1W:3 2W:0xffffff6a } 7s:route"); put_(F, NFT_MSG_NEWRULE, APP, RULE UDPPORT "1{ 1s:immediate 2{ 1W:1 2{ 1x:01 } } } 1{ 1s:meta 2{ 2W:12 3W:1 } } 1{ 1s:immediate 2{ 1W:1 2{ 1x:07000000 } } } 1{ 1s:meta 2{ 2W:3 3W:1 } } }"); shut("marked, routed again, traced"); word("  a word", 7601, 40); nl_quiet = 1; tell("  the trace", nl_events(&ev, 0)); nl_quiet = 0; bare(F); }
    /* in a wrong way */
    open_(); put_(F, NFT_MSG_NEWRULE, APP, RULE "}"); put_(F, NFT_MSG_NEWTABLE, NLM_F_CREATE, ""); shut("no such table"); open_(); put_(F, NFT_MSG_NEWTABLE, NLM_F_CREATE, "1s:t"); put_(F, NFT_MSG_NEWCHAIN, NLM_F_CREATE, "1s:t 3s:in 4{ 1W:9 2W:0 } 7s:filter"); shut("no such hook"); sys(close, ear); sys(close, mouth); }
  /* at a device's own doors; for both families at once */
  ear = bound(INET, DGRAM, 0, a4(127, 0, 0, 1, 7601)); mouth = sock(INET, DGRAM, 0); fam_ = INET; for (int e = 0; e < 2; e++) { open_(); put_(5, NFT_MSG_NEWTABLE, NLM_F_CREATE, "1s:t"); put_(5, NFT_MSG_NEWCHAIN, NLM_F_CREATE, e ? "1s:t 3s:in 4{ 1W:1 2W:0 3s:lo } 7s:filter" : "1s:t 3s:in 4{ 1W:0 2W:0 3s:lo } 7s:filter"); put_(5, NFT_MSG_NEWRULE, APP, RULE "1{ 1s:counter } }"); shut(e ? "where it leaves lo" : "where it comes to lo"); word("  a word", 7601, 40); one("  read", 5, NFT_MSG_GETRULE, NLM_F_DUMP, ""); bare(5); }
  table(1, RULE UDPPORT "1{ 1s:reject 2{ 1W:2 2b:1 } } }", "for both"); fam_ = INET; word("  a word", 7601, 40); bare(1);
  /* known connections */
  open_(); put_(2, NFT_MSG_NEWTABLE, NLM_F_CREATE, "1s:t"); put_(2, NFT_MSG_NEWCHAIN, NLM_F_CREATE, "1s:t 3s:in 4{ 1W:1 2W:0 } 7s:filter"); put_(2, NFT_MSG_NEWRULE, APP, RULE "1{ 1s:ct 2{ 1W:1 2W:0 } } 1{ 1s:bitwise 2{ 1W:1 2W:1 3W:4 4{ 1x:02000000 } 5{ 1x:00000000 } } } 1{ 1s:cmp 2{ 1W:1 2W:1 3{ 1x:00000000 } } } 1{ 1s:counter } }"); shut("connections known"); { long c, a; tell("  a stream", tcp_pair(INET, a4(127, 0, 0, 1, 7602), &c, &a, 0)); flow("  through", c, a, 50000, 5000); sys(close, c); sys(close, a); } word("  a word", 7601, 40); word("  again", 7601, 40); tell("  as many", read_all("/proc/sys/net/netfilter/nf_conntrack_count")); { addr_t no = a4(127, 0, 0, 1, 7609); send_to(mouth, "x", 1, 0, &no); nap(5); tell("  an error of one known", get(mouth, 1, SO_ERROR)); } { long f = sys(socket, NETLINK, RAW, NETLINK_NETFILTER); sys(close, f); } bare(2); nl_quiet = 1; nl_events(&ev, 0); nl_quiet = 0; sys(close, ear); sys(close, mouth);
  sub("no such part", 14, 1, 0, 0, ""); sub("no such message", NFNL_SUBSYS_NFTABLES, 99, 2, 0, "");
}
