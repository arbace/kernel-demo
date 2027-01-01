/* init.c: the first program of the kernel demo's second reference boot (our own writing; amd64, static, no libc).
 *
 * As process 1, from the initramfs, it mounts, then uses files, memory, faults, signals, pipes, clocks, timers, futexes, children, other
 * users, proc, sysfs, devices, the serial port and the log, and ends the machine. It prints one line a part, each with one write(2), and
 * only what is the same at every run: results, sizes, modes; never a time, another process's number or an address.
 * As any other process than 1 (in Arbace's x86i, on a host) it leaves out by name what would touch the host (mounts, /dev, /proc, the
 * log, the end) and works in the current directory.
 *
 *   init             the end by reboot(2)'s power-off
 *   init panic       the end by exit(0): the kernel's "Attempted to kill init!"
 *   init child ...   what the program runs itself as, by execve: prints its arguments' count and exits 42
 *
 * The kernel's own lines reach the serial port from a thread of the kernel's ("pr/ttyS0"), the program's from the port's interrupts: two
 * writers on one wire, in an order the scheduler makes. So that the order is the same at every boot, the program waits for its own bytes
 * to be sent after each line, and for the thread to have nothing left to print (settle) where the kernel may just have logged something.
 */

typedef unsigned long u64;
typedef long i64;
typedef unsigned int u32;
typedef int i32;
typedef unsigned short u16;
typedef unsigned char u8;

enum { NR_read = 0, NR_write = 1, NR_close = 3, NR_fstat = 5, NR_poll = 7, NR_lseek = 8, NR_mmap = 9, NR_mprotect = 10, NR_munmap = 11,
       NR_brk = 12, NR_sigaction = 13, NR_sigprocmask = 14, NR_ioctl = 16, NR_pread = 17, NR_pwrite = 18, NR_access = 21, NR_msync = 26,
       NR_dup = 32, NR_dup2 = 33, NR_pause = 34, NR_nanosleep = 35, NR_setitimer = 38, NR_getpid = 39, NR_socket = 41, NR_fork = 57,
       NR_execve = 59, NR_wait4 = 61, NR_kill = 62, NR_uname = 63, NR_shmdt = 67, NR_fcntl = 72, NR_flock = 73, NR_ftruncate = 77,
       NR_chdir = 80, NR_rename = 82, NR_mkdir = 83, NR_rmdir = 84, NR_link = 86, NR_unlink = 87, NR_symlink = 88, NR_readlink = 89,
       NR_chmod = 90, NR_chown = 92, NR_umask = 95, NR_getuid = 102, NR_syslog = 103, NR_getgid = 104, NR_geteuid = 107, NR_getegid = 108,
       NR_getppid = 110, NR_setgroups = 116, NR_setresuid = 117, NR_getresuid = 118, NR_setresgid = 119, NR_sigpending = 127,
       NR_sigtimedwait = 128, NR_sigaltstack = 131, NR_mknod = 133, NR_statfs = 137, NR_sync = 162, NR_mount = 165, NR_umount2 = 166,
       NR_reboot = 169, NR_futex = 202, NR_io_setup = 206, NR_getdents64 = 217, NR_timer_create = 222, NR_timer_settime = 223,
       NR_timer_delete = 226, NR_clock_gettime = 228, NR_clock_getres = 229, NR_exit_group = 231, NR_openat = 257, NR_signalfd4 = 289,
       NR_eventfd2 = 290, NR_epoll_create1 = 291, NR_pipe2 = 293, NR_inotify_init1 = 294, NR_timerfd_create = 283, NR_finit_module = 313,
       NR_seccomp = 317, NR_getrandom = 318, NR_memfd_create = 319, NR_membarrier = 324 };

enum { RDONLY = 0, WRONLY = 1, RDWR = 2, CREAT = 0100, EXCL = 0200, NOCTTY = 0400, APPEND = 02000, NONBLOCK = 04000, DIRECTORY = 0200000 };
enum { SIGILL = 4, SIGTRAP = 5, SIGBUS = 7, SIGFPE = 8, SIGKILL = 9, SIGUSR1 = 10, SIGSEGV = 11, SIGUSR2 = 12, SIGPIPE = 13, SIGALRM = 14 };

struct timespec { i64 sec, nsec; };
struct sigaction { u64 handler, flags, restorer, mask; };
struct pollfd { i32 fd; u16 events, revents; };

static i64 call(i64 n, i64 a, i64 b, i64 c, i64 d, i64 e, i64 f)
{
	i64 r;
	register i64 r10 __asm__("r10") = d;
	register i64 r8 __asm__("r8") = e;
	register i64 r9 __asm__("r9") = f;
	__asm__ volatile("syscall" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8), "r"(r9) : "rcx", "r11", "memory");
	return r;
}
#define A(x) ((i64)(x))
#define S7(n, a, b, c, d, e, f, ...) call(n, A(a), A(b), A(c), A(d), A(e), A(f))
#define sys(...) S7(__VA_ARGS__, 0, 0, 0, 0, 0, 0, 0)
#define open(path, flags, mode) sys(NR_openat, -100, path, flags, mode)

extern u8 _start[];

static u8 big[262144], altstk[8192] __attribute__((aligned(16)));
static union { u8 b[8192]; u32 w[2048]; u64 q[1024]; } buf;
static u64 st[18];
static u32 tio[16];
static char line[8192];
static u64 lp;                         /* the line's length so far */
static char *self;
static int isinit;
static i64 fd;                         /* d/a, open from the files' part to the end */
static i32 two[2];                     /* a pipe's ends: to read, to write */
static struct timespec ts0;
static const char t_line[] = "a line of text\n";
static const char t_script[] = "#!/init child of a script\n";
static const char t_kmsg[] = "<6>arbace init: a line of its own for the log\n";
static char *argv[] = { 0, "child", 0 };
static char *envp[] = { "HOME=/", 0 };

/* (a line for the log ends in a newline: without it the kernel holds the record open for the line's next part, and no reader sees it) */

/* what the signals' handler leaves */
u64 resume;                            /* where a fault goes on; the asm below names it */
static volatile i64 hsig, hcode, count;
static volatile u64 hsp;

/* ---- the line */
static void put(const char *s) { while (*s && lp < sizeof line - 64) line[lp++] = *s++; }
static void nl(void)
{
	u64 at = 0;
	line[lp++] = '\n';
	while (at < lp) {
		i64 n = sys(NR_write, 1, line + at, lp - at);
		if (n <= 0) break;
		at += n;
	}
	sys(NR_ioctl, 1, 0x5409, 1);    /* TCSBRK 1: until the last byte is sent; a file or a pipe refuses, and needs none */
	lp = 0;
}
static void digits(u64 v, u32 base)
{
	char d[32];
	int i = 31;
	d[i] = 0;
	do { d[--i] = "0123456789abcdef"[v % base]; v /= base; } while (v);
	put(d + i);
}
static void pnum(i64 v) { if (v < 0) { put("-"); v = -v; } digits(v, 10); }
static void pok(i64 v) { if (v < 0) pnum(v); else put("ok"); }
static void name(const char *s) { put(" "); put(s); put(" "); }
static void r(const char *s, i64 v) { name(s); pnum(v); }                      /* NAME number */
static void ok(const char *s, i64 v) { name(s); pok(v); }                      /* NAME ok, for any result of 0 and above (a descriptor) */
static void x(const char *s, u64 v) { name(s); put("0x"); digits(v, 16); }
static void yes(const char *s, int v) { name(s); put(v ? "yes" : "no"); }
static void left(void) { put(" left out, this is not process 1"); }

static i64 shut(i64 d) { if (d >= 0) sys(NR_close, d); return d; }
static int same(const u8 *a, const char *b, u64 n) { while (n && *a == (u8)*b) a++, b++, n--; return !n; }

/* ---- the kernel's printer: a process's name and state from /proc/N/stat, "N (name) S ..." */
static i64 printer;                    /* its number, once found */
static char state(i64 pid, const char *want)    /* its state's letter; 0 if there is none or its name isn't WANT */
{
	char path[32] = "/proc/", text[64];
	i64 n = 6, k, f;
	for (k = 1; k <= pid / 10; k *= 10) ;
	for (; k; k /= 10) path[n++] = '0' + pid / k % 10;
	for (k = 0; k < 6; k++) path[n++] = "/stat"[k];
	f = open(path, RDONLY, 0);
	if (f < 0) return 0;
	n = sys(NR_read, f, text, sizeof text - 1);
	sys(NR_close, f);
	if (n < 0) return 0;
	text[n] = 0;
	for (k = 0; k < n && text[k] != '('; k++) ;
	for (k++; *want && k < n && text[k] == *want; k++, want++) ;
	return !*want && text[k] == ')' ? text[k + 2] : 0;
}
/* What the kernel logged is printed. The thread is woken by the next tick at the latest, so after a sleep of some ticks it runs or has run;
 * it sleeps ('S') only when no line is left. */
static void settle(void)
{
	struct timespec ticks = { 0, 20000000 };
	i64 pid;
	if (!isinit) return;
	sys(NR_nanosleep, &ticks, 0);
	for (pid = 2; !printer && pid < 400; pid++) if (state(pid, "pr/ttyS0")) printer = pid;
	while (printer && state(printer, "pr/ttyS0") != 'S') sys(NR_nanosleep, &ticks, 0);
	if (!printer) { put("no printer of the kernel's log found"); nl(); }
}

/* ---- signals */
__asm__(".text\nrestorer:\tmov $15, %eax\n\tsyscall\n");
extern u8 restorer[];
static void handler(int sig, i32 *info, u64 *context)
{
	hsig = sig;
	hcode = info[2];
	hsp = (u64)__builtin_frame_address(0);
	count++;
	if (resume) { context[21] = resume; resume = 0; }                      /* the ucontext's RIP */
}
static void catch(int sig, u64 more)
{
	struct sigaction a = { (u64)handler, 0x04000004 | more, (u64)restorer, 0 };    /* SA_RESTORER, SA_SIGINFO */
	sys(NR_sigaction, sig, &a, 0, 8);
}
static void last(void) { put(" "); pnum(hsig); put("/"); pnum(hcode); hsig = hcode = 0; }
/* fault NAME, INSTRUCTION: the instruction faults, the handler goes on behind it; the signal and its si_code */
#define fault(what, insn, ...) do { \
	__asm__ volatile("movq $1f, resume(%%rip)\n\t" insn "\n1:" : : __VA_ARGS__ : "rax", "rcx", "rdx", "memory", "cc"); \
	put(" " what); last(); } while (0)

/* ---- processes */
static void stat(i32 status) { if (status & 0x7f) r("signal", status & 0x7f); else r("exit", status >> 8 & 0xff); }
static i64 wait(i64 pid, i32 *status, int flags) { return sys(NR_wait4, pid, status, flags, 0); }
static void quit(int code) { for (;;) sys(NR_exit_group, code); }
static void sleep1(void) { struct timespec t = { 0, 1000000 }; sys(NR_nanosleep, &t, 0); }

static void start(u64 *sp)
{
	u64 *p = sp + 1 + sp[0] + 1;
	i64 n = 0;
	put("arbace init:");
	yes("process 1", isinit);
	r("arguments", sp[0]);
	while (*p++) n++;
	r("environment", n);
	for (; p[0]; p += 2) {
		if (p[0] == 6) r("page", p[1]);
		if (p[0] == 9) yes("entry", p[1] == (u64)_start);
	}
	nl();
	put("users:");
	r("uid", sys(NR_getuid));
	r("euid", sys(NR_geteuid));
	r("gid", sys(NR_getgid));
	r("egid", sys(NR_getegid));
	nl();
}

static void fstype(const char *path)
{
	i64 n = sys(NR_statfs, path, &buf);
	put(" ");
	if (n < 0) pnum(n); else { put("0x"); digits(buf.q[0], 16); }
}
static void mounts(void)
{
	put("mounts:");
	if (!isinit) { left(); nl(); return; }
	r("umask before", sys(NR_umask, 022));
	r("mkdir dev", sys(NR_mkdir, "/dev", 0755));
	r("proc", sys(NR_mkdir, "/proc", 0555));
	r("sys", sys(NR_mkdir, "/sys", 0555));
	r("tmp", sys(NR_mkdir, "/tmp", 01777));
	r("devtmpfs", sys(NR_mount, "devtmpfs", "/dev", "devtmpfs", 2, 0));
	r("proc", sys(NR_mount, "proc", "/proc", "proc", 14, 0));
	r("sysfs", sys(NR_mount, "sysfs", "/sys", "sysfs", 14, 0));
	r("tmpfs", sys(NR_mount, "tmpfs", "/tmp", "tmpfs", 6, "mode=1777,size=1m"));
	r("no such type", sys(NR_mount, "none-such", "/tmp", "none-such", 0, 0));
	nl();
	put("mounted: types");
	fstype("/");
	fstype("/dev");
	fstype("/proc");
	fstype("/sys");
	fstype("/tmp");
	r("chdir", sys(NR_chdir, "/tmp"));
	nl();
}

static void entries(i64 dir)            /* the count of a directory's names and the sum of their bytes: the order is the file system's */
{
	i64 n = sys(NR_getdents64, dir, big, 65536), at = 0, names = 0, sum = 0;
	while (at < n) {
		u8 *s = big + at + 19;
		names++;
		while (*s) sum += *s++;
		at += *(u16 *)(big + at + 16);
	}
	r("entries", names);
	r("their bytes", sum);
}
static void files(void)
{
	i64 f;
	put("files:");
	sys(NR_umask, 022);
	r("mkdir", sys(NR_mkdir, "d", 0777));
	r("again", sys(NR_mkdir, "d", 0777));
	ok("create", fd = open("d/a", RDWR | CREAT | EXCL, 0666));
	r("write", sys(NR_write, fd, t_line, sizeof t_line - 1));
	r("pwrite past the end", sys(NR_pwrite, fd, t_line, 3, 20));
	r("end", sys(NR_lseek, fd, 0, 2));
	r("before the start", sys(NR_lseek, fd, -1, 0));
	r("pread", sys(NR_pread, fd, &buf, 64, 10));
	r("in the hole", buf.b[5]);
	sys(NR_fstat, fd, st);
	r("size", st[6]);
	x("mode", (u32)st[3]);
	r("truncate", sys(NR_ftruncate, fd, 5));
	ok("open to append", f = open("d/a", WRONLY | APPEND, 0));
	r("append", sys(NR_write, f, t_line, 4));
	r("read it", sys(NR_read, f, &buf, 4));
	r("close", sys(NR_close, f));
	r("again", sys(NR_close, f));
	sys(NR_lseek, fd, 2, 0);
	f = sys(NR_dup, fd);
	sys(NR_read, f, &buf, 3);
	r("a duplicate moves the place to", sys(NR_lseek, fd, 0, 1));
	sys(NR_close, f);
	nl();
	put("names:");
	r("link", sys(NR_link, "d/a", "d/b"));
	r("symlink", sys(NR_symlink, "a", "d/l"));
	r("readlink", sys(NR_readlink, "d/l", &buf, 64));
	sys(NR_fstat, fd, st);
	r("links", st[2]);
	ok("open through it", f = open("d/l", RDONLY, 0));
	sys(NR_close, f);
	r("rename", sys(NR_rename, "d/b", "d/c"));
	ok("the old name", open("d/b", RDONLY, 0));
	ok("a directory to write", open("d", WRONLY, 0));
	r("chmod", sys(NR_chmod, "d/a", 0400));
	r("readable", sys(NR_access, "d/a", 4));
	r("rmdir of a full one", sys(NR_rmdir, "d"));
	entries(f = open("d", RDONLY | DIRECTORY, 0));
	sys(NR_close, f);
	r("flock", sys(NR_flock, fd, 2));
	f = open("d/a", RDONLY, 0);
	r("by another description", sys(NR_flock, f, 6));
	sys(NR_close, f);
	r("getfd", sys(NR_fcntl, fd, 1, 0));
	x("getfl", sys(NR_fcntl, fd, 3, 0) & 0x403);
	nl();
}

static void memory(void)
{
	volatile u64 *p, *q;
	volatile u8 *b, *c;
	i64 brk;
	put("memory:");
	p = (u64 *)sys(NR_mmap, 0, 12288, 3, 0x22, -1, 0);
	q = p + 512;
	ok("map", A(p));
	r("its zeros", p[0] + p[1024]);
	*q = 77;
	r("protect", sys(NR_mprotect, q, 4096, 1));
	r("read", *q);
	r("unmap the middle", sys(NR_munmap, q, 4096));
	r("protect over the hole", sys(NR_mprotect, p, 12288, 1));
	yes("fixed there", sys(NR_mmap, q, 4096, 3, 0x32, -1, 0) == A(q));
	r("new zeros", *q);
	r("unmap", sys(NR_munmap, p, 12288));
	r("nothing", sys(NR_mmap, 0, 0, 3, 0x22, -1, 0));
	brk = sys(NR_brk, 0);
	yes("break moved", sys(NR_brk, brk + 8192) == brk + 8192);
	r("zeros", *(volatile u64 *)(brk + 8184));
	sys(NR_brk, brk);
	nl();
	put("mapped files:");
	sys(NR_ftruncate, fd, 5000);
	b = (u8 *)sys(NR_mmap, 0, 8192, 3, 1, fd, 0);
	ok("shared", A(b));
	r("first byte", b[0]);
	b[1] = 'X';
	r("msync", sys(NR_msync, b, 8192, 4));
	sys(NR_pread, fd, &buf, 2, 0);
	r("in the file", buf.b[1]);
	r("after its end", b[5001]);
	c = (u8 *)sys(NR_mmap, 0, 4096, 3, 2, fd, 0);
	ok("private", A(c));
	c[1] = 'Y';
	sys(NR_pread, fd, &buf, 2, 0);
	r("the file still", buf.b[1]);
	sys(NR_munmap, c, 4096);
	r("unmap", sys(NR_munmap, b, 8192));
	nl();
}

static void signals(void)
{
	static const int caught[] = { SIGILL, SIGTRAP, SIGBUS, SIGFPE, SIGSEGV, SIGUSR1, SIGUSR2, SIGALRM };
	u64 set, old[2], ss[3] = { (u64)altstk, 0, sizeof altstk }, ign[4] = { 1, 0, 0, 0 };
	i64 pid = sys(NR_getpid), p;
	u32 i;
	for (i = 0; i < sizeof caught / sizeof *caught; i++) catch(caught[i], 0);
	put("faults, signal and code:");
	fault("null", "xorl %%eax, %%eax\n\tmovq (%%rax), %%rax", "S"(0L));
	fault("write to text", "movb $1, (%0)", "r"(t_line));
	fault("run data", "jmp *%0", "r"(&buf));
	fault("no address", "movabsq $0x8000000000000000, %%rax\n\tmovq (%%rax), %%rax", "S"(0L));
	p = sys(NR_mmap, 0, 12288, 1, 1, fd, 0);
	fault("past a file", "movb 8192(%0), %%al", "r"(p));
	sys(NR_munmap, p, 12288);
	fault("divide", "xorl %%edx, %%edx\n\txorl %%ecx, %%ecx\n\tmovl $1, %%eax\n\tdivl %%ecx", "S"(0L));
	fault("ud2", "ud2", "S"(0L));
	fault("int3", "int3", "S"(0L));
	fault("hlt", "hlt", "S"(0L));
	settle();                       /* the kernel's lines about process 1's faults */
	nl();
	put("signals:");
	r("kill", sys(NR_kill, pid, SIGUSR1));
	last();
	set = 1 << (SIGUSR1 - 1);
	r("block", sys(NR_sigprocmask, 0, &set, 0, 8));
	sys(NR_kill, pid, SIGUSR1);
	sys(NR_kill, pid, SIGUSR1);
	r("handled so far", count);
	sys(NR_sigpending, old, 8);
	x("pending", old[0]);
	r("unblock", sys(NR_sigprocmask, 1, &set, 0, 8));
	r("handled", count);
	r("other stack", sys(NR_sigaltstack, ss, 0));
	catch(SIGUSR2, 0x08000000);                                            /* SA_ONSTACK */
	sys(NR_kill, pid, SIGUSR2);
	yes("handler on it", hsp - (u64)altstk < sizeof altstk);
	ss[1] = 2;                                                             /* SS_DISABLE */
	r("put away", sys(NR_sigaltstack, ss, 0));
	r("signal 0", sys(NR_kill, pid, 0));
	r("signal 99", sys(NR_kill, pid, 99));
	r("ignore SIGPIPE", sys(NR_sigaction, SIGPIPE, ign, 0, 8));
	nl();
}

static void pipes(void)
{
	struct pollfd p[2];
	put("pipes:");
	r("pipe", sys(NR_pipe2, two, 0));
	r("write", sys(NR_write, two[1], t_line, 10));
	sys(NR_ioctl, two[0], 0x541b, &buf);                                   /* FIONREAD */
	r("waiting", buf.w[0]);
	p[0].fd = two[0]; p[0].events = 1; p[0].revents = 0;
	p[1].fd = two[1]; p[1].events = 4; p[1].revents = 0;
	r("poll", sys(NR_poll, p, 2, 0));
	x("to read", p[0].revents);
	x("to write", p[1].revents);
	r("read", sys(NR_read, two[0], &buf, 4));
	r("the rest", sys(NR_read, two[0], &buf, 64));
	sys(NR_fcntl, two[0], 4, NONBLOCK);
	r("empty", sys(NR_read, two[0], &buf, 64));
	r("dup2", sys(NR_dup2, two[1], 20));
	sys(NR_close, two[1]);
	r("by the copy", sys(NR_write, 20, t_line, 1));
	sys(NR_close, 20);
	sys(NR_read, two[0], &buf, 64);
	r("no writer", sys(NR_read, two[0], &buf, 64));
	sys(NR_close, two[0]);
	sys(NR_pipe2, two, 0);
	sys(NR_close, two[0]);
	r("no reader", sys(NR_write, two[1], t_line, 1));
	sys(NR_close, two[1]);
	nl();
}

static i64 since(void)                  /* the nanoseconds of the monotonic clock since ts0 */
{
	struct timespec t;
	sys(NR_clock_gettime, 1, &t);
	return (t.sec - ts0.sec) * 1000000000 + t.nsec - ts0.nsec;
}
static void clocks(void)
{
	struct timespec t, five = { 5, 0 }, wait1 = { 0, 1000000 };
	u64 set = 1 << (SIGALRM - 1), itv[4] = { 0, 0, 0, 1000 }, sev[8] = { 1234, SIGUSR2 }, its[4] = { 0, 0, 0, 1000000 }, info[16];
	i32 id = 0;
	i64 n;
	u32 word = 5;
	put("clocks:");
	r("realtime", sys(NR_clock_gettime, 0, &t));
	r("monotonic", sys(NR_clock_gettime, 1, &ts0));
	r("boottime", sys(NR_clock_gettime, 7, &t));
	r("process", sys(NR_clock_gettime, 2, &t));
	r("no such", sys(NR_clock_gettime, 99, &t));
	r("resolution", sys(NR_clock_getres, 1, &t));
	t.sec = 0; t.nsec = 2000000;
	r("sleep", sys(NR_nanosleep, &t, 0));
	yes("long enough", since() >= 2000000);
	sys(NR_sigprocmask, 0, &set, 0, 8);                                    /* waited for, so that no moment is lost */
	r("itimer", sys(NR_setitimer, 0, itv, 0));
	r("its signal", sys(NR_sigtimedwait, &set, 0, &five, 8));
	sys(NR_sigprocmask, 1, &set, 0, 8);
	nl();
	put("posix timers:");
	set = 1 << (SIGUSR2 - 1);
	sys(NR_sigprocmask, 0, &set, 0, 8);
	r("create", n = sys(NR_timer_create, 1, sev, &id));
	if (n >= 0) {
		r("set", sys(NR_timer_settime, id, 0, its, 0));
		r("signal", sys(NR_sigtimedwait, &set, info, &five, 8));
		r("code", (i32)info[1]);
		r("value", info[3]);
		r("delete", sys(NR_timer_delete, id));
		r("again", sys(NR_timer_delete, id));
	}
	sys(NR_sigprocmask, 1, &set, 0, 8);
	nl();
	put("futex:");
	r("wake", sys(NR_futex, &word, 129, 1));
	r("wait for another value", sys(NR_futex, &word, 128, 4, 0));
	r("wait to the end", sys(NR_futex, &word, 128, 5, &wait1));
	nl();
}

static void run(const char *path) { argv[0] = self; sys(NR_execve, path, argv, envp); quit(1); }
static volatile i64 priv;
static void processes(void)
{
	i32 status = 0, in[2], out[2];
	i64 pid, f, n, k;
	volatile i64 *shared;
	put("processes:");
	nl();
	pid = sys(NR_fork);
	if (!pid) quit(7);
	if (pid < 0) {
		put("  fork");
		r("gives", pid);
		put(", the rest of the part left out;");
		r("wait4", wait(-1, &status, 0));
		nl();
		return;
	}
	put("  exit:");
	yes("the child", wait(pid, &status, 0) == pid);
	stat(status);
	pid = sys(NR_fork);
	if (!pid) for (;;) sys(NR_pause);
	r("; not yet", wait(pid, &status, 1));
	sys(NR_kill, pid, SIGKILL);
	wait(pid, &status, 0);
	put("; killed");
	stat(status);
	if (isinit) {                   /* the kernel's line about a fault names the stack's address, another at each run: off */
		f = open("/proc/sys/debug/exception-trace", WRONLY, 0);
		sys(NR_write, f, "0\n", 2);
		sys(NR_close, f);
	}
	pid = sys(NR_fork);
	if (!pid) {                     /* the default action, then a fault */
		u64 dfl[4] = { 0, 0, 0, 0 };
		sys(NR_sigaction, SIGSEGV, dfl, 0, 8);
		__asm__ volatile("movq %0, (%0)" : : "r"(0L) : "memory");
	}
	wait(pid, &status, 0);
	put("; by a fault");
	stat(status);
	r("; none left", wait(-1, &status, 0));
	nl();

	/* memory: private pages copied at a write, shared ones not; two pipes, a counter sent there and back; a futex across processes */
	shared = (i64 *)sys(NR_mmap, 0, 4096, 3, 0x21, -1, 0);
	priv = 1;
	sys(NR_pipe2, in, 0);
	sys(NR_pipe2, out, 0);
	pid = sys(NR_fork);
	if (!pid) {
		priv = 2;
		shared[0] = 2;
		for (k = 0; k < 3; k++) { sys(NR_read, in[0], &n, 8); n++; sys(NR_write, out[1], &n, 8); }
		while (!*(volatile i32 *)(shared + 1)) sys(NR_futex, shared + 1, 0, 0, 0);
		shared[2] = 3;
		quit(0);
	}
	n = 10;
	for (k = 0; k < 3; k++) { sys(NR_write, in[1], &n, 8); sys(NR_read, out[0], &n, 8); }
	put("  two processes:");
	r("there and back", n);
	r("private", priv);
	r("shared", shared[0]);
	*(volatile i32 *)(shared + 1) = 1;
	sys(NR_futex, shared + 1, 1, 1);
	wait(pid, &status, 0);
	r("after the futex", shared[2]);
	stat(status);
	sys(NR_close, in[0]); sys(NR_close, in[1]); sys(NR_close, out[0]); sys(NR_close, out[1]);
	nl();

	/* execve: the program itself, a script that names it, what is no program */
	pid = sys(NR_fork);
	if (!pid) run(self);
	wait(pid, &status, 0);
	put("  execve:");
	stat(status);
	nl();
	if (isinit) {                   /* the script names /init */
		f = open("d/s", WRONLY | CREAT, 0755);
		sys(NR_write, f, t_script, sizeof t_script - 1);
		sys(NR_close, f);
		pid = sys(NR_fork);
		if (!pid) run("d/s");
		wait(pid, &status, 0);
		put("  a script:");
		stat(status);
		sys(NR_unlink, "d/s");
		nl();
	}
	put("  no program:");
	r("not executable", sys(NR_execve, "d/c", argv, envp));                /* mode 0400 */
	r("a directory", sys(NR_execve, "d", argv, envp));
	r("none", sys(NR_execve, "a", argv, envp));
	nl();
	if (!isinit) return;
	pid = sys(NR_fork);             /* an orphan comes to process 1 */
	if (!pid) {
		if (sys(NR_fork)) quit(8);
		while (sys(NR_getppid) != 1) sleep1();
		quit(9);
	}
	wait(pid, &status, 0);
	put("  a child with a child:");
	stat(status);
	yes("; the orphan is another", wait(-1, &status, 0) != pid);
	stat(status);
	nl();
}

/* ---- proc and sysfs */
static void show(const char *path)      /* the file's name, its text as it is */
{
	i64 f = open(path, RDONLY, 0), n;
	put(path);
	put(":");
	if (f < 0) { put(" "); pnum(f); nl(); return; }
	nl();
	while ((n = sys(NR_read, f, &buf, 4095)) > 0) sys(NR_write, 1, &buf, n);
	sys(NR_close, f);
}
static void readall(const char *path)   /* read to its end: whether it has any text, for a text that is another at each run or for each image */
{
	i64 f = open(path, RDONLY, 0), n, all = 0;
	name(path);
	if (f < 0) { pnum(f); return; }
	while ((n = sys(NR_read, f, &buf, 1000)) > 0) all += n;
	sys(NR_close, f);
	if (n < 0) pnum(n); else put(all ? "yes" : "no");
}
static void procsys(void)
{
	static const char *const shown[] = { "/proc/sys/kernel/ostype", "/proc/sys/kernel/printk", "/proc/cmdline", "/proc/self/comm", "/proc/filesystems",
		"/proc/tty/drivers", "/sys/class/tty/console/active", "/sys/class/tty/ttyS0/type" };
	static const char *const read[] = { "/proc/mounts", "/proc/self/limits", "/proc/self/maps", "/proc/uptime", "/proc/meminfo", "/proc/stat",
		"/proc/interrupts", "/proc/self/status", "/sys/kernel/uevent_seqnum", "/proc/cpuinfo", "/proc/devices", "/proc/consoles", "/proc/softirqs",
		"/proc/loadavg", "/proc/version", "/proc/self/stat", "/proc/kallsyms", "/proc/none" };
	i64 f;
	u32 i;
	for (i = 0; i < sizeof shown / sizeof *shown; i++) show(shown[i]);
	put("proc:");
	r("self's name has", sys(NR_readlink, "/proc/self", &buf, 64));
	r("exe's", sys(NR_readlink, "/proc/self/exe", &buf, 64));
	ok("hostname opened", f = open("/proc/sys/kernel/hostname", WRONLY, 0));
	r("written", sys(NR_write, f, "arbace\n", 7));
	sys(NR_close, f);
	sys(NR_uname, &buf);
	yes("uname has it", same(buf.b + 65, "arba", 4));
	for (i = 0; i < sizeof read / sizeof *read; i++) readall(read[i]);
	nl();
}

static void devices(void)
{
	i64 f;
	put("devices:");
	ok("null", f = open("/dev/null", RDWR, 0));
	r("write", sys(NR_write, f, t_line, 5));
	r("read", sys(NR_read, f, &buf, 5));
	sys(NR_close, f);
	ok("zero", f = open("/dev/zero", RDWR, 0));
	r("read", sys(NR_read, f, &buf, 4096));
	sys(NR_close, f);
	ok("full", f = open("/dev/full", RDWR, 0));
	r("write", sys(NR_write, f, t_line, 5));
	sys(NR_close, f);
	ok("urandom", f = open("/dev/urandom", RDONLY, 0));
	r("read", sys(NR_read, f, &buf, 16));
	sys(NR_close, f);
	r("getrandom", sys(NR_getrandom, &buf, 16, 1));
	r("mknod", sys(NR_mknod, "/tmp/null", 020666, 0x103));
	ok("it opened", f = open("/tmp/null", RDWR, 0));
	sys(NR_close, f);
	sys(NR_unlink, "/tmp/null");
	ok("no terminal of its own", open("/dev/tty", RDWR, 0));
	nl();
}

/* ---- the serial port: what the 8250 driver and the tty layer answer to ioctl(2) */
static void serial(void)
{
	u32 n = 0, ws[2] = { 0, 0 };
	i64 f;
	int i;
	put("serial:");
	ok("open", f = open("/dev/ttyS0", RDWR | NOCTTY | NONBLOCK, 0));
	for (i = 0; i < 16; i++) buf.w[i] = 0;
	r("TCGETS", sys(NR_ioctl, f, 0x5401, tio));
	x("iflag", tio[0]);
	x("oflag", tio[1]);
	x("cflag", tio[2]);
	x("lflag", tio[3]);
	tio[3] &= ~8;                                                          /* ECHO off */
	r("TCSETSW", sys(NR_ioctl, f, 0x5403, tio));
	r("TCGETS2", sys(NR_ioctl, f, 0x802c542a, tio));
	x("lflag", tio[3]);
	r("speed", tio[10]);
	tio[3] |= 8;
	r("TCSETS2", sys(NR_ioctl, f, 0x402c542b, tio));
	nl();
	put("serial port:");
	r("TIOCGSERIAL", sys(NR_ioctl, f, 0x541e, &buf));
	r("type", buf.w[0]);
	r("line", buf.w[1]);
	x("port", buf.w[2]);
	r("irq", buf.w[3]);
	r("fifo", buf.w[5]);
	r("baud base", buf.w[7]);
	r("TIOCSSERIAL", sys(NR_ioctl, f, 0x541f, &buf));
	r("TIOCMGET", sys(NR_ioctl, f, 0x5415, &n));
	x("lines", n);
	n = 2;                                                                 /* DTR */
	r("TIOCMBIC", sys(NR_ioctl, f, 0x5417, &n));
	sys(NR_ioctl, f, 0x5415, &n);
	x("lines", n);
	n = 2;
	r("TIOCMBIS", sys(NR_ioctl, f, 0x5416, &n));
	r("TIOCGICOUNT", sys(NR_ioctl, f, 0x545d, &buf));
	r("TIOCSERGETLSR", sys(NR_ioctl, f, 0x5459, &n));
	r("empty", n);
	nl();
	put("terminal:");
	r("TIOCGWINSZ", sys(NR_ioctl, f, 0x5413, ws));
	x("size", ws[0]);
	ws[0] = 0x500018;                                                      /* 24 lines, 80 columns */
	r("TIOCSWINSZ", sys(NR_ioctl, f, 0x5414, ws));
	ws[0] = 0;
	sys(NR_ioctl, f, 0x5413, ws);
	x("size", ws[0]);
	r("TCSBRK", sys(NR_ioctl, f, 0x5409, 1));
	r("TIOCOUTQ", sys(NR_ioctl, f, 0x5411, &n));
	r("left", n);
	r("FIONREAD", sys(NR_ioctl, f, 0x541b, &n));
	r("typed", n);
	r("TCFLSH", sys(NR_ioctl, f, 0x540b, 2));
	r("TCXONC", sys(NR_ioctl, f, 0x540a, 1));
	r("TIOCGETD", sys(NR_ioctl, f, 0x5424, &n));
	r("discipline", n);
	r("TIOCGPGRP", sys(NR_ioctl, f, 0x540f, &n));                          /* not this process's terminal */
	r("none such", sys(NR_ioctl, f, 0x5400, &n));
	r("read", sys(NR_read, f, &buf, 16));
	r("close", sys(NR_close, f));
	nl();
}

/* ---- the kernel's log: /dev/kmsg and syslog(2) */
static void klog(void)
{
	i64 f, end, written, back, n, i, there = 0;
	put("log:");
	nl();                           /* the program's line, then the kernel's */
	f = open("/dev/kmsg", RDWR | NONBLOCK, 0);
	end = sys(NR_lseek, f, 0, 2);
	written = sys(NR_write, f, t_kmsg, sizeof t_kmsg - 1);
	settle();
	back = sys(NR_read, f, &buf, 4096);
	put("  kmsg:");
	ok("open", f);
	r("to the end", end);
	r("written", written);
	ok("read back", back);
	r("no more", sys(NR_read, f, &buf, 4096));
	r("to the start", sys(NR_lseek, f, 0, 0));
	ok("the first", sys(NR_read, f, &buf, 4096));
	r("into too little", sys(NR_read, f, &buf, 4));
	sys(NR_close, f);
	nl();
	put("  syslog:");
	r("the buffer's size", sys(NR_syslog, 10, 0, 0));
	yes("unread", sys(NR_syslog, 9, 0, 0) > 0);
	n = sys(NR_syslog, 3, big, sizeof big);                                /* all, ending in the line above */
	yes("all", n > 1000);
	for (i = 0; i + A(sizeof t_kmsg) - 5 <= n && !there; i++) there = same(big + i, t_kmsg + 3, sizeof t_kmsg - 5);
	yes("its line there", there);
	r("console off", sys(NR_syslog, 6, 0, 0));
	f = open("/dev/kmsg", WRONLY, 0);
	r("written", sys(NR_write, f, t_kmsg, sizeof t_kmsg - 1));             /* to the log alone */
	settle();
	sys(NR_close, f);
	r("on", sys(NR_syslog, 7, 0, 0));
	r("level 9", sys(NR_syslog, 8, 0, 9));
	r("level 7", sys(NR_syslog, 8, 0, 7));
	r("clear", sys(NR_syslog, 5, 0, 0));
	r("left", sys(NR_syslog, 3, big, sizeof big));
	r("none such", sys(NR_syslog, 99, 0, 0));
	nl();
}

/* ---- another user, in a child of its own: what it may no longer do */
static void drop(void)
{
	i32 status = 0, ids[3] = { 100, 0, 0 };
	i64 pid;
	put("another user:");
	nl();
	pid = sys(NR_fork);
	if (pid) {
		wait(pid, &status, 0);
		put("  its end:");
		stat(status);
		nl();
		return;
	}
	put(" ");
	r("setgroups", sys(NR_setgroups, 1, ids));
	r("setresgid", sys(NR_setresgid, 100, 100, 100));
	r("setresuid", sys(NR_setresuid, 1000, 1000, 1000));
	sys(NR_getresuid, ids, ids + 1, ids + 2);
	r("saved uid", ids[2]);
	ok("root's file", open("d/a", RDONLY, 0));                             /* 0400 */
	ok("kmsg", open("/dev/kmsg", WRONLY, 0));
	ok("a file in tmp", open("/tmp/theirs", WRONLY | CREAT, 0600));
	r("given away", sys(NR_chown, "/tmp/theirs", 0, 0));
	r("unlink", sys(NR_unlink, "/tmp/theirs"));
	r("mkdir in the root", sys(NR_mkdir, "/x", 0755));
	r("umount", sys(NR_umount2, "/tmp", 0));
	r("kill 1", sys(NR_kill, 1, 0));
	r("syslog", sys(NR_syslog, 5, 0, 0));
	r("reboot", sys(NR_reboot, 0xfee1dead, 672274793, 0));
	r("back to root", sys(NR_setresuid, 0, -1, -1));
	nl();
	quit(5);
}

/* ---- calls the step's configuration may leave out: -38 where it does */
static void later(void)
{
	u64 set = 0;
	put("calls of later steps:");
	ok("epoll", shut(sys(NR_epoll_create1, 0)));
	ok("eventfd", shut(sys(NR_eventfd2, 0, 0)));
	ok("signalfd", shut(sys(NR_signalfd4, -1, &set, 8, 0)));
	ok("timerfd", shut(sys(NR_timerfd_create, 1, 0)));
	ok("inotify", shut(sys(NR_inotify_init1, 0)));
	ok("memfd", shut(sys(NR_memfd_create, "a", 0)));
	ok("socket", shut(sys(NR_socket, 1, 1, 0)));
	r("shmdt", sys(NR_shmdt, -1));
	r("aio", sys(NR_io_setup, 0, 0));
	ok("membarrier", sys(NR_membarrier, 0, 0));
	r("seccomp", sys(NR_seccomp, 99, 0, 0));
	r("module", sys(NR_finit_module, -1, 0, 0));
	nl();
}

__asm__(".text\n.globl _start\n_start:\tmovq %rsp, %rdi\n\tandq $-16, %rsp\n\tcall begin\n");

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
	if (isinit) {                   /* the boot's last lines, before the first of ours; /proc for that alone, and away again */
		sys(NR_mkdir, "/proc", 0555);
		sys(NR_mount, "proc", "/proc", "proc", 14, 0);
		settle();
		sys(NR_umount2, "/proc", 0);
		sys(NR_rmdir, "/proc");
	}
	start(sp);
	mounts();
	files();
	memory();
	signals();
	pipes();
	clocks();
	processes();
	if (isinit) {
		procsys();
		devices();
		serial();
		klog();
		drop();
	} else {
		put("proc, sysfs, devices, serial, log, other users:");
		left();
		nl();
	}
	later();
	put("clean:");
	sys(NR_close, fd);
	r("unlink", sys(NR_unlink, "d/a"));
	r("unlink", sys(NR_unlink, "d/c"));
	r("unlink", sys(NR_unlink, "d/l"));
	r("rmdir", sys(NR_rmdir, "d"));
	r("again", sys(NR_rmdir, "d"));
	r("sync", sys(NR_sync));
	nl();
	put("arbace init: the end");
	nl();
	if (isinit && !(sp[0] > 1 && args[1][0] == 'p')) {
		r("reboot", sys(NR_reboot, 0xfee1dead, 672274793, 0x4321fedc));    /* power off: does not come back */
		nl();
	}
	quit(0);
}
