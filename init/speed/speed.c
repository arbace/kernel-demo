/* speed.c: the first program of bin/boot-speed's guest (our own writing): some plain loads of a kernel, each timed in many short rounds; the shortest and the middle
 * one are told, in picoseconds an operation. Two numbers of one machine are worth something beside each other alone, never by themselves.
 * It does nothing unless it is process 1 of a machine where nobody has mounted /proc yet. */
#define begin begin_b2
#include "../init.c"
#undef begin

enum { NR_madvise = 28, NR_connect = 42, NR_accept = 43, NR_sendto = 44, NR_recvfrom = 45, NR_bind = 49, NR_listen = 50, NR_setsockopt = 54, ROUNDS = 41 };
static struct { u16 family, port; u32 addr; u8 zero[8]; } lo = { 2, 0x1127, 0x0100007f, { 0 } };
static u8 page[65536];
static i64 file, peer, down[2], up[2];

static i64 now(void) { struct timespec t; sys(NR_clock_gettime, 1, &t); return t.sec * 1000000000 + t.nsec; }

static void must(const char *what, i64 v) { if (v < 0) { put("speed: FAILS:"); r(what, v); nl(); sys(NR_reboot, 0xfee1dead, 672274793, 0x4321fedc); quit(0); } }

static void whole(i64 f, i64 n) { while (n > 0) { i64 k = sys(NR_read, f, page, n); must("read", k ? k : -1); n -= k; } }

/* a child that gives back each N bytes it reads from IN, OUT < 0: that only reads */
static i64 echo(i64 in, i64 out, i64 n)
{
	i64 p = sys(NR_fork), k;
	must("fork", p);
	if (p) return p;
	while ((k = sys(NR_read, in, page, n)) > 0) if (out >= 0) sys(NR_write, out, page, k);
	quit(0);
	return 0;
}

static void do_calls(i64 n) { while (n--) sys(NR_getppid); }
static void do_reads(i64 n) { while (n--) sys(NR_pread, file, page, 64, 0); }
static void do_opens(i64 n) { while (n--) sys(NR_close, open("/init", RDONLY, 0)); }
static void do_pipes(i64 n) { while (n--) { sys(NR_write, down[1], page, 1); whole(up[0], 1); } }
static void do_rounds(i64 n) { while (n--) { sys(NR_write, peer, page, 64); whole(peer, 64); } }
static void do_streams(i64 n) { while (n--) { i64 a = 0; while (a < (i64)sizeof page) { i64 k = sys(NR_write, peer, page + a, sizeof page - a); must("write", k); a += k; } } }
static void do_forks(i64 n) { while (n--) { i64 p = sys(NR_fork); if (!p) quit(0); must("fork", p); sys(NR_wait4, p, 0, 0, 0); } }
static void do_faults(i64 n)
{
	u8 *m = (u8 *)sys(NR_mmap, 0, n * 4096, 3, 0x22, -1, 0);
	i64 k;
	sys(NR_madvise, m, n * 4096, 15);
	for (k = 0; k < n; k++) ((volatile u8 *)m)[k * 4096] = 1;
	sys(NR_munmap, m, n * 4096);
}

static void load(const char *what, void (*f)(i64), i64 n)
{
	i64 t[ROUNDS], k, j, a;
	f(n);
	for (k = 0; k < ROUNDS; k++) {
		a = now(); f(n); a = (now() - a) * 1000 / n;
		for (j = k; j > 0 && t[j - 1] > a; j--) t[j] = t[j - 1];
		t[j] = a;
	}
	put("speed: "); put(what); r("least", t[0]); r("middle", t[ROUNDS / 2]); nl();
}

static i64 joined(i64 server)
{
	i64 one = 1, c = sys(NR_socket, 2, 1, 0), s;
	must("connect", sys(NR_connect, c, &lo, 16));
	s = sys(NR_accept, server, 0, 0); must("accept", s);
	sys(NR_setsockopt, c, 6, 1, &one, 4); sys(NR_setsockopt, s, 6, 1, &one, 4);
	peer = c;
	return s;
}

void begin(u64 *sp)
{
	struct { char name[16]; u16 flags; u8 rest[22]; } q = { "lo", 0x41, { 0 } };
	i64 s, k;
	if (sys(NR_getpid) != 1 || open("/proc/cmdline", RDONLY, 0) >= 0) quit(2);
	(void)begin_b2; (void)sp;
	file = sys(NR_memfd_create, "f", 0); must("a file", file); sys(NR_ftruncate, file, 4096);
	s = sys(NR_socket, 2, 1, 0); must("a socket", s); must("lo", sys(NR_ioctl, s, 0x8914, &q));
	must("bind", sys(NR_bind, s, &lo, 16)); must("listen", sys(NR_listen, s, 4));
	must("pipe", sys(NR_pipe2, buf.w, 0)); down[0] = buf.w[0]; down[1] = buf.w[1]; must("pipe", sys(NR_pipe2, buf.w, 0)); up[0] = buf.w[0]; up[1] = buf.w[1];
	load("a call that does nothing (getppid)", do_calls, 40000);
	load("64 bytes read of a file in memory", do_reads, 20000);
	load("a file opened and closed", do_opens, 5000);
	load("a page touched first, and given back", do_faults, 4096);
	load("a child made, ended and waited for", do_forks, 60);
	echo(down[0], up[1], 1);
	load("a byte by a pipe to a process and back", do_pipes, 3000);
	k = joined(s); echo(k, k, 64);
	load("64 bytes by TCP over lo and back", do_rounds, 1500);
	k = joined(s); echo(k, -1, sizeof page);
	load("64 KiB by TCP over lo, one way", do_streams, 200);
	put("speed: the end"); nl();
	sys(NR_reboot, 0xfee1dead, 672274793, 0x4321fedc);
	quit(0);
}
