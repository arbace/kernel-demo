/* Sockets, addresses, sums, netlink and three small networks for the eighth process 1. Ours. */
#include "net.h"
#include <linux/net_namespace.h>
#include <linux/veth.h>
#include <linux/xfrm.h>
int silent; char line[4096]; int at; u8 big[1 << 20], got[1 << 20]; u64 mask_, over_[3]; const char *nl_deep; int nl_quiet, nl_raw, answer_id;
u64 sum_on(u64 h, const void *p, u64 n) { const u8 *b = p; while (n--) h = (h ^ *b++) * 0x100000001b3; return h; }
u64 sum(const void *p, u64 n) { u64 h = sum_on(0xcbf29ce484222325, p, n); return (h ^ h >> 32) & 0xffffffff; }
void hexes(const void *p, long n) { const u8 *b = p; for (long i = 0; i < n; i++) put("0123456789abcdef"[b[i] >> 4]), put("0123456789abcdef"[b[i] & 15]); }
int is(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *a == *b; }
u16 swap2(u16 v) { return v << 8 | v >> 8; } u32 swap4(u32 v) { return __builtin_bswap32(v); }
addr_t a4(u8 a, u8 b, u8 c, u8 d, u16 port) { addr_t r; memset(&r, 0, sizeof r); r.v4.sin_family = INET; r.v4.sin_port = swap2(port); u8 *x = (u8 *)&r.v4.sin_addr; x[0] = a; x[1] = b; x[2] = c; x[3] = d; return r; }
addr_t a6(u16 head, u16 low, u16 port) { addr_t r; memset(&r, 0, sizeof r); r.v6.sin6_family = INET6; r.v6.sin6_port = swap2(port); u8 *x = (u8 *)&r.v6.sin6_addr; x[0] = head >> 8; x[1] = head; x[14] = low >> 8; x[15] = low; return r; }
u32 size_of(const addr_t *a) { return a->v4.sin_family == INET ? sizeof a->v4 : sizeof a->v6; }
long set(long f, int level, int name, long v) { int x = v; return sys(setsockopt, f, level, name, &x, 4); }
long get(long f, int level, int name) { int x = 0; u32 n = 4; long r = sys(getsockopt, f, level, name, &x, &n); return r < 0 ? r - 100000 : x; }
long sock(int fam, int type, int proto) { long f = sys(socket, fam, type, proto); if (f >= 0) { ts_t t = { 2, 0 }; sys(setsockopt, f, 1, SO_RCVTIMEO_NEW, &t, 16); sys(setsockopt, f, 1, SO_SNDTIMEO_NEW, &t, 16); } return f; }
long bound(int fam, int type, int proto, addr_t a) { long f = sock(fam, type, proto), r; if (f < 0) return f; set(f, 1, SO_REUSEADDR, 1); r = sys(bind, f, &a, size_of(&a)); if (r < 0) { sys(close, f); return r; } return f; }
long pull(long f, void *b, long n) { long k = 0, r; while (k < n) { r = sys(read, f, (u8 *)b + k, n - k); if (r <= 0) return k ? k : r; k += r; } return k; }
long wait_for(long f, short events, long t) { struct { int fd; short ev, rev; } p = { f, events, 0 }; ts_t d = ms(t); long r = sys(ppoll, &p, 1, &d, 0, 0); return r <= 0 ? r : p.rev; }
long quiet(const char *p, const char *w) { return say(p, w); }
void path_(const char *p, const char *w) { long r = say(p, w); s("write "); s(w); s(" to "); s(p); s(": "); num(r < 0 ? r : 0); end(); }
static int starts_(const char *a, const char *b) { while (*b) if (*a++ != *b++) return 0; return 1; }
void shown(const char *p) { long n = read_all(p); if (starts_(p, "/proc/net/sockstat")) for (char *q = text; *q; q++) if (starts_(q, " mem ")) { char *e = q += 5; while (*e >= '0' && *e <= '9') e++; if (e > q) { *q++ = '~'; char *z = q; while ((*z++ = *e++)) ; } n = length(text); }
  s(p); s(": "); if (n < 0) num(n); else for (long i = 0; i < n && i < 900; i++) if (text[i] == '\n') { if (i + 1 < n) s(" | "); } else put(text[i] < 32 ? ' ' : text[i]); end(); }
/* a file whose lines stand in a drawn order: sorted, a place in a table left out */
void sorted(const char *p) { static char *l[2000]; long n = read_all(p); int k = 0; for (char *q = text; n > 0 && *q && k < 2000;) { l[k++] = q; while (*q && *q != '\n') q++; if (*q) *q++ = 0; } s(p); s(": "); num(n < 0 ? n : k); end(); for (int i = 0; i < k; i++) for (char *q = l[i]; *q && q < l[i] + 9; q++) if (*q == ':') { l[i] = q + 1; break; } for (int i = 1; i < k; i++) for (int j = i; j; j--) { const char *a = l[j], *b = l[j - 1]; while (*a && *a == *b) a++, b++; if ((u8)*a >= (u8)*b) break; char *t = l[j]; l[j] = l[j - 1]; l[j - 1] = t; } for (int i = 0; i < k; i++) { s("  "); for (char *q = l[i]; *q; q++) put(*q < 32 ? ' ' : *q); end(); } }
long lines(const char *p, void (*f)(char *l)) { long n = read_all(p); if (n < 0) { s(p); s(": "); num(n); end(); return n; } char *a = text; for (char *q = text; *q; q++) if (*q == '\n') { *q = 0; f(a); a = q + 1; } return n; }
long send_to(long f, const void *b, long n, int fl, addr_t *a) { return sys(sendto, f, b, n, fl, a, a ? size_of(a) : 0); }
long recv_msg(long f, void *b, long n, int fl, const char *w) {
  static u8 c[4096] __attribute__((aligned(8))); addr_t a; memset(&a, 0, sizeof a); struct vec v = { b, n }; struct msg m = { &a, sizeof a, 0, &v, 1, c, sizeof c, 0, 0 }; long r = sys(recvmsg, f, &m, fl);
  s(w); s(": "); num(r); if (r < 0) { end(); return r; } s(" flags "); hex(m.flags); if (m.namelen) { s(" from "); if (a.v4.sin_family == INET) hexes(&a.v4.sin_addr, 4); else if (a.v4.sin_family == INET6) hexes(&a.v6.sin6_addr, 16); else s("family "), num(a.v4.sin_family); }
  s(" sum "); if (!fl && r > 20 && *(u8 *)b == 0x45) *(u16 *)((u8 *)b + 4) = *(u16 *)((u8 *)b + 10) = 0;       /* a head of four: its number is drawn, its sum with it */
  hex(sum(b, r < n ? r : n));
  for (u64 i = 0; i + 16 <= m.controllen;) { struct cm *x = (void *)(c + i); if (x->len < 16) break; long k = x->len - 16; s("; "); num(x->level); put('/'); num(x->type); put(' '); num(k); int time = x->level == 1 && (x->type == SO_TIMESTAMP_OLD || x->type == SO_TIMESTAMPNS_OLD || x->type == SO_TIMESTAMPING_OLD || x->type == SO_TIMESTAMP_NEW || x->type == SO_TIMESTAMPNS_NEW || x->type == SO_TIMESTAMPING_NEW || x->type == SCM_TIMESTAMPING_OPT_STATS); if (!time && k <= 64) put(' '), hexes(x->data, k); else if (!time) put(' '), hex(sum(x->data, k)); i += (x->len + 7) & ~7UL; }
  end(); return r;
}

/* netlink */
void nl_open(struct nl *q, int proto) { q->fd = sock(NETLINK, RAW, proto); q->seq = 1; struct sockaddr_nl a = { .nl_family = NETLINK }; sys(bind, q->fd, &a, sizeof a); set(q->fd, 270, NETLINK_EXT_ACK, 1); set(q->fd, 270, NETLINK_CAP_ACK, 1); set(q->fd, 270, NETLINK_GET_STRICT_CHK, 1); }
void nl_head(struct nl *q, int type, int flags, const void *h, int n) { memset(q->b, 0, 64); struct nlmsghdr *m = (void *)q->b; m->nlmsg_type = type; m->nlmsg_flags = flags | NLM_F_REQUEST; memcpy(q->b + 16, h, n); q->n = (16 + n + 3) & ~3; q->depth = 0; }
void nl_put(struct nl *q, int type, const void *p, int n) { struct nlattr *a = (void *)(q->b + q->n); a->nla_type = type; a->nla_len = 4 + n; memcpy(a + 1, p, n); for (int i = n; i & 3; i++) ((u8 *)(a + 1))[i] = 0; q->n += (4 + n + 3) & ~3; }
void nl_u8(struct nl *q, int t, u8 v) { nl_put(q, t, &v, 1); } void nl_u16(struct nl *q, int t, u16 v) { nl_put(q, t, &v, 2); } void nl_u32(struct nl *q, int t, u32 v) { nl_put(q, t, &v, 4); } void nl_u64(struct nl *q, int t, u64 v) { nl_put(q, t, &v, 8); } void nl_str(struct nl *q, int t, const char *v) { nl_put(q, t, v, length(v) + 1); }
void nl_in(struct nl *q, int type) { q->nest[q->depth++] = q->n; nl_put(q, type | NLA_F_NESTED, 0, 0); }
void nl_out(struct nl *q) { int at_ = q->nest[--q->depth]; ((struct nlattr *)(q->b + at_))->nla_len = q->n - at_; }
static int head_of(int proto_type, const u8 *p) {             /* the length of the family's own header */
  static const u8 n[] = { 16, 8, 12, 12, 12, 20, 20, 20, 4, 12, 8, 8, 4, 0, 12, 0, 4, 8, 4, 12, 4, 20, 8, 16, 8, 8, 8 }; int k = (proto_type - 16) / 4; return proto_type >= 16 && k < (int)sizeof n ? n[k] : 4;      /* RTM_NEWLINK is 16, then four by four */
}
static char *bag; static long bag_n, bag_at[4096]; static int bag_k;
static void line_away(void) { if (bag_k < 4096 && bag_n + at + 1 < (4 << 20)) { bag_at[bag_k++] = bag_n; memcpy(bag + bag_n, line, at); bag_n += at; bag[bag_n++] = 0; } at = 0; }
static void bag_out(const char *w) { for (int i = 1; i < bag_k; i++) { long x = bag_at[i]; int j = i; while (j && ({ const char *a = bag + x, *b = bag + bag_at[j - 1]; while (*a && *a == *b) a++, b++; (u8)*a < (u8)*b; })) bag_at[j] = bag_at[j - 1], j--; bag_at[j] = x; } for (int i = 0; i < bag_k; i++) { s(w); s("  "); s(bag + bag_at[i]); end(); } bag_k = 0; bag_n = 0; }
/* what NL_DEEP says of the attribute at PATH: '{', '~' or 0 */
static char deep(const u16 *path, int n) {
  for (const char *p = nl_deep; p && *p;) { while (*p == ' ') p++; int k = 0, ok = 1; while (*p && *p != '{' && *p != '~') { int any = *p == '*', v = 0; if (any) p++; else while (*p >= '0' && *p <= '9') v = v * 10 + *p++ - '0'; if (k >= n || (!any && path[k] != v)) ok = 0; k++; if (*p == '.') p++; } char c = *p; if (*p) p++; if (ok && k == n) return c; }
  return 0;
}
static u16 path__[16];
static void attrs(const u8 *p, long n, u64 varies, int d) {
  for (long i = 0; i + 4 <= n;) { const struct nlattr *a = (const void *)(p + i); long k = a->nla_len - 4; if (k < 0 || i + 4 + k > n) { s(" ?"); break; } int t = a->nla_type & 0x3fff; put(' '); num(t); if (at > 3800) { s(".."); break; }
    path__[d] = t; char c = deep(path__, d + 1); if (c == '~' || (!d && (t < 64 ? varies >> t & 1 : t < 256 && over_[t / 64 - 1] >> (t & 63) & 1))) s(":~"); else if (d < 14 && (c == '{' || (nl_deep && a->nla_type & NLA_F_NESTED))) { s("{"); attrs((const u8 *)(a + 1), k, 0, d + 1); s(" }"); } else { put(':'); if (k <= 24) hexes(a + 1, k); else { num(k); put('/'); hex(sum(a + 1, k)); } } i += (a->nla_len + 3) & ~3; }
}
/* IPsec's messages have long heads with times in them: the head's length, the times made 0 */
static long secured_head(int type, u8 *p) {
  int cur = -1; long n = 0; switch (type) { case XFRM_MSG_NEWSA: case XFRM_MSG_UPDSA: n = sizeof(struct xfrm_usersa_info); cur = __builtin_offsetof(struct xfrm_usersa_info, curlft); break; case XFRM_MSG_EXPIRE: n = sizeof(struct xfrm_user_expire); cur = __builtin_offsetof(struct xfrm_usersa_info, curlft); break; case XFRM_MSG_NEWPOLICY: case XFRM_MSG_UPDPOLICY: n = sizeof(struct xfrm_userpolicy_info); cur = __builtin_offsetof(struct xfrm_userpolicy_info, curlft); break; case XFRM_MSG_POLEXPIRE: n = sizeof(struct xfrm_user_polexpire); cur = __builtin_offsetof(struct xfrm_userpolicy_info, curlft); break; case XFRM_MSG_ACQUIRE: n = sizeof(struct xfrm_user_acquire); ((struct xfrm_user_acquire *)p)->seq = 0; cur = __builtin_offsetof(struct xfrm_user_acquire, policy) + __builtin_offsetof(struct xfrm_userpolicy_info, curlft); break; case XFRM_MSG_NEWAE: n = sizeof(struct xfrm_aevent_id); break; case XFRM_MSG_DELSA: n = sizeof(struct xfrm_usersa_id); break; case XFRM_MSG_DELPOLICY: case XFRM_MSG_MIGRATE: n = sizeof(struct xfrm_userpolicy_id); break; case XFRM_MSG_REPORT: n = sizeof(struct xfrm_user_report); break; case XFRM_MSG_MAPPING: n = sizeof(struct xfrm_user_mapping); break; case XFRM_MSG_MIGRATE_STATE: n = sizeof(struct xfrm_user_migrate_state); break; case XFRM_MSG_FLUSHSA: n = sizeof(struct xfrm_usersa_flush); break; case XFRM_MSG_FLUSHPOLICY: n = 0; break; default: n = 4; }
  if (cur >= 0) memset(p + cur + 16, 0, 16); return n;
}
static void one_msg(int proto, const struct nlmsghdr *m) {
  if (proto == NETLINK_XFRM) { u8 *x = (u8 *)(m + 1); long k = m->nlmsg_len - 16, a = secured_head(m->nlmsg_type, x); if (a > k) a = k; num(m->nlmsg_type); put(' '); num(a); put('/'); hex(sum(x, a)); s(" ="); attrs(x + ((a + 3) & ~3), k - ((a + 3) & ~3), mask_, 0); return; }
  const u8 *p = (const u8 *)(m + 1); long n = m->nlmsg_len - 16; int h = proto == NETLINK_ROUTE ? head_of(m->nlmsg_type, p) : proto == NETLINK_GENERIC || proto == NETLINK_NETFILTER ? 4 : n < 32 ? n : 32; if (h > n) h = n; if (proto == NETLINK_ROUTE) answer_id = n >= 8 ? *(int *)(p + 4) : 0;
  num(m->nlmsg_type); if (m->nlmsg_flags & ~2) put('+'), hex(m->nlmsg_flags & ~2); put(' '); if (nl_raw) { num(n); put(' '); hex(sum(p, n)); return; } hexes(p, h); s(" ="); attrs(p + ((h + 3) & ~3), n - ((h + 3) & ~3), mask_, 0);
}
static u8 *in_; static int proto_of(long fd) { return get(fd, 1, SO_PROTOCOL); }
static long answers(struct nl *q, const char *w, u32 seq, int events) {
  if (!in_) { in_ = map(1 << 20, 3); bag = map(4 << 20, 3); } int proto = proto_of(q->fd), count = 0; long r, res = -9999; bag_k = 0; bag_n = 0;
  while (res == -9999 && (r = sys(recvfrom, q->fd, in_, 1 << 20, events ? DONTWAIT : 0, 0, 0)) > 0) for (long i = 0; i + 16 <= r;) {
    struct nlmsghdr *m = (void *)(in_ + i); if (m->nlmsg_len < 16) break; i += (m->nlmsg_len + 3) & ~3; if (!events && m->nlmsg_seq != seq) continue;
    if (m->nlmsg_type == NLMSG_DONE) { res = *(int *)(m + 1); break; }
    if (m->nlmsg_type == NLMSG_ERROR) { res = *(int *)(m + 1); if (m->nlmsg_flags & NLM_F_ACK_TLVS) for (long j = 36; j + 4 <= m->nlmsg_len;) { struct nlattr *a = (void *)((u8 *)m + j); if (a->nla_len < 4) break; if ((a->nla_type & 0x3fff) == NLMSGERR_ATTR_MSG && !nl_quiet) { s("says: "); for (int k = 0; k < a->nla_len - 5; k++) put(((char *)(a + 1))[k]); line_away(); } else if ((a->nla_type & 0x3fff) == NLMSGERR_ATTR_OFFS && !nl_quiet) { s("at byte "); num(*(int *)(a + 1)); line_away(); } else if ((a->nla_type & 0x3fff) == NLMSGERR_ATTR_MISS_TYPE && !nl_quiet) { s("it lacks "); num(*(int *)(a + 1)); line_away(); } j += (a->nla_len + 3) & ~3; } break; }
    count++; if (!nl_quiet) { one_msg(proto, m); line_away(); } else if (proto == NETLINK_ROUTE) answer_id = *(int *)((u8 *)(m + 1) + 4);
  }
  if (res == -9999) res = r == -11 && events ? 0 : r; if (w) { bag_out(w); if (!nl_quiet || res) { s(w); s(": "); num(res); if (count) s(", messages "), num(count); end(); } } return res;
}
long nl_ask(struct nl *q, const char *w) { struct nlmsghdr *m = (void *)q->b; u32 seq = m->nlmsg_seq = ++q->seq; m->nlmsg_len = q->n; int dump = (m->nlmsg_flags & NLM_F_DUMP) == NLM_F_DUMP; if (!dump) m->nlmsg_flags |= NLM_F_ACK; struct sockaddr_nl a = { .nl_family = NETLINK }; long r = sys(sendto, q->fd, q->b, q->n, 0, &a, sizeof a); if (r < 0) { if (w) { s(w); s(": not sent, "); num(r); end(); } return r; } return answers(q, w, seq, 0); }
static u64 number(const char **p) { u64 v = 0; const char *c = *p; int neg = *c == '-'; if (neg) c++; if (*c == '0' && c[1] == 'x') { c += 2; for (;; c++) { int d = *c >= '0' && *c <= '9' ? *c - '0' : *c >= 'a' && *c <= 'f' ? *c - 'a' + 10 : -1; if (d < 0) break; v = v * 16 + d; } } else while (*c >= '0' && *c <= '9') v = v * 10 + *c++ - '0'; *p = c; return neg ? -v : v; }
static int digit(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; }
void nl_spec(struct nl *q, const char *c) {
  for (;;) { while (*c == ' ') c++; if (!*c) return; if (*c == '}') { nl_out(q); c++; continue; }
    if (*c == '+') { c++; int n = 0; while (digit(*c) >= 0) q->b[q->n + n++] = digit(*c) << 4 | digit(c[1]), c += 2; q->n += (n + 3) & ~3; continue; }
    int t = number(&c); char k = *c++; if (k == '{') { nl_in(q, t); continue; } if (k == 'z') { nl_put(q, t, 0, 0); continue; } if (*c == ':') c++;
    if (k == 's' || k == 'x') { char v[600]; int n = 0; while (*c && *c != ' ') if (k == 's') v[n++] = *c++; else v[n++] = digit(*c) << 4 | digit(c[1]), c += 2; if (k == 's') v[n++] = 0; nl_put(q, t, v, n); continue; }
    u64 v; if (*c == '@') { char d[20]; int n = 0; c++; while (*c && *c != ' ' && n < 19) d[n++] = *c++; d[n] = 0; v = ifindex(d); } else v = number(&c);
    if (k == 'b') nl_u8(q, t, v); else if (k == 'h') nl_u16(q, t, v); else if (k == 'w') nl_u32(q, t, v); else if (k == 'q') nl_u64(q, t, v); else if (k == 'H') nl_u16(q, t, swap2(v)); else if (k == 'W') nl_u32(q, t, swap4(v)); else if (k == 'Q') nl_u64(q, t, __builtin_bswap64(v)); else { s("a word that isn't one: "); put(k); end(); return; } }
}
long nl_say(struct nl *q, const char *w, int type, int flags, const void *h, int n, const char *sp) { nl_head(q, type, flags, h, n); nl_spec(q, sp); return nl_ask(q, w); }
long nl_events(struct nl *q, const char *w) { return answers(q, w, 0, 1); }
int family(struct nl *q, const char *name) {
  struct genlmsghdr g = { CTRL_CMD_GETFAMILY, 2, 0 }; nl_head(q, GENL_ID_CTRL, 0, &g, 4); nl_str(q, CTRL_ATTR_FAMILY_NAME, name); struct nlmsghdr *m = (void *)q->b; m->nlmsg_len = q->n; u32 seq = m->nlmsg_seq = ++q->seq; m->nlmsg_flags |= NLM_F_ACK; static u8 b[32768]; int id = -1; sys(write, q->fd, q->b, q->n);
  for (int end_ = 0; !end_;) { long r = sys(read, q->fd, b, sizeof b); if (r <= 0) break; for (long i = 0; i + 16 <= r;) { m = (void *)(b + i); if (m->nlmsg_len < 16) break; i += (m->nlmsg_len + 3) & ~3; if (m->nlmsg_seq != seq) continue; if (m->nlmsg_type == NLMSG_ERROR) { end_ = 1; break; } for (long j = 20; j + 4 <= m->nlmsg_len;) { struct nlattr *a = (void *)((u8 *)m + j); if (a->nla_len < 4) break; if (a->nla_type == CTRL_ATTR_FAMILY_ID) id = *(u16 *)(a + 1); j += (a->nla_len + 3) & ~3; } } }
  return id;
}

/* devices and namespaces */
long ifindex(const char *name) { struct ifreq r; memset(&r, 0, sizeof r); memcpy(r.ifr_name, name, length(name) + 1); long f = sys(socket, INET, DGRAM, 0), k = sys(ioctl, f, SIOCGIFINDEX, &r); sys(close, f); return k < 0 ? k : r.ifr_ifindex; }
static struct nl *rt(void) { static struct nl q; nl_open(&q, NETLINK_ROUTE); return &q; }           /* one for each call: it belongs to the namespace of the moment */
static void done(struct nl *q, const char *w, const char *x) { int k = nl_quiet; nl_quiet = 1; long r = nl_ask(q, 0); nl_quiet = k; if (r) { s(w); put(' '); s(x); s(": "); num(r); end(); } sys(close, q->fd); }
void up(const char *dev, int on) { struct nl *q = rt(); struct ifinfomsg i = { .ifi_index = ifindex(dev), .ifi_flags = on ? IFF_UP : 0, .ifi_change = IFF_UP }; nl_head(q, RTM_NEWLINK, 0, &i, sizeof i); done(q, "up", dev); }
void addr_on(int fam, const char *dev, addr_t a, int plen, int del) { struct nl *q = rt(); struct ifaddrmsg m = { fam, plen, fam == INET6 ? IFA_F_NODAD : 0, 0, ifindex(dev) }; nl_head(q, del ? RTM_DELADDR : RTM_NEWADDR, del ? 0 : NLM_F_CREATE | NLM_F_EXCL, &m, sizeof m); void *p = fam == INET ? (void *)&a.v4.sin_addr : (void *)&a.v6.sin6_addr; int n = fam == INET ? 4 : 16; nl_put(q, IFA_LOCAL, p, n); nl_put(q, IFA_ADDRESS, p, n); done(q, "address on", dev); }
void route_on(int fam, addr_t *dst, int plen, addr_t *via, const char *dev, int del) {
  struct nl *q = rt(); struct rtmsg m = { .rtm_family = fam, .rtm_dst_len = plen, .rtm_table = RT_TABLE_MAIN, .rtm_protocol = RTPROT_STATIC, .rtm_scope = via ? RT_SCOPE_UNIVERSE : fam == INET ? RT_SCOPE_LINK : 0, .rtm_type = RTN_UNICAST }; int n = fam == INET ? 4 : 16; nl_head(q, del ? RTM_DELROUTE : RTM_NEWROUTE, del ? 0 : NLM_F_CREATE | NLM_F_EXCL, &m, sizeof m);
  if (dst) nl_put(q, RTA_DST, fam == INET ? (void *)&dst->v4.sin_addr : (void *)&dst->v6.sin6_addr, n); if (via) nl_put(q, RTA_GATEWAY, fam == INET ? (void *)&via->v4.sin_addr : (void *)&via->v6.sin6_addr, n); if (dev) nl_u32(q, RTA_OIF, ifindex(dev)); done(q, "route by", dev ? dev : "address");
}
void lo_up(void) { up("lo", 1); }
long ns_file(void) { return file("/proc/thread-self/ns/net", 0); }
void in(long ns) { long r = sys(setns, ns, 0x40000000); if (r) tell("setns", r); }
long unshared(void) { long r = sys(unshare, 0x40000000); if (r) tell("unshare", r); quiet("/proc/sys/net/ipv6/auto_flowlabels", "0");      /* else drawn from a secret */
  lo_up(); return ns_file(); }
void pair(const char *a, const char *b, int peer_ns, u32 mode) {
  static u8 k = 0; u8 ma[6] = { 2, 0, 0, 0, 1, ++k }, mb[6] = { 2, 0, 0, 0, 2, k }; struct nl *q = rt(); struct ifinfomsg i = { 0 }; nl_head(q, RTM_NEWLINK, NLM_F_CREATE | NLM_F_EXCL, &i, sizeof i); nl_str(q, IFLA_IFNAME, a); if (!mode) nl_put(q, IFLA_ADDRESS, ma, 6);
  nl_in(q, IFLA_LINKINFO); nl_str(q, IFLA_INFO_KIND, "netkit"); nl_in(q, IFLA_INFO_DATA); nl_u32(q, IFLA_NETKIT_MODE, mode); nl_in(q, IFLA_NETKIT_PEER_INFO); memcpy(q->b + q->n, &i, sizeof i); q->n += sizeof i; nl_str(q, IFLA_IFNAME, b); if (!mode) nl_put(q, IFLA_ADDRESS, mb, 6); if (peer_ns >= 0) nl_u32(q, IFLA_NET_NS_FD, peer_ns); nl_out(q); nl_out(q); nl_out(q); done(q, "pair", a);
}
void three(struct three *t) {
  t->left = unshared(); t->right = unshared(); t->mid = unshared(); pair("ma", "a0", t->left, 0); pair("mb", "b0", t->right, 0);
  quiet("/proc/sys/net/ipv4/ip_forward", "1"); quiet("/proc/sys/net/ipv6/conf/all/forwarding", "1"); quiet("/proc/sys/net/ipv6/conf/all/accept_dad", "0"); quiet("/proc/sys/net/ipv6/conf/ma/accept_dad", "0"); quiet("/proc/sys/net/ipv6/conf/mb/accept_dad", "0");
  addr_on(INET, "ma", a4(10, 1, 0, 1, 0), 24, 0); addr_on(INET, "mb", a4(10, 2, 0, 1, 0), 24, 0); addr_on(INET6, "ma", a6(0xfd01, 1, 0), 64, 0); addr_on(INET6, "mb", a6(0xfd02, 1, 0), 64, 0); up("ma", 1); up("mb", 1);
  for (int k = 0; k < 2; k++) { const char *d = k ? "b0" : "a0"; in(k ? t->right : t->left); quiet(k ? "/proc/sys/net/ipv6/conf/b0/accept_dad" : "/proc/sys/net/ipv6/conf/a0/accept_dad", "0"); addr_on(INET, d, a4(10, 1 + k, 0, 2, 0), 24, 0); addr_on(INET6, d, a6(0xfd01 + k, 2, 0), 64, 0); up(d, 1); addr_t g = a4(10, 1 + k, 0, 1, 0), g6 = a6(0xfd01 + k, 1, 0); route_on(INET, 0, 0, &g, d, 0); route_on(INET6, 0, 0, &g6, d, 0); }
  in(t->left); nap(100);                                       /* the devices' coming up is news of its own, told later: a first packet before it can be lost */
}

/* a listener at TO, a client and what accept gives */
long tcp_pair(int fam, addr_t to, long *client, long *server, void (*opt)(long f, int listening)) {
  long l = sock(fam, STREAM, 0), r; *client = *server = -1; if (l < 0) return l; set(l, 1, SO_REUSEADDR, 1); if (opt) opt(l, 1); if ((r = sys(bind, l, &to, size_of(&to))) || (r = sys(listen, l, 8))) { sys(close, l); return r; }
  long c = sock(fam, STREAM, 0); if (opt) opt(c, 0); r = sys(connect, c, &to, size_of(&to)); if (r) { sys(close, l); sys(close, c); return r; } addr_t p; u32 n = sizeof p; long a = sys(accept4, l, &p, &n, 0); sys(close, l); if (a < 0) return a; ts_t t = { 2, 0 }; sys(setsockopt, a, 1, SO_RCVTIMEO_NEW, &t, 16); *client = c; *server = a; return 0;
}
/* TOTAL bytes in pieces from one end to the other, by one process: written until it is full, read until it is empty */
long flow(const char *w, long from, long to, long total, long piece) {
  long out = 0, came = 0, r, idle = 0, bad = 0; u64 h = 0xcbf29ce484222325, g = h; while (came < total && idle < 600) { int moved = 0;
    while (out < total) { long k = total - out < piece ? total - out : piece, o = out % (sizeof big - piece); r = sys(sendto, from, big + o, k, DONTWAIT, 0, 0); if (r <= 0) { if (r != -11) bad = r; break; } h = sum_on(h, big + o, r); out += r; moved = 1; }
    while (came < total) { r = sys(recvfrom, to, got, 65536, DONTWAIT, 0, 0); if (r <= 0) { if (r != -11) bad = r ? r : -1; break; } g = sum_on(g, got, r); came += r; moved = 1; }
    if (bad) break; if (moved) idle = 0; else { idle++; nap(5); } }
  s(w); s(": out "); num(out); s(", came "); num(came); s(h == g ? ", the same" : ", NOT THE SAME"); if (bad) s(", stopped by "), num(bad); end(); return came;
}
