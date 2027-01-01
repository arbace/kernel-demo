/* init4c.c: the first program of the boot with sockets and no card (plan/B4C.md; our own writing): the loopback device by ioctl and by
 * netlink, unix, UDP, ICMP, TCP, MPTCP and packet sockets over it in IPv4 and IPv6, addresses, routes and rules, message queues, a net of a
 * process's own, what /proc and /sys say of it all, and the end of the machine. What init.c's header says of the lines and of the
 * printer holds here; a port the kernel chose, a time and an inode's number are never printed. Only process 1 runs it: it changes the net. */

#define begin begin_b2
#include "init.c"
#undef begin

enum { NR_sendfile = 40, NR_connect = 42, NR_accept = 43, NR_sendto = 44, NR_recvfrom = 45, NR_sendmsg = 46, NR_recvmsg = 47, NR_shutdown = 48,
       NR_bind = 49, NR_listen = 50, NR_getsockname = 51, NR_getpeername = 52, NR_socketpair = 53, NR_setsockopt = 54, NR_getsockopt = 55,
       NR_mq_open = 240, NR_mq_unlink = 241, NR_mq_timedsend = 242, NR_mq_timedreceive = 243, NR_mq_getsetattr = 245, NR_unshare = 272 };
enum { UNIX = 1, INET = 2, INET6 = 10, NETLINK = 16, PACKET = 17, STREAM = 1, DGRAM = 2, RAW = 3, SEQPACKET = 5, DONTWAIT = 0x40, PEEK = 2, OOB = 1 };

struct sin { u16 family, port; u8 ip[4]; u64 zero; };
struct sin6 { u16 family, port; u32 flow; u8 ip[16]; u32 scope; };
struct sun { u16 family; char path[30]; };
struct sll { u16 family, protocol; i32 index; u16 hatype; u8 pkttype, halen, addr[8]; };
struct iov { void *base; u64 len; };
struct msghdr { void *name; u64 namelen; struct iov *iov; u64 iovlen; void *control; u64 controllen; u64 flags; };
struct ifreq { char name[16]; union { u8 b[24]; i32 i; short s; struct sin a; u64 q; } u; };
struct nl { u32 len; u16 type, flags; u32 seq, pid; };

static const u8 home[4] = { 127, 0, 0, 1 }, ten[4] = { 10, 0, 0, 1 }, group[4] = { 224, 0, 0, 99 };
static const u8 home6[16] = { [15] = 1 };
static struct sin sin;
static struct sin6 sin6;
static struct sll sll;
static struct ifreq ifr;
static u32 len;

static u16 net16(u32 v) { return (u16)((v & 255) << 8 | (v >> 8 & 255)); }
static void copy(void *to, const void *from, u64 n) { u8 *t = to; const u8 *f = from; while (n--) *t++ = *f++; }
static void zero(void *to, u64 n) { volatile u8 *t = to; while (n--) *t++ = 0; }
static i64 text(const char *s) { i64 n = 0; while (s[n]) n++; return n; }
static struct sin *at(const u8 *ip, u32 port) { zero(&sin, 16); sin.family = INET; sin.port = net16(port); copy(sin.ip, ip, 4); return &sin; }
static struct sin6 *at6(const u8 *ip, u32 port) { zero(&sin6, 28); sin6.family = INET6; sin6.port = net16(port); copy(sin6.ip, ip, 16); return &sin6; }
static i64 sock(int family, int type, int protocol) { return sys(NR_socket, family, type, protocol); }
static i64 setopt(i64 s, int level, int what, u32 v) { return sys(NR_setsockopt, s, level, what, &v, 4); }
static i64 opt(i64 s, int level, int what) { u32 v = 0; i64 n; len = 4; n = sys(NR_getsockopt, s, level, what, &v, &len); return n < 0 ? n : v; }
static void dotted(const u8 *ip) { u32 i; for (i = 0; i < 4; i++) { if (i) put("."); pnum(ip[i]); } }
static i64 ready(i64 s, u32 events)      /* what poll finds within a second */
{
	struct pollfd p = { (i32)s, (u16)events, 0 };
	i64 n = sys(NR_poll, &p, 1, 1000);
	return n <= 0 ? n : p.revents;
}
static i64 get(i64 s)                    /* a datagram or what a stream has, waited for a second at most */
{
	i64 n = ready(s, 1);
	return n <= 0 ? n ? n : -110 : sys(NR_recvfrom, s, &buf, sizeof buf, DONTWAIT, 0, 0);
}
static i64 fput(const char *path, const char *s)
{
	i64 n, f = open(path, WRONLY, 0);
	if (f < 0) return f;
	n = sys(NR_write, f, s, text(s));
	sys(NR_close, f);
	return n;
}
static void value(const char *path)      /* a file's text, on the line, up to its newline */
{
	i64 f = open(path, RDONLY, 0), n;
	put(" ");
	if (f < 0) { pnum(f); return; }
	n = sys(NR_read, f, &buf, 200);
	sys(NR_close, f);
	if (n < 0) { pnum(n); return; }
	buf.b[n] = 0;
	if (n && buf.b[n - 1] == '\n') buf.b[n - 1] = 0;
	put((char *)buf.b);
}
static void ends(i64 pid) { i32 status = 0; wait(pid, &status, 0); stat(status); }

/* ---- the device, by ioctl */
static i64 io(i64 s, u32 what) { copy(ifr.name, "lo", 3); return sys(NR_ioctl, s, what, &ifr); }
static void device(void)
{
	i64 s = sock(INET, DGRAM, 0), n;
	struct { i32 len; void *p; } conf = { 1024, &buf };
	put("lo, as it starts:");
	ok("socket", s);
	r("index", io(s, 0x8933) < 0 ? -1 : ifr.u.i);
	r("flags", io(s, 0x8913));
	x("are", (u16)ifr.u.s);
	r("mtu", io(s, 0x8921) < 0 ? -1 : ifr.u.i);
	r("address", io(s, 0x8915));
	r("a send", sys(NR_sendto, s, "x", 1, 0, at(home, 7), 16));
	r("names", sys(NR_ioctl, s, 0x8912, &conf));
	r("bytes", conf.len);
	nl();
	put("lo, up:");
	io(s, 0x8913);
	ifr.u.s |= 1;
	r("up", io(s, 0x8914));
	r("flags", io(s, 0x8913));
	x("are", (u16)ifr.u.s);
	r("address", io(s, 0x8915));
	put(" ");
	dotted(ifr.u.a.ip);
	r("mask", io(s, 0x891b));
	put(" ");
	dotted(ifr.u.a.ip);
	conf.len = 1024;
	r("names", sys(NR_ioctl, s, 0x8912, &conf));
	r("bytes", conf.len);
	n = sys(NR_ioctl, s, 0x8927, (copy(ifr.name, "none", 5), &ifr));
	r("no such device", n);
	sys(NR_close, s);
	nl();
	put("in /sys:");
	value("/sys/class/net/lo/mtu");
	value("/sys/class/net/lo/address");
	value("/sys/class/net/lo/operstate");
	value("/sys/class/net/lo/type");
	value("/sys/class/net/lo/statistics/tx_dropped");
	nl();
	show("/proc/net/if_inet6");
	show("/proc/net/route");
	show("/proc/net/fib_trie");
	show("/proc/net/ptype");
}

/* ---- netlink */
static u8 req[256];
static i64 nls;
static void head(u32 type, u32 flags, u32 body) { struct nl *h = (struct nl *)req; zero(req, sizeof req); h->len = 16 + body; h->type = (u16)type; h->flags = (u16)(flags | 1); h->seq = 1; }
static void attr(u32 type, const void *v, u32 n)
{
	struct nl *h = (struct nl *)req;
	*(u16 *)(req + h->len) = (u16)(n + 4);
	*(u16 *)(req + h->len + 2) = (u16)type;
	copy(req + h->len + 4, v, n);
	h->len += (n + 4 + 3) & ~3u;
}
static i64 ask(void)                     /* sent; an acknowledgement's word */
{
	i64 n = sys(NR_sendto, nls, req, ((struct nl *)req)->len, 0, 0, 0);
	if (n < 0) return n;
	n = get(nls);
	return n < 0 ? n : ((struct nl *)&buf)->type == 2 ? (i32)buf.w[4] : 1;
}
static i64 dump(i64 *bytes)              /* a dump's messages, counted to its end */
{
	i64 n = sys(NR_sendto, nls, req, ((struct nl *)req)->len, 0, 0, 0), all = 0, o;
	*bytes = 0;
	if (n < 0) return n;
	for (;;) {
		if ((n = get(nls)) <= 0) return n;
		for (o = 0; o + 16 <= n; o += (((struct nl *)(buf.b + o))->len + 3) & ~3u) {
			struct nl *h = (struct nl *)(buf.b + o);
			if (h->type == 3) return all;
			if (h->type == 2) return (i32)*(u32 *)(buf.b + o + 16);
			if (h->len < 16) return -1;
			all++;
			*bytes += h->len;
		}
	}
}
static void dumps(const char *what, u32 type, u32 body, u32 family)
{
	i64 b;
	head(type, 0x300, body);
	req[16] = (u8)family;
	r(what, dump(&b));
}
static void address(int add, const u8 *ip, u32 n, u32 prefix, int family)
{
	head(add ? 20 : 21, add ? 0x604 : 4, 8);         /* RTM_NEWADDR, RTM_DELADDR; acknowledged */
	req[16] = (u8)family; req[17] = (u8)prefix; req[18] = add ? 2 : 0;       /* IFA_F_NODAD */
	*(u32 *)(req + 20) = 1;
	attr(2, ip, n);
	attr(1, ip, n);
}
static void route(int add, const u8 *ip, u32 prefix, u32 type, u32 table)
{
	u32 lo = 1;
	head(add ? 24 : 25, add ? 0x604 : 4, 12);
	req[16] = INET; req[17] = (u8)prefix; req[20] = (u8)table; req[21] = 4; req[22] = type == 1 ? 253 : 0; req[23] = (u8)type;
	attr(1, ip, 4);
	if (type == 1) attr(4, &lo, 4);
}
static void rule(int add, u32 mark, u32 table)
{
	u32 first = 100;
	head(add ? 32 : 33, add ? 0x604 : 4, 12);
	req[16] = INET; req[20] = (u8)table; req[23] = 1;
	attr(6, &first, 4);
	attr(10, &mark, 4);
}
static void netlink(void)
{
	static const u8 far[4] = { 10, 9, 0, 0 }, one[4] = { 10, 9, 0, 1 }, fd1[16] = { 0xfd, [15] = 1 };
	i64 s, b;
	put("netlink:");
	ok("socket", nls = sock(NETLINK, RAW, 0));
	dumps("links", 18, 16, 0);
	dumps("addresses", 22, 8, 0);
	dumps("routes of IPv4", 26, 12, INET);
	dumps("rules", 34, 12, INET);
	dumps("of IPv6", 34, 12, INET6);
	dumps("tables of neighbours", 66, 20, INET);
	head(99, 4, 16);
	r("no such request", ask());
	nl();
	put("addresses and routes:");
	address(1, ten, 4, 24, INET);
	r("10.0.0.1/24", ask());
	r("again", ask());
	address(1, fd1, 16, 64, INET6);
	r("fd00::1/64", ask());
	dumps("addresses", 22, 8, 0);
	s = sock(INET, DGRAM, 0);
	r("nowhere", sys(NR_connect, s, at(one, 9), 16));
	route(1, far, 16, 1, 254);
	r("a route", ask());
	r("connect", sys(NR_connect, s, at(one, 9), 16));
	len = 16;
	r("from", sys(NR_getsockname, s, &sin, &len));
	put(" ");
	dotted(sin.ip);
	route(1, one, 32, 6, 254);                       /* a blackhole */
	r("a hole", ask());
	r("connect", sys(NR_connect, s, at(one, 9), 16));
	route(1, one, 32, 7, 100);                       /* unreachable, in a table of its own, for a mark */
	r("another table", ask());
	rule(1, 7, 100);
	r("its rule", ask());
	r("mark", setopt(s, 1, 36, 7));
	r("connect", sys(NR_connect, s, at(one, 9), 16));
	dumps("rules", 34, 12, INET);
	sys(NR_close, s);
	rule(0, 7, 100);
	r("undone", ask());
	route(0, one, 32, 7, 100);
	r("", ask());
	route(0, one, 32, 6, 254);
	r("", ask());
	route(0, far, 16, 1, 254);
	r("", ask());
	r("gone before", ask());
	nl();
	sys(NR_close, nls);
	put("generic netlink:");
	ok("socket", nls = sock(NETLINK, RAW, 16));
	head(16, 0x300, 4);                              /* the controller: CTRL_CMD_GETFAMILY */
	req[16] = 3; req[17] = 1;
	r("families", dump(&b));
	head(16, 0, 4);
	req[16] = 3; req[17] = 1;
	attr(2, "ethtool", 8);
	r("ethtool's", ask());
	x("the family", buf.b[16]);
	head(16, 0, 4);
	req[16] = 3; req[17] = 1;
	attr(2, "nonesuch", 9);
	r("none", ask());
	sys(NR_close, nls);
	nl();
}

/* ---- unix */
static i64 pass(i64 s, i64 f, const char *s1, i64 *got)         /* a message with a descriptor and the sender's names, sent over s and received at f */
{
	u64 c[8] = { 20, 1UL << 32 | 1, (u64)*got, 0, 0, 0, 0, 0 };       /* SOL_SOCKET, SCM_RIGHTS */
	struct iov v = { (void *)s1, (u64)text(s1) }, w = { &buf, 64 };
	struct msghdr m = { 0, 0, &v, 1, c, 24, 0 };
	i64 n = sys(NR_sendmsg, s, &m, 0);
	if (n < 0) return n;
	zero(c, sizeof c);
	m = (struct msghdr){ 0, 0, &w, 1, c, sizeof c, 0 };
	n = sys(NR_recvmsg, f, &m, 0);
	*got = (c[1] >> 32) == 1 ? (i32)c[2] : -1;
	return n;
}
static void unixes(void)
{
	static struct sun name = { UNIX, "/tmp/s" }, hidden = { UNIX, "\0of no file" }, none = { UNIX, "/tmp/none" };
	i32 p[2], q[2];
	i64 s, c, a, f, pid;
	struct { i32 pid; u32 uid, gid; } who = { 0, 9, 9 };
	put("unix, a pair:");
	r("stream", sys(NR_socketpair, UNIX, STREAM, 0, p));
	r("write", sys(NR_write, p[0], t_line, 15));
	r("peek", sys(NR_recvfrom, p[1], &buf, 4, PEEK, 0, 0));
	r("read", sys(NR_read, p[1], &buf, 64));
	r("out of band", sys(NR_sendto, p[0], "ab", 2, OOB, 0, 0));
	r("its mark", sys(NR_recvfrom, p[1], &buf, 1, OOB, 0, 0));
	yes("b", buf.b[0] == 'b');
	r("the rest", sys(NR_recvfrom, p[1], &buf, 64, DONTWAIT, 0, 0));
	f = open("/proc/version", RDONLY, 0);
	a = f;
	r("a descriptor sent", pass(p[0], p[1], "take this", &a));
	yes("another", a >= 0 && a != f);
	r("reads", sys(NR_read, a, &buf, 5));
	yes("Linux", same(buf.b, "Linux", 5));
	sys(NR_close, a);
	sys(NR_close, f);
	r("shutdown", sys(NR_shutdown, p[0], 1));
	r("read", sys(NR_read, p[1], &buf, 64));
	r("write", sys(NR_sendto, p[0], "x", 1, 0x4000, 0, 0));          /* MSG_NOSIGNAL */
	sys(NR_close, p[0]);
	sys(NR_close, p[1]);
	nl();
	put("unix, messages:");
	r("datagrams", sys(NR_socketpair, UNIX, DGRAM, 0, p));
	r("of packets", sys(NR_socketpair, UNIX, SEQPACKET, 0, q));
	sys(NR_write, p[0], "one", 3);
	sys(NR_write, p[0], "", 0);
	sys(NR_write, p[0], "three", 5);
	r("read", sys(NR_read, p[1], &buf, 2));
	r("empty", sys(NR_read, p[1], &buf, 64));
	r("read", sys(NR_read, p[1], &buf, 64));
	r("none", sys(NR_recvfrom, p[1], &buf, 64, DONTWAIT, 0, 0));
	a = q[1];                                        /* a socket that waits in its own queue: the collector's */
	{ u64 c1[3] = { 20, 1UL << 32 | 1, (u32)q[1] }; struct iov v = { "x", 1 }; struct msghdr m = { 0, 0, &v, 1, c1, 24, 0 };
	  r("a socket through itself", sys(NR_sendmsg, q[0], &m, 0)); }
	sys(NR_close, q[0]);
	sys(NR_close, q[1]);
	sys(NR_close, p[0]);
	sys(NR_close, p[1]);
	nl();
	put("unix, by name:");
	ok("socket", s = sock(UNIX, STREAM, 0));
	r("bind", sys(NR_bind, s, &name, 9));
	r("again", sys(NR_bind, s, &name, 9));
	r("listen", sys(NR_listen, s, 1));
	c = sock(UNIX, STREAM, 0);
	r("no such", sys(NR_connect, c, &none, 12));
	pid = sys(NR_fork);
	if (!pid) {
		sys(NR_setresuid, 65534, 65534, 65534);
		quit(sys(NR_connect, c, &name, 9) == -13 ? 3 : 4);
	}
	ends(pid);
	r("chmod", sys(NR_chmod, "/tmp/s", 0777));
	pid = sys(NR_fork);
	if (!pid) {
		sys(NR_setresgid, 65534, 65534, 65534);
		sys(NR_setresuid, 65534, 65534, 65534);
		if (sys(NR_connect, c, &name, 9)) quit(1);
		sys(NR_write, c, "hello", 5);
		quit(0);
	}
	sys(NR_close, c);
	ok("accept", a = ready(s, 1) == 1 ? sys(NR_accept, s, 0, 0) : -110);
	r("read", sys(NR_read, a, &buf, 64));
	len = 12;
	r("whose", sys(NR_getsockopt, a, 1, 17, &who, &len));
	yes("the child's", who.pid == pid);
	r("uid", who.uid);
	r("gid", who.gid);
	ends(pid);
	sys(NR_close, a);
	sys(NR_close, s);
	c = sock(UNIX, STREAM, 0);
	r("nobody listens", sys(NR_connect, c, &name, 9));
	sys(NR_close, c);
	r("unlink", sys(NR_unlink, "/tmp/s"));
	s = sock(UNIX, DGRAM, 0);
	r("a name of no file", sys(NR_bind, s, &hidden, 13));
	c = sock(UNIX, DGRAM, 0);
	r("sent", sys(NR_sendto, c, "hi", 2, 0, &hidden, 13));
	r("read", sys(NR_read, s, &buf, 64));
	sys(NR_close, c);
	sys(NR_close, s);
	nl();
}

/* ---- datagrams of the internet */
static void echo(int six)                /* a raw socket asks lo for its echo: the kernel's answer */
{
	static u8 p[16] = { 8, 0, 0, 0, 0x12, 0x34, 0, 1, 'e', 'c', 'h', 'o' };
	i64 s = sock(six ? INET6 : INET, RAW, six ? 58 : 1), n, i, answers = 0, asked = 0;
	u32 c = 0;
	ok(six ? "ICMPv6" : "ICMP", s);
	p[0] = six ? 128 : 8;
	p[2] = p[3] = 0;
	if (!six) {
		for (i = 0; i < 12; i += 2) c += *(u16 *)(p + i);
		c = (c & 0xffff) + (c >> 16);
		*(u16 *)(p + 2) = (u16)~(c + (c >> 16));
	}
	r("asked", six ? sys(NR_sendto, s, p, 12, 0, at6(home6, 0), 28) : sys(NR_sendto, s, p, 12, 0, at(home, 0), 16));
	for (i = 0; i < 2; i++) {
		u8 *q = buf.b + (six ? 0 : 20);
		if ((n = get(s)) < 0) { r("read", n); break; }
		if (n != (six ? 12 : 32) || !same(q + 4, "\x12\x34\0\1echo", 8)) continue;
		if (q[0] == p[0]) asked++;
		if (q[0] == (six ? 129 : 0)) answers++;
	}
	r("the question", asked);
	r("the answer", answers);
	sys(NR_close, s);
}
static void udp(void)
{
	i64 s, c, i;
	u32 sum;
	struct { u8 group[4], here[4]; } join;
	put("UDP:");
	ok("socket", s = sock(INET, DGRAM, 0));
	r("bind", sys(NR_bind, s, at(home, 5000), 16));
	c = sock(INET, DGRAM, 0);
	r("taken", sys(NR_bind, c, at(home, 5000), 16));
	r("not ours", sys(NR_bind, c, at((const u8 *)"\x0a\x63\0\1", 0), 16));
	r("bind", sys(NR_bind, c, at(ten, 5001), 16));
	r("send", sys(NR_sendto, c, "datagram", 8, 0, at(home, 5000), 16));
	len = 16;
	r("read", ready(s, 1) == 1 ? sys(NR_recvfrom, s, &buf, 64, 0, &sin, &len) : -110);
	put(" from ");
	dotted(sin.ip);
	r("port", net16(sin.port));
	r("short", (sys(NR_sendto, c, "datagram", 8, 0, at(home, 5000), 16), sys(NR_recvfrom, s, &buf, 3, 0x20, 0, 0)));   /* MSG_TRUNC */
	r("connect", sys(NR_connect, c, at(home, 5002), 16));
	r("nobody there", sys(NR_write, c, "x", 1));
	r("refused", sys(NR_read, c, &buf, 64));
	r("too long", sys(NR_sendto, c, big, 65508, 0, at(home, 5000), 16));
	r("no broadcast", sys(NR_sendto, c, "x", 1, 0, at((const u8 *)"\xff\xff\xff\xff", 5000), 16));
	nl();
	put("UDP, in fragments:");
	i = sock(INET, DGRAM, 0);
	io(i, 0x8921);
	ifr.u.i = 1500;
	r("mtu 1500", io(i, 0x8922));
	for (sum = 0; sum < 60000; sum++) big[sum] = (u8)(sum * 13 + (sum >> 9));
	r("send", sys(NR_sendto, i, big, 60000, 0, at(home, 5000), 16));
	zero(big + 65536, 60000);
	r("read", ready(s, 1) == 1 ? sys(NR_read, s, big + 65536, 65536) : -110);
	for (sum = 0; sum < 60000 && big[sum] == big[65536 + sum]; sum++) ;
	yes("whole", sum == 60000);
	r("whole by the option", setopt(i, 0, 10, 2));   /* IP_MTU_DISCOVER, DO */
	r("send", sys(NR_sendto, i, big, 60000, 0, at(home, 5000), 16));
	io(i, 0x8921);
	ifr.u.i = 65536;
	r("mtu back", io(i, 0x8922));
	sys(NR_close, i);
	sys(NR_close, c);
	sys(NR_close, s);
	nl();
	put("UDP, a group:");
	s = sock(INET, DGRAM, 0);
	r("bind", sys(NR_bind, s, at((const u8 *)"\0\0\0\0", 5003), 16));
	copy(join.group, group, 4);
	copy(join.here, home, 4);
	r("join", sys(NR_setsockopt, s, 0, 35, &join, 8));
	c = sock(INET, DGRAM, 0);
	r("by lo", sys(NR_setsockopt, c, 0, 32, home, 4));
	r("send", sys(NR_sendto, c, "to all", 6, 0, at(group, 5003), 16));
	r("read", get(s));
	r("leave", sys(NR_setsockopt, s, 0, 36, &join, 8));
	r("again", sys(NR_setsockopt, s, 0, 36, &join, 8));
	sys(NR_close, c);
	sys(NR_close, s);
	nl();
	put("UDP of IPv6:");
	ok("socket", s = sock(INET6, DGRAM, 0));
	r("bind", sys(NR_bind, s, at6(home6, 5004), 28));
	c = sock(INET6, DGRAM, 0);
	r("send", sys(NR_sendto, c, "six", 3, 0, at6(home6, 5004), 28));
	r("read", get(s));
	sys(NR_close, s);
	s = sock(INET6, DGRAM, 0);
	r("of both", setopt(s, 41, 26, 0));
	r("bind", sys(NR_bind, s, at6((const u8 *)"\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0", 5005), 28));
	i = sock(INET, DGRAM, 0);
	r("send by IPv4", sys(NR_sendto, i, "four", 4, 0, at(home, 5005), 16));
	len = 28;
	r("read", ready(s, 1) == 1 ? sys(NR_recvfrom, s, &buf, 64, 0, &sin6, &len) : -110);
	yes("from ::ffff:127.0.0.1", same(sin6.ip, "\0\0\0\0\0\0\0\0\0\0\xff\xff\x7f\0\0\1", 16));
	sys(NR_close, i);
	sys(NR_close, c);
	sys(NR_close, s);
	nl();
	put("echoes:");
	r("without a raw socket", sock(INET, DGRAM, 1));
	echo(0);
	echo(1);
	nl();
}

/* ---- streams of the internet */
static void stream(const char *what, int six, int protocol, u32 port, u32 bytes)
{
	i64 s = sock(six ? INET6 : INET, STREAM, protocol), c, a, n, pid, got = 0, good = 1, i;
	void *to = six ? (void *)at6(home6, port) : (void *)at(home, port);
	int size = six ? 28 : 16;
	put(what);
	put(":");
	ok("socket", s);
	r("reuse", setopt(s, 1, 2, 1));
	r("bind", sys(NR_bind, s, to, size));
	c = sock(six ? INET6 : INET, STREAM, protocol);
	r("nobody listens", sys(NR_connect, c, to, size));
	sys(NR_close, c);
	r("listen", sys(NR_listen, s, 4));
	pid = sys(NR_fork);
	if (!pid) {                                      /* the child connects, sends its bytes, reads an answer of one byte and the end */
		c = sock(six ? INET6 : INET, STREAM, protocol);
		if (sys(NR_connect, c, to, size)) quit(1);
		for (i = 0; i < A(sizeof big); i++) big[i] = (u8)(i * 7 + (i >> 8));
		for (i = 0; i < bytes; i += n) {
			i64 o = i % A(sizeof big), k = A(sizeof big) - o;
			if ((n = sys(NR_write, c, big + o, k < bytes - i ? k : bytes - i)) <= 0) quit(2);
		}
		if (sys(NR_shutdown, c, 1)) quit(3);
		if (sys(NR_read, c, &buf, 64) != 1 || buf.b[0] != '!') quit(4);
		quit(sys(NR_read, c, &buf, 64) ? 5 : 0);
	}
	ok("accept", a = ready(s, 1) == 1 ? sys(NR_accept, s, 0, 0) : -110);
	while ((n = sys(NR_read, a, big, sizeof big)) > 0)
		for (i = 0; i < n; i++, got++) { i64 k = got % A(sizeof big); if (big[i] != (u8)(k * 7 + (k >> 8))) good = 0; }
	r("the end", n);
	r("bytes", got);
	yes("as sent", good);
	r("answer", sys(NR_write, a, "!", 1));
	sys(NR_close, a);
	ends(pid);
	sys(NR_close, s);
	nl();
}
static void tcp(void)
{
	i64 s, c, a, f, n;
	u32 linger[2] = { 1, 0 };
	stream("TCP", 0, 0, 6000, 3000000);
	stream("TCP of IPv6", 1, 0, 6001, 3000000);
	stream("MPTCP", 0, 262, 6002, 300000);
	put("TCP, a connection's life:");
	s = sock(INET, STREAM, 0);
	setopt(s, 1, 2, 1);
	sys(NR_bind, s, at(home, 6003), 16);
	sys(NR_listen, s, 4);
	c = sock(INET, STREAM | NONBLOCK, 0);
	n = sys(NR_connect, c, at(home, 6003), 16);
	yes("under way or there", n == -115 || !n);
	x("poll", ready(c, 4));
	r("its error", opt(c, 1, 4));
	ok("accept", a = sys(NR_accept, s, 0, 0));
	zero(&buf, 16);
	len = 104;
	r("info", sys(NR_getsockopt, a, 6, 11, &buf, &len));
	r("state", buf.b[0]);
	len = 16;
	r("control", sys(NR_getsockopt, a, 6, 13, &buf, &len));
	put(" ");
	put((char *)buf.b);
	r("another", sys(NR_setsockopt, a, 6, 13, "reno", 4));
	r("no such", sys(NR_setsockopt, a, 6, 13, "none", 4));
	r("no delay", setopt(a, 6, 1, 1));
	r("urgent", sys(NR_sendto, a, "u", 1, OOB, 0, 0));
	x("poll", ready(c, 2));
	r("read", sys(NR_recvfrom, c, &buf, 1, OOB, 0, 0));
	f = open("/proc/self/exe", RDONLY, 0);
	r("a file's 20000 bytes", sys(NR_sendfile, a, f, 0, 20000));
	for (n = 0; n < 20000; ) { i64 k = get(c); if (k <= 0) { r("read", k); break; } n += k; }
	r("read", n);
	sys(NR_close, f);
	r("linger 0", sys(NR_setsockopt, a, 1, 13, linger, 8));
	sys(NR_close, a);
	x("reset", ready(c, 1));
	r("read", sys(NR_read, c, &buf, 64));
	r("again", sys(NR_read, c, &buf, 64));
	sys(NR_close, c);
	nl();
	put("TCP, cookies for all:");
	r("set", fput("/proc/sys/net/ipv4/tcp_syncookies", "2\n"));
	settle();
	c = sock(INET, STREAM, 0);
	r("connect", sys(NR_connect, c, at(home, 6003), 16));
	ok("accept", a = ready(s, 1) == 1 ? sys(NR_accept, s, 0, 0) : -110);
	r("write", sys(NR_write, c, "cookie", 6));
	r("read", get(a));
	r("back", fput("/proc/sys/net/ipv4/tcp_syncookies", "1\n"));
	sys(NR_close, a);
	sys(NR_close, c);
	sys(NR_close, s);
	nl();
}

/* ---- packets */
static void packets(void)
{
	/* IPv4's UDP to the port 7000, by the kernel's own machine for filters */
	static const struct { u16 code; u8 jt, jf; u32 k; } prog[] = { { 0x28, 0, 0, 12 }, { 0x15, 0, 5, 0x800 }, { 0x30, 0, 0, 23 }, { 0x15, 0, 3, 17 },
		{ 0x28, 0, 0, 36 }, { 0x15, 0, 1, 7000 }, { 6, 0, 0, 0x40000 }, { 6, 0, 0, 0 } };
	struct { u16 n; const void *p; } filter = { sizeof prog / sizeof *prog, prog };
	i64 s, c, n, i;
	put("packets:");
	ok("socket", s = sock(PACKET, RAW, net16(3)));
	r("filter", sys(NR_setsockopt, s, 1, 26, &filter, 16));
	zero(&sll, 20);
	sll.family = PACKET; sll.protocol = net16(3); sll.index = 1;
	r("bind", sys(NR_bind, s, &sll, 20));
	while (sys(NR_recvfrom, s, &buf, 64, DONTWAIT, 0, 0) >= 0) ;             /* what came before the filter and the device were set */
	c = sock(INET, DGRAM, 0);
	sys(NR_sendto, c, "not this", 8, 0, at(home, 7001), 16);
	r("send", sys(NR_sendto, c, "seen", 4, 0, at(home, 7000), 16));
	for (i = 0; i < 2; i++) {
		len = 20;
		n = ready(s, 1) == 1 ? sys(NR_recvfrom, s, &buf, 1000, 0, &sll, &len) : -110;
		r(i ? "and in" : "out", n);
		r("kind", sll.pkttype);
		yes("its bytes", same(buf.b + 42, "seen", 4));
	}
	x("the ethernet type", (u32)buf.b[12] << 8 | buf.b[13]);
	x("version and length", buf.b[14]);
	r("no more", sys(NR_recvfrom, s, &buf, 64, DONTWAIT, 0, 0));
	sys(NR_close, c);
	c = sock(INET, DGRAM, 0);
	r("no checksum", setopt(c, 1, 11, 1));           /* SO_NO_CHECK: over lo the kernel leaves the sum unmade, and a copy would be refused */
	sys(NR_bind, c, at(home, 7000), 16);
	sys(NR_sendto, c, "seen", 4, 0, at(home, 7000), 16);
	get(c);
	n = get(s);
	for (i = 0; i < n; i++) big[i] = buf.b[i];                              /* the same packet once more, by the packet socket itself */
	get(s);
	r("a packet of ours", sys(NR_sendto, s, big, n, 0, &sll, 20));
	r("from 127.0.0.1, refused", get(c));            /* a sender's address that is the host's own comes from nowhere but its own sockets */
	fput("/proc/sys/net/ipv4/conf/lo/route_localnet", "1\n");
	fput("/proc/sys/net/ipv4/conf/lo/accept_local", "1\n");
	r("allowed by two settings", sys(NR_sendto, s, big, n, 0, &sll, 20));
	r("arrives", get(c));
	fput("/proc/sys/net/ipv4/conf/lo/route_localnet", "0\n");
	fput("/proc/sys/net/ipv4/conf/lo/accept_local", "0\n");
	yes("its bytes", same(buf.b, "seen", 4));
	sys(NR_close, c);
	sys(NR_close, s);
	nl();
}

/* ---- message queues */
static void queues(void)
{
	struct { i64 flags, most, size, now; u64 zero[4]; } a = { 0, 4, 32, 0, { 0, 0, 0, 0 } };
	struct timespec past = { 1, 0 };
	u32 prio = 0;
	i64 q;
	put("message queues:");
	ok("open", q = sys(NR_mq_open, "q", RDWR | CREAT | EXCL, 0600, &a));
	r("again", sys(NR_mq_open, "q", RDWR | CREAT | EXCL, 0600, &a));
	r("send", sys(NR_mq_timedsend, q, "low", 3, 1, 0));
	r("send", sys(NR_mq_timedsend, q, "urgent", 6, 9, 0));
	r("too long", sys(NR_mq_timedsend, q, big, 33, 0, 0));
	r("attributes", sys(NR_mq_getsetattr, q, 0, &a));
	r("waiting", a.now);
	r("first", sys(NR_mq_timedreceive, q, &buf, 32, &prio, 0));
	r("of priority", prio);
	r("then", sys(NR_mq_timedreceive, q, &buf, 32, &prio, 0));
	r("of priority", prio);
	r("none in time", sys(NR_mq_timedreceive, q, &buf, 32, &prio, &past));
	r("unlink", sys(NR_mq_unlink, "q"));
	r("again", sys(NR_mq_unlink, "q"));
	sys(NR_close, q);
	r("the file system", sys(NR_mkdir, "/tmp/mq", 0755) ? -1 : sys(NR_mount, "mqueue", "/tmp/mq", "mqueue", 0, 0));
	fstype("/tmp/mq");
	r("umount", sys(NR_umount2, "/tmp/mq", 0));
	nl();
}

/* ---- a net of its own, and another user */
static void own(void)
{
	i64 pid, s;
	pid = sys(NR_fork);
	if (!pid) {
		put("a net of its own:");
		r("unshare", sys(NR_unshare, 0x40000000));
		s = sock(INET, DGRAM, 0);
		r("lo's index", io(s, 0x8933) < 0 ? -1 : ifr.u.i);
		io(s, 0x8913);
		x("flags", (u16)ifr.u.s);
		r("its address", io(s, 0x8915));
		r("a send", sys(NR_sendto, s, "x", 1, 0, at(home, 9), 16));
		ifr.u.s = 1;
		r("up", io(s, 0x8914));
		r("a send", sys(NR_sendto, s, "x", 1, 0, at(home, 9), 16));
		r("the other's address", sys(NR_bind, s, at(ten, 0), 16));
		nl();
		quit(0);
	}
	put("the process with it:");
	ends(pid);
	nl();
	settle();
	pid = sys(NR_fork);
	if (!pid) {
		put("another user:");
		sys(NR_setresgid, 65534, 65534, 65534);
		sys(NR_setresuid, 65534, 65534, 65534);
		r("a raw socket", sock(INET, RAW, 1));
		r("a packet socket", sock(PACKET, RAW, net16(3)));
		s = sock(INET, STREAM, 0);
		r("the port 80", sys(NR_bind, s, at(home, 80), 16));
		r("the port 8080", sys(NR_bind, s, at(home, 8080), 16));
		r("lo down", (ifr.u.s = 0, io(s, 0x8914)));
		nls = sock(NETLINK, RAW, 0);
		address(1, ten, 4, 8, INET);
		r("an address", ask());
		nl();
		quit(0);
	}
	put("the process of it:");
	ends(pid);
	nl();
}

static void settings(void)
{
	static const char *const path[] = { "core/somaxconn", "core/default_qdisc", "core/bpf_jit_enable", "ipv4/ip_forward", "ipv4/tcp_congestion_control",
		"ipv4/tcp_available_congestion_control", "ipv4/ip_local_port_range", "ipv4/ping_group_range", "ipv4/tcp_syncookies", "ipv4/conf/lo/rp_filter",
		"ipv6/conf/all/forwarding", "ipv6/conf/lo/disable_ipv6", "unix/max_dgram_qlen", "mptcp/enabled" };
	char p[64] = "/proc/sys/net/";
	u32 i, n;
	for (i = 0; i < sizeof path / sizeof *path; i++) {
		for (n = 0; path[i][n]; n++) p[14 + n] = path[i][n];
		p[14 + n] = 0;
		put(path[i]);
		value(p);
		if (i % 4 == 3) nl(); else put("; ");
	}
	put("ip_forward set:");
	r("write", fput("/proc/sys/net/ipv4/ip_forward", "1\n"));
	value("/proc/sys/net/ipv4/conf/lo/forwarding");
	r("back", fput("/proc/sys/net/ipv4/ip_forward", "0\n"));
	nl();
	put("read:");
	readall("/proc/net/dev");
	readall("/proc/net/snmp");
	readall("/proc/net/netstat");
	readall("/proc/net/protocols");
	readall("/proc/net/sockstat");
	readall("/proc/net/tcp");
	readall("/proc/net/udp6");
	readall("/proc/net/unix");
	readall("/proc/net/packet");
	readall("/proc/net/netlink");
	nl();
}

void begin(u64 *sp)
{
	(void)sp;
	(void)begin_b2;
	isinit = sys(NR_getpid) == 1;
	if (!isinit) { put("arbace init: sockets: for process 1 alone"); nl(); quit(1); }
	sys(NR_mkdir, "/dev", 0755);
	sys(NR_mkdir, "/proc", 0555);
	sys(NR_mkdir, "/sys", 0555);
	sys(NR_mkdir, "/tmp", 01777);
	sys(NR_mount, "proc", "/proc", "proc", 14, 0);
	sys(NR_mount, "sysfs", "/sys", "sysfs", 14, 0);
	sys(NR_mount, "tmpfs", "/tmp", "tmpfs", 6, 0);
	settle();
	put("arbace init: sockets without a card");
	nl();
	device();
	netlink();
	unixes();
	udp();
	tcp();
	packets();
	queues();
	own();
	settings();
	settle();
	put("arbace init: the end");
	nl();
	r("reboot", sys(NR_reboot, 0xfee1dead, 672274793, 0x4321fedc));
	nl();
	quit(0);
}
