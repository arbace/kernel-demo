/* reach-oom.c: the first program of a boot in which a process takes all memory until the kernel kills it (plan/unreached-117.tsv; our own
 * writing), on B4's kernel. What the kernel writes then is full of addresses, numbers of pages and processes that change by run. So the program
 * keeps the log off the console (level 1), reads its records from /dev/kmsg itself, and prints whether they say what they must. What init.c's
 * header says of the lines and of the printer holds here. (The stacks of every processor, sysrq l, are of kernels for several alone.) */

#define begin begin_b2
#include "init.c"
#undef begin

static i64 fput(const char *path, const char *s)        /* S written into the file, or the first error */
{
	i64 n = 0, f = open(path, WRONLY, 0);
	if (f < 0) return f;
	while (s[n]) n++;
	n = sys(NR_write, f, s, n);
	sys(NR_close, f);
	return n;
}
static int has(const char *want)        /* is WANT in big's text */
{
	const u8 *p;
	i64 k;
	for (p = big; *p; p++) {
		for (k = 0; want[k] && p[k] == (u8)want[k]; k++) ;
		if (!want[k]) return 1;
	}
	return 0;
}

static i64 taken;                       /* the records read, and the bytes of their texts in big */
static void records_new(i64 k)          /* what the log has got since the last time */
{
	i64 n, i, at = 0;
	taken = 0;
	while ((n = sys(NR_read, k, &buf, sizeof buf - 1)) > 0 || n == -32) {    /* -32: records were overwritten, it goes on behind them */
		if (n < 0) continue;
		for (i = 0; i < n && buf.b[i] != ';'; i++) ;
		for (i++; i < n && at < A(sizeof big) - 1; i++) big[at++] = buf.b[i];
		taken++;
	}
	big[at] = 0;
}
static void say(const char *what) { yes(what, has(what)); }

static void hunger(i64 k)
{
	i32 status = 0;
	i64 mark = fput("/proc/sys/kernel/tainted", "512"), pid = sys(NR_fork), i;  /* as after a warning: the dump names it */
	if (!pid) {
		volatile u8 *p = (u8 *)sys(NR_mmap, 0, 1L << 28, 3, 0x4022, -1, 0);                   /* 256 MiB of the machine's 128, reserved nowhere */
		for (i = 0; i < 1L << 28; i += 4096) p[i] = 1;
		quit(1);
	}
	wait(pid, &status, 0);
	settle();
	records_new(k);
	put("a process that takes all memory:");
	stat(status);
	r("marked", mark);
	yes("records", taken > 10);
	say("init invoked oom-killer");
	say("Tainted: [W]=WARN");
	say("Call Trace:");
	say("dump_stack_lvl");
	say("Mem-Info:");
	say("Out of memory: Killed process");
	nl();
}

void begin(u64 *sp)
{
	i64 k;
	(void)sp;
	(void)begin_b2;
	isinit = 1;
	sys(NR_mkdir, "/dev", 0755);
	sys(NR_mkdir, "/proc", 0555);
	sys(NR_mount, "proc", "/proc", "proc", 14, 0);
	settle();
	put("arbace init: what the kernel says of itself");
	r("devtmpfs", sys(NR_mount, "devtmpfs", "/dev", "devtmpfs", 2, 0));
	ok("the log", k = open("/dev/kmsg", RDONLY | NONBLOCK, 0));
	records_new(k);
	r("its level", sys(NR_syslog, 8, 0, 1));
	nl();
	hunger(k);
	put("arbace init: the end");
	r("the level again", sys(NR_syslog, 8, 0, 7));
	nl();
	r("reboot", sys(NR_reboot, 0xfee1dead, 672274793, 0x4321fedc));
	nl();
	quit(0);
}
