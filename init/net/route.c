/* rtnetlink: links, addresses, routes, rules, neighbours, next hops, queueing disciplines, labels. Ours. */
#include "net.h"
#include <linux/fib_rules.h>
#include <linux/if_addrlabel.h>
#include <linux/neighbour.h>
#include <linux/netconf.h>
#include <linux/nexthop.h>
#include <linux/pkt_sched.h>
#include <linux/pkt_cls.h>
#include <linux/net_namespace.h>
#include <linux/if_bridge.h>
static struct nl q;
enum { DUMP = NLM_F_DUMP, NEW = NLM_F_CREATE | NLM_F_EXCL };
/* what varies: links' counters, times and random numbers */
static const u64 L_ = BIT(IFLA_STATS) | BIT(IFLA_STATS64) | BIT(IFLA_AF_SPEC);
static void ask(const char *w, u64 varies) { mask_ = varies; nl_ask(&q, w); mask_ = 0; }
static void dump(const char *w, int type, const void *h, int n, u64 varies) { nl_head(&q, type, DUMP, h, n); ask(w, varies); }
static void *ip_of(addr_t *x) { return x->v4.sin_family == INET6 ? (void *)&x->v6.sin6_addr : (void *)&x->v4.sin_addr; }
static int ip_len(addr_t *x) { return x->v4.sin_family == INET6 ? 16 : 4; }

static void dumps(const char *w) {
  struct ifinfomsg i = { 0 }; struct ifaddrmsg a = { 0 }; struct rtmsg r = { 0 }; struct fib_rule_hdr f = { 0 }; struct tcmsg t = { 0 }; struct nhmsg h = { 0 }; struct ifaddrlblmsg l = { .ifal_family = INET6 }; struct netconfmsg c = { 0 };
  s(w); s(":"); end();
  nap(2600);      /* a new device's own address comes by a worker */
  dump("links", RTM_GETLINK, &i, 16, L_); dump("addresses", RTM_GETADDR, &a, 8, BIT(IFA_CACHEINFO));
  for (int k = 0; k < 2; k++) {
    struct ndmsg n = { .ndm_family = k ? INET6 : INET }; r.rtm_family = f.family = c.ncm_family = n.ndm_family;
    dump(k ? "routes 6" : "routes 4", RTM_GETROUTE, &r, 12, BIT(RTA_CACHEINFO)); dump(k ? "rules 6" : "rules 4", RTM_GETRULE, &f, 12, 0);
    dump(k ? "neighbours 6" : "neighbours 4", RTM_GETNEIGH, &n, 12, BIT(NDA_CACHEINFO) | BIT(NDA_PROBES)); n.ndm_flags = NTF_PROXY; dump("proxies", RTM_GETNEIGH, &n, 12, 0);
    dump(k ? "netconf 6" : "netconf 4", RTM_GETNETCONF, &c, 4, 0);
  }
  dump("queues", RTM_GETQDISC, &t, 20, BIT(TCA_STATS) | BIT(TCA_STATS2)); dump("next hops", RTM_GETNEXTHOP, &h, 8, 0); dump("labels", RTM_GETADDRLABEL, &l, 12, 0);
}

static void link_(int type, int flags, const char *dev) { struct ifinfomsg i = { .ifi_index = dev ? ifindex(dev) : 0 }; nl_head(&q, type, flags, &i, 16); }
static void new_link(const char *w, const char *name, const char *kind, u32 mode, const char *peer) {
  struct ifinfomsg i = { 0 }; link_(RTM_NEWLINK, NEW, 0); nl_str(&q, IFLA_IFNAME, name); nl_in(&q, IFLA_LINKINFO); nl_str(&q, IFLA_INFO_KIND, kind);
  if (peer) { nl_in(&q, IFLA_INFO_DATA); nl_u32(&q, IFLA_NETKIT_MODE, mode); nl_in(&q, IFLA_NETKIT_PEER_INFO); memcpy(q.b + q.n, &i, 16); q.n += 16; nl_str(&q, IFLA_IFNAME, peer); nl_out(&q); nl_out(&q); }
  nl_out(&q); ask(w, 0);
}
static void usual(void) { nl_u32(&q, IFLA_MTU, 1400); nl_u32(&q, IFLA_TXQLEN, 77); nl_str(&q, IFLA_IFALIAS, "the first of two"); nl_u32(&q, IFLA_GROUP, 5); nl_u32(&q, IFLA_GSO_MAX_SEGS, 9); nl_u32(&q, IFLA_GRO_MAX_SIZE, 30000); }
void links(void) {
  unshared(); nl_open(&q, NETLINK_ROUTE); struct nl e; e.fd = sock(NETLINK, RAW, NETLINK_ROUTE); struct sockaddr_nl g = { .nl_family = NETLINK, .nl_groups = 0xffffffff }; tell("all groups", sys(bind, e.fd, &g, sizeof g));
  pair("n0", "n1", -1, 0); pair("t0", "t1", -1, 1); new_link("a kind nobody knows", "x0", "nothing", 0, 0); new_link("a name in use", "n0", "netkit", 0, "n9"); new_link("a name that can't be", "bad/name", "netkit", 0, "n9"); new_link("a mode that isn't", "w0", "netkit", 7, "w1");
  link_(RTM_NEWLINK, 0, "n0"); usual(); nl_u32(&q, IFLA_PROMISCUITY, 1); ask("much at once, one of it not to be set", 0); link_(RTM_NEWLINK, 0, "n0"); usual(); ask("without it", 0);
  link_(RTM_NEWLINK, 0, "n0"); nl_u32(&q, IFLA_MTU, 10); ask("mtu 10", 0);
  { u8 m[6] = { 1, 2, 3, 4, 5, 6 }; link_(RTM_NEWLINK, 0, "n1"); nl_put(&q, IFLA_ADDRESS, m, 6); ask("an address of many", 0); m[0] = 2; link_(RTM_NEWLINK, 0, "n1"); nl_put(&q, IFLA_ADDRESS, m, 6); ask("an address", 0); }
  link_(RTM_NEWLINKPROP, NEW, "n0"); nl_in(&q, IFLA_PROP_LIST); nl_str(&q, IFLA_ALT_IFNAME, "a-second-name-that-is-long"); nl_str(&q, IFLA_ALT_IFNAME, "third"); nl_out(&q); ask("other names", 0);
  link_(RTM_GETLINK, 0, 0); nl_str(&q, IFLA_ALT_IFNAME, "third"); ask("found by it", L_); link_(RTM_DELLINKPROP, 0, "n0"); nl_in(&q, IFLA_PROP_LIST); nl_str(&q, IFLA_ALT_IFNAME, "third"); nl_out(&q); ask("one away", 0);
  up("n0", 1); up("n1", 1); up("t0", 1); up("t1", 1);
  link_(RTM_NEWLINK, 0, "n0"); nl_in(&q, IFLA_AF_SPEC); nl_in(&q, INET); nl_in(&q, IFLA_INET_CONF); nl_u32(&q, 1, 1); nl_out(&q); nl_out(&q); nl_in(&q, INET6); nl_u8(&q, IFLA_INET6_ADDR_GEN_MODE, 1); nl_out(&q); nl_out(&q); ask("its families' settings", 0);
  link_(RTM_NEWLINK, 0, "n0"); nl_in(&q, IFLA_AF_SPEC); nl_in(&q, INET6); nl_u8(&q, IFLA_INET6_ADDR_GEN_MODE, 9); nl_out(&q); nl_out(&q); ask("a mode of addresses nobody knows", 0);
  for (int k = 0; k < 2; k++) { link_(RTM_NEWLINK, 0, "n0"); nl_in(&q, IFLA_XDP); nl_u32(&q, IFLA_XDP_FD, k ? 0 : -1); nl_out(&q); ask(k ? "a file that is no program" : "no program there", 0); }
  { struct if_stats_msg m = { .ifindex = ifindex("n0"), .filter_mask = 0x1f }; nl_head(&q, RTM_GETSTATS, 0, &m, 12); ask("numbers of one", 0x3f); m.ifindex = 0; m.filter_mask = 0; nl_head(&q, RTM_GETSTATS, DUMP, &m, 12); ask("numbers of all, none wanted", 0x3f); }
  { u32 m = 0; long other = file("/proc/1/ns/net", 0); nl_head(&q, RTM_GETNSID, DUMP, &m, 4); ask("numbers of networks", 0); nl_head(&q, RTM_NEWNSID, 0, &m, 4); nl_u32(&q, NETNSA_NSID, 42); nl_u32(&q, NETNSA_FD, other); ask("a number for the first", 0); nl_head(&q, RTM_GETNSID, 0, &m, 4); nl_u32(&q, NETNSA_FD, other); ask("asked for", 0);
    link_(RTM_NEWLINK, 0, "t1"); nl_u32(&q, IFLA_NET_NS_FD, other); nl_str(&q, IFLA_IFNAME, "far1"); ask("one device goes there", 0); link_(RTM_GETLINK, 0, "t0"); ask("the one that stays", L_); link_(RTM_GETLINK, 0, 0); nl_u32(&q, IFLA_TARGET_NETNSID, 42); nl_str(&q, IFLA_IFNAME, "far1"); ask("the other seen from here", L_); }
  dumps("as it is");
  { struct br_port_msg m = { 0 }; struct ndmsg f = { .ndm_family = 7 }; u8 mac[6] = { 2, 9, 9, 9, 9, 9 }; dump("groups of bridges", RTM_GETMDB, &m, 8, 0); f.ndm_ifindex = ifindex("n0"); f.ndm_state = NUD_NOARP; f.ndm_flags = NTF_SELF;
    nl_head(&q, RTM_NEWNEIGH, NEW, &f, 12); nl_put(&q, NDA_LLADDR, mac, 6); ask("an entry of a device's own", 0); struct ndmsg all = { .ndm_family = 7 }; dump("devices' own tables", RTM_GETNEIGH, &all, 12, BIT(NDA_CACHEINFO)); nl_head(&q, RTM_DELNEIGH, 0, &f, 12); nl_put(&q, NDA_LLADDR, mac, 6); ask("and away", 0); }
  sorted("/proc/net/dev_mcast"); link_(RTM_NEWLINK, 0, "n0"); nl_str(&q, IFLA_IFNAME, "renamed"); ask("a new name", 0); link_(RTM_DELLINK, 0, "lo"); ask("lo can't go", 0); link_(RTM_DELLINK, 0, "renamed"); ask("gone, and its peer", 0); link_(RTM_GETLINK, 0, 0); nl_str(&q, IFLA_IFNAME, "n1"); ask("the peer", 0); link_(RTM_DELLINK, 0, 0); nl_u32(&q, IFLA_GROUP, 9); ask("a group that has none", 0); link_(RTM_DELLINK, 0, "t0"); ask("the one whose peer is far", 0);
  nap(50); nl_quiet = 1; tell("the groups had something to say", nl_events(&e, 0)); nl_quiet = 0;
}

static void addr(const char *w, int type, int flags, const char *dev, int plen, addr_t x, addr_t *far, u32 fl, u32 valid, u32 prefd, const char *label) {
  struct ifaddrmsg m = { x.v4.sin_family, plen, fl, 0, dev ? ifindex(dev) : 0 }; int n = ip_len(&x); nl_head(&q, type, flags, &m, 8); nl_put(&q, IFA_LOCAL, ip_of(&x), n); nl_put(&q, IFA_ADDRESS, ip_of(far ? far : &x), n);
  if (fl) nl_u32(&q, IFA_FLAGS, fl); if (valid) { struct ifa_cacheinfo c = { prefd, valid, 0, 0 }; nl_put(&q, IFA_CACHEINFO, &c, sizeof c); } if (label) nl_str(&q, IFA_LABEL, label); ask(w, BIT(IFA_CACHEINFO));
}
void addresses(void) {
  unshared(); nl_open(&q, NETLINK_ROUTE); pair("n0", "n1", -1, 0); quiet("/proc/sys/net/ipv6/conf/n0/accept_dad", "1"); quiet("/proc/sys/net/ipv6/conf/n0/dad_transmits", "1"); up("n0", 1); up("n1", 1); u32 no = IFA_F_NODAD; addr_t far = a4(10, 9, 0, 9, 0), far6 = a6(0xfd09, 9, 0);
  addr("one", RTM_NEWADDR, NEW, "n0", 24, a4(10, 5, 0, 1, 0), 0, 0, 0, 0, "n0:one"); addr("again", RTM_NEWADDR, NEW, "n0", 24, a4(10, 5, 0, 1, 0), 0, 0, 0, 0, 0); addr("a second in the same net", RTM_NEWADDR, NEW, "n0", 24, a4(10, 5, 0, 2, 0), 0, 0, 0, 0, 0); addr("one end, another", RTM_NEWADDR, NEW, "n0", 32, a4(10, 9, 0, 1, 0), &far, 0, 0, 0, 0);
  addr("for a time", RTM_NEWADDR, NEW, "n0", 16, a4(10, 6, 0, 1, 0), 0, 0, 1000, 500, 0); addr("for a wrong time", RTM_NEWADDR, NEW, "n0", 16, a4(10, 7, 0, 1, 0), 0, 0, 10, 500, 0); addr("40 bits", RTM_NEWADDR, NEW, "n0", 40, a4(10, 8, 0, 1, 0), 0, 0, 0, 0, 0); addr("on lo", RTM_NEWADDR, NEW, "lo", 32, a4(10, 8, 0, 3, 0), 0, 0, 0, 0, 0);
  addr("six", RTM_NEWADDR, NEW, "n0", 64, a6(0xfd05, 1, 0), 0, no, 0, 0, 0); addr("again", RTM_NEWADDR, NEW, "n0", 64, a6(0xfd05, 1, 0), 0, no, 0, 0, 0); addr("replaced, for a time", RTM_NEWADDR, NLM_F_REPLACE, "n0", 64, a6(0xfd05, 1, 0), 0, no, 1000, 500, 0); addr("two ends", RTM_NEWADDR, NEW, "n0", 128, a6(0xfd09, 1, 0), &far6, no, 0, 0, 0); addr("of many", RTM_NEWADDR, NEW, "n0", 64, a6(0xff02, 0x77, 0), 0, 0, 0, 0, 0); addr("without its route", RTM_NEWADDR, NEW, "n0", 64, a6(0xfd06, 1, 0), 0, no | IFA_F_NOPREFIXROUTE, 0, 0, 0);
  /* the same address on both ends: the one that comes second finds the first */
  addr("the first", RTM_NEWADDR, NEW, "n1", 64, a6(0xfd08, 8, 0), 0, no, 0, 0, 0); addr("its double", RTM_NEWADDR, NEW, "n0", 64, a6(0xfd08, 8, 0), 0, 0, 0, 0, 0); nap(3000); dumps("after three seconds"); sorted("/proc/net/if_inet6");
  for (int k = 0; k < 2; k++) addr(k ? "gone already" : "gone", RTM_DELADDR, 0, "n0", 24, a4(10, 5, 0, 1, 0), 0, 0, 0, 0, 0); for (int k = 0; k < 2; k++) addr(k ? "gone already" : "gone", RTM_DELADDR, 0, "n0", 64, a6(0xfd05, 1, 0), 0, 0, 0, 0, 0);
  quiet("/proc/sys/net/ipv6/conf/n0/disable_ipv6", "1"); dumps("less"); up("n0", 0); up("n0", 1); quiet("/proc/sys/net/ipv6/conf/n0/disable_ipv6", "0");
  /* the old way, by ioctl */
  long f = sock(INET, DGRAM, 0), g = sock(INET6, DGRAM, 0); struct ifreq r; static const struct { const char *w; int a, b; } o[] = { { "address", SIOCSIFADDR, SIOCGIFADDR }, { "mask", SIOCSIFNETMASK, SIOCGIFNETMASK }, { "broadcast", SIOCSIFBRDADDR, SIOCGIFBRDADDR }, { "other end", SIOCSIFDSTADDR, SIOCGIFDSTADDR } };
  for (int k = 0; k < 4; k++) { memset(&r, 0, sizeof r); memcpy(r.ifr_name, "n1:old", 7); addr_t x = k == 1 ? a4(255, 255, 0, 0, 0) : k == 2 ? a4(10, 20, 255, 255, 0) : a4(10, 20, 0, 1 + k, 0); memcpy(&r.ifr_addr, &x, 16); long u = sys(ioctl, f, o[k].a, &r); memset(&r.ifr_addr, 0, 16); long v = sys(ioctl, f, o[k].b, &r); s("old "); s(o[k].w); s(": "); num(u); put(' '); num(v); put(' '); hexes(&r.ifr_addr, 16); end(); }
  struct { struct in6_addr a; u32 plen; int i; } six; addr_t x = a6(0xfd0a, 1, 0); six.a = x.v6.sin6_addr; six.plen = 64; six.i = ifindex("n1"); tell("old six: there, twice, gone, twice", sys(ioctl, g, SIOCSIFADDR, &six), sys(ioctl, g, SIOCSIFADDR, &six), sys(ioctl, g, SIOCDIFADDR, &six), sys(ioctl, g, SIOCDIFADDR, &six));
  static u8 all[2048]; struct ifconf c; c.ifc_len = sizeof all; c.ifc_buf = (void *)all; long k = sys(ioctl, f, SIOCGIFCONF, &c); s("all of them: "); num(k); put(' '); num(c.ifc_len); put(' '); hex(sum(all, c.ifc_len)); end();
}

static void route(int type, int flags, addr_t x, int plen, addr_t *via, const char *dev, int kind, u32 table, u32 prio) {
  struct rtmsg m = { .rtm_family = x.v4.sin_family, .rtm_dst_len = plen, .rtm_table = table < 256 ? table : 0, .rtm_protocol = 4, .rtm_scope = via || kind != 1 || ip_len(&x) == 16 ? 0 : RT_SCOPE_LINK, .rtm_type = kind }; if (type == RTM_DELROUTE) m.rtm_scope = RT_SCOPE_NOWHERE;
  nl_head(&q, type, flags, &m, 12); nl_put(&q, RTA_DST, ip_of(&x), ip_len(&x)); if (via) nl_put(&q, RTA_GATEWAY, ip_of(via), ip_len(via)); if (dev) nl_u32(&q, RTA_OIF, ifindex(dev)); if (table > 255) nl_u32(&q, RTA_TABLE, table); if (prio) nl_u32(&q, RTA_PRIORITY, prio);
}
#define ROUTE(w, ...) (route(__VA_ARGS__), ask(w, BIT(RTA_CACHEINFO)))
static void look(const char *w, addr_t x, addr_t *from, u32 mark, const char *dev, int fl) {
  int n = ip_len(&x); struct rtmsg m = { .rtm_family = x.v4.sin_family, .rtm_dst_len = n * 8, .rtm_src_len = from ? n * 8 : 0, .rtm_flags = fl }; nl_head(&q, RTM_GETROUTE, 0, &m, 12); nl_put(&q, RTA_DST, ip_of(&x), n); if (from) nl_put(&q, RTA_SRC, ip_of(from), n); if (mark) nl_u32(&q, RTA_MARK, mark); if (dev) nl_u32(&q, RTA_IIF, ifindex(dev)); ask(w, BIT(RTA_CACHEINFO));
}
static void metrics(int six) { nl_in(&q, RTA_METRICS); nl_u32(&q, RTAX_MTU, 1300); nl_u32(&q, RTAX_INITCWND, 5); nl_u32(&q, RTAX_HOPLIMIT, 33); nl_str(&q, RTAX_CC_ALGO, "reno"); nl_u32(&q, RTAX_FEATURES, 1); nl_out(&q); if (!six) nl_u32(&q, RTA_FLOW, 0x20003); }
static int fam_;
static void rule(int type, int act) { struct fib_rule_hdr h = { .family = fam_, .action = act }; nl_head(&q, type, type == RTM_NEWRULE ? NEW : 0, &h, 12); }
#define RULE(w, type, act, ...) do { rule(type, act); __VA_ARGS__; ask(w, 0); } while (0)
static addr_t X(int n) { return fam_ == INET6 ? a6(0xfd30 + n, 0, 0) : a4(10, 30 + n, 0, 0, 0); }
void routes(void) {
  struct three t; three(&t); nl_open(&q, NETLINK_ROUTE); addr_t g = a4(10, 1, 0, 1, 0), g6 = a6(0xfd01, 1, 0), bad = a4(9, 9, 9, 9, 0), bad6 = a6(0xfd99, 9, 0);
  for (int six = 0; six < 2; six++) {
    addr_t *v = six ? &g6 : &g, *no = six ? &bad6 : &bad; int full = six ? 128 : 32, net = six ? 64 : 24; fam_ = six ? INET6 : INET; s(six ? "routes of version 6" : "routes of version 4"); end();
    ROUTE("through the middle", RTM_NEWROUTE, NEW, X(0), net, v, 0, 1, 254, 0); ROUTE("again", RTM_NEWROUTE, NEW, X(0), net, v, 0, 1, 254, 0); ROUTE("appended", RTM_NEWROUTE, NLM_F_CREATE | NLM_F_APPEND, X(0), net, 0, "a0", 1, 254, 0); ROUTE("replaced", RTM_NEWROUTE, NLM_F_REPLACE, X(0), net, v, "a0", 1, 254, 0); ROUTE("replaced, not there", RTM_NEWROUTE, NLM_F_REPLACE, X(9), net, v, "a0", 1, 254, 0); ROUTE("by nobody", RTM_NEWROUTE, NEW, X(1), net, no, 0, 1, 254, 0);
    ROUTE("blackhole", RTM_NEWROUTE, NEW, X(2), net, 0, 0, RTN_BLACKHOLE, 254, 0); ROUTE("unreachable", RTM_NEWROUTE, NEW, X(3), net, 0, 0, RTN_UNREACHABLE, 254, 0); ROUTE("prohibit", RTM_NEWROUTE, NEW, X(4), net, 0, 0, RTN_PROHIBIT, 254, 0); ROUTE("throw", RTM_NEWROUTE, NEW, X(5), net, 0, 0, RTN_THROW, 254, 0); ROUTE("another table", RTM_NEWROUTE, NEW, X(6), net, v, 0, 1, 1000, 0); ROUTE("a second price", RTM_NEWROUTE, NEW, X(0), net, v, 0, 1, 254, 700); ROUTE("too long", RTM_NEWROUTE, NEW, X(0), full + 1, v, 0, 1, 254, 0); if (!six) ROUTE("bits beyond", RTM_NEWROUTE, NEW, a4(10, 40, 0, 1, 0), 24, v, 0, 1, 254, 0);
    route(RTM_NEWROUTE, NEW, X(7), net, v, 0, 1, 254, 0); metrics(six); nl_u32(&q, RTA_MARK, 3); ask("with a mark", 0); route(RTM_NEWROUTE, NLM_F_CREATE | NLM_F_REPLACE, X(7), net, v, 0, 1, 254, 0); metrics(six); ask("with metrics", 0);
    route(RTM_NEWROUTE, NEW, X(8), net, 0, 0, 1, 254, 0); ((struct rtmsg *)(q.b + 16))->rtm_scope = 0; { int k = q.n; nl_put(&q, RTA_MULTIPATH, 0, 0); for (int i = 0; i < 2; i++) { int o = q.n; struct rtnexthop h = { 0, 0, i ? 3 : 0, ifindex("a0") }; addr_t w = six ? a6(0xfd01, 1 + i * 7, 0) : a4(10, 1, 0, 1 + i * 7, 0); memcpy(q.b + o, &h, 8); q.n += 8; nl_put(&q, RTA_GATEWAY, ip_of(&w), ip_len(&w)); ((struct rtnexthop *)(q.b + o))->rtnh_len = q.n - o; } ((struct nlattr *)(q.b + k))->nla_len = q.n - k; } ask("two ways", 0);
    look("asked: there", X(0), 0, 0, 0, 0); look("asked: the table's own entry", X(0), 0, 0, 0, RTM_F_FIB_MATCH); look("asked: blackhole", X(2), 0, 0, 0, 0); look("asked: unreachable", X(3), 0, 0, 0, 0); look("asked: prohibit", X(4), 0, 0, 0, 0); look("asked: metrics", X(7), 0, 0, 0, 0); look("asked: as if it came in", X(0), v, 0, "a0", 0); look("asked: ourselves", six ? a6(0xfd01, 2, 0) : a4(10, 1, 0, 2, 0), 0, 0, 0, 0); look("asked: many", six ? a6(0xff02, 1, 0) : a4(224, 0, 0, 1, 0), 0, 0, 0, 0);
    for (int k = 0; k < 2; k++) RULE(k ? "the same again" : "mark 7: that table", RTM_NEWRULE, FR_ACT_TO_TBL, nl_u32(&q, FRA_TABLE, 1000); nl_u32(&q, FRA_FWMARK, 7); nl_u32(&q, FRA_FWMASK, 0xff); nl_u32(&q, FRA_PRIORITY, 100));
    RULE("from a device", RTM_NEWRULE, FR_ACT_PROHIBIT, nl_str(&q, FRA_IIFNAME, "a0"); nl_u32(&q, FRA_PRIORITY, 101); nl_u32(&q, FRA_SUPPRESS_PREFIXLEN, 3)); RULE("to a device", RTM_NEWRULE, FR_ACT_UNREACHABLE, nl_str(&q, FRA_OIFNAME, "nowhere"); nl_u32(&q, FRA_PRIORITY, 102)); RULE("a jump", RTM_NEWRULE, FR_ACT_GOTO, nl_u32(&q, FRA_GOTO, 200); nl_u32(&q, FRA_PRIORITY, 103); nl_u32(&q, FRA_FWMARK, 99)); RULE("its end", RTM_NEWRULE, FR_ACT_NOP, nl_u32(&q, FRA_PRIORITY, 200)); RULE("a jump back", RTM_NEWRULE, FR_ACT_GOTO, nl_u32(&q, FRA_GOTO, 100); nl_u32(&q, FRA_PRIORITY, 201));
    RULE("ports, a protocol, a user", RTM_NEWRULE, FR_ACT_TO_TBL, nl_u32(&q, FRA_TABLE, 1000); nl_u32(&q, FRA_PRIORITY, 104); struct fib_rule_port_range p = { 7000, 7010 }; nl_put(&q, FRA_DPORT_RANGE, &p, 4); nl_u8(&q, FRA_IP_PROTO, 17); struct fib_rule_uid_range u = { 5, 9 }; nl_put(&q, FRA_UID_RANGE, &u, 8)); RULE("ports the wrong way", RTM_NEWRULE, FR_ACT_TO_TBL, nl_u32(&q, FRA_TABLE, 1000); struct fib_rule_port_range p = { 9, 2 }; nl_put(&q, FRA_DPORT_RANGE, &p, 4)); RULE("without a table", RTM_NEWRULE, FR_ACT_TO_TBL, );
    look("asked with the mark", X(6), 0, 7, 0, 0); look("asked without", X(6), 0, 0, 0, 0); dumps(six ? "all, with 6's" : "all, with 4's");
    RULE("one away", RTM_DELRULE, 0, nl_u32(&q, FRA_PRIORITY, 100)); RULE("not there", RTM_DELRULE, 0, nl_u32(&q, FRA_PRIORITY, 777)); ROUTE("gone", RTM_DELROUTE, 0, X(0), net, 0, 0, 0, 254, 0); ROUTE("gone, the dearer", RTM_DELROUTE, 0, X(0), net, 0, 0, 0, 254, 700); ROUTE("nothing left", RTM_DELROUTE, 0, X(0), net, 0, 0, 0, 254, 0); look("asked again", X(0), 0, 0, 0, 0);
  }
  /* the old way */
  long f = sock(INET, DGRAM, 0), f6 = sock(INET6, DGRAM, 0); struct { u64 p1; u8 dst[16], gw[16], mask[16]; u16 fl; short p2; u64 p3; void *p4; short metric; char *dev; u64 mtu, win; u16 irtt; } o; memset(&o, 0, sizeof o); addr_t d = a4(10, 60, 0, 0, 0), m = a4(255, 255, 0, 0, 0); memcpy(o.dst, &d, 16); memcpy(o.gw, &g, 16); memcpy(o.mask, &m, 16); o.fl = 3; o.metric = 4; o.mtu = 1200;
  tell("the old way: there, twice, gone, twice", sys(ioctl, f, SIOCADDRT, &o), sys(ioctl, f, SIOCADDRT, &o), sys(ioctl, f, SIOCDELRT, &o), sys(ioctl, f, SIOCDELRT, &o)); sys(ioctl, f, SIOCADDRT, &o);
  struct { struct in6_addr d, s, g; u32 type; u16 dl, sl; u32 metric; u64 info; u32 fl; int i; } o6; memset(&o6, 0, sizeof o6); addr_t d6 = a6(0xfd60, 0, 0); o6.d = d6.v6.sin6_addr; o6.g = g6.v6.sin6_addr; o6.dl = 64; o6.metric = 9; o6.fl = 3;
  tell("and of six", sys(ioctl, f6, SIOCADDRT, &o6), sys(ioctl, f6, SIOCADDRT, &o6), sys(ioctl, f6, SIOCDELRT, &o6), sys(ioctl, f6, SIOCDELRT, &o6)); shown("/proc/net/route"); shown("/proc/net/fib_trie"); shown("/proc/net/rt_acct");
}

static void hop(const char *w, u32 id, addr_t *via, const char *dev, int black) { struct nhmsg m = { .nh_family = via ? via->v4.sin_family : INET, .nh_protocol = 4 }; nl_head(&q, RTM_NEWNEXTHOP, NEW, &m, 8); nl_u32(&q, NHA_ID, id); if (via) nl_put(&q, NHA_GATEWAY, ip_of(via), ip_len(via)); if (dev) nl_u32(&q, NHA_OIF, ifindex(dev)); if (black) nl_put(&q, NHA_BLACKHOLE, 0, 0); ask(w, 0); }
static void group(const char *w, u32 id, int n, u32 a, u32 b, int type) { struct nhmsg m = { .nh_protocol = 4 }; struct nexthop_grp g[2]; memset(g, 0, sizeof g); g[0].id = a; g[1].id = b; g[1].weight = 1; nl_head(&q, RTM_NEWNEXTHOP, NEW, &m, 8); nl_u32(&q, NHA_ID, id); nl_put(&q, NHA_GROUP, g, n * sizeof *g); nl_u16(&q, NHA_GROUP_TYPE, type); if (type == NEXTHOP_GRP_TYPE_RES) { nl_in(&q, NHA_RES_GROUP); nl_u16(&q, NHA_RES_GROUP_BUCKETS, 8); nl_u32(&q, NHA_RES_GROUP_IDLE_TIMER, 6000); nl_out(&q); } ask(w, 0); }
void hops(void) {
  struct three t; three(&t); nl_open(&q, NETLINK_ROUTE); addr_t g = a4(10, 1, 0, 1, 0), g6 = a6(0xfd01, 1, 0), g2 = a4(10, 1, 0, 8, 0); struct nhmsg m = { 0 };
  hop("a next hop", 1, &g, "a0", 0); hop("again", 1, &g, "a0", 0); hop("of six", 2, &g6, "a0", 0); hop("a black one", 3, 0, 0, 1); hop("a device", 4, 0, "a0", 0); hop("without a device", 5, &g, 0, 0); hop("a second", 6, &g2, "a0", 0);
  group("a group", 10, 2, 1, 6, 0); group("with a stranger", 11, 2, 1, 99, 0); group("twice the same", 12, 2, 1, 1, 0); group("with a black one", 13, 2, 1, 3, 0); group("one that remembers", 14, 2, 1, 6, NEXTHOP_GRP_TYPE_RES); group("a group of a group", 15, 1, 10, 0, 0); group("black alone", 16, 1, 3, 0, 0);
  for (int k = 0; k < 4; k++) { static const u32 id[] = { 1, 10, 14, 55 }; route(RTM_NEWROUTE, NEW, a4(10, 70 + k, 0, 0, 0), 24, 0, 0, 1, 254, 0); ((struct rtmsg *)(q.b + 16))->rtm_scope = 0; nl_u32(&q, RTA_NH_ID, id[k]); ask("a route by it", 0); if (!k) look("asked", a4(10, 70, 0, 7, 0), 0, 0, 0, 0); }
  for (int k = 0; k < 2; k++) { route(RTM_NEWROUTE, NEW, a6(0xfd70 + k, 0, 0), 64, 0, 0, 1, 254, 0); nl_u32(&q, RTA_NH_ID, 2 - k); ask(k ? "of six by one of four" : "of six by it", 0); }
  dumps("all of it"); nl_head(&q, RTM_GETNEXTHOPBUCKET, DUMP, &m, 8); nl_u32(&q, NHA_ID, 14); ask("its buckets", BIT(NHA_RES_BUCKET)); nl_head(&q, RTM_GETNEXTHOP, DUMP, &m, 8); nl_put(&q, NHA_GROUPS, 0, 0); ask("groups alone", 0); nl_head(&q, RTM_GETNEXTHOP, 0, &m, 8); nl_u32(&q, NHA_ID, 10); nl_u32(&q, NHA_OP_FLAGS, 1); ask("one, with its numbers", 0);
  for (int k = 0; k < 2; k++) { nl_head(&q, RTM_DELNEXTHOP, 0, &m, 8); nl_u32(&q, NHA_ID, 1); ask(k ? "twice" : "one away", 0); } dumps("what is left"); up("a0", 0); dumps("its device is down");
}

void queues(void) {
  unshared(); nl_open(&q, NETLINK_ROUTE); pair("n0", "n1", -1, 0); up("n0", 1); up("n1", 1); static const char *const kind[] = { "pfifo", "bfifo", "pfifo_fast", "pfifo_head_drop", "noqueue", "mq", "htb", "nothing" }; u64 V = BIT(TCA_STATS) | BIT(TCA_STATS2); addr_on(INET, "n0", a4(10, 5, 0, 1, 0), 24, 0); int n0 = ifindex("n0");
  for (int k = 0; k < 8; k++) {
    struct tcmsg t = { .tcm_ifindex = n0, .tcm_parent = TC_H_ROOT, .tcm_handle = 0x10000 * (k + 1) }, g = { .tcm_ifindex = n0 }; nl_head(&q, RTM_NEWQDISC, NLM_F_CREATE | NLM_F_REPLACE, &t, 20); nl_str(&q, TCA_KIND, kind[k]); if (k < 2) { struct tc_fifo_qopt o = { k ? 9000 : 6 }; nl_put(&q, TCA_OPTIONS, &o, 4); } s("the queue "); s(kind[k]); end(); ask("  the answer", V); dump("  now", RTM_GETQDISC, &g, 20, V); dump("  classes", RTM_GETTCLASS, &g, 20, V); g.tcm_parent = TC_H_ROOT; dump("  filters", RTM_GETTFILTER, &g, 20, 0);
    long f = sock(INET, DGRAM, 0), r = 0; set(f, 1, SO_BROADCAST, 1); addr_t all = a4(10, 5, 0, 255, 7); for (int i = 0; i < 9; i++) r += send_to(f, big, 100, 0, &all); tell("  sent through it", r); sys(close, f);
  }
  struct tcmsg t = { .tcm_ifindex = n0, .tcm_parent = TC_H_ROOT, .tcm_info = 0x03000300 }, bl = { .tcm_ifindex = -1, .tcm_parent = 5 }; for (int k = 0; k < 3; k++) { nl_head(&q, RTM_NEWTFILTER, NEW, &t, 20); nl_str(&q, TCA_KIND, k == 0 ? "u32" : k == 1 ? "flower" : "basic"); ask("a filter", 0); } nl_head(&q, RTM_NEWCHAIN, NEW, &t, 20); nl_u32(&q, TCA_CHAIN, 5); ask("a chain", 0); dump("chains", RTM_GETCHAIN, &t, 20, 0); dump("filters of a block", RTM_GETTFILTER, &bl, 20, 0);
  struct tcamsg a = { 0 }; for (int k = 0; k < 3; k++) { nl_head(&q, k == 1 ? RTM_NEWACTION : k ? RTM_DELACTION : RTM_GETACTION, k == 1 ? NEW : k ? 0 : DUMP, &a, 4); nl_in(&q, 1); nl_in(&q, 1); nl_str(&q, 1, "gact"); nl_out(&q); nl_out(&q); ask("an action", 0); } nl_head(&q, RTM_NEWACTION, NEW, &a, 4); ask("none", 0);
  t.tcm_info = 0; t.tcm_handle = 0x10000; nl_head(&q, RTM_DELQDISC, 0, &t, 20); ask("away with the first", V); t.tcm_handle = 0; nl_head(&q, RTM_DELQDISC, 0, &t, 20); ask("away with what is there", V); nl_head(&q, RTM_NEWQDISC, NEW, &t, 20); ask("without a kind", V); struct tcmsg i = { .tcm_ifindex = n0, .tcm_parent = TC_H_INGRESS, .tcm_handle = 0xffff0000 }; nl_head(&q, RTM_NEWQDISC, NEW, &i, 20); nl_str(&q, TCA_KIND, "clsact"); ask("one for what comes in", V);
  shown("/proc/sys/net/core/default_qdisc"); path_("/proc/sys/net/core/default_qdisc", "nothing"); shown("/proc/net/psched");
  /* one with three queues: a queue of queues */
  struct ifinfomsg l = { 0 }; nl_head(&q, RTM_NEWLINK, NEW, &l, 16); nl_str(&q, IFLA_IFNAME, "m0"); nl_u32(&q, IFLA_NUM_TX_QUEUES, 3); nl_u32(&q, IFLA_NUM_RX_QUEUES, 2); nl_in(&q, IFLA_LINKINFO); nl_str(&q, IFLA_INFO_KIND, "netkit"); nl_in(&q, IFLA_INFO_DATA); nl_in(&q, IFLA_NETKIT_PEER_INFO); memcpy(q.b + q.n, &l, 16); q.n += 16; nl_str(&q, IFLA_IFNAME, "m1"); nl_out(&q); nl_out(&q); nl_out(&q); ask("three queues", 0); up("m0", 1); up("m1", 1);
  struct tcmsg r = { .tcm_ifindex = ifindex("m0"), .tcm_parent = TC_H_ROOT }, all = { .tcm_ifindex = r.tcm_ifindex }; nl_head(&q, RTM_NEWQDISC, NLM_F_CREATE | NLM_F_REPLACE, &r, 20); nl_str(&q, TCA_KIND, "mq"); ask("a queue of queues", V); dump("  now", RTM_GETQDISC, &all, 20, V); dump("  classes", RTM_GETTCLASS, &all, 20, V);
#define Q "/sys/class/net/m0/queues/"
  shown(Q "tx-1/xps_cpus"); path_(Q "tx-1/xps_cpus", "1"); shown(Q "tx-1/xps_cpus"); path_(Q "rx-1/rps_cpus", "1"); shown(Q "rx-1/rps_cpus"); path_(Q "rx-1/rps_flow_cnt", "32"); shown(Q "rx-1/rps_flow_cnt"); shown(Q "tx-1/tx_timeout"); shown(Q "tx-1/traffic_class"); path_(Q "tx-1/tx_maxrate", "5");
}

void neighbours(void) {
  struct three t; three(&t); nl_open(&q, NETLINK_ROUTE); u8 mac[6] = { 2, 0, 0, 0, 9, 9 }; int a0 = ifindex("a0"); long f;
  for (int six = 0; six < 2; six++) {
    addr_t x = six ? a6(0xfd01, 0x33, 0) : a4(10, 1, 0, 33, 0); u8 fam = six ? INET6 : INET;
#define NEAR(w, type, flags, st, fl, ...) do { struct ndmsg h = { .ndm_family = fam, .ndm_ifindex = a0, .ndm_state = st, .ndm_flags = fl }; nl_head(&q, type, flags, &h, 12); nl_put(&q, NDA_DST, ip_of(&x), ip_len(&x)); __VA_ARGS__; ask(w, BIT(NDA_CACHEINFO)); } while (0)
    NEAR("a neighbour for good", RTM_NEWNEIGH, NEW, NUD_PERMANENT, 0, nl_put(&q, NDA_LLADDR, mac, 6); nl_u8(&q, NDA_PROTOCOL, 4)); NEAR("again", RTM_NEWNEIGH, NEW, NUD_PERMANENT, 0, nl_put(&q, NDA_LLADDR, mac, 6)); mac[5]++; NEAR("moved", RTM_NEWNEIGH, NLM_F_REPLACE, NUD_NOARP, NTF_ROUTER, nl_put(&q, NDA_LLADDR, mac, 6)); NEAR("asked for", RTM_GETNEIGH, 0, 0, 0, ); NEAR("a short address", RTM_NEWNEIGH, NLM_F_REPLACE, NUD_PERMANENT, 0, nl_put(&q, NDA_LLADDR, mac, 5)); NEAR("a proxy", RTM_NEWNEIGH, NEW, NUD_PERMANENT, NTF_PROXY, );
    struct ndmsg h = { .ndm_family = fam }; nl_head(&q, RTM_GETNEIGH, DUMP, &h, 12); nl_u32(&q, NDA_IFINDEX, a0); ask("all here", BIT(NDA_CACHEINFO) | BIT(NDA_PROBES)); shown("/proc/net/arp"); NEAR("the proxy away", RTM_DELNEIGH, 0, 0, NTF_PROXY, ); NEAR("the neighbour away", RTM_DELNEIGH, 0, 0, 0, ); NEAR("twice", RTM_DELNEIGH, 0, 0, 0, );
    struct ndtmsg d = { .ndtm_family = fam }; dump("the table's settings", RTM_GETNEIGHTBL, &d, 4, BIT(NDTA_CONFIG) | BIT(NDTA_STATS) | BIT(NDTA_PARMS)); nl_head(&q, RTM_SETNEIGHTBL, 0, &d, 4); nl_str(&q, NDTA_NAME, six ? "ndisc_cache" : "arp_cache"); nl_in(&q, NDTA_PARMS); nl_u32(&q, NDTPA_IFINDEX, a0); nl_u32(&q, NDTPA_APP_PROBES, 0); nl_u32(&q, NDTPA_MCAST_PROBES, 2); nl_u64(&q, NDTPA_RETRANS_TIME, 100); nl_out(&q); ask("changed", 0);
    shown(six ? "/proc/sys/net/ipv6/neigh/a0/mcast_solicit" : "/proc/sys/net/ipv4/neigh/a0/mcast_solicit"); shown(six ? "/proc/sys/net/ipv6/neigh/a0/retrans_time_ms" : "/proc/sys/net/ipv4/neigh/a0/retrans_time_ms");
    /* nobody there: told after the tries are over */
    addr_t none = six ? a6(0xfd01, 0x44, 9) : a4(10, 1, 0, 44, 9); f = sock(fam, DGRAM, 0); set(f, six ? IPPROTO_IPV6 : IPPROTO_IP, six ? IPV6_RECVERR : IP_RECVERR, 1); tell("to nobody", sys(connect, f, &none, size_of(&none)), sys(write, f, big, 10)); tell("told", wait_for(f, 1, 5000)); recv_msg(f, got, 100, ERRQ, "  what"); sys(close, f);
  }
  /* arp by hand */
  f = sock(INET, DGRAM, 0); for (int k = 0; k < 4; k++) { struct arpreq r; memset(&r, 0, sizeof r); addr_t x = a4(10, 1, 0, 55, 0); memcpy(&r.arp_pa, &x, 16); r.arp_ha.sa_family = 1; memcpy(r.arp_ha.sa_data, mac, 6); memcpy(r.arp_dev, "a0", 3); r.arp_flags = ATF_PERM | ATF_COM; long v = sys(ioctl, f, k == 0 ? SIOCSARP : k == 2 ? SIOCDARP : SIOCGARP, &r); s("arp by hand: "); num(v); put(' '); hex(r.arp_flags); put(' '); hexes(r.arp_ha.sa_data, 6); end(); }
  /* labels */
  struct ifaddrlblmsg l = { .ifal_family = INET6, .ifal_prefixlen = 48 }; addr_t x = a6(0xfd77, 0, 0); for (int k = 0; k < 5; k++) { l.ifal_prefixlen = k == 2 ? 128 : 48; nl_head(&q, k == 2 ? RTM_GETADDRLABEL : k > 2 ? RTM_DELADDRLABEL : RTM_NEWADDRLABEL, k > 1 ? 0 : NEW, &l, 12); nl_put(&q, IFAL_ADDRESS, &x.v6.sin6_addr, 16); if (k != 2) nl_u32(&q, IFAL_LABEL, 88); ask("a label", 0); }
}
