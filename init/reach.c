/* reach.c: the first program of a boot that enters units no other boot enters (plan/unreached-117.tsv, the rows `program`; our own writing), on
 * B4's kernel with a disk of bin/diskimage's. One line a call or a group of calls, each value the same at every boot: what a run changes
 * (addresses, times, counts of cycles, sizes of texts with them) is asked as a question here and printed as yes or no. What init.c's
 * header says of the lines and of the printer holds here. What the kernel says when it runs out of memory is reach-oom.c's, a boot of its own. */

#define begin begin_b2
#include "init.c"
#undef begin

enum { NR_mincore = 27, NR_madvise = 28, NR_sendfile = 40, NR_ioperm = 173, NR_unshare = 272, NR_splice = 275, NR_tee = 276, NR_vmsplice = 278, NR_perf_event_open = 298, NR_copy_file_range = 326, NR_move_mount = 429, NR_fsopen = 430, NR_fsconfig = 431,
       NR_fsmount = 432, NR_mseal = 462, NR_file_getattr = 468, NR_file_setattr = 469 };

static i64 fput(const char *path, const char *s)        /* S written into the file, or the first error */
{
	i64 n = 0, f = open(path, WRONLY, 0);
	if (f < 0) return f;
	while (s[n]) n++;
	n = sys(NR_write, f, s, n);
	sys(NR_close, f);
	return n;
}
static i64 fget(const char *path)       /* the file's first bytes into big, a zero behind them; how many, or the first error */
{
	i64 f = open(path, RDONLY, 0), n;
	if (f < 0) return f;
	n = sys(NR_read, f, big, 65536);
	sys(NR_close, f);
	big[n > 0 ? n : 0] = 0;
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
static u8 *map(i64 f, i64 size, int flags) { return (u8 *)sys(NR_mmap, 0, size, 3, flags, f, 0); }
static int bad(const void *p) { return A(p) < 0 && A(p) > -4096; }

/* ---- memory */
static void pages(void)
{
	u8 *p = map(-1, 4 * 4096, 0x22);
	put("pages:");
	p[4096] = 1;
	r("mincore", sys(NR_mincore, p, 4 * 4096, &buf));
	r("resident", buf.b[0] & 1);
	r("resident", buf.b[1] & 1);
	r("resident", buf.b[2] & 1);
	r("not a page's start", sys(NR_mincore, p + 1, 4096, &buf));
	r("mseal", sys(NR_mseal, p, 4096, 0));
	r("unmap the sealed one", sys(NR_munmap, p, 4096));
	r("protect it", sys(NR_mprotect, p, 4096, 1));
	r("unmap the next", sys(NR_munmap, p + 4096, 3 * 4096));
	r("unshare the memory", sys(NR_unshare, 0x100));                       /* CLONE_VM, by a process of one thread */
	nl();
}

/* ---- file systems */
static void ramfs(void)
{
	i64 f, m, k;
	u8 *p;
	put("a file system by steps:");
	ok("fsopen", f = sys(NR_fsopen, "ramfs", 0));
	r("a mode that is none", sys(NR_fsconfig, f, 1, "mode", "9", 0));
	r("mode", sys(NR_fsconfig, f, 1, "mode", "750", 0));
	r("create", sys(NR_fsconfig, f, 6, 0, 0, 0));
	ok("fsmount", m = sys(NR_fsmount, f, 0, 0));
	r("mkdir", sys(NR_mkdir, "/ram", 0755));
	r("move_mount", sys(NR_move_mount, m, "", -100, "/ram", 4));
	fstype("/ram");
	shut(m);
	shut(f);
	ok("no such type", sys(NR_fsopen, "none-such", 0));
	nl();
	put("a file mapped there:");
	ok("create", f = open("/ram/f", RDWR | CREAT, 0600));
	r("truncate", sys(NR_ftruncate, f, 8192));
	p = map(f, 8192, 1);
	ok("map", bad(p) ? A(p) : 0);
	if (!bad(p)) { p[5000] = 77; sys(NR_munmap, p, 8192); }
	k = sys(NR_pread, f, &buf, 1, 5000);
	r("read", k);
	r("the byte", buf.b[0]);
	sys(NR_close, f);
	r("umount", sys(NR_umount2, "/ram", 0));
	nl();
}
static void through(i64 f, i64 g)         /* the bytes of f, 8192 with 'X' and 'Y' behind the first, through pipes into g without a copy of the program's */
{
	i32 p[2], q[2];
	u64 at = 0;
	struct { const void *p; u64 n; } v = { big, 100 };
	put("through pipes:");
	r("pipe", sys(NR_pipe2, p, 0));
	r("pipe", sys(NR_pipe2, q, NONBLOCK));
	r("file to pipe", sys(NR_splice, f, &at, p[1], 0, 5000, 0));
	r("at", at);
	r("tee", sys(NR_tee, p[0], q[1], 5000, 0));
	r("pipe to file", sys(NR_splice, p[0], 0, g, 0, 5000, 0));
	r("pipe to pipe", sys(NR_splice, q[0], 0, p[1], 0, 4096, 0));
	r("read", sys(NR_read, p[0], &buf, 4096));
	yes("the file's", buf.b[0] == 'm' && buf.b[1] == 'X' && buf.b[2] == 'Y' && buf.b[4095] == 'm');
	r("the rest", sys(NR_read, q[0], &buf, 8192));
	r("empty", sys(NR_splice, q[0], 0, g, 0, 100, 2));                      /* without waiting */
	r("memory to pipe", sys(NR_vmsplice, p[1], &v, 1, 0));
	v.p = &buf;
	r("pipe to memory", sys(NR_vmsplice, p[0], &v, 1, 0));
	r("two files", sys(NR_splice, f, 0, g, 0, 100, 0));
	at = 0;
	r("sendfile", sys(NR_sendfile, g, f, &at, 8192));
	at = 1;
	r("copy", sys(NR_copy_file_range, f, &at, g, 0, 4000, 0));
	r("size", sys(NR_lseek, g, 0, 2));
	sys(NR_pread, g, &buf, 1, 13192);
	r("the copy's first byte", buf.b[0]);
	sys(NR_close, p[0]); sys(NR_close, p[1]); sys(NR_close, q[0]); sys(NR_close, q[1]);
	nl();
}
static void disk(void)
{
	i64 f, g;
	u64 flags = 0;
	u8 *p;
	g = sys(NR_mount, "/dev/vda", "/disk", "ext2", 0, 0);
	settle();
	put("on the disk:");
	r("mount", g);
	ok("create", f = open("/disk/m", RDWR | CREAT | EXCL, 0600));
	for (g = 0; g < 8192; g++) big[g] = 'm';
	r("write", sys(NR_write, f, big, 8192));
	p = map(f, 8192, 1);
	ok("map", bad(p) ? A(p) : 0);
	if (!bad(p)) {
		p[1] = 'X';
		r("msync", sys(NR_msync, p, 8192, 4));                         /* the page's one mapping is found, and made read-only */
		p[2] = 'Y';                                                    /* so this faults, and is written again */
		r("msync", sys(NR_msync, p, 8192, 4));
		r("page out", sys(NR_madvise, p, 8192, 21));
		r("a byte", p[2]);
		sys(NR_munmap, p, 8192);
	}
	ok("another", g = open("/disk/n", RDWR | CREAT | EXCL, 0600));
	r("clone", sys(NR_ioctl, g, 0x40049409, f));                           /* FICLONE: ext2 has none */
	nl();
	through(f, g);
	sys(NR_close, g);
	put("a file's attributes:");
	r("get", sys(NR_ioctl, f, 0x80086601, &flags));
	x("flags", flags);
	flags |= 0x40;                                                         /* no dump */
	r("set", sys(NR_ioctl, f, 0x40086602, &flags));
	flags = 0;
	r("get", sys(NR_ioctl, f, 0x80086601, &flags));
	x("flags", flags);
	buf.q[0] = 0;
	r("file_getattr", sys(NR_file_getattr, -100, "/disk/m", &buf, 24, 0));
	x("flags", buf.q[0]);
	buf.q[0] = 0;
	r("file_setattr", sys(NR_file_setattr, -100, "/disk/m", &buf, 24, 0));
	r("get", sys(NR_ioctl, f, 0x80086601, &flags));
	x("flags", flags);
	sys(NR_close, f);
	r("unlink", sys(NR_unlink, "/disk/m"));
	r("unlink", sys(NR_unlink, "/disk/n"));
	r("umount", sys(NR_umount2, "/disk", 0));
	nl();
}

/* ---- /proc and /sys */
static void proc(void)
{
	static u64 q[13];                                                      /* struct procmap_query */
	char path[32] = "/proc/";
	i64 pid, f, n, k, m;
	i32 status = 0;
	put("a child that waits:");
	pid = sys(NR_fork);
	if (!pid) for (;;) sys(NR_pause);
	ok("fork", pid);
	for (n = 6, k = 1; k <= pid / 10; k *= 10) ;
	for (; k; k /= 10) path[n++] = '0' + pid / k % 10;
	for (k = 0; k < 9; k++) path[n++] = "/syscall"[k];
	for (k = 0; k < 1000; k++) {                                           /* until it sleeps in its call */
		n = fget(path);
		if (n < 0 || same(big, "34 ", 3)) break;
		sleep1();
	}
	ok("its file", n);
	yes("in pause", n > 0 && same(big, "34 0x", 5));
	sys(NR_kill, pid, SIGKILL);
	wait(pid, &status, 0);
	stat(status);
	nl();
	put("this process's maps:");
	ok("open", f = open("/proc/self/maps", RDONLY, 0));
	q[0] = 104;
	q[2] = (u64)_start;
	((u32 *)q)[21] = 20;                                                   /* room for a build id; the program has none */
	q[12] = (u64)&buf;
	r("query", sys(NR_ioctl, f, 0xc0686611, q));
	yes("it holds the entry", q[3] <= (u64)_start && (u64)_start < q[4]);
	r("page", q[6]);
	r("build id", ((u32 *)q)[21]);
	sys(NR_close, f);
	ok("map_files", f = open("/proc/self/map_files", RDONLY | DIRECTORY, 0));
	n = sys(NR_getdents64, f, big, 65536);
	for (k = m = 0; k < n; k += *(u16 *)(big + k + 16)) m++;
	r("entries", m);
	shut(f);
	nl();
	put("timers:");
	n = fget("/proc/timer_list");
	ok("read", n);
	yes("a clock's base", n > 0 && has("clock 0:"));
	yes("a timer", n > 0 && has(" #0: <"));
	nl();
	put("the kernel's messages:");
	r("a pattern that fits no file", fput("/proc/dynamic_debug/control", "file none-such*.c +p\n"));
	r("a word it lacks", fput("/proc/dynamic_debug/control", "none-such ext2 +p\n"));
	settle();
	nl();
	put("a work queue's processors:");
	r("mkdir", sys(NR_mkdir, "/sys", 0555));
	r("sysfs", sys(NR_mount, "sysfs", "/sys", "sysfs", 14, 0));
	r("write", fput("/sys/devices/virtual/workqueue/cpumask", "1\n"));
	r("no number", fput("/sys/devices/virtual/workqueue/cpumask", "z\n"));
	n = fget("/sys/devices/virtual/workqueue/cpumask");
	r("read", n);
	yes("the first", n > 1 && big[n - 2] == '1');
	nl();
	n = fput("/sys/bus/platform/drivers/virtio-mmio/unbind", "virtio-mmio.0");  /* its driver gives back all it took for the disk */
	settle();
	put("the disk's driver:");
	r("taken away", n);
	ok("the disk", shut(open("/dev/vda", RDONLY, 0)));
	n = fput("/sys/bus/platform/drivers/virtio-mmio/bind", "virtio-mmio.0");
	settle();
	r("given again", n);
	ok("the disk", f = shut(open("/dev/vda", RDONLY, 0)));
	r("a driver that is none", fput("/sys/bus/platform/drivers/virtio-mmio/bind", "none-such"));
	r("umount", sys(NR_umount2, "/sys", 0));
	nl();
}

/* ---- events that the kernel counts */
struct attr { u32 type, size; u64 config, period, sample, format, flags; u32 wakeup, bp; u64 c1, c2, branch, regs; u32 stack; i32 clock; u64 intr;
              u32 aux; u16 max, res; };
#define NOKERNEL (1UL << 5 | 1UL << 6)
#define DEFER (1UL << 38 | 1UL << 39)   /* defer_callchain, defer_output */
static i64 event(struct attr *a) { a->size = sizeof *a; return sys(NR_perf_event_open, a, 0, -1, -1, 0); }
static u64 records(u8 *ring, u32 type)  /* how many of the TYPE the ring holds; the first one's place in count */
{
	u64 at = 0, head = *(volatile u64 *)(ring + 1024), n = 0;
	count = -1;
	while (at < head) {
		u32 *h = (u32 *)(ring + 4096 + at);
		if (*h == type) { if (count < 0) count = at; n++; }
		if (!(h[1] >> 16)) break;
		at += h[1] >> 16;
	}
	return n;
}
static void touch(i64 n) { volatile u8 *p = map(-1, n * 4096, 0x22); i64 i; for (i = 0; i < n; i++) p[i * 4096] = 1; sys(NR_munmap, p, n * 4096); }
static void perf(void)
{
	struct attr a = { .type = 1, .config = 2, .period = 1, .sample = 1 << 12, .flags = NOKERNEL, .regs = 1 << 7 | 1 << 8 };
	volatile u64 spin;
	u64 *s, n;
	i64 f;
	u8 *ring;
	put("faults sampled:");                                                /* each page fault of the program, with its stack pointer and place */
	ok("open", f = event(&a));
	ring = map(f, 9 * 4096, 1);
	ok("map", bad(ring) ? A(ring) : 0);
	if (!bad(ring)) {
		n = records(ring, 9);
		touch(3);
		r("samples", records(ring, 9) - n);
		s = (u64 *)(ring + 4096 + count + 8);
		r("the registers' kind", count < 0 ? 0 : s[0]);
		yes("a stack", count >= 0 && s[1] > (1UL << 40));
		yes("a place in the program", count >= 0 && s[2] >= 0x400000 && s[2] < 0x500000);
		r("unmap", sys(NR_munmap, ring, 9 * 4096));
	}
	shut(f);
	nl();
	put("their callers, later:");
	a.sample = 1 << 5;
	a.flags = NOKERNEL | DEFER;
	ok("open", f = event(&a));
	ring = map(f, 9 * 4096, 1);
	ok("map", bad(ring) ? A(ring) : 0);
	if (!bad(ring)) {
		touch(3);
		yes("samples", records(ring, 9) > 0);
		yes("chains that came after", records(ring, 22) > 0);          /* PERF_RECORD_CALLCHAIN_DEFERRED */
		sys(NR_munmap, ring, 9 * 4096);
	}
	shut(f);
	nl();
	put("faults sampled backwards, with some stack:");
	a = (struct attr){ .type = 1, .config = 2, .period = 1, .sample = 1 << 12 | 1 << 13, .flags = NOKERNEL | 1UL << 27, .regs = 1 << 7, .stack = 64 };
	ok("open", f = event(&a));
	ring = (u8 *)sys(NR_mmap, 0, 9 * 4096, 1, 1, f, 0);                    /* read only: the kernel writes over the oldest */
	ok("map", bad(ring) ? A(ring) : 0);
	if (!bad(ring)) {
		touch(3);
		n = *(volatile u64 *)(ring + 1024);
		yes("the head went back", A(n) < 0);
		s = (u64 *)(ring + 4096 + (n & (8 * 4096 - 1)));
		r("the last one's kind", *(u32 *)s);
		r("its stack's room", s[3]);
		sys(NR_munmap, ring, 9 * 4096);
	}
	shut(f);
	nl();
	put("mappings told:");                                                 /* each with its file's build id, if it has one */
	a = (struct attr){ .type = 1, .config = 9, .flags = 1UL << 8 | 1UL << 23 | 1UL << 34 };
	ok("open", f = event(&a));
	ring = map(f, 9 * 4096, 1);
	ok("map", bad(ring) ? A(ring) : 0);
	if (!bad(ring)) {
		i64 g = open("/init", RDONLY, 0);
		n = records(ring, 10);
		sys(NR_munmap, sys(NR_mmap, 0, 4096, 5, 2, g, 0), 4096);       /* to run */
		r("records", records(ring, 10) - n);                          /* PERF_RECORD_MMAP2 */
		sys(NR_munmap, ring, 9 * 4096);
		shut(g);
	}
	shut(f);
	nl();
	put("the processor's counter:");
	a = (struct attr){ .type = 0, .config = 1, .flags = NOKERNEL };        /* instructions */
	ok("open", f = event(&a));
	if (f >= 0) {
		for (spin = 0; spin < 10000; spin++) ;
		r("read", sys(NR_read, f, &n, 8));
		yes("it counted", n > 10000);
	}
	shut(f);
	nl();
}

/* ---- terminals */
static u32 cell(i64 f, i64 at) { u32 c = 0; sys(NR_pread, f, &c, 4, at * 4); return c; }
static void screen(void)
{
	static const char wide[] = "\x1b[2J\x1b[H\xe4\xbd\xa0" "e\xcc\x81|\xe2\x80\x8b.\n";       /* a wide character, e and its accent, a space of no width */
	static const char lines[] = "\x1b[2;9r\x1b[2;1HA\n\n\n\n\n\n\nB\x1b[2;1H\x1b[3M";         /* a region of eight lines, its first three taken out */
	i64 f, g, i;
	put("a screen:");
	ok("open", f = open("/dev/tty1", RDWR | NOCTTY, 0));
	ok("its characters", g = open("/dev/vcsu1", RDONLY, 0));
	r("read", sys(NR_read, g, &buf, 64));
	r("write", sys(NR_write, f, wide, sizeof wide - 1));
	for (i = 0; i < 6; i++) x("cell", cell(g, i));
	r("lines", sys(NR_write, f, lines, sizeof lines - 1));
	r("two put in", sys(NR_write, f, "\x1b[2L", 4));
	sys(NR_ioctl, f, 0x5413, &tio);                                        /* TIOCGWINSZ: rows, columns */
	i = tio[0] >> 16;
	r("columns", i);
	x("cell", cell(g, 7 * i));
	x("cell", cell(g, 6 * i));
	shut(g);
	shut(f);
	nl();
}
/* After the program's last line: the console's own port is taken down, asked for its interrupt, and started again. The kernel's search finds
 * none here and leaves the port without, so no later line of the program's would leave: the result goes into the kernel's log, whose lines
 * the kernel sends itself. The search puts one byte of 0xff on the wire: the program ends that line at the port, so that the log's begins anew. */
static void port(void)
{
	static u32 s[18];                                                      /* struct serial_struct */
	i64 f = open("/dev/kmsg", WRONLY, 0), a, b, c, d, irq;
	settle();
	a = sys(NR_ioctl, 1, 0x541e, s);
	irq = s[3];
	s[4] |= 1 << 7;                                                        /* ASYNC_AUTO_IRQ */
	b = sys(NR_ioctl, 1, 0x541f, s);
	c = sys(NR_ioctl, 1, 0x5453, 0);
	sys(NR_ioctl, 1, 0x541e, s);
	d = sys(NR_ioperm, 0x3f8, 8, 1);
	if (!d) __asm__ volatile("outb %%al, %%dx\n\tmov $10, %%al\n\toutb %%al, %%dx" : : "a"('\r'), "d"(0x3f8));
	put("<6>arbace init: the port's interrupt:");
	r("get", a);
	r("it was", irq);
	r("set", b);
	r("ask the port", c);
	r("it says", s[3]);
	line[lp++] = '\n';
	sys(NR_write, f, line, lp);
	lp = 0;
	settle();
}

void begin(u64 *sp)
{
	(void)sp;
	(void)begin_b2;
	isinit = 1;
	sys(NR_mkdir, "/dev", 0755);
	sys(NR_mkdir, "/proc", 0555);
	sys(NR_mkdir, "/disk", 0755);
	sys(NR_mount, "proc", "/proc", "proc", 14, 0);
	settle();
	put("arbace init: what no other boot asks");
	r("devtmpfs", sys(NR_mount, "devtmpfs", "/dev", "devtmpfs", 2, 0));
	nl();
	pages();
	ramfs();
	disk();
	proc();
	perf();
	screen();
	put("arbace init: the end");
	nl();
	port();
	r("reboot", sys(NR_reboot, 0xfee1dead, 672274793, 0x4321fedc));
	nl();
	quit(0);
}
