/* Written after faults were planted in alp-8 and nine of them passed unnoticed (results/k4/alp-8.net-faults.tsv): for each whose effect a program can see, what shows it. Ours. */
#include "net.h"
#include <linux/devlink.h>
#include <linux/ethtool_netlink.h>
#include <linux/if_tun.h>
#include <linux/pkt_sched.h>
static struct nl g, e;
static long clock_(void) { long t[2]; sys(clock_gettime, 1, t); return t[0] * 1000 + t[1] / 1000000; }
/* what the listener heard of the policers, as it came: the command, the policer's number */
static void in_order(const char *w, int only) {
  s(w); put(':'); long n; while ((n = sys(recvfrom, e.fd, got, sizeof got, DONTWAIT, 0, 0)) > 0) for (long i = 0; i + 20 <= n;) { struct nlmsghdr *h = (void *)(got + i); int c = got[i + 16]; if ((c == DEVLINK_CMD_TRAP_POLICER_NEW || c == DEVLINK_CMD_TRAP_POLICER_DEL) && (!only || c == only)) for (u32 k = 20; k + 4 <= h->nlmsg_len;) { struct nlattr *a = (void *)(got + i + k); if ((a->nla_type & 0x3fff) == DEVLINK_ATTR_TRAP_POLICER_ID) { put(' '); num(c); put('/'); num(*(u32 *)(a + 1)); } if (a->nla_len < 4) break; k += (a->nla_len + 3) & ~3; } i += (h->nlmsg_len + 3) & ~3; }
  end();
}
void to_the_end(void);
void shown_(void) {
  long here = unshared();
  /* a device that knows one number of coalescing's: the others aren't told */
  { sys(mknodat, -100, "/tmp/tun", 0020600, 10 << 8 | 200); long f = file("/tmp/tun", 2); struct ifreq r; memset(&r, 0, sizeof r); memcpy(r.ifr_name, "tap0", 5); r.ifr_flags = IFF_TAP | IFF_NO_PI; tell("a tap", f >= 0, sys(ioctl, f, TUNSETIFF, &r)); nl_open(&g, NETLINK_GENERIC); int et = family(&g, "ethtool"); struct genlmsghdr h = { ETHTOOL_MSG_COALESCE_GET, 1, 0 }; nl_say(&g, "what it coalesces", et, 0, &h, 4, "1{ 2s:tap0 }"); sys(close, f); }
  /* a report's nests, each with its end */
  { int dl = family(&g, "devlink"); nl_open(&e, NETLINK_GENERIC); for (int i = 1; i < 64; i++) set(e.fd, 270, NETLINK_ADD_MEMBERSHIP, i); path_("/sys/bus/netdevsim/new_device", "6 1 1"); in_order("  policers put, in this order", DEVLINK_CMD_TRAP_POLICER_NEW);
#define DEV "1s:netdevsim 2s:netdevsim6 "
    struct genlmsghdr h = { DEVLINK_CMD_HEALTH_REPORTER_DIAGNOSE, 1, 0 }; nl_deep = "106{ 106.113~"; nl_say(&g, "a report", dl, 0, &h, 4, DEV "115s:dummy"); nl_deep = 0;
    /* the policers of a device that is made anew: which goes first */
    h.cmd = DEVLINK_CMD_RELOAD; nl_say(&g, "made anew", dl, 0, &h, 4, DEV); in_order("  policers gone and put, in this order", 0); path_("/sys/bus/netdevsim/del_device", "6"); }
  to_the_end();
  /* a rate that takes its time */
  { long there = unshared(); veth_pair(here, there, "w0", "w1", 7); in(there); addr_on(INET, "w1", a4(10, 7, 0, 2, 0), 24, 0); up("w1", 1); long ear = bound(INET, DGRAM, 0, a4(10, 7, 0, 2, 7200)); in(here); addr_on(INET, "w0", a4(10, 7, 0, 1, 0), 24, 0); up("w0", 1); nap(50); long f = sock(INET, DGRAM, 0); addr_t to = a4(10, 7, 0, 2, 7200); tell("a word", send_to(f, big, 10, 0, &to), sys(recvfrom, ear, got, 2000, 0, 0, 0));
    nl_open(&g, NETLINK_ROUTE); struct tcmsg m = { .tcm_ifindex = ifindex("w0"), .tcm_handle = 0x10000, .tcm_parent = TC_H_ROOT }; struct tc_tbf_qopt o = { .limit = 20000, .buffer = 450000, .rate = { .rate = 40000, .linklayer = 1, .cell_log = 3 } }; nl_head(&g, RTM_NEWQDISC, NLM_F_CREATE | NLM_F_EXCL, &m, sizeof m); nl_str(&g, TCA_KIND, "tbf"); nl_in(&g, TCA_OPTIONS); nl_put(&g, TCA_TBF_PARMS, &o, sizeof o); nl_out(&g); nl_ask(&g, "a slow bucket");
    long t = clock_(), k = 0; for (int i = 0; i < 6; i++) k += send_to(f, big, 1000, 0, &to) == 1000; tell("  sent", k); for (k = 0; k < 6 && sys(recvfrom, ear, got, 2000, 0, 0, 0) == 1000;) k++; t = clock_() - t; tell("  came, not before 100 ms", k, t >= 100); }
}
