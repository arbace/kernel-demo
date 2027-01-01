/* more.c: the parts of units.c for units that a program reaches and the first three boots of bin/boot-units do not (plan/PROGRAMS.md, "The last
 * programs"); included there. Each group does one thing whose answer is known without the kernel: a count of our own calls, a sum by hand, a text's
 * own bytes. What the answer is stands beside. */

/* ---- block: a disk in memory, 1 MiB of ones, a piece made zero, a piece given back; ext4's own map of its disk */
static i64 ones(i64 f, u64 at) { i64 i, n = 0; if (sys(NR_pread, f, big, 65536, at) != 65536) return -1; for (i = 0; i < 65536; i++) n += big[i] == 0xff; return n; }
static void blocks(void)
{
	static u64 g[24 + 8 * 200]; i64 f, i; u64 sum = 0;
	put("a disk of ones:"); r("size", fput("/sys/block/zram0/disksize", "1048576")); settle(); ok("open", f = open("/dev/zram0", RDWR, 0)); for (i = 0; i < 65536; i++) big[i] = 0xff; for (i = 0; i < 16; i++) sys(NR_write, f, big, 65536); r("sync", sys(74, f));
	z[0] = 65536; z[1] = 65536; r("zeros", sys(NR_ioctl, f, 0x127f, z)); z[0] = 196608; r("given back", sys(NR_ioctl, f, 0x1277, z)); r("for ever", sys(NR_ioctl, f, 0x127d, z)); z[0] = 1; r("no block's start", sys(NR_ioctl, f, 0x127f, z));
	put(" ones left:"); for (i = 0; i < 5; i++) each(i, ones(f, i * 65536)); sys(NR_close, f); r("reset", fput("/sys/block/zram0/reset", "1")); settle(); nl();         /* 65536 0 65536 0 65536 */
	put("the disk's map:"); f = open("/new", RDONLY | DIRECTORY, 0); ((u32 *)g)[2] = 200; for (i = 16; i < 21; i++) g[i] = -1; r("asked", sys(NR_ioctl, f, 0xc0c0583b, g)); sys(NR_close, f);
	for (i = 0; i < ((u32 *)g)[3]; i++) sum += g[24 + 8 * i + 4];
	yes("pieces", ((u32 *)g)[3] > 5); r("bytes", sum); nl();         /* the disk's: 67108864 */
}

/* ---- texts: a mask, a list, a pattern, a word with a number, written to the kernel's files and read back */
static void said(const char *path, const char *s) { i64 n; put(" "); put(path); r("", fput(path, s)); n = fget(path); if (n > 0 && n < 100) { big[n - 1] = 0; put(" = "); put((char *)big); } nl(); }
static void texts(void)
{
	said("/sys/class/net/lo/queues/rx-0/rps_cpus", "1"); said("/sys/class/net/lo/queues/rx-0/rps_cpus", "x"); said("/proc/irq/default_smp_affinity", "1"); r("on", fput("/sys/fs/cgroup/cgroup.subtree_control", "+cpuset +memory")); sys(NR_mkdir, "/sys/fs/cgroup/kt", 0755); nl();
	said("/sys/fs/cgroup/kt/cpuset.cpus", "0-0"); said("/sys/fs/cgroup/kt/cpuset.cpus", "0-");
	put("none to reclaim:"); r("60", fput("/sys/fs/cgroup/kt/memory.reclaim", "0 swappiness=60")); r("999", fput("/sys/fs/cgroup/kt/memory.reclaim", "0 swappiness=999")); r("no number", fput("/sys/fs/cgroup/kt/memory.reclaim", "0 swappiness=x")); r("max", fput("/sys/fs/cgroup/kt/memory.reclaim", "0 swappiness=max")); r("away", sys(NR_rmdir, "/sys/fs/cgroup/kt")); nl();
	put("messages by a pattern:"); r("none", fput("/proc/dynamic_debug/control", "func none*such +p")); r("some", fput("/proc/dynamic_debug/control", "file init/m*n.c +p")); r("off", fput("/proc/dynamic_debug/control", "file init/m*n.c -p")); nl();
	put("mapped files:"); entries(open("/proc/self/map_files", RDONLY | DIRECTORY, 0)); nl();
}

/* ---- a screen that nobody sees: e and an accent are one letter, a Chinese letter takes two cells */
static void letters(void)
{
	i64 t, v; put("a screen:"); ok("open", t = open("/dev/tty1", RDWR, 0)); ok("its letters", v = open("/dev/vcsu1", RDONLY, 0)); r("read", sys(NR_read, v, &buf, 32)); r("write", sys(NR_write, t, "\033[H\033[2Je\xcc\x81\xe4\xb8\xadz", 14)); r("read", sys(NR_pread, v, &buf, 32, 0));
	each(0, buf.w[0]); each(1, buf.w[1]); each(3, buf.w[3]); sys(NR_close, v); sys(NR_close, t); nl();       /* 233, 20013, then z, 122 */
}

/* ---- the kernel's book of processes that ended */
static void book(void)
{
	i64 p; i32 st; put("a book:"); sys(NR_close, open("/new/book", RDWR | CREAT, 0600)); r("open", sys(163, "/new/book")); p = sys(NR_fork); if (!p) quit(5); wait(p, &st, 0); r("shut", sys(163, 0)); r("read", fget("/new/book"));
	r("version", big[1]); r("exit", *(u32 *)(big + 4)); yes("its number", *(u32 *)(big + 16) == (u32)p); yes("its parent", *(u32 *)(big + 20) == (u32)sys(NR_getpid)); put(" named "); put((char *)big + 48); r("no file", sys(163, "/new/none")); settle(); nl();    /* 3, 5 << 8, units */
	sys(NR_unlink, "/new/book");
}

/* ---- landlock, all threads of a process at once: the other thread did not ask */
static volatile u32 stage; static volatile i64 other; static u64 tstack[512] __attribute__((aligned(16)));
static void thread(void) __attribute__((used));
static void thread(void) { other = open("/etc/fstab", RDONLY, 0); stage = 1; while (stage != 2) sleep1(); other = open("/etc/fstab", RDONLY, 0); stage = 3; for (;;) sys(60, 0); }
static void threads(void)
{
	i64 f, t; i32 st; f = sys(NR_fork); if (f) { wait(f, &st, 0); return; }      /* a process of its own, for nothing outside it can be read after */
	put("two threads:"); z[0] = 0x1fff; z[1] = 0; z[2] = 0; ok("make", f = sys(444, z, 24, 0));
	__asm__ volatile("syscall\n\ttest %%rax, %%rax\n\tjnz 1f\n\tcall thread\n1:" : "=a"(t) : "a"(56), "D"(0x50f00), "S"(tstack + 510), "d"(0), "r"(0) : "rcx", "r8", "r9", "r10", "r11", "memory"); yes("begun", t > 0);
	while (stage != 1) sleep1();
	yes("reads", other >= 0); r("no new rights", sys(157, 38, 1, 0, 0, 0)); r("enter, both", sys(446, f, 8)); stage = 2; while (stage != 3) sleep1();
	r("reads", other); nl(); quit(0);        /* -13 */
}

/* ---- io_uring: what it knows, without a ring; the bytes that wait in a socket */
static void rings(void)
{
	static u32 p[30]; static u64 q[8], a[8]; i64 i; static i32 pair[2];
	put("asked:"); q[1] = (u64)a; ((u32 *)q)[4] = 0; ((u32 *)q)[5] = sizeof a; r("ring", sys(427, -1, 35, q, 0)); r("result", ((i32 *)q)[6]); r("operations", ((u32 *)a)[0]); r("registers", ((u32 *)a)[1]); zero(q + 2, 32); ((u32 *)q)[4] = 99; r("no such", sys(427, -1, 35, q, 0)); r("result", ((i32 *)q)[6]); nl();        /* the header's: 65 and 38 */
	put("a socket by it:"); ok("set up", ring = sys(425, 8, p)); for (i = 0; i < 10; i++) sqo[i] = p[10 + i], cqo[i] = p[20 + i];
	sq = (u8 *)sys(NR_mmap, 0, (cqo[5] + 16 * p[1] + 4095) & ~4095u, 3, 0x8001, ring, 0); sqes = (u8 *)sys(NR_mmap, 0, 4096, 3, 0x8001, ring, 0x10000000);
	{ u8 b[32]; i64 n = address(b, 0, 5050); lo(0); pair[0] = sys(NR_socket, 2, 2, 0); r("bind", sys(49, pair[0], b, n)); r("send", sys(44, pair[0], "hello", 5, 0, b, n)); } r("waits", op(46, pair[0], 0, 0, 0, 0, 0)); r("to go", op(46, pair[0], 1, 0, 0, 0, 0)); r("no such", op(46, pair[0], 99, 0, 0, 0, 0)); nl();       /* 5, 0 */
	sys(NR_close, ring);
}

/* ---- perf: our own calls counted at a trace point and at a probe; the block layer's word for a read */
static i64 counter(u32 type, u64 config, u64 c1, u64 c2) { static u64 a[16]; zero(a, sizeof a); ((u32 *)a)[0] = type; ((u32 *)a)[1] = 72; a[1] = config; a[7] = c1; a[8] = c2; return sys(NR_perf_event_open, a, 0, -1, -1, 0); }
static u32 number(const char *path) { u32 n = 0, i; if (fget(path) <= 0) return 0; for (i = 0; big[i] >= '0' && big[i] <= '9'; i++) n = n * 10 + big[i] - '0'; return n; }
static void clear(void) { sys(NR_close, open(T "trace", WRONLY | 01000, 0)); }
static void counts(void)
{
	i64 f, i, d; u8 *p; static u64 n;
	put("counted:"); ok("a trace point", f = counter(2, number(T "events/syscalls/sys_enter_getppid/id"), 0, 0)); for (i = 0; i < 7; i++) sys(NR_getppid); r("read", sys(NR_read, f, &n, 8)); r("calls", n); sys(NR_close, f);          /* 7 */
	ok("a probe", f = counter(number("/sys/bus/event_source/devices/kprobe/type"), 0, (u64)"__x64_sys_getppid", 0)); for (i = 0; i < 9; i++) sys(NR_getppid); r("read", sys(NR_read, f, &n, 8)); r("calls", n); sys(NR_close, f);        /* 9 */
	ok("a program's", f = counter(number("/sys/bus/event_source/devices/uprobe/type"), 0, (u64)"/units", 0x1000)); sys(NR_close, f); nl();
	put("told of the disk:"); clear(); r("on", fput(T "events/block/block_rq_issue/enable", "1")); p = map(-1, 4096, 0x22); d = open("/dev/vda", RDONLY | 040000, 0); r("read", sys(NR_pread, d, p, 4096, 8192)); sys(NR_close, d); fget(T "trace"); yes("a read of 4096 at 16", has(" RS 4096 () 16 + 8 ")); r("off", fput(T "events/block/block_rq_issue/enable", "0")); nl();
	put("told of a device's power:"); clear(); r("on", fput(T "events/rpm/enable", "1")); r("kept on", fput("/sys/devices/system/cpu/cpu0/power/control", "on")); r("as it likes", fput("/sys/devices/system/cpu/cpu0/power/control", "auto")); fget(T "trace"); yes("cpu0", has("cpu0")); r("off", fput(T "events/rpm/enable", "0")); nl();
	put("the tracer that does nothing:"); r("accept", fput(T "trace_options", "test_nop_accept")); r("refuse", fput(T "trace_options", "test_nop_refuse")); nl();         /* -22 */
}

/* ---- sockets: a segment lost and sent again, and a first packet with bytes over several ways */
static void lost(void)
{
	static struct { u16 code; u8 jt, jf; u32 k; } none[1] = { { 6, 0, 0, 0 } }; struct { u16 n; void *f; } fil = { 1, none }; u8 a[32]; i64 l, c, s, i, n = address(a, 0, 5060), got = 0, bad = 0; i32 len = 232; struct timespec t = { 0, 20000000 };
	put("a segment lost:"); lo(0); l = sys(NR_socket, 2, 1, 0); r("bind", sys(49, l, a, n)); r("listen", sys(50, l, 1)); c = sys(NR_socket, 2, 1, 0); opt(c, 6, 1, &one, 4); r("connect", sys(42, c, a, n)); s = sys(43, l, 0, 0);
	for (i = 0; i < 8000; i++) big[i] = i % 251;
	r("deaf", opt(s, 1, 26, &fil, 16)); r("send", sys(44, c, big, 1000, 0, 0, 0)); r("hears", opt(s, 1, 27, &one, 4)); for (i = 1; i < 8; i++) { sys(44, c, big + 1000 * i, 1000, 0, 0, 0); } sys(NR_nanosleep, &t, 0);
	while (got < 8000 && (i = sys(45, s, big + 65536 / 2 + got, 8000 - got, 0, 0, 0)) > 0) got += i;
	for (i = 0; i < 8000; i++) bad += big[32768 + i] != i % 251;
	r("bytes", got); r("wrong", bad); zero(z, 232); sys(55, c, 6, 11, z, &len); yes("sent again", ((u32 *)z)[25] > 0); sys(NR_close, c); sys(NR_close, s); sys(NR_close, l); nl();
	fput("/proc/sys/net/ipv4/tcp_fastopen", "1543\n"); stream("mptcp, its first packet:", 0, 262, 5061, 1);
}

/* ---- bpf: a program that decides on a socket's message, one on packets that come in, one that mends a sum; frames of a program's own */
static i64 load2(int type, u32 expect, u64 *insn, int n) { zero(at, sizeof at); ((u32 *)at)[0] = type; ((u32 *)at)[1] = n; at[1] = (u64)insn; at[2] = (u64)"GPL"; ((u32 *)at)[17] = expect; return bpf(5); }
static i64 give(u64 v, u64 *ins) { ins[0] = I(0xb7, 0, 0, 0, v); ins[1] = I(0x95, 0, 0, 0, 0); return 2; }
static i64 self1(i64 s, u8 *a, i64 n) { sys(44, s, "x", 1, 0, a, n); return sys(45, s, buf.b, 8, 0x40, 0, 0); }
static void verdicts(void)
{
	static u64 ins[16]; static u32 k; u32 v; u8 a[32]; i64 m, p, l, c, s, i, n = address(a, 0, 5070);
	lo(0); put("a message judged:"); zero(at, sizeof at); ((u32 *)at)[0] = 15; ((u32 *)at)[1] = ((u32 *)at)[2] = 4; ((u32 *)at)[3] = 1; ok("map", m = bpf(0));
	l = sys(NR_socket, 2, 1, 0); sys(49, l, a, n); sys(50, l, 1);
	for (i = 1; i >= 0; i--) {        /* a connection each: a socket keeps the program it came in with */
		c = sys(NR_socket, 2, 1, 0); r("connect", sys(42, c, a, n)); s = sys(43, l, 0, 0);
		give(i, ins); ok(i ? "lets pass" : "lets none", p = load2(16, 7, ins, 2)); zero(at, sizeof at); ((u32 *)at)[0] = m; ((u32 *)at)[1] = p; ((u32 *)at)[2] = 7; r("on", bpf(8));
		{ v = c; zero(at, sizeof at); ((u32 *)at)[0] = m; at[1] = (u64)&k; at[2] = (u64)&v; r("the socket in", bpf(2)); }
		r("send", sys(44, c, big, 1000, 0, 0, 0)); r("receive", sys(45, s, big, 4096, 0x40, 0, 0));            /* 1000 and 1000, then -13 and -11 */
		sys(NR_close, c); sys(NR_close, s);
	}
	sys(NR_close, l); sys(NR_close, m); nl();
	put("packets judged:"); n = address(a, 0, 5071); s = sys(NR_socket, 2, 2, 0); sys(49, s, a, n); r("before", self1(s, a, n)); give(0, ins); ok("lets none in", p = load2(32, 45, ins, 2)); zero(at, sizeof at); ((u32 *)at)[0] = p; ((u32 *)at)[2] = 45; ((u32 *)at)[4] = 2; ((u32 *)at)[5] = 1; ((u32 *)at)[6] = 10; ok("a link", l = bpf(28));
	{ char q[] = "/proc/self/fdinfo/00"; q[18] = l > 9 ? '0' + l / 10 : '0' + l; q[19] = l > 9 ? '0' + l % 10 : 0; yes("told", l > 0 && fget(q) > 0 && has("hooknum:\t1")); } r("with it", self1(s, a, n)); sys(NR_close, l); r("without it", self1(s, a, n)); sys(NR_close, s); nl();      /* 1, -11, 1 */
	put("a sum mended:"); i = 0; ins[i++] = I(0xb7, 2, 0, 0, 40); ins[i++] = I(0xb7, 3, 0, 0, 0); ins[i++] = I(0xb7, 4, 0, 0, 0x04030201); ins[i++] = I(0xb7, 5, 0, 0, 4); ins[i++] = I(0x85, 0, 0, 0, 11); ins[i++] = I(0x95, 0, 0, 0, 0); ok("program", p = load2(3, 0, ins, i));
	zero(big, 64); big[40] = 0x12; big[41] = 0x34; zero(at, sizeof at); ((u32 *)at)[0] = p; ((u32 *)at)[2] = 64; ((u32 *)at)[3] = 64; at[2] = (u64)big; at[3] = (u64)&buf; r("run", bpf(10)); r("gives", ((u32 *)at)[1]); hex("the sum", buf.b + 40, 2); nl();       /* 1234 less 0102 and 0304: 0e2e */
}
static void frames(void)
{
	static u32 thirty2 = 32; static u64 off[16]; i64 s; i32 len = 128; u8 *mem = map(-1, 65536, 0x22), *tx, *cr; static struct { u16 f, how; u32 dev, queue, fd; } to = { 44, 2, 1, 0, 0 };
	put("frames of one's own:"); lo(0); ok("socket", s = sys(NR_socket, 44, 3, 0)); zero(z, 64); z[0] = A(mem); z[1] = 65536; ((u32 *)z)[4] = 4096; r("memory", opt(s, 283, 4, z, 32)); r("again", opt(s, 283, 4, z, 32)); r("fill", opt(s, 283, 5, &thirty2, 4)); r("done", opt(s, 283, 6, &thirty2, 4)); r("out", opt(s, 283, 3, &thirty2, 4)); thirty2 = 33; r("no power of 2", opt(s, 283, 2, &thirty2, 4));
	r("where", sys(55, s, 283, 1, off, &len)); tx = (u8 *)sys(NR_mmap, 0, off[6] + 32 * 16, 3, 0x8001, s, 0x80000000); cr = (u8 *)sys(NR_mmap, 0, off[14] + 32 * 8, 3, 0x8001, s, 0x180000000); yes("mapped", !bad(tx) && !bad(cr)); r("bind", sys(49, s, &to, 16)); if (bad(tx) || bad(cr)) { nl(); return; }
	mem[8192 + 12] = 0x88; mem[8192 + 13] = 0xb5; *(u64 *)(tx + off[6]) = 8192; *(u32 *)(tx + off[6] + 8) = 60; *(volatile u32 *)(tx + off[4]) = 1; r("send", sys(44, s, 0, 0, 0x40, 0, 0)); sleep1(); r("done", *(volatile u32 *)(cr + off[12])); r("which", *(u64 *)(cr + off[14])); sys(NR_close, s); nl();        /* 1, 8192 */
}

/* ---- a public key: our own certificate, a number to its power, a ring that takes what the kernel's own keys signed */
static void certs(void)
{
	i64 f, n, k, ring2; static u32 par[8]; static u8 in[512], out[512];
	put("a certificate:"); f = open("/mod/key.x509", RDONLY, 0); n = sys(NR_read, f, big, 65536); sys(NR_close, f); ok("key", k = sys(248, "asymmetric", "", big, n, -2)); r("described", sys(250, 24, k, 0, "enc=raw", z)); r("bits", ((u32 *)z)[1]);
	in[511] = 2; par[0] = k; par[1] = par[2] = 512; r("2 to its power", sys(250, 25, par, "enc=raw", in, out)); hex("begins", out, 16); par[1] = 5; r("hidden", sys(250, 25, par, "enc=pkcs1", "hello", out)); r("undone without its secret", sys(250, 26, par, "enc=pkcs1", out, in)); nl();
	put("a ring for signed ones:"); ring2 = sys(248, "keyring", "kc", 0, 0, -1); r("limit", sys(250, 29, ring2, "asymmetric", "builtin_trusted")); f = open("/mod/key.x509", RDONLY, 0); n = sys(NR_read, f, big, 65536); sys(NR_close, f); yes("ours, the kernel's own", sys(248, "asymmetric", "", big, n, ring2) > 0);
	f = open("/mod/stranger.x509", RDONLY, 0); n = sys(NR_read, f, big, 65536); sys(NR_close, f); r("a stranger's", sys(248, "asymmetric", "", big, n, ring2)); nl();
	{ static u8 num[256]; static i32 of[3]; u32 i; put("a number to a power, 32 bits:"); for (i = 0; i < 256; i++) num[i] = 0xff - (i > 7 && i < 200 ? i : 0); of[1] = sys(248, "user", "p", num, 256, ring2 = sys(248, "keyring", "kq", 0, 0, -1)); of[0] = of[2] = sys(248, "user", "g", "\2", 1, ring2);
	  num[255] = 0; r("made", s32(288, 23, of, num, 256, 0)); for (n = i = 0; i < 255; i++) n += num[i]; r("above it", n); r("2 to the 2", num[255]); nl(); }        /* 256, 0, 4 */
}

/* ---- netlink: numbers asked by a set, and a kind that is none */
static i64 family(const char *n) { u32 j; *(u32 *)(req + 16) = 0x0103; if (ask(16, 0, attr(20, 2, n, length(n) + 1)) < 0) return -1; for (j = 20; j < 200 && *(u16 *)(first + j); j += (*(u16 *)(first + j) + 3) & ~3) if (*(u16 *)(first + j + 2) == 1) return *(u16 *)(first + j + 4); return -1; }
static void askings(void)
{
	i64 id, n, m; u32 v = 15; u8 b;
	nls = sys(NR_socket, 16, 3, 16); put("a device's numbers:"); id = family("ethtool"); *(u32 *)(req + 16) = 32 | 0x100; n = attr(24, 2, "lo", 3); *(u16 *)(req + 20) = n - 20; *(u16 *)(req + 22) = 0x8002; m = n; n = attr(n + 4, 1, 0, 0); n = attr(n, 2, (v = 4, &v), 4); n = attr(n, 4, (v = 15, &v), 4); *(u16 *)(req + m) = n - m; *(u16 *)(req + m + 2) = 0x8003; r("asked", ask(id, 0, n)); nl();
	put("a kind of number:"); id = family("devlink"); for (b = 1; b < 100; b += 98) { *(u32 *)(req + 16) = 39 | 0x100; n = attr(20, 1, "none", 5); n = attr(n, 2, "none", 5); n = attr(n, 83, &b, 1); each(b, ask(id, 0, n)); } sys(NR_close, nls); nl();       /* no such device; not a kind */
}

/* ---- address spaces for a device to come: no IOMMU is needed to keep them */
static i64 place(i64 f, u32 as, void *p, u64 n, u64 at) { static u64 m[5]; ((u32 *)m)[0] = 40; ((u32 *)m)[1] = 7; ((u32 *)m)[2] = as; m[2] = (u64)p; m[3] = n; m[4] = at; return sys(NR_ioctl, f, 0x3b85, m); }
static i64 displace(i64 f, u32 as, u64 at, u64 n) { static u64 m[3]; i64 e; ((u32 *)m)[0] = 24; ((u32 *)m)[1] = as; m[1] = at; m[2] = n; e = sys(NR_ioctl, f, 0x3b86, m); return e ? e : (i64)m[2]; }
static void spaces(void)
{
	static u32 a[3] = { 12 }, b[3] = { 12 }; static u64 c[5], g[4], span[2]; i64 f; u8 *p = map(-1, 65536, 0x22);
	put("an address space:"); ok("open", f = open("/dev/iommu", RDWR, 0)); if (f < 0) { nl(); return; } r("made", sys(NR_ioctl, f, 0x3b81, a)); r("another", sys(NR_ioctl, f, 0x3b81, b));
	((u32 *)g)[0] = 32; ((u32 *)g)[1] = a[2]; ((u32 *)g)[2] = 1; g[2] = (u64)span; r("free", sys(NR_ioctl, f, 0x3b84, g)); r("pieces", ((u32 *)g)[2]); yes("all of it", span[0] == 0 && span[1] == ~0ull);
	r("8192 at 65536", place(f, a[2], p, 8192, 65536)); r("over it", place(f, a[2], p, 4096, 69632)); r("behind it", place(f, a[2], p + 8192, 4096, 73728));
	((u32 *)c)[0] = 40; ((u32 *)c)[1] = 7; ((u32 *)c)[2] = b[2]; ((u32 *)c)[3] = a[2]; c[2] = 12288; c[3] = 0; c[4] = 65536; r("copied", sys(NR_ioctl, f, 0x3b83, c));
	r("half of one away", displace(f, a[2], 65536, 4096)); r("both away", displace(f, a[2], 65536, 12288)); r("again", displace(f, a[2], 65536, 12288)); r("the copy's", displace(f, b[2], 0, ~0ull)); r("vfio's version", sys(NR_ioctl, f, 0x3b64, 0)); r("its kind 1", sys(NR_ioctl, f, 0x3b65, 1)); sys(NR_close, f); nl();      /* 0, taken (-17), 0, 0, none so (-2), 12288, none, 12288 */
}

/* ---- a way that carries less than its device: a router's word (ICMP, "too large: 1400") about a datagram that we sent ourselves, to an address of the
 * loopback device's that nothing else uses; and two timers of our own processor time, far away (they name a signal: one that tells nobody is not queued) */
static void paths(void)
{
	struct sin a = { 2, swab(5071), 0x0900007f, 0 }, b = { 2, 0, 0x0900007f, 0 }; u8 m[36]; i64 s, w, i; u32 sum = 0; i32 v = 0, len = 4, id[2]; static u64 ev[8], far[4] = { 0, 0, 1000, 0 }, left[4];
	put("a narrow way:"); lo(0); s = sys(NR_socket, 2, 2, 0); r("bind", sys(49, s, &a, 16)); r("connect", sys(42, s, &a, 16)); r("its width", sys(55, s, 0, 14, &v, &len) ? -1 : v);
	zero(m, 36); m[0] = 3; m[1] = 4; m[6] = 1400 >> 8; m[7] = 1400 & 255; m[8] = 0x45; m[11] = 28; m[16] = 64; m[17] = 17; m[20] = m[24] = 127; m[23] = m[27] = 9; m[28] = m[30] = 5071 >> 8; m[29] = m[31] = 5071 & 255; m[33] = 8;
	for (i = 0; i < 36; i += 2) sum += m[i] << 8 | m[i + 1];
	sum = (sum & 65535) + (sum >> 16); sum = ~(sum + (sum >> 16)); m[2] = sum >> 8; m[3] = sum;
	v = 2; r("never in pieces", opt(s, 0, 10, &v, 4)); w = sys(NR_socket, 2, 3, 1); r("the word", sys(44, w, m, 36, 0, &b, 16)); sys(NR_close, w);
	r("told", sys(44, s, big, 100, 0, 0, 0)); r("its width", sys(55, s, 0, 14, &v, &len) ? -1 : v); r("1372 bytes", sys(44, s, big, 1372, 0, 0, 0)); r("1373", sys(44, s, big, 1373, 0, 0, 0)); sys(NR_close, s); nl();        /* 65535, the most of an IP packet, then -90, 1400, 1372, -90 */
	put("timers of our own time:"); ev[1] = 14; for (i = 0; i < 2; i++) { r("made", sys(222, 2, ev, &id[i])); far[2] = 1000 * (i + 1); r("set", sys(223, id[i], 0, far, 0)); }
	for (i = 0; i < 2; i++) { r("asked", sys(224, id[i], left)); each(i, (left[2] + 1) / 1000); r("away", sys(226, id[i])); } nl();        /* 1 and 2 thousand seconds */
}

/* ---- instructions that tell where the kernel's tables are: not told */
static u64 kept, ustack[64]; static struct { u16 n; u64 at; } __attribute__((packed)) gdt, idt; static u64 msw;
static void tables(void)
{
	static u64 cl[11]; i32 pid = 3001, st; i64 f; u8 h[8]; u32 i;
	cl[4] = 17; cl[8] = (u64)&pid; cl[9] = 1; f = sys(435, cl, 88); if (f) { put("tables:"); ok("process 3001", f == 3001 ? 0 : f); wait(f, &st, 0); stat(st); nl(); return; }
	__asm__ volatile("movq %%rsp, %0\n\tmovq %4, %%rsp\n\tsgdt %1\n\tsidt %2\n\tsmsw %3\n\tmovq %0, %%rsp" : "+m"(kept), "=m"(gdt), "=m"(idt), "=r"(msw) : "r"(ustack + 60) : "memory");
	put("tables:"); for (i = 0; i < 8; i++) h[i] = gdt.at >> (56 - 8 * i); hex("gdt", h, 8); r("of", gdt.n); for (i = 0; i < 8; i++) h[i] = idt.at >> (56 - 8 * i); hex("idt", h, 8); r("of", idt.n); r("word", msw & 65535); nl(); quit(0);         /* fffffffffffe0000, ffffffffffff0000, 51 */
}

/* ---- a sleep that something wakes before it begins: the processes are stopped and go on */
static void sleeps(void)
{
	i64 e, n; i32 pair[2]; u64 ev[2] = { 1 | 1u << 29, 0 }; put("a sleep:"); fput("/proc/sys/kernel/printk", "3"); clear(); r("told", fput(T "events/power/suspend_resume/enable", "1")); r("no writing out before", fput("/sys/power/sync_on_suspend", "0")); n = fget("/sys/power/wakeup_count"); yes("a count", n > 0); r("as told", fput("/sys/power/wakeup_count", (char *)big) == n); sys(NR_pipe2, pair, 0); sys(NR_write, pair[1], "x", 1); e = sys(NR_epoll_create1, 0); r("a waker", sys(233, e, 1, pair[0], ev)); r("sleep", fput("/sys/power/state", "freeze")); sys(NR_close, e);
	fput("/proc/sys/kernel/printk", "7"); fget(T "trace"); yes("all stopped", has("freeze_processes[0] begin")); yes("and let go", has("thaw_processes[0] end")); nl();       /* -16; the kernel's own lines tell how long, so they are held back */
}
