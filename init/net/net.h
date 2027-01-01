/* What the parts of the eighth process 1 share: sockets, addresses, sums, netlink. Numbers and layouts from the uapi headers, included, not copied. Ours. */
#include "abi.h"
#include <asm/socket.h>
#include <linux/in.h>
#include <linux/in6.h>
#include <linux/ip.h>
#include <linux/ipv6.h>
#include <linux/tcp.h>
#include <linux/udp.h>
#include <linux/icmp.h>
#include <linux/icmpv6.h>
#include <linux/if.h>
#include <linux/if_link.h>
#include <linux/if_addr.h>
#include <linux/if_arp.h>
#include <linux/if_ether.h>
#include <linux/netlink.h>
#include <linux/rtnetlink.h>
#include <linux/genetlink.h>
#include <linux/sockios.h>
#include <asm/ioctls.h>
enum { STREAM = 1, DGRAM = 2, RAW = 3, SEQ = 5, UNIX = 1, INET = 2, INET6 = 10, NETLINK = 16, XDP = 44, NB = 04000, DONTWAIT = 0x40, PEEK_ = 2, OOB = 1, TRUNC = 0x20, ERRQ = 0x2000, WAITALL = 0x100, MORE = 0x8000, CONFIRM = 0x800, FASTOPEN = 0x20000000, ZEROCOPY = 0x4000000 };
#define BIT(n) (1UL << (n))
extern u8 big[1 << 20], got[1 << 20];                      /* what is sent, and where it comes */
struct vec { void *p; u64 n; };
struct msg { void *name; u32 namelen, pad; struct vec *iov; u64 iovlen; void *control; u64 controllen; u32 flags, pad2; };
typedef union { struct sockaddr_in v4; struct sockaddr_in6 v6; u8 b[128]; } addr_t;

u64 sum(const void *p, u64 n); u64 sum_on(u64 h, const void *p, u64 n);
void hexes(const void *p, long n);
int is(const char *a, const char *b);
u16 swap2(u16 v); u32 swap4(u32 v);
addr_t a4(u8 a, u8 b, u8 c, u8 d, u16 port); addr_t a6(u16 head, u16 low, u16 port);      /* HEAD::LOW; 0 and 1 is ::1 */
u32 size_of(const addr_t *a);
long sock(int fam, int type, int proto);                   /* waits at most two seconds for anything */
long set(long f, int level, int name, long v); long get(long f, int level, int name);      /* one int; get gives the number or minus the error less 100000 */
long bound(int fam, int type, int proto, addr_t a);
long pull(long f, void *b, long n);                         /* reads until N came, the end or an error; how many, or the first answer's error */
void sorted(const char *p); void columns(const char *p, int n); void path_(const char *p, const char *w);                   /* write a word and tell */
long quiet(const char *p, const char *w);                    /* write a word */
void shown(const char *p); long lines(const char *p, void (*f)(char *l));
struct cm { u64 len; int level, type; u8 data[]; };
long send_to(long f, const void *b, long n, int fl, addr_t *a);
long recv_msg(long f, void *b, long n, int fl, const char *w); /* a message with its address's port and its control, told as W */
long wait_for(long f, short events, long t);                 /* poll */

/* netlink */
extern u64 mask_, over_[3]; extern const char *nl_deep;   /* paths of attributes, numbers with dots, * for any: 7.2{ is looked into, 7.2.1~ may vary; with a nl_deep an attribute that says it is a nest is looked into anyway */
 extern int nl_quiet, nl_raw;               /* attributes whose value may vary: only their length is told; nothing but the answer; one sum for each message */
struct nl { long fd; u32 seq; int n, headlen; u8 b[16384]; int nest[8], depth; };
void nl_open(struct nl *q, int proto);
void nl_head(struct nl *q, int type, int flags, const void *h, int n);
void nl_put(struct nl *q, int type, const void *p, int n); void nl_u8(struct nl *q, int t, u8 v); void nl_u16(struct nl *q, int t, u16 v); void nl_u32(struct nl *q, int t, u32 v); void nl_u64(struct nl *q, int t, u64 v); void nl_str(struct nl *q, int t, const char *v);
void nl_in(struct nl *q, int type); void nl_out(struct nl *q);
long nl_ask(struct nl *q, const char *w);                    /* send, tell every answer in order of their text, and the end's number */
long nl_events(struct nl *q, const char *w);
void nl_spec(struct nl *q, const char *sp);                  /* attributes in words: NUMBER, then { .. }, or b h w q (8 to 64 bits), H W Q (big end first), s (text), x (bytes in hexadecimal), z (nothing), :VALUE; w:@DEVICE its interface; +HEX bytes as they are */
long nl_say(struct nl *q, const char *w, int type, int flags, const void *h, int n, const char *sp);      /* one whole request */
int family(struct nl *q, const char *name);                  /* a generic family's number */
extern int answer_id;                                        /* the first u32 of the last message's header that a caller may want (its interface) */

/* namespaces and devices */
long unshared(void);                                         /* a network of its own, lo up; its file */
void lo_up(void);
long ifindex(const char *name);
void addr_on(int fam, const char *dev, addr_t a, int plen, int del);
void route_on(int fam, addr_t *dst, int plen, addr_t *via, const char *dev, int del);
void up(const char *dev, int on);
void pair(const char *a, const char *b, int peer_ns, u32 mode); /* two netkit devices, the second in the namespace of that file */
void veth_pair(long here, long there, const char *a, const char *b, int k);      /* two veth devices with receive offload */
struct three { long left, mid, right; };                      /* left a0 - ma, mb - b0 right; the middle forwards. 10.1.0.0/24 and 10.2.0.0/24, fd01::/64 and fd02::/64 */
void three(struct three *t); void in(long ns);
long tcp_pair(int fam, addr_t to, long *client, long *server, void (*opt)(long f, int listening));
long flow(const char *w, long from, long to, long total, long piece);
