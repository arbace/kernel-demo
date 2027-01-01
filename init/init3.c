/* init3.c: the first program of the third reference boot (plan/B3.md; our own writing): all that init.c does, in its order, then a part for
 * each thing plan/b3.config adds that a program can see. What init.c's header says of the lines, of the printer and of a process other
 * than 1 holds here; as such a process this program does init.c's parts alone, since most of the others touch the host. */

#define begin begin_b2
#include "init.c"
#undef begin

enum { NR_madvise = 28, NR_shmget = 29, NR_shmat = 30, NR_shmctl = 31, NR_semget = 64, NR_semop = 65, NR_semctl = 66, NR_msgget = 68,
       NR_msgsnd = 69, NR_msgrcv = 70, NR_msgctl = 71, NR_modify_ldt = 154, NR_prctl = 157, NR_setrlimit = 160, NR_acct = 163,
       NR_sethostname = 170, NR_iopl = 172, NR_ioperm = 173, NR_io_destroy = 207, NR_io_getevents = 208, NR_io_submit = 209, NR_fadvise = 221,
       NR_epoll_wait = 232, NR_epoll_ctl = 233, NR_inotify_add = 254, NR_unshare = 272, NR_timerfd_settime = 286, NR_fanotify_init = 300,
       NR_fanotify_mark = 301, NR_name_to_handle = 303, NR_open_by_handle = 304, NR_vm_readv = 310, NR_vm_writev = 311, NR_kcmp = 312,
       NR_rseq = 334, NR_landlock_create = 444, NR_landlock_restrict = 446, NR_memfd_secret = 447, NR_cachestat = 451, NR_lsm_list = 461 };

static i64 fput(const char *path, const char *s)        /* S written into the file, or the first error */
{
	i64 n = 0, f = open(path, WRONLY, 0);
	if (f < 0) return f;
	while (s[n]) n++;
	n = sys(NR_write, f, s, n);
	sys(NR_close, f);
	return n;
}
static void ends(i64 pid) { i32 status = 0; wait(pid, &status, 0); stat(status); }

/* the archive's parts, each a cpio of one file packed by one method (init/mkparts.py): a line of text, 300 times 'a', a newline */
static void parts(void)
{
	static const char *const method[] = { "gzip", "bzip2", "lzma", "xz", "lzo", "zstd", "lz4" };
	static const char text[] = "a part of the archive, packed by ";
	char path[16] = "/part-";
	u32 i;
	put("archive:");
	for (i = 0; i < sizeof method / sizeof *method; i++) {
		i64 f, n, k, good;
		for (n = 0; method[i][n]; n++) path[6 + n] = method[i][n];
		path[6 + n] = 0;
		f = open(path, RDONLY, 0);
		if (f < 0) { r(method[i], f); continue; }
		k = sys(NR_read, f, &buf, 1024);
		sys(NR_close, f);
		good = k == A(sizeof text) - 1 + n + 1 + 300 + 1 && same(buf.b, text, sizeof text - 1) && same(buf.b + sizeof text - 1, method[i], n);
		for (k = 0; k < 300; k++) good = good && buf.b[sizeof text + n + k] == 'a';
		yes(method[i], good);
	}
	nl();
}

static void ipc(void)
{
	volatile i64 *p;
	i64 id, pid;
	struct { u16 num; short op, flags; } sop = { 0, -1, 04000 };           /* IPC_NOWAIT */
	struct { i64 type; char text[24]; } m = { 3, "three" };
	put("shared memory:");
	ok("get", id = sys(NR_shmget, 0, 8192, 01600));
	p = (i64 *)sys(NR_shmat, id, 0, 0);
	ok("attach", A(p));
	r("its zeros", p[1023]);
	pid = sys(NR_fork);
	if (!pid) { p[0] = 41; quit(0); }
	ends(pid);
	r("the child's value", p[0]);
	r("stat", sys(NR_shmctl, id, 2, &buf));
	r("bytes", buf.q[6]);
	r("attached", buf.q[11]);
	r("remove", sys(NR_shmctl, id, 0, 0));
	r("detach", sys(NR_shmdt, p));
	r("again", sys(NR_shmdt, p));
	r("gone", sys(NR_shmctl, id, 2, &buf));
	nl();
	put("semaphores:");
	ok("get", id = sys(NR_semget, 0, 2, 01600));
	r("take", sys(NR_semop, id, &sop, 1));
	sop.flags = 0;
	pid = sys(NR_fork);
	if (!pid) { sop.op = 2; sleep1(); quit(sys(NR_semop, id, &sop, 1)); }
	r("wait for the child's", sys(NR_semop, id, &sop, 1));
	ends(pid);
	r("left", sys(NR_semctl, id, 0, 12, 0));
	r("set", sys(NR_semctl, id, 1, 16, 7));
	r("get", sys(NR_semctl, id, 1, 12, 0));
	r("remove", sys(NR_semctl, id, 0, 0, 0));
	nl();
	put("messages:");
	ok("get", id = sys(NR_msgget, 0, 01600));
	r("send", sys(NR_msgsnd, id, &m, 6, 0));
	m.type = 5;
	r("another", sys(NR_msgsnd, id, &m, 2, 0));
	r("the second's type first", sys(NR_msgrcv, id, &m, 24, 5, 0));
	r("then any", sys(NR_msgrcv, id, &m, 24, 0, 0));
	r("of type", m.type);
	r("none", sys(NR_msgrcv, id, &m, 24, 0, 04000));
	r("remove", sys(NR_msgctl, id, 0, 0));
	nl();
}

/* descriptors that wait for something: event, timer, signal, a file's events, all of them through epoll */
static void events(void)
{
	struct { u32 events; u64 data; } __attribute__((packed)) ev = { 1, 7 }, got[4];
	u64 v = 3, set = 1 << (SIGUSR1 - 1), its[4] = { 0, 0, 0, 1000000 };
	i64 e, ep, t, s, in, f;
	put("events:");
	ok("eventfd", e = sys(NR_eventfd2, 0, NONBLOCK | 1));                  /* a semaphore: each read takes one */
	r("empty", sys(NR_read, e, &v, 8));
	r("write", sys(NR_write, e, &v, 8));
	r("read", sys(NR_read, e, &v, 8));
	r("value", v);
	ok("epoll", ep = sys(NR_epoll_create1, 0));
	r("add", sys(NR_epoll_ctl, ep, 1, e, &ev));
	r("again", sys(NR_epoll_ctl, ep, 1, e, &ev));
	r("ready", sys(NR_epoll_wait, ep, got, 4, 0));
	r("data", got[0].data);
	sys(NR_read, e, &v, 8);
	sys(NR_read, e, &v, 8);
	r("taken", sys(NR_epoll_wait, ep, got, 4, 0));
	ok("timerfd", t = sys(NR_timerfd_create, 1, 0));
	ev.data = 8;
	sys(NR_epoll_ctl, ep, 1, t, &ev);
	r("set", sys(NR_timerfd_settime, t, 0, its, 0));
	r("wait for it", sys(NR_epoll_wait, ep, got, 4, 5000));
	r("data", got[0].data);
	sys(NR_read, t, &v, 8);
	r("expired", v);
	sys(NR_sigprocmask, 0, &set, 0, 8);
	ok("signalfd", s = sys(NR_signalfd4, -1, &set, 8, 0));
	sys(NR_kill, sys(NR_getpid), SIGUSR1);
	r("read", sys(NR_read, s, &buf, 128));
	r("signal", buf.w[0]);
	sys(NR_sigprocmask, 1, &set, 0, 8);
	sys(NR_close, e); sys(NR_close, ep); sys(NR_close, t); sys(NR_close, s);
	nl();
	put("a directory's events:");
	ok("inotify", in = sys(NR_inotify_init1, NONBLOCK));
	r("watch", sys(NR_inotify_add, in, "d", 0x300));                       /* create, delete */
	sys(NR_close, open("d/new", WRONLY | CREAT, 0600));
	sys(NR_unlink, "d/new");
	r("bytes", sys(NR_read, in, &buf, 1024));
	x("mask", buf.w[1]);
	yes("named", same(buf.b + 16, "new", 4));
	x("then", buf.w[9]);
	r("no more", sys(NR_read, in, &buf, 1024));
	sys(NR_close, in);
	ok("fanotify", in = sys(NR_fanotify_init, 4 | 2, 0));                  /* of the class that may be asked, not blocking */
	r("mark", sys(NR_fanotify_mark, in, 1, 0x20, -100, "d/a"));
	sys(NR_close, f = open("d/a", RDONLY, 0));
	r("bytes", sys(NR_read, in, &buf, 24));
	x("mask", buf.q[1]);
	yes("by this process", buf.w[5] == sys(NR_getpid));
	sys(NR_close, (i32)buf.w[4]);
	r("a mark to be asked", sys(NR_fanotify_mark, in, 1, 0x10000, -100, "/dev/null"));
	sys(NR_close, in);
	nl();
}

static void aio(void)
{
	struct { u64 data; u32 key, rw; u16 op, prio; i32 fd; u64 buf, n; i64 off; u64 r2; u32 flags, res; } cb = { .data = 9, .op = 1 };
	u64 ctx = 0, ev[4] = { 0, 0, 0, 0 };
	void *one = &cb;
	i64 f;
	put("asynchronous files:");
	f = open("d/aio", RDWR | CREAT, 0600);
	r("setup", sys(NR_io_setup, 4, &ctx));
	cb.fd = f; cb.buf = (u64)t_line; cb.n = 8; cb.off = 4;
	r("submit", sys(NR_io_submit, ctx, 1, &one));
	r("events", sys(NR_io_getevents, ctx, 1, 1, ev, 0));
	r("data", ev[0]);
	r("written", ev[2]);
	r("size", sys(NR_lseek, f, 0, 2));
	r("destroy", sys(NR_io_destroy, ctx));
	sys(NR_close, f);
	sys(NR_unlink, "d/aio");
	nl();
}

/* the clocks: high resolution, the tick of 1000 a second; a sleep of a tenth of a tick ends within a tick, at least once in 50 */
static void fine(void)
{
	struct timespec t = { 0, 0 }, tenth = { 0, 100000 };
	i64 k, best = 1000000000;
	put("fine clocks:");
	sys(NR_clock_getres, 1, &t);
	r("resolution", t.nsec);
	sys(NR_clock_getres, 6, &t);
	r("the coarse one's", t.nsec);
	for (k = 0; k < 50; k++) {
		i64 n;
		sys(NR_clock_gettime, 1, &ts0);
		sys(NR_nanosleep, &tenth, 0);
		n = since();
		if (n < best) best = n;
	}
	yes("a tenth of a tick slept", best >= 100000 && best < 900000);
	nl();
}

static void processes3(void)
{
	static u32 rseq[8] __attribute__((aligned(32)));
	u64 l[2], m[2], lim[2] = { ~0ul, ~0ul }, dfl[4] = { 0, 0, 0, 0 }, range[2] = { 0, 0 };
	i32 status = 0, in[2];
	i64 pid, f, g;
	volatile u8 *p;
	put("another process's memory:");
	priv = 5;
	sys(NR_pipe2, in, 0);
	pid = sys(NR_fork);
	if (!pid) { sys(NR_read, in[0], &g, 1); quit(priv); }
	g = 0;
	l[0] = (u64)&g; m[0] = (u64)&priv; l[1] = m[1] = 8;
	r("read", sys(NR_vm_readv, pid, l, 1, m, 1, 0));
	r("value", g);
	g = 6;
	r("write", sys(NR_vm_writev, pid, l, 1, m, 1, 0));
	sys(NR_write, in[1], &g, 1);
	ends(pid);
	r("here still", priv);
	sys(NR_close, in[0]); sys(NR_close, in[1]);
	f = sys(NR_dup, fd);
	g = open("d/a", RDONLY, 0);
	pid = sys(NR_getpid);
	r("a duplicate compared", sys(NR_kcmp, pid, pid, 0, fd, f));
	yes("another description", sys(NR_kcmp, pid, pid, 0, fd, g) > 0);
	sys(NR_close, f); sys(NR_close, g);
	nl();

	put("accounting:");
	nl();
	sys(NR_close, open("/tmp/acct", WRONLY | CREAT, 0600));
	put(" ");
	r("on", sys(NR_acct, "/tmp/acct"));
	pid = sys(NR_fork);
	if (!pid) quit(3);
	wait(pid, &status, 0);
	settle();                       /* the kernel's line, that it resumes accounting */
	r("off", sys(NR_acct, 0));
	f = open("/tmp/acct", RDONLY, 0);
	r("bytes", sys(NR_read, f, &buf, 256));
	r("version", buf.b[1]);
	x("exit code", buf.w[1]);
	yes("its number", buf.w[4] == (u32)pid);
	sys(NR_close, f);
	sys(NR_unlink, "/tmp/acct");
	nl();

	put("a core file:");
	r("pattern", fput("/proc/sys/kernel/core_pattern", "/tmp/core\n"));
	pid = sys(NR_fork);
	if (!pid) {
		sys(NR_setrlimit, 4, lim);
		sys(NR_sigaction, SIGSEGV, dfl, 0, 8);
		__asm__ volatile("movq %0, (%0)" : : "r"(0L) : "memory");
	}
	wait(pid, &status, 0);
	stat(status);
	yes("dumped", status & 0x80);
	ok("open", f = open("/tmp/core", RDONLY, 0));
	sys(NR_read, f, &buf, 64);
	yes("ELF", same(buf.b, "\177ELF", 4));
	r("type", buf.b[16]);
	sys(NR_close, f);
	r("unlink", sys(NR_unlink, "/tmp/core"));
	settle();
	nl();

	put("small calls:");
	p = (u8 *)sys(NR_mmap, 0, 4096, 3, 0x22, -1, 0);
	p[0] = 1;
	r("madvise", sys(NR_madvise, p, 4096, 4));
	r("its zeros", p[0]);
	sys(NR_munmap, p, 4096);
	r("fadvise", sys(NR_fadvise, fd, 0, 0, 3));
	r("cachestat", sys(NR_cachestat, fd, range, &buf, 0));
	r("pages", buf.q[0]);
	x("membarrier", sys(NR_membarrier, 0, 0));
	r("register", sys(NR_membarrier, 16, 0));
	r("use", sys(NR_membarrier, 8, 0));
	rseq[1] = ~0u;
	r("rseq", sys(NR_rseq, rseq, 32, 0, 0x53053053));
	r("processor", (i32)rseq[1]);
	r("away", sys(NR_rseq, rseq, 32, 1, 0x53053053));
	ok("secret memory", f = sys(NR_memfd_secret, 0));
	sys(NR_ftruncate, f, 4096);
	p = (u8 *)sys(NR_mmap, 0, 4096, 3, 1, f, 0);
	ok("mapped", A(p));
	if (A(p) > 0) { p[5] = 6; r("its byte", p[5]); r("another call's use of it", sys(NR_write, two[1] = open("d/s", RDWR | CREAT, 0600), p, 6)); }
	sys(NR_close, two[1]);
	sys(NR_unlink, "d/s");
	sys(NR_munmap, p, 4096);
	sys(NR_close, f);
	nl();

	put("a file's handle:");
	buf.w[0] = 128;
	r("get", sys(NR_name_to_handle, -100, "d/a", &buf, &status, 0));
	r("bytes", buf.w[0]);
	r("type", buf.w[1]);
	ok("open by it", f = sys(NR_open_by_handle, fd, &buf, RDONLY));
	sys(NR_fstat, f, st);
	r("links", st[2]);
	sys(NR_close, f);
	nl();
}

static void spaces(void)                /* namespaces, in children of their own */
{
	i64 pid, f;
	struct timespec t;
	put("namespaces:");
	f = open("/proc/self/ns", RDONLY | DIRECTORY, 0);
	entries(f);
	sys(NR_close, f);
	nl();
	pid = sys(NR_fork);
	if (!pid) {
		put(" ");
		r("names", sys(NR_unshare, 0x04000000));
		r("set", sys(NR_sethostname, "inner", 5));
		sys(NR_uname, &buf);
		yes("inner", same(buf.b + 65, "inner", 6));
		r("messages", sys(NR_unshare, 0x08000000));
		r("the first's number", sys(NR_msgget, 0, 01600));
		r("clocks", sys(NR_unshare, 0x80));
		r("offset", fput("/proc/self/timens_offsets", "monotonic 100000 0\n"));
		r("processes", sys(NR_unshare, 0x20000000));
		nl();
		pid = sys(NR_fork);
		if (!pid) {
			put(" ");
			r("inside, this process", sys(NR_getpid));
			r("its parent", sys(NR_getppid));
			sys(NR_clock_gettime, 1, &t);
			yes("a day later", t.sec >= 100000);
			nl();
			quit(4);
		}
		put(" ");
		ends(pid);
		nl();
		quit(6);
	}
	put(" ");
	ends(pid);
	sys(NR_uname, &buf);
	yes("the name here as before", same(buf.b + 65, "arba", 4));
	nl();
	pid = sys(NR_fork);
	if (!pid) {
		put(" ");
		r("users", sys(NR_unshare, 0x10000000));
		r("uid", sys(NR_getuid));
		r("map", fput("/proc/self/uid_map", "0 0 1\n"));
		r("uid", sys(NR_getuid));
		r("mount of proc", sys(NR_mount, "proc", "/tmp", "proc", 14, 0));
		nl();
		quit(0);
	}
	put(" ");
	ends(pid);
	nl();
}

static void security(void)
{
	u64 attr[1] = { 4 };                                                   /* reading files */
	i64 pid, rules;
	u32 size = 64 * 8, i;
	i64 n = sys(NR_lsm_list, &buf, &size, 0);
	put("security:");
	r("modules", n);
	for (i = 0; A(i) < n; i++) r("number", buf.q[i]);                      /* the kernel's own numbers for them (uapi/linux/lsm.h) */
	r("landlock's version", sys(NR_landlock_create, 0, 0, 1));
	nl();
	show("/proc/sys/kernel/yama/ptrace_scope");
	pid = sys(NR_fork);
	if (!pid) {
		put(" ");
		ok("rules", rules = sys(NR_landlock_create, attr, 8, 0));
		r("no more privileges", sys(NR_prctl, 38, 1, 0, 0, 0));
		r("restrict", sys(NR_landlock_restrict, rules, 0));
		ok("a file to read", open("d/a", RDONLY, 0));
		ok("to write", open("d/a", WRONLY, 0));
		nl();
		quit(0);
	}
	put(" ");
	ends(pid);
	nl();
}

static u64 bits(volatile u8 *page)      /* its word in /proc/self/pagemap */
{
	u64 v = 0;
	i64 f = open("/proc/self/pagemap", RDONLY, 0);
	sys(NR_pread, f, &v, 8, (u64)page / 4096 * 8);
	sys(NR_close, f);
	return v;
}
static void processor(void)
{
	u32 desc[4] = { 0, 0, 0xfff, 0x40 };                                   /* a segment of 16 bits, usable */
	struct { u16 limit; u64 base; } __attribute__((packed)) gdt = { 1, 1 };
	volatile u8 *p;
	u8 c = 0;
	i64 f;
	put("ports and segments:");
	ok("/dev/mem", f = open("/dev/mem", RDONLY, 0));
	r("the BIOS's place", sys(NR_pread, f, &buf, 4, 0xf0000));
	r("the kernel's", sys(NR_pread, f, &buf, 4, 0x1000000));
	sys(NR_close, f);
	ok("/dev/port", f = open("/dev/port", RDWR, 0));
	r("read", sys(NR_pread, f, &c, 1, 0x3ff));
	sys(NR_close, f);
	r("ioperm", sys(NR_ioperm, 0x3ff, 1, 1));
	__asm__ volatile("movw $0x3ff, %%dx\n\toutb %b0, %%dx\n\tinb %%dx, %b0" : "=a"(c) : "a"(0x5a) : "rdx");   /* the port's scratch byte */
	x("the port's own byte", c);
	sys(NR_ioperm, 0x3ff, 1, 0);
	fault("without", "movw $0x3ff, %%dx\n\tinb %%dx, %%al", "S"(0L));
	r("iopl", sys(NR_iopl, 3));
	r("back", sys(NR_iopl, 0));
	r("modify_ldt", sys(NR_modify_ldt, 1, desc, 16));
	r("read", sys(NR_modify_ldt, 0, &buf, 64));
	x("segment", buf.q[0]);
	fault("vsyscall", "jmp *%0", "r"(0xffffffffff600000));
	__asm__ volatile("sgdt %0" : "=m"(gdt));
	x("sgdt", gdt.base);
	r("limit", gdt.limit);
	nl();
	put("pages:");
	p = (u8 *)sys(NR_mmap, 0, 4096, 3, 0x22, -1, 0);
	p[0] = 1;
	r("present", bits(p) >> 63);
	r("written since", bits(p) >> 55 & 1);
	r("cleared", fput("/proc/self/clear_refs", "4\n"));
	r("written since", bits(p) >> 55 & 1);
	p[0] = 2;
	r("written since", bits(p) >> 55 & 1);
	sys(NR_munmap, p, 4096);
	nl();
}

static void procsys3(void)
{
	static const char *const shown[] = { "/proc/sys/vm/mmap_min_addr", "/proc/sys/dev/tty/ldisc_autoload", "/proc/sys/dev/tty/legacy_tiocsti",
		"/proc/sys/kernel/sysrq", "/proc/sys/kernel/shmmni", "/proc/sys/kernel/msgmni", "/proc/sys/kernel/sem", "/proc/sys/fs/aio-max-nr",
		"/proc/sys/kernel/sched_schedstats", "/sys/class/vtconsole/vtcon0/bind" };
	static const char *const read[] = { "/proc/self/smaps", "/proc/self/smaps_rollup", "/proc/self/task/1/children", "/proc/self/stack",
		"/proc/self/schedstat", "/proc/schedstat", "/proc/latency_stats", "/proc/vmstat", "/proc/sysvipc/shm", "/proc/self/timens_offsets",
		"/proc/dynamic_debug/control", "/proc/kallsyms", "/sys/kernel/slab/kmalloc-64/object_size" };
	u32 i;
	for (i = 0; i < sizeof shown / sizeof *shown; i++) show(shown[i]);
	put("proc, more:");
	for (i = 0; i < sizeof read / sizeof *read; i++) readall(read[i]);
	ok("an old terminal", open("/dev/ptyp0", RDWR, 0));
	nl();
	put("the kernel's keys:");
	nl();
	i = fput("/proc/sysrq-trigger", "h");                                  /* it prints its own help */
	settle();
	put(" ");
	r("written", i);
	nl();
}

void begin(u64 *sp)
{
	char **args = (char **)(sp + 1);
	self = args[0];
	if (sp[0] > 1 && args[1][0] == 'c') {
		put("exec: a program again, arguments ");
		pnum(sp[0]);
		nl();
		quit(42);
	}
	isinit = sys(NR_getpid) == 1;
	if (!isinit) begin_b2(sp);
	sys(NR_mkdir, "/proc", 0555);   /* as init.c's begin does, and says why */
	sys(NR_mount, "proc", "/proc", "proc", 14, 0);
	settle();
	sys(NR_umount2, "/proc", 0);
	sys(NR_rmdir, "/proc");
	start(sp);
	mounts();
	files();
	memory();
	signals();
	pipes();
	clocks();
	processes();
	procsys();
	devices();
	serial();
	klog();
	drop();
	later();
	put("arbace init: the third reference's parts");
	nl();
	parts();
	ipc();
	events();
	aio();
	fine();
	processes3();
	spaces();
	security();
	processor();
	procsys3();
	put("arbace init: the end");
	nl();
	sys(NR_sync);
	r("reboot", sys(NR_reboot, 0xfee1dead, 672274793, 0x4321fedc));         /* power off: does not come back */
	nl();
	quit(0);
}
