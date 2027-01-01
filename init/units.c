/* units.c: a program of parts for Alpine's whole configuration (plan/PROGRAMS.md; our own writing): `units PART` calls what enters units that no
 * other boot enters, and init/init-units.sh runs the parts. One line a group of calls, results alone, as init.c's header says; an error is the
 * kernel's number for it, and a call that the kernel refuses is there for the refusal. No part takes longer than its alarm. Constants are
 * written as numbers, so that no header of the host's is asked. */
#include "reach.c"

static u64 z[64];                                                       /* a block of arguments, cleared before each use */
static void zero(void *p, u64 n) { u8 *b = p; while (n--) *(volatile u8 *)b++ = 0; }
static void copy(void *d, const void *s, u64 n) { volatile u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; }
static u64 length(const char *s) { u64 n = 0; while (s[n]) n++; return n; }
static void each(i64 n, i64 v) { put(" "); pnum(n); put(":"); pnum(v); }

static void late(int sig) { (void)sig; put(" ... too long"); nl(); quit(3); }
static void guard(void)         /* no part waits for ever: after 20 s, the line as far as it is, and the end */
{
	struct sigaction a = { (u64)late, 0x04000000, (u64)restorer, 0 };
	sys(NR_sigaction, SIGALRM, &a, 0, 8);
	sys(37, 20);
}

/* ---- sockets on the loopback device */
struct sin { u16 family, port; u32 addr; u64 pad; };
struct sin6 { u16 family, port; u32 flow; u8 addr[16]; u32 scope; };
static u16 swab(u32 v) { return v << 8 | (v >> 8 & 255); }
static i32 one = 1;
static i64 address(void *a, int v6, u32 port)
{
	struct sin *s = a;
	struct sin6 *t = a;
	zero(a, 28);
	s->port = swab(port);
	if (v6) { t->family = 10; t->addr[15] = 1; return 28; }
	s->family = 2; s->addr = 0x0100007f;
	return 16;
}
static i64 opt(i64 s, int level, int name, const void *v, i64 n) { return sys(54, s, level, name, v, n); }
static void lo(int say)
{
	i64 s = sys(NR_socket, 2, 2, 0);
	zero(z, 64); z[0] = 'l' | 'o' << 8;
	z[4] = sys(NR_ioctl, s, 0x8913, z);
	z[2] |= 1;
	z[5] = sys(NR_ioctl, s, 0x8914, z);
	if (say) { r("flags", z[4]); r("up", z[5]); r("mtu", sys(NR_ioctl, s, 0x8921, z)); r("no such ioctl", sys(NR_ioctl, s, 0x89f0, z)); }
	sys(NR_close, s);
}
static void loopback(void) { lo(1); }
static void stream(const char *what, int v6, int proto, u32 port, int fast)    /* a listener, a connection, bytes both ways, the end */
{
	u8 a[32];
	i64 n = address(a, v6, port), l, c, s;
	i32 qlen = 5, len = 4;
	put(what);
	ok("socket", l = sys(NR_socket, v6 ? 10 : 2, 1, proto));
	if (l < 0) { nl(); return; }
	r("reuse", opt(l, 1, 2, &one, 4));
	r("reuse port", opt(l, 1, 15, &one, 4));
	r("bind", sys(49, l, a, n));
	if (fast) r("fast open", opt(l, 6, 23, &qlen, 4));
	r("listen", sys(50, l, 4));
	ok("socket", c = sys(NR_socket, v6 ? 10 : 2, 1, proto));
	r("no delay", opt(c, 6, 1, &one, 4));
	r("keep alive", opt(c, 1, 9, &one, 4));
	if (fast) r("sent with the first packet", sys(44, c, "hello", 5, 0x20000000, a, n));
	else r("connect", sys(42, c, a, n));
	ok("accept", s = sys(43, l, 0, 0));
	r("send", sys(44, c, big, 100000, 0x40, 0, 0) > 0);
	r("peek", sys(45, s, buf.b, 4, 2, 0, 0));
	r("receive", sys(45, s, big, 4096, 0x100, 0, 0) > 0);
	r("back", sys(44, s, "there", 5, 0, 0, 0));
	r("receive", sys(45, c, buf.b, 4096, 0, 0, 0));
	r("urgent", sys(44, s, "!", 1, 1, 0, 0));
	len = 232; zero(z, 232);
	r("its state", sys(55, c, 6, 11, z, &len) == 0 ? (i64)(z[0] & 255) : -1);
	r("half shut", sys(48, c, 1));
	while (sys(45, s, big, sizeof big, 0x40, 0, 0) > 0) ;
	r("shut", sys(NR_close, s));
	r("shut", sys(NR_close, c));
	r("shut", sys(NR_close, l));
	nl();
}
struct msg { void *name; i64 namelen; void *iov; i64 iovlen; void *control; i64 controllen; i64 flags; };
static void datagrams(int v6, u32 port)
{
	u8 a[32], c[256];
	i64 n = address(a, v6, port), s, i;
	u64 iov[2] = { (u64)big, 1000 };
	struct msg m = { 0, 0, iov, 1, c, sizeof c, 0 };
	i32 v = 0x7f, tos = 16;
	put(v6 ? "datagrams, 6:" : "datagrams, 4:");
	ok("socket", s = sys(NR_socket, v6 ? 10 : 2, 2, 0));
	r("bind", sys(49, s, a, n));
	r("connect", sys(42, s, a, n));
	if (v6) for (i = 49; i < 58; i++) each(i, opt(s, 41, i, &one, 4));      /* what a receiver is told of each packet */
	else {
		for (i = 6; i < 14; i++) each(i, opt(s, 0, i, &one, 4));
		r("tos", opt(s, 0, 1, &tos, 4));
		r("record the route", opt(s, 0, 4, "\7\7\4\0\0\0\0\1", 8));
	}
	r("time stamps", opt(s, 1, 37, &v, 4));
	r("send", sys(44, s, big, 1000, 0, 0, 0));
	r("receive", sys(47, s, &m, 0));
	yes("told", m.controllen > 0);
	m.controllen = sizeof c;
	yes("stamped", sys(47, s, &m, 0x2040) >= 0);
	v = 500;
	r("in segments", opt(s, 17, 103, &v, 4));
	r("send", sys(44, s, big, 1500, 0, 0, 0));
	r("larger than a packet", sys(44, s, big, 65535, 0, 0, 0));
	sys(NR_close, s);
	ok("raw", s = sys(NR_socket, v6 ? 10 : 2, 3, v6 ? 58 : 1));
	zero(z, 64); ((u8 *)z)[0] = v6 ? 128 : 8;                               /* an echo, its sum by hand for 4 */
	((u8 *)z)[2] = v6 ? 0 : 0xf7; ((u8 *)z)[3] = v6 ? 0 : 0xff;
	address(a, v6, 0);
	r("an echo", sys(44, s, z, 64, 0, a, n));
	yes("received", sys(45, s, big, 4096, 0x40, 0, 0) > 0);
	sys(NR_close, s);
	nl();
}
static void net(void)
{
	u8 a[32], c[64];
	i64 s, t, n;
	i32 pair[2], v;
	u64 iov[2] = { (u64)&buf, 1 };
	struct msg m = { 0, 0, iov, 1, c, 24, 0 };
	put("the loopback device:"); loopback(); nl();
	stream("tcp, 4:", 0, 0, 5001, 0);
	stream("tcp, 6:", 1, 0, 5002, 0);
	r("fast open allowed", fput("/proc/sys/net/ipv4/tcp_fastopen", "1539\n")); nl();
	stream("tcp, fast open:", 0, 0, 5003, 1);
	stream("tcp, fast open again:", 0, 0, 5003, 1);
	r("cookies for every connection", fput("/proc/sys/net/ipv4/tcp_syncookies", "2\n")); nl();
	stream("tcp, 4, a cookie:", 0, 0, 5004, 0);
	stream("tcp, 6, a cookie:", 1, 0, 5005, 0);
	stream("mptcp, 4:", 0, 262, 5006, 0);
	stream("mptcp, 6:", 1, 262, 5007, 0);
	datagrams(0, 5008);
	datagrams(1, 5009);
	put("nobody there:");
	n = address(a, 0, 5010);
	s = sys(NR_socket, 2, 1, 0);
	r("connect", sys(42, s, a, n)); sys(NR_close, s);
	n = address(a, 1, 5010);
	s = sys(NR_socket, 10, 1, 0);
	r("connect", sys(42, s, a, n)); sys(NR_close, s);
	nl();
	put("two at one port:");
	n = address(a, 0, 5011);
	s = sys(NR_socket, 2, 2, 0); t = sys(NR_socket, 2, 2, 0);
	opt(s, 1, 15, &one, 4); opt(t, 1, 15, &one, 4);
	r("bind", sys(49, s, a, n)); r("bind", sys(49, t, a, n));
	r("send", sys(44, s, "x", 1, 0, a, n));
	r("one has it", (sys(45, s, buf.b, 8, 0x40, 0, 0) == 1) + (sys(45, t, buf.b, 8, 0x40, 0, 0) == 1));
	sys(NR_close, s); sys(NR_close, t); nl();
	put("a descriptor sent:");
	r("pair", sys(53, 1, 1, 0, pair));
	zero(c, 64); *(u64 *)c = 20; *(u32 *)(c + 8) = 1; *(u32 *)(c + 12) = 1; *(i32 *)(c + 16) = pair[0];
	r("send", sys(46, pair[0], &m, 0));
	zero(c, 64); m.controllen = 24;
	r("receive", sys(47, pair[1], &m, 0));
	yes("a new one", (v = *(i32 *)(c + 16)) > pair[1]);
	nl();
}

/* ---- generic netlink: each family's commands, asked of the loopback device */
static i64 nls; static u32 seq;
static u8 req[1024], first[1024];                                        /* a request; the first message that answers it */
static i64 ask(u16 type, u16 flags, i64 len)    /* the message in req, LEN bytes with its head; the error, or how many messages answer */
{
	i64 n, got = 0, at;
	struct pollfd p = { nls, 1, 0 };
	zero(first, sizeof first);
	*(u32 *)req = len; *(u16 *)(req + 4) = type; *(u16 *)(req + 6) = flags | 5; *(u32 *)(req + 8) = ++seq; *(u32 *)(req + 12) = 0;
	n = sys(NR_write, nls, req, len);
	if (n < 0) return n;
	while (sys(NR_poll, &p, 1, 2000) == 1) {
		if ((n = sys(NR_read, nls, big, 65536)) < 0) return n;
		if (!got) copy(first, big, n < A(sizeof first) ? n : A(sizeof first));
		for (at = 0; at + 16 <= n; at += (*(u32 *)(big + at) + 3) & ~3u) {
			u32 t = *(u16 *)(big + at + 4);
			if (*(u32 *)(big + at) < 16) return -999;
			if (t == 2 || t == 3) { i32 e = *(i32 *)(big + at + 16); return e ? e : got; }
			got++;
		}
	}
	return -998;
}
static i64 attr(i64 at, u16 type, const void *v, i64 n)
{
	*(u16 *)(req + at) = n + 4; *(u16 *)(req + at + 2) = type;
	zero(req + at + 4, (n + 3) & ~3); copy(req + at + 4, v, n);
	return at + 4 + ((n + 3) & ~3);
}
static void netlink(void)
{
	static const struct { const char *name; int last; } fam[] = { { "nlctrl", 10 }, { "ethtool", 52 }, { "devlink", 84 }, { "netdev", 16 },
		{ "handshake", 3 }, { "tcp_metrics", 2 }, { "mptcp_pm", 12 }, { "net-shaper", 5 }, { "SEG6", 4 }, { "IOAM6", 7 }, { "NLBL_CALIPSO", 4 }, { "none-such", 1 } };
	u32 i, c, id, j;
	i64 n;
	put("the loopback device:"); loopback(); nl();
	nls = sys(NR_socket, 16, 3, 16);
	for (i = 0; i < sizeof fam / sizeof *fam; i++) {
		put("family "); put(fam[i].name); put(":");
		*(u32 *)(req + 16) = 0x0103;                                    /* CTRL_CMD_GETFAMILY, version 1 */
		n = ask(16, 0, attr(20, 2, fam[i].name, length(fam[i].name) + 1));
		r("known", n);
		if (n < 0) { nl(); continue; }
		for (id = 0, j = 20; j < 200 && *(u16 *)(first + j); j += (*(u16 *)(first + j) + 3) & ~3) if (*(u16 *)(first + j + 2) == 1) { id = *(u16 *)(first + j + 4); break; }
		*(u32 *)(req + 16) = 0x010a;                                    /* CTRL_CMD_GETPOLICY */
		yes("its policy", ask(16, 0x300, attr(20, 1, &id, 2)) >= 0);
		nl();
		if (i == 0) continue;
		for (j = 0; j < 2; j++) {
			put(j ? " of all:" : " of one:");
			for (c = 1; c <= (u32)fam[i].last; c++) {
				*(u32 *)(req + 16) = c | 0x100;
				if (i == 1) { n = attr(24, 2, "lo", 3); *(u16 *)(req + 20) = n - 20; *(u16 *)(req + 22) = 0x8001; }
				else n = 20;
				each(c, ask(id, j ? 0x300 : 0, n));
			}
			nl();
		}
	}
	sys(NR_close, nls);
	put("queues:");
	nls = sys(NR_socket, 16, 3, 0);
	for (i = 0; i < 4; i++) {                                               /* a queue at the device's root: made, looked at, away */
		static const char *kind[] = { "pfifo", "bfifo", "mq", "none-such" };
		zero(req, 64); *(u32 *)(req + 20) = 1; *(u32 *)(req + 28) = 0xffffffff;
		r(kind[i], ask(36, 0x500, attr(36, 1, kind[i], length(kind[i]) + 1)));
		zero(req, 64); r("look", ask(38, 0x300, 36));
		zero(req, 64); *(u32 *)(req + 20) = 1; *(u32 *)(req + 28) = 0xffffffff;
		r("away", ask(37, 0, 36));
	}
	nl();
}

/* ---- the 32-bit system calls, by int 0x80 from a program whose data lies below 4 GiB */
static i64 c32(u32 n, u64 a, u64 b, u64 c, u64 d, u64 e)
{
	i64 v;
	__asm__ volatile("int $0x80" : "=a"(v) : "a"((u64)n), "b"(a), "c"(b), "d"(c), "S"(d), "D"(e) : "r8", "r9", "r10", "r11", "memory", "cc");
	return (i32)v;
}
#define C5(n, a, b, c, d, e, ...) c32(n, (u64)(a), (u64)(b), (u64)(c), (u64)(d), (u64)(e))
#define s32(...) C5(__VA_ARGS__, 0, 0, 0, 0, 0)
extern u8 handler32[];
u64 keep[2]; u32 seen32, pid32; static u32 a32[64];
u8 low32[16384] __attribute__((aligned(16)));
__asm__(".text\n.code32\nhandler32:\tincl seen32\n\taddl $4, %esp\n\tmovl $173, %eax\n\tint $0x80\n.code64\n");   /* a handler with SA_SIGINFO, back by rt_sigreturn */
static void signal32(void)
{
	a32[0] = (u32)(u64)handler32; a32[1] = 4; a32[2] = 0; a32[3] = a32[4] = 0;
	r("rt_sigaction", s32(174, SIGUSR1, a32, 0, 8));
	pid32 = sys(NR_getpid);
	__asm__ volatile("movq %%rsp, keep(%%rip)\n\tmovq %%rbp, keep+8(%%rip)\n\tmovq $low32+16000, %%rsp\n\t"
		"movl $37, %%eax\n\tmovl pid32(%%rip), %%ebx\n\tmovl $10, %%ecx\n\tint $0x80\n\t"
		"movq keep(%%rip), %%rsp\n\tmovq keep+8(%%rip), %%rbp"
		: : : "rax", "rbx", "rcx", "rdx", "rsi", "rdi", "r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15", "memory", "cc");
	r("handled", seen32);
}
static void int80(void)
{
	static u32 iov[2], m[8], args[6], desc[4];
	static i32 pair[2];
	i64 f, q, i;
	put("numbers of 16 bits:");
	r("getuid", s32(24)); r("getgid", s32(47)); r("geteuid", s32(49)); r("getegid", s32(50));
	r("getresuid", s32(165, a32, a32 + 1, a32 + 2)); r("getresgid", s32(171, a32, a32 + 1, a32 + 2));
	a32[0] = 7 << 16 | 5;
	r("setgroups", s32(81, 2, a32)); r("getgroups", s32(80, 2, a32)); r("setgroups", s32(81, 0, 0));
	r("setreuid", s32(70, 0xffff, 0xffff)); r("setregid", s32(71, 0xffff, 0xffff)); r("setresuid", s32(164, 0, 0, 0)); r("setresgid", s32(170, 0, 0, 0));
	r("setuid", s32(23, 0)); r("setgid", s32(46, 0)); r("setfsuid", s32(138, 0)); r("setfsgid", s32(139, 0));
	nl();
	put("files, 32 bits:");
	sys(NR_close, open("/tmp/f32", RDWR | CREAT, 0644));
	ok("open", f = s32(5, "/tmp/f32", RDWR, 0));
	r("chown", s32(182, "/tmp/f32", 1, 2)); r("lchown", s32(16, "/tmp/f32", 1, 2)); r("fchown", s32(95, f, 0, 0));
	r("write", s32(4, f, "hello", 5)); r("pwrite", s32(181, f, "there", 5, 4096, 0)); r("pread", s32(180, f, &buf, 5, 4096, 0));
	r("stat64", s32(195, "/tmp/f32", &buf)); r("size", buf.w[11]); r("lstat64", s32(196, "/tmp/f32", &buf)); r("fstat64", s32(197, f, &buf));
	r("fstatat64", s32(300, -100, "/tmp/f32", &buf, 0)); r("stat", s32(106, "/tmp/f32", &buf)); r("statfs64", s32(268, "/tmp", 84, &buf));
	r("truncate64", s32(193, "/tmp/f32", 8192, 0)); r("ftruncate64", s32(194, f, 16384, 0)); r("fallocate", s32(324, f, 0, 0, 0, 100));
	r("fadvise64_64", s32(272, f, 0, 0, 100, 0)); r("readahead", s32(225, f, 0, 0, 100)); r("sync_file_range", s32(314, f, 0, 0, 100, 0));
	a32[0] = 0; a32[1] = 4096; a32[2] = 1; a32[3] = 2; a32[4] = f; a32[5] = 0;
	ok("mmap", s32(90, a32) > 0 || 1);
	r("fcntl64", s32(221, f, 3)); r("getdents", s32(141, f, &buf, 100)); r("ioctl", s32(54, f, 0x5401, &buf));
	iov[0] = (u32)(u64)&buf; iov[1] = 5;
	r("readv", s32(145, f, iov, 1)); r("utimensat", s32(320, -100, "/tmp/f32", 0, 0));
	nl();
	put("time and signals, 32 bits:");
	r("nanosleep", (a32[0] = 0, a32[1] = 1000, s32(162, a32, 0))); r("clock_gettime", s32(265, 1, a32)); r("gettimeofday", s32(78, a32, 0));
	r("getitimer", s32(105, 0, a32)); r("setitimer", s32(104, 0, a32, 0)); r("getrusage", s32(77, 0, &buf)); r("times", s32(43, &buf) != 0);
	r("sigprocmask", s32(126, 0, 0, a32)); r("rt_sigprocmask", s32(175, 0, 0, a32, 8)); r("sigpending", s32(73, a32));
	r("getaffinity", s32(242, 0, 4, a32)); r("setaffinity", s32(241, 0, 4, a32)); r("sysinfo", s32(116, &buf)); r("ugetrlimit", s32(191, 7, a32));
	zero(z, 64); r("timer_create", s32(259, 1, z, a32)); r("timer_delete", s32(263, a32[0])); r("futex", s32(240, a32, 1, 1));
	signal32();
	nl();
	put("a segment of its own:");
	desc[0] = -1; desc[1] = 0x1000; desc[2] = 0xfff; desc[3] = 0x51;
	r("set", s32(243, desc)); yes("given", desc[0] >= 12 && desc[0] <= 14); r("get", s32(244, desc)); desc[0] = 99; r("none", s32(243, desc));
	nl();
	put("ipc and sockets, 32 bits:");
	ok("semget", q = s32(117, 2, 0, 1, 0x380)); r("stat", (a32[0] = (u32)(u64)&buf, s32(117, 3, q, 0, 0x102, a32))); r("remove", s32(117, 3, q, 0, 0, a32));
	ok("msgget", q = s32(117, 13, 0, 0x380)); *(u32 *)&buf = 1; r("send", s32(117, 11, q, 4, 0, &buf)); r("stat", s32(117, 14, q, 0x102, 0, &buf)); r("remove", s32(117, 14, q, 0, 0, 0));
	ok("shmget", q = s32(117, 23, 0, 4096, 0x380)); r("stat", s32(117, 24, q, 0x102, 0, &buf)); r("remove", s32(117, 24, q, 0, 0, 0)); r("no such call", s32(117, 99));
	args[0] = 1; args[1] = 1; args[2] = 0; args[3] = (u32)(u64)pair;
	r("socketpair", s32(102, 8, args));
	iov[0] = (u32)(u64)"hello"; iov[1] = 5; zero(m, sizeof m); m[2] = (u32)(u64)iov; m[3] = 1;
	desc[0] = 16; desc[1] = 1; desc[2] = 1; desc[3] = pair[0]; m[4] = (u32)(u64)desc; m[5] = 16;
	args[0] = pair[0]; args[1] = (u32)(u64)m; args[2] = 0; r("sendmsg", s32(102, 16, args));
	iov[0] = (u32)(u64)&buf; m[5] = 16; args[0] = pair[1]; r("recvmsg", s32(102, 17, args));
	a32[0] = 1; a32[1] = 0; r("setsockopt", s32(366, pair[0], 1, 20, a32, 8)); a32[7] = 8; r("getsockopt", s32(365, pair[0], 1, 20, a32, a32 + 7));
	r("keyctl", s32(288, 0, -3, 0) > 0); r("ptrace", s32(26, 99, 0, 0, 0)); r("prctl", s32(172, 3)); r("none", s32(17)); r("none", s32(9999));
	nl();
	put("what this configuration leaves out:");
	for (i = 0; i < 5; i++) { static const u16 n[] = { 134, 156, 180, 323, 211 }; each(n[i], sys(n[i], 0, 0, 0)); }
	nl();
}

/* ---- files */
static void files2(void)
{
	i64 f, g, i, e;
	static u32 h[36];
	put("an event's counter:");
	ok("eventfd", e = sys(NR_eventfd2, 3, NONBLOCK)); z[0] = 4;
	r("write", sys(NR_write, e, z, 8)); r("read", sys(NR_read, e, z, 8)); r("sum", z[0]); r("again", sys(NR_read, e, z, 8)); nl();
	put("a watch:");
	ok("inotify", f = sys(NR_inotify_init1, NONBLOCK)); r("add", sys(254, f, "/tmp", 0xfff));
	g = open("/tmp/w", RDWR | CREAT, 0644); sys(NR_write, g, "x", 1); sys(NR_close, g); sys(NR_rename, "/tmp/w", "/tmp/w2"); sys(NR_unlink, "/tmp/w2");
	r("bytes of events", sys(NR_read, f, &buf, 4096)); nl();
	put("a watch of a mount:");
	ok("fanotify", g = sys(300, 2, 0)); r("mark", sys(301, g, 0x11, 0x3b, -100, "/tmp"));
	sys(NR_close, open("/tmp/w", RDWR | CREAT, 0644)); i = sys(NR_read, g, &buf, 4096); r("bytes of events", i);
	for (e = 0; e + 24 <= i; e += buf.w[e / 4]) sys(NR_close, buf.w[e / 4 + 4]);
	nl();
	put("this process's descriptors:");
	for (i = 0; i < 2; i++) {
		static char p[] = "/proc/self/fdinfo/0";
		p[18] = '0' + (i ? g : f); yes("told", fget(p) > 0); yes("a watch", has("notify"));
	}
	r("no more", sys(255, f, 1));
	entries(i = open("/proc/self/fd", RDONLY | DIRECTORY, 0)); sys(NR_close, i); sys(NR_close, f); sys(NR_close, g);
	entries(i = open("/proc/self/ns", RDONLY | DIRECTORY, 0)); sys(NR_close, i);
	yes("a name space", sys(NR_readlink, "/proc/self/ns/net", &buf, 64) > 0); ok("open", f = open("/proc/self/ns/net", RDONLY, 0)); r("enter it", sys(308, f, 0)); sys(NR_close, f); nl();
	put("a handle:");
	sys(NR_close, open("/new/h", RDWR | CREAT, 0644));
	h[0] = 128; i = 0; r("name", sys(303, -100, "/new/h", h, &i, 0)); r("bytes", h[0]);
	g = open("/new", RDONLY, 0); ok("open", f = sys(304, g, h, RDWR)); r("write", sys(NR_write, f, big, 20000)); nl();
	put("ranges and advice:");
	for (i = 0; i < 6; i++) each(i, sys(221, f, 0, 4096, i));
	i = open("/new/h2", RDWR | CREAT, 0644); r("share blocks", sys(NR_ioctl, i, 0x40049409, f)); r("copy", sys(NR_copy_file_range, f, z + 8, i, z + 9, 8192, 0));
	zero(z, 64); z[0] = f; z[2] = 4096; r("same blocks", sys(NR_ioctl, i, 0xc0189436, z)); sys(NR_close, i);
	r("attributes", sys(NR_file_getattr, -100, "/new/h", z, 24, 0)); r("set", sys(NR_file_setattr, -100, "/new/h", z, 24, 0));
	r("flags", sys(NR_ioctl, f, 0x80086601, z)); r("sync a range", sys(277, f, 0, 4096, 7)); r("allocate", sys(285, f, 0, 0, 65536)); sys(NR_close, f);
	r("extended", sys(188, "/tmp/w", "user.a", "b", 1, 0)); r("read", sys(191, "/tmp/w", "user.a", &buf, 9)); r("list", sys(194, "/tmp/w", &buf, 99)); r("remove", sys(197, "/tmp/w", "user.a")); nl();
	put("quotas and priorities:");
	for (i = 0; i < 9; i++) each(i, sys(179, (0x800001 + i) << 8, "/dev/vda", 0, &buf));
	r("priority", sys(252, 1, 0)); r("set", sys(251, 1, 0, 2 << 13 | 3)); r("priority", sys(252, 1, 0)); r("too high", sys(251, 1, 0, 7 << 13)); nl();
	put("a mount by steps:");
	ok("open", f = sys(430, "tmpfs", 0)); r("size", sys(431, f, 1, "size", "1m", 0)); r("no such", sys(431, f, 1, "none-such", "1", 0)); yes("why", sys(NR_read, f, &buf, 999) > 0);
	r("make", sys(431, f, 6, 0, 0, 0)); ok("mount", g = sys(432, f, 0, 0)); sys(NR_mkdir, "/tmp/m", 0755); r("move", sys(429, g, "", -100, "/tmp/m", 4));
	sys(NR_close, f); ok("pick", f = sys(433, -100, "/tmp/m", 0)); sys(NR_close, f); ok("a copy", f = sys(428, -100, "/tmp/m", 1)); sys(NR_close, f); sys(NR_close, g); r("away", sys(NR_umount2, "/tmp/m", 0)); nl();
	ramfs();
	put("another scheduler:"); r("bfq", fput("/sys/block/vda/queue/scheduler", "bfq\n")); f = open("/new/h2", RDWR, 0); r("write", sys(NR_write, f, big, 262144)); r("sync", sys(74, f)); r("away", sys(221, f, 0, 0, 4)); r("read", sys(NR_read, f, big, 262144)); sys(NR_close, f);
	r("discard", sys(NR_ioctl, f = open("/dev/vda", RDWR, 0), 0x1277, z)); sys(NR_close, f); r("none", fput("/sys/block/vda/queue/scheduler", "none\n")); nl();
	sys(NR_unlink, "/new/h"); sys(NR_unlink, "/new/h2"); sys(NR_sync);
}

/* ---- memory: advice, another's memory, and pages compressed and brought back */
static void swapped(const char *how)
{
	enum { SIZE = 2 << 20 };
	i64 i, bad = 0;
	u8 *p = map(-1, SIZE, 0x22);
	put("pages out and in, "); put(how); put(":");
	r("compressor", fput("/sys/module/zswap/parameters/compressor", how));
	r("on", fput("/sys/module/zswap/parameters/enabled", "Y"));
	for (i = 0; i < SIZE; i++) p[i] = i % 61 + (i >> 12);
	r("out", sys(NR_madvise, p, SIZE, 21));
	fget("/proc/self/status"); yes("some are", has("VmSwap:") && !has("VmSwap:\t       0 kB"));
	for (i = 0; i < SIZE; i++) bad += p[i] != (u8)(i % 61 + (i >> 12));
	r("bytes changed", bad);
	r("off", fput("/sys/module/zswap/parameters/enabled", "N"));
	sys(NR_munmap, p, SIZE);
	nl();
}
static void memory2(void)
{
	static u64 a[2], b[2];
	i64 i, f, pid;
	u8 *p;
	pages();
	p = map(-1, 64 * 4096, 0x22);
	for (i = 0; i < 64; i++) p[i * 4096] = i;
	put("advice:");
	for (i = 0; i < 26; i++) if (i != 21 && i != 9) each(i, sys(NR_madvise, p, 16 * 4096, i));
	nl();
	put("another's memory:");
	pid = sys(NR_getpid); a[0] = (u64)&buf; a[1] = 64; b[0] = (u64)p; b[1] = 64;
	r("read", sys(310, pid, a, 1, b, 1, 0)); r("write", sys(311, pid, a, 1, b, 1, 0)); r("none", sys(310, 99999, a, 1, b, 1, 0)); nl();
	put("a file's pages:");
	f = open("/new/m", RDWR | CREAT, 0644); sys(NR_ftruncate, f, 65536); p = map(f, 65536, 1); p[5] = 1; p[9000] = 2;
	r("msync", sys(NR_msync, p, 65536, 4)); r("async", sys(NR_msync, p, 65536, 1)); r("none", sys(NR_msync, p, 65536, 5)); r("advise", sys(NR_madvise, p, 65536, 4));
	yes("maps", fget("/proc/self/smaps") > 0); r("clear", fput("/proc/self/clear_refs", "4")); i = open("/proc/self/pagemap", RDONLY, 0); r("page map", sys(NR_pread, i, &buf, 64, A(p) / 512)); sys(NR_close, i);
	yes("numa maps", fget("/proc/self/numa_maps") > 0); sys(NR_munmap, p, 65536); sys(NR_close, f); sys(NR_unlink, "/new/m"); nl();
	put("a file to swap to:"); r("swapon", sys(167, "/new/swap", 0)); nl();
	swapped("lzo"); swapped("deflate");
	put("without it:"); p = map(-1, 65536, 0x22); for (i = 0; i < 65536; i++) p[i] = i; r("out", sys(NR_madvise, p, 65536, 21)); for (i = f = 0; i < 65536; i++) f += p[i] != (u8)i; r("bytes changed", f);
	r("swapoff", sys(168, "/new/swap")); nl();
}

/* ---- processes: futexes, timers, ports, a traced child */
static void process2(void)
{
	static u32 w, v; static struct timespec t = { 0, 1000000 };
	i64 pid, i, f;
	i32 st;
	put("futexes:");
	r("wait", sys(202, &w, 0, 0, &t)); r("not so", sys(202, &w, 0, 1, &t)); r("wake", sys(202, &w, 1, 1)); r("requeue", sys(202, &w, 3, 1, 1, &v)); r("if so", sys(202, &w, 4, 1, 1, &v, 0));
	r("and set", sys(202, &w, 5, 1, 1, &v, 1 << 12)); r("mine", sys(202, &w, 6, 0, 0)); yes("held", w != 0); r("again", sys(202, &w, 8)); r("let go", sys(202, &w, 7)); r("not mine", sys(202, &w, 7));
	r("robust", sys(273, z, 24)); r("no size", sys(273, z, 23)); zero(z, 64); z[1] = (u64)&w; ((u32 *)z)[4] = 2; w = 0; z[20] = 0; z[21] = 1; r("a vector", sys(449, z, 1, 0, z + 20, 1)); z[0] = 1; r("not so", sys(449, z, 1, 0, 0, 1)); r("wake", sys(454, &w, -1, 1, 2)); r("bit set", sys(202, &w, 9 | 256, 0, z + 30, 0, 1)); nl();
	put("interval timers:"); catch(14, 0); catch(26, 0); catch(27, 0);
	for (i = 0; i < 3; i++) { zero(z, 32); z[3] = 2000; r("set", sys(38, i, z, 0)); while (!hsig) if (!i) sleep1(); r("signal", hsig); hsig = 0; r("left", sys(36, i, z)); }
	guard();
	nl();
	put("ports:"); r("ioperm", sys(NR_ioperm, 0x80, 1, 1)); __asm__ volatile("outb %%al, $0x80" : : "a"(0)); r("off", sys(NR_ioperm, 0x80, 1, 0)); r("iopl", sys(172, 3)); r("iopl", sys(172, 0)); r("too high", sys(NR_ioperm, 0x10000, 1, 1)); nl();
	put("a traced child:");
	pid = sys(NR_fork);
	if (!pid) { sys(101, 0, 0, 0, 0); sys(NR_kill, sys(NR_getpid), 19); sys(NR_getppid); __asm__ volatile("int3"); quit(5); }
	wait(pid, &st, 0); r("stopped by", st >> 8);
	for (i = 0; i < 5; i++) {
		static const u16 kind[] = { 1, 2, 0x202, 0x200, 0x99 };
		z[0] = (u64)big; z[1] = 8192; f = sys(101, 0x4204, pid, kind[i], z); each(kind[i], f); if (!f) r("set", sys(101, 0x4205, pid, kind[i], z));
	}
	r("fp", sys(101, 14, pid, 0, &buf)); r("fp set", sys(101, 15, pid, 0, &buf)); r("peek", sys(101, 3, pid, 0x88, z)); r("options", sys(101, 0x4200, pid, 0, 1));
	{ char p[32] = "/proc/"; i64 k = 100000, n = 6; while (pid / k == 0) k /= 10; for (; k; k /= 10) p[n++] = '0' + pid / k % 10; copy(p + n, "/syscall", 9); yes("where it is", fget(p) > 0); copy(p + n, "/stack", 7); yes("its stack", fget(p) > 0); copy(p + n, "/auxv", 6); yes("auxv", fget(p) > 0); }
	r("to the call", sys(101, 24, pid, 0, 0)); wait(pid, &st, 0); r("stopped by", st >> 8); r("step", sys(101, 9, pid, 0, 0)); wait(pid, &st, 0); r("stopped by", st >> 8); r("on", sys(101, 7, pid, 0, 0)); wait(pid, &st, 0); r("stopped by", st >> 8); r("on", sys(101, 7, pid, 0, 0)); wait(pid, &st, 0); stat(st); nl();
	put("the security modules:"); *(u32 *)z = 512; r("list", sys(461, &buf, z, 0)); *(u32 *)z = 512; r("mine", sys(459, 100, &buf, z, 0)); r("set", sys(460, 100, &buf, 32, 0)); nl();
	perf();
	put("another user's space:"); r("unshare", sys(NR_unshare, 0x7e020000 | 0x10000000)); r("uid", sys(NR_getuid)); r("map", fput("/proc/self/uid_map", "0 0 1\n")); r("uid", sys(NR_getuid)); r("a mount", sys(NR_mount, "t", "/tmp", "tmpfs", 0, 0)); nl();
}

/* ---- keys */
static void keys(void)
{
	i64 ring, k, i, p, q;
	static u8 num[256];
	put("keys:");
	ok("keyring", ring = sys(248, "keyring", "kd", 0, 0, -1)); ok("key", k = sys(248, "user", "a", "secret", 6, ring)); ok("again", sys(248, "user", "a", "another", 7, ring)); ok("logon", sys(248, "logon", "s:a", "x", 1, ring));
	r("no such type", sys(248, "none-such", "a", "x", 1, ring)); r("read", sys(250, 11, k, &buf, 64)); yes("described", sys(250, 6, k, &buf, 256) > 0); yes("found", sys(250, 10, ring, "user", "a", 0) == k);
	r("update", sys(250, 2, k, "third", 5)); r("permissions", sys(250, 5, k, 0x3f3f0000)); r("owner", sys(250, 4, k, 0, 0)); r("time", sys(250, 15, k, 1000)); r("security", sys(250, 17, k, &buf, 64)); r("ring read", sys(250, 11, ring, &buf, 64));
	r("link", sys(250, 8, k, -2)); r("move", sys(250, 30, k, -2, -5, 0)); r("unlink", sys(250, 9, k, -5)); r("default ring", sys(250, 14, 2)); r("limit", sys(250, 29, ring, "asymmetric", "builtin_trusted")); r("limit", sys(250, 29, ring, "none", 0)); r("features", sys(250, 31, &buf, 8)); nl();
	put("asked for:"); r("request", sys(249, "user", "none-such", 0, 0)); r("by a program", sys(249, "user", "none-such", "info", 0)); r("assume", sys(250, 16, k)); r("instantiate", sys(250, 12, k, "x", 1, 0)); r("reject", sys(250, 19, k, 1, 126, 0));
	r("not a certificate", sys(248, "asymmetric", "c", "\x30\x03\x02\x01\x00", 5, ring)); r("of a key", sys(250, 24, k, 0, "", z)); r("persistent", sys(250, 22, -1, ring) > 0); r("a session", sys(250, 1, "kd") > 0); r("parent's", sys(250, 18)); nl();
	put("numbers to a power:"); ring = sys(248, "keyring", "kd2", 0, 0, -1);
	for (i = 0; i < 256; i++) num[i] = 0xff - (i > 7 && i < 200 ? i : 0);
	p = sys(248, "user", "p", num, 256, ring); q = sys(248, "user", "g", "\2", 1, ring); ((i32 *)z)[0] = q; ((i32 *)z)[1] = p; ((i32 *)z)[2] = q;
	r("size", sys(250, 23, z, 0, 0, 0)); for (i = 0; i < 1; i++) r("made", sys(250, 23, z, &buf, 256, 0)); r("last byte", buf.b[255]); nl();
	put("away:"); r("revoke", sys(250, 3, k)); r("read", sys(250, 11, k, &buf, 64)); r("invalidate", sys(250, 21, k)); r("clear", sys(250, 7, ring)); yes("listed", fget("/proc/keys") > 0); yes("users", fget("/proc/key-users") > 0); sleep1(); nl();
}

/* ---- landlock */
static void landlock(void)
{
	i64 f, d; i32 st;
	struct { u64 access; i32 fd; } __attribute__((packed)) path;
	u64 port[2] = { 1, 5001 };
	put("a ruleset:");
	r("version", sys(444, 0, 0, 1)); z[0] = 0x1fff; z[1] = 3; z[2] = 3; ok("make", f = sys(444, z, 24, 0)); d = open("/tmp", 010000000, 0);
	path.access = 0xc; path.fd = d; r("a path", sys(445, f, 1, &path, 0)); r("a port", sys(445, f, 2, port, 0)); path.access = 0; r("nothing", sys(445, f, 1, &path, 0)); r("no such", sys(445, f, 9, &path, 0)); r("no such way", sys(446, f, 0x100)); nl();
	d = sys(NR_fork);
	if (!d) {
		u8 a[32]; i64 n = address(a, 0, 5002), s = sys(NR_socket, 2, 1, 0);
		put("inside it:"); r("no new rights", sys(157, 38, 1, 0, 0, 0)); r("enter", sys(446, f, 0)); r("read elsewhere", open("/etc/fstab", RDONLY, 0)); r("write there", open("/tmp/l", RDWR | CREAT, 0600)); ok("read there", open("/tmp", RDONLY | DIRECTORY, 0));
		r("bind", sys(49, s, a, n)); r("connect", sys(42, s, a, n)); r("signal", sys(NR_kill, 1, 0)); r("rename", sys(NR_rename, "/tmp/f32", "/new/x")); r("mount", sys(NR_mount, "t", "/tmp", "tmpfs", 0, 0)); r("again", sys(446, f, 0)); nl(); quit(0);
	}
	wait(d, &st, 0); put("and out:"); stat(st); nl();
}

/* ---- io_uring */
static u8 *sq, *sqes; static u32 sqo[10], cqo[10]; static i64 ring;
static u64 uvec[2], udata; static i32 ures;
#define SQ(i) (*(volatile u32 *)(sq + sqo[i]))
#define CQ(i) (*(volatile u32 *)(sq + cqo[i]))
static void sqe(u8 op, u8 flags, i64 fd, u64 off, const void *addr, u32 len, u32 rw, u32 more)      /* one more to submit */
{
	u32 t = SQ(1), i = t & SQ(2); u8 *e = sqes + 64 * i;
	zero(e, 64); e[0] = op; e[1] = flags; *(i32 *)(e + 4) = fd; *(u64 *)(e + 8) = off; *(u64 *)(e + 16) = (u64)addr; *(u32 *)(e + 24) = len; *(u32 *)(e + 28) = rw; *(u64 *)(e + 32) = ++udata;
	*(u16 *)(e + 40) = more; *(u32 *)(e + 44) = more >> 16;
	((volatile u32 *)(sq + sqo[6]))[i] = i; __asm__ volatile("" : : : "memory"); SQ(1) = t + 1;
}
static i64 reap(void)       /* the results that are there, added by submission's order; how many */
{
	i64 n = 0;
	while (CQ(0) != CQ(1)) { u32 h = CQ(0); u8 *c = sq + cqo[5] + 16 * (h & CQ(2)); ures = *(i32 *)(c + 8); CQ(0) = h + 1; n++; }
	return n;
}
static i64 op(u8 o, i64 fd, u64 off, const void *addr, u32 len, u32 rw, u32 more)
{
	i64 e;
	sqe(o, 0, fd, off, addr, len, rw, more);
	e = sys(426, ring, 1, 1, 1, 0, 0);
	if (e < 0) return e;
	ures = -997; reap();
	return ures;
}
static void uring(void)
{
	static u32 p[30], w; static struct timespec t = { 0, 1000000 }; static u64 si[16];
	static i32 fds[2], pair[2]; static u8 a[32], text[8] = "hello"; static struct msg m;
	i64 f, i, s, c, n, d;
	put("a ring:");
	p[2] = 0; ok("set up", ring = sys(425, 8, p)); if (ring < 0) { nl(); return; }
	for (i = 0; i < 10; i++) sqo[i] = p[10 + i], cqo[i] = p[20 + i];
	sq = (u8 *)sys(NR_mmap, 0, 65536 < cqo[5] + 16 * 64 ? 65536 : (cqo[5] + 16 * p[1] + 4095) & ~4095u, 3, 0x8001, ring, 0); sqes = (u8 *)sys(NR_mmap, 0, 4096, 3, 0x8001, ring, 0x10000000);
	yes("mapped", !bad(sq) && !bad(sqes));
	uvec[0] = (u64)big; uvec[1] = 65536; r("buffers", sys(427, ring, 0, uvec, 1));
	fds[0] = f = open("/new/u", RDWR | CREAT, 0644); fds[1] = -1; r("files", sys(427, ring, 2, fds, 2)); fds[0] = sys(NR_eventfd2, 0, 0); r("an event", sys(427, ring, 4, fds, 1));
	r("probe", sys(427, ring, 8, &buf, 64)); r("no such", sys(427, ring, 99, 0, 0)); nl();
	put("its operations:");
	uvec[0] = (u64)text; uvec[1] = 5;
	each(0, op(0, -1, 0, 0, 0, 0, 0)); each(2, op(2, f, 0, uvec, 1, 0, 0)); each(1, op(1, f, 0, uvec, 1, 0, 0)); each(3, op(3, f, 0, 0, 0, 0, 0)); each(5, op(5, f, 0, big, 4096, 0, 0)); each(4, op(4, f, 0, big, 4096, 0, 0));
	each(23, op(23, f, 0, big, 100, 0, 0)); each(22, op(22, f, 0, &buf, 100, 0, 0)); each(8, op(8, f, 0, 0, 100, 0, 0)); each(17, op(17, f, 0, (void *)65536, 0, 0, 0)); each(24, op(24, f, 0, 0, 100, 0, 0)); each(25, op(25, -1, 0, map(-1, 4096, 0x22), 4096, 4, 0));
	d = op(18, -100, 0, "/new/u", 0, RDWR, 0); each(18, d >= 0); each(19, op(19, d, 0, 0, 0, 0, 0)); zero(z, 24); d = op(28, -100, (u64)z, "/new/u", 24, 0, 0); each(28, d >= 0); sys(NR_close, d); each(21, op(21, -100, (u64)&buf, "/new/u", 0x7ff, 0, 0)); each(20, op(20, -1, 1, fds, 1, 0, 0));
	each(37, op(37, -100, 0, "/new/ud", 0755, 0, 0)); each(38, op(38, -100, (u64)"/new/ul", "u", 0, 0, 0)); each(39, op(39, -100, (u64)"/new/uh", "/new/u", -100, 0, 0)); each(35, op(35, -100, (u64)"/new/ui", "/new/uh", -100, 0, 0));
	each(36, op(36, -100, 0, "/new/ui", 0, 0, 0)); each(36, op(36, -100, 0, "/new/ul", 0, 0, 0)); each(36, op(36, -100, 0, "/new/ud", 0, 0x200, 0)); each(55, op(55, f, 100, 0, 0, 0, 0)); nl();
	put("more of them:");
	n = open("/tmp/ux", RDWR | CREAT, 0644); each(41, op(41, n, (u64)"b", "user.a", 1, 0, 0)); each(43, op(43, n, (u64)&buf, "user.a", 9, 0, 0)); sys(NR_close, n);
	sys(NR_pipe2, pair, 0); each(30, op(30, pair[1], -1, 0, 50, 0, (u32)f << 16)); each(33, op(33, pair[1], 0, 0, 5, 0, (u32)pair[0] << 16)); each(6, op(6, pair[0], 0, 0, 0, 1, 0)); each(7, op(7, -1, 0, (void *)9999, 0, 0, 0));
	each(31, op(31, 2, 0, big, 4096, 0, 7)); each(32, op(32, 1, 0, 0, 0, 0, 7)); each(11, op(11, -1, 0, &t, 1, 0, 0)); each(12, op(12, -1, 0, (void *)9999, 0, 0, 0)); each(14, op(14, -1, 0, (void *)9999, 0, 0, 0));
	i = sys(NR_epoll_create1, 0); zero(z, 16); z[0] = 1; each(29, op(29, i, pair[0], z, 1, 0, 0)); each(59, op(59, i, 0, &buf, 1, 0, 0)); each(40, op(40, ring, 5, 0, 7, 0, 0));
	w = 0; each(52, op(52, 2, 1, &w, 0, 0, 0)); { i64 k = sys(NR_fork); if (!k) quit(3); each(50, op(50, k, (u64)si, 0, 1, 0, 4 << 16)); wait(k, &pair[0], 0); } each(54, op(54, 0, 0, 0, 0, 0, 0) >= 0); each(46, op(46, f, 0, 0, 0, 0, 0)); each(99, op(99, -1, 0, 0, 0, 0, 0)); nl();
	put("sockets by it:");
	loopback(); n = address(a, 0, 5020); s = op(45, 2, 1, 0, 0, 0, 0); each(45, s >= 0); each(56, op(56, s, n, a, 0, 0, 0)); each(57, op(57, s, 0, 0, 4, 0, 0)); c = sys(NR_socket, 2, 1, 0); each(16, op(16, c, n, a, 0, 0, 0)); d = op(13, s, 0, 0, 0, 0, 0); each(13, d >= 0);
	each(26, op(26, c, 0, "hello", 5, 0, 0)); each(27, op(27, d, 0, &buf, 100, 0, 0)); m.iov = uvec; m.iovlen = 1; each(9, op(9, c, 0, &m, 1, 0, 0)); each(10, op(10, d, 0, &m, 1, 0, 0)); each(47, op(47, c, 0, "hello", 5, 0, 0)); each(34, op(34, c, 0, 0, 1, 0, 0));
	sys(NR_close, c); sys(NR_close, d); sys(NR_close, s); reap(); nl();
	put("a chain, and one that waits:");
	sys(NR_pipe2, pair, 0); sqe(0, 4, -1, 0, 0, 0, 0, 0); sqe(0, 16, -1, 0, 0, 0, 0, 0); r("two", sys(426, ring, 2, 2, 1, 0, 0)); r("done", reap()); sqe(22, 4, pair[0], 0, &buf, 5, 0, 0); sqe(15, 0, -1, 0, &t, 1, 0, 0); r("two", sys(426, ring, 2, 2, 1, 0, 0)); r("done", reap());
	sqe(51, 4, 2, 0, &w, 0, 0, 0); *(u64 *)(sqes + 64 * ((SQ(1) - 1) & SQ(2)) + 48) = 1; sqe(15, 0, -1, 0, &t, 1, 0, 0); r("two", sys(426, ring, 2, 2, 1, 0, 0)); r("done", reap()); nl();
	put("its end:"); { static char q[] = "/proc/self/fdinfo/0"; q[18] = '0' + ring; yes("told", fget(q) > 0); } r("no buffers", sys(427, ring, 1, 0, 0)); r("no files", sys(427, ring, 3, 0, 0)); r("close", sys(NR_close, ring)); zero(p, sizeof p); p[2] = 2; p[4] = 1; ok("one polled by a thread", ring = sys(425, 8, p)); r("close", sys(NR_close, ring)); sys(NR_unlink, "/new/u"); nl();
}

/* ---- bpf: a map of each kind, and small programs through the verifier */
static u64 at[20];
static i64 bpf(int cmd) { return sys(321, cmd, at, 128); }
#define I(op, dst, src, off, imm) ((u64)(op) | (u64)(dst) << 8 | (u64)(src) << 12 | (u64)(u16)(off) << 16 | (u64)(u32)(imm) << 32)
static i64 load(int type, u64 *insn, int n, int level)
{
	zero(at, sizeof at); ((u32 *)at)[0] = type; ((u32 *)at)[1] = n; at[1] = (u64)insn; at[2] = (u64)"GPL"; big[0] = 0;
	((u32 *)at)[6] = level; ((u32 *)at)[7] = level ? sizeof big : 0; at[4] = level ? (u64)big : 0;
	return bpf(5);
}
static void bpfs(void)
{
	static const struct { u8 type, key, value, entries; u32 flags; } kind[] = { { 1, 4, 8, 4, 0 }, { 2, 4, 8, 4, 0 }, { 3, 4, 4, 4, 0 }, { 4, 4, 4, 1, 0 }, { 5, 4, 8, 4, 0 }, { 6, 4, 8, 4, 0 }, { 7, 4, 80, 4, 0 }, { 8, 4, 4, 1, 0 },
		{ 9, 4, 8, 4, 0 }, { 10, 4, 8, 4, 0 }, { 11, 8, 8, 4, 1 }, { 14, 4, 4, 1, 0 }, { 15, 4, 4, 1, 0 }, { 16, 4, 4, 1, 0 }, { 17, 4, 4, 1, 0 }, { 18, 4, 4, 1, 0 }, { 20, 4, 8, 1, 0 }, { 22, 0, 8, 4, 0 }, { 23, 0, 8, 4, 0 },
		{ 24, 4, 4, 0, 1 }, { 25, 4, 4, 1, 0 }, { 27, 0, 0, 0, 0 }, { 28, 4, 4, 0, 1 }, { 29, 4, 4, 0, 1 }, { 30, 0, 8, 4, 0 }, { 32, 4, 4, 0, 1 }, { 33, 0, 0, 1, 0x400 }, { 12, 4, 4, 1, 0 }, { 13, 4, 4, 1, 0 }, { 99, 4, 4, 1, 0 } };
	static u64 k[8], v[32]; static u64 ins[64]; static u32 btf[12]; i64 types;
	u32 i, j, n; i64 m, hash = 0, p, s; i32 pair[2];
	btf[0] = 0x0001eb9f; btf[1] = 24; btf[3] = 16; btf[4] = 16; btf[5] = 5; btf[6] = 1; btf[7] = 1 << 24; btf[8] = 4; btf[9] = 1 << 24 | 32; copy(btf + 10, "\0int", 5);    /* the type int */
	zero(at, sizeof at); at[0] = (u64)btf; ((u32 *)at)[4] = 45; put("a type:"); ok("known", types = bpf(18)); nl();
	put("maps, each made, written, read, walked, emptied:"); nl();
	for (i = 0; i < sizeof kind / sizeof *kind; i++) {
		zero(at, sizeof at); ((u32 *)at)[0] = kind[i].type; ((u32 *)at)[1] = kind[i].key; ((u32 *)at)[2] = kind[i].value; ((u32 *)at)[3] = kind[i].type == 27 ? 4096 : kind[i].entries; ((u32 *)at)[4] = kind[i].flags; if (kind[i].type == 12 || kind[i].type == 13) ((u32 *)at)[5] = hash;
		if (!kind[i].entries && kind[i].flags) { ((u32 *)at)[12] = types; ((u32 *)at)[13] = ((u32 *)at)[14] = 1; }
		m = bpf(0); put(" kind "); pnum(kind[i].type); ok("made", m); if (m < 0) { nl(); continue; }
		if (i == 0) hash = m;
		zero(k, 64); zero(v, 256); v[0] = 5; if (kind[i].type == 11) ((u32 *)k)[0] = 16; if (kind[i].type == 12 || kind[i].type == 13) v[0] = hash; if (kind[i].type == 14 || kind[i].type == 25) v[0] = 1;
		if (kind[i].type == 24) k[0] = sys(NR_socket, 1, 1, 0);
		if (kind[i].type == 28) k[0] = open("/tmp", RDONLY, 0);
		if (kind[i].type == 29) k[0] = sys(434, sys(NR_getpid), 0);
		if (kind[i].type == 32) k[0] = open("/sys/fs/cgroup", RDONLY | DIRECTORY, 0);
		for (j = 1; j <= 4; j++) { static const u8 cmd[] = { 0, 2, 1, 4, 3 }; zero(at, sizeof at); ((u32 *)at)[0] = m; at[1] = kind[i].key ? (u64)k : 0; at[2] = cmd[j] == 3 ? 0 : (u64)(cmd[j] == 4 ? k + 4 : v); each(cmd[j], bpf(cmd[j])); }
		zero(at, sizeof at); ((u32 *)at)[0] = m; ((u32 *)at)[1] = 80; at[1] = (u64)&buf; r("told", bpf(15)); zero(at, sizeof at); at[1] = (u64)k; at[2] = (u64)&buf; at[3] = (u64)v; at[4] = 0; ((u32 *)at)[8] = 1; ((u32 *)at)[9] = m; r("in one go", bpf(24)); if (i) sys(NR_close, m); nl();
	}
	put("programs:");
	n = 0; ins[n++] = I(0xb7, 0, 0, 0, 7); ins[n++] = I(0x95, 0, 0, 0, 0); ok("returns 7", p = load(1, ins, n, 1)); sys(NR_close, p);
	n = 0; ins[n++] = I(0x95, 0, 0, 0, 0); r("returns nothing set", load(1, ins, n, 1)); yes("said why", big[0] != 0);
	n = 0; ins[n++] = I(0x79, 0, 1, 0x4000, 0); ins[n++] = I(0x95, 0, 0, 0, 0); r("reads outside", load(1, ins, n, 2));
	n = 0; ins[n++] = I(0x05, 0, 0, -1, 0); ins[n++] = I(0x95, 0, 0, 0, 0); r("never ends", load(1, ins, n, 2));
	n = 0;
	ins[n++] = I(0xbf, 6, 1, 0, 0); ins[n++] = I(0x62, 10, 0, -4, 0); ins[n++] = I(0xbf, 2, 10, 0, 0); ins[n++] = I(0x07, 2, 0, 0, -4);   /* r2 = &key */
	ins[n++] = I(0x18, 1, 1, 0, hash); ins[n++] = 0; ins[n++] = I(0x85, 0, 0, 0, 1); ins[n++] = I(0x15, 0, 0, 5, 0);                      /* the map's value, if any */
	ins[n++] = I(0x79, 1, 0, 0, 0); ins[n++] = I(0x57, 1, 0, 0, 15); ins[n++] = I(0x27, 1, 0, 0, 3); ins[n++] = I(0x7b, 0, 1, 0, 0); ins[n++] = I(0xdb, 0, 1, 0, 0);
	ins[n++] = I(0x61, 7, 6, 0, 0); ins[n++] = I(0xb7, 8, 0, 0, 0); ins[n++] = I(0x07, 8, 0, 0, 1); ins[n++] = I(0xa5, 8, 0, -2, 20);     /* a loop of 20 */
	ins[n++] = I(0x57, 7, 0, 0, 255); ins[n++] = I(0x25, 7, 0, 1, 100); ins[n++] = I(0x77, 7, 0, 0, 1); ins[n++] = I(0xbf, 0, 8, 0, 0); ins[n++] = I(0x95, 0, 0, 0, 0);
	ok("a map, a loop", p = load(1, ins, n, 2)); yes("its log", big[0] != 0);
	if (p < 0) { u32 e = length((char *)big); put((char *)big + (e > 300 ? e - 300 : 0)); }
	zero(at, sizeof at); ((u32 *)at)[0] = p; ((u32 *)at)[2] = 64; at[2] = (u64)big; ((u32 *)at)[8] = 3; r("run", bpf(10)); r("gives", ((u32 *)at)[1]);
	sys(53, 1, 2, 0, pair); r("on a socket", opt(pair[1], 1, 50, &p, 4)); r("send", sys(44, pair[0], big, 100, 0, 0, 0)); r("receive", sys(45, pair[1], big, 200, 0x40, 0, 0));
	zero(at, sizeof at); ((u32 *)at)[0] = p; ((u32 *)at)[1] = 200; zero(&buf, 200); at[1] = (u64)&buf; r("told", bpf(15)); nl();
	put("attached:"); ins[0] = I(0xb7, 0, 0, 0, 1); ins[1] = I(0x95, 0, 0, 0, 0);
	s = open("/sys/fs/cgroup", RDONLY | DIRECTORY, 0); ok("to a group's sockets", p = load(8, ins, 2, 0)); zero(at, sizeof at); ((u32 *)at)[0] = s; ((u32 *)at)[1] = p; ((u32 *)at)[2] = 0; r("on", bpf(8)); zero(at, sizeof at); ((u32 *)at)[0] = s; r("asked", bpf(16)); zero(at, sizeof at); ((u32 *)at)[0] = s; ((u32 *)at)[1] = p; r("off", bpf(9));
	ok("to a device's packets", p = load(3, ins, 2, 0)); zero(at, sizeof at); ((u32 *)at)[0] = 1; ((u32 *)at)[1] = p; ((u32 *)at)[2] = 46; r("on", bpf(8)); r("off", bpf(9));
	ok("express", p = load(6, ins, 2, 0)); zero(at, sizeof at); ((u32 *)at)[0] = p; ((u32 *)at)[1] = 1; ((u32 *)at)[2] = 37; ((u32 *)at)[3] = 2; ok("a link", s = bpf(28)); sys(NR_close, s);
	ok("a trace point", p = load(5, ins, 2, 0)); zero(at, sizeof at); r("a token", bpf(36)); nl();
}

/* ---- tracing, by its files */
#define T "/sys/kernel/tracing/"
static void traces(void)
{
	u8 a[32]; i64 f, i, s, n;
	put("probes:"); r("one", fput(T "kprobe_events", "p:kd/one ksys_write fd=%di:u32 text=+0(%si):string\n")); r("its return", fput(T "kprobe_events", "r:kd/two ksys_write got=$retval\n")); r("no such place", fput(T "kprobe_events", "p:kd/no none_such_function\n")); r("in a program", fput(T "uprobe_events", "p:kd/up /units:0x1000\n"));
	r("on", fput(T "events/kd/one/enable", "1")); r("on", fput(T "events/kd/two/enable", "1")); f = open("/tmp/t", WRONLY | CREAT, 0600); sys(NR_write, f, "probed", 7); sys(NR_close, f); fget(T "trace"); yes("seen", has("text=\"probed\"")); yes("its return seen", has("got=7"));
	r("off", fput(T "events/kd/enable", "0")); r("away", fput(T "kprobe_events", "\n")); r("away", fput(T "uprobe_events", "\n")); nl();
	put("events:"); r("one process", fput(T "set_event_pid", "1\n"));
	for (i = 0; i < 10; i++) { static const char *g[] = { "power", "net", "sock", "napi", "qdisc", "irq", "timer", "block", "writeback", "syscalls" }; static char p[64]; u64 e = length(T "events/"), k = length(g[i]); copy(p, T "events/", e); copy(p + e, g[i], k); copy(p + e + k, "/enable", 8); r(g[i], fput(p, "1")); lo(0); s = sys(NR_socket, 2, 1, 0); n = address(a, 0, 5030); sys(42, s, a, n); sys(NR_close, s); sleep1(); sys(NR_sync); fget(T "trace"); fput(p, "0"); }
	r("any process", fput(T "set_event_pid", "\n")); nl();
	put("tracers:"); yes("nop", fget(T "available_tracers") > 0 && has("nop")); r("option", fput(T "trace_options", "stacktrace\n")); r("option", fput(T "trace_options", "nostacktrace\n")); r("mark", fput(T "trace_marker", "a mark\n")); fget(T "trace"); yes("seen", has("a mark")); r("clock", fput(T "trace_clock", "x86-tsc\n")); r("clock", fput(T "trace_clock", "global\n")); r("filter", fput(T "events/sched/sched_switch/filter", "prev_comm ~ \"un*\" && next_pid > 0\n")); r("trigger", fput(T "events/sched/sched_switch/trigger", "traceoff:1\n")); r("away", fput(T "events/sched/sched_switch/trigger", "!traceoff:1\n")); r("an instance", sys(NR_mkdir, T "instances/kd", 0755)); r("away", sys(NR_rmdir, T "instances/kd")); r("off", fput(T "trace", "")); nl();
}

/* ---- another kernel loaded, never started */
static void kexec(void)
{
	static u64 seg[4]; i64 i;
	put("a kernel to come:"); for (i = 0; i < 4096; i++) big[i] = 0xf4;
	seg[0] = (u64)big; seg[1] = 4096; seg[2] = 0x2000000; seg[3] = 4096; r("load", sys(246, 0x2000000, 1, seg, 62 << 16)); yes("there", fget("/sys/kernel/kexec_loaded") > 0 && big[0] == '1'); r("away", sys(246, 0, 0, 0, 62 << 16)); r("for a crash", sys(246, 0x2000000, 1, seg, 62 << 16 | 1)); r("another machine's", sys(246, 0, 1, seg, 40 << 16)); nl();
}

#include "modules.c"
#include "more.c"

static void begin_units(u64 *sp) __attribute__((used));
static void begin_units(u64 *sp)
{
	static const struct { const char *name; void (*part)(void); } part[] = { { "net", net }, { "netlink", netlink }, { "int80", int80 }, { "files", files2 }, { "memory", memory2 }, { "process", process2 }, { "keys", keys },
		{ "landlock", landlock }, { "uring", uring }, { "bpf", bpfs }, { "trace", traces }, { "kexec", kexec },
		{ "zram", zram }, { "mapped", mapped }, { "algs", algs }, { "ext4", ext4 }, { "latency", latency }, { "tuns", tuns }, { "xfrm", xfrm },
		{ "blocks", blocks }, { "texts", texts }, { "letters", letters }, { "book", book }, { "threads", threads }, { "rings", rings }, { "counts", counts }, { "lost", lost }, { "verdicts", verdicts }, { "frames", frames }, { "certs", certs }, { "askings", askings }, { "spaces", spaces }, { "paths", paths }, { "tables", tables }, { "sleeps", sleeps } };
	char **args = (char **)(sp + 1); u32 i;
	self = args[0]; isinit = 1; (void)begin;
	guard();
	for (i = 0; sp[0] > 1 && i < sizeof part / sizeof *part; i++) if (length(part[i].name) == length(args[1]) && same((u8 *)args[1], part[i].name, length(args[1]))) {
		settle(); put("units: "); put(args[1]); nl(); part[i].part(); settle(); quit(0);
	}
	put("units: no such part"); nl(); quit(2);
}
__asm__(".text\n.globl units_start\nunits_start:\tmovq %rsp, %rdi\n\tandq $-16, %rsp\n\tcall begin_units\n");
