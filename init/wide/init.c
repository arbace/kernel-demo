/* The wide program: what a first program can ask of an x86-64 kernel beyond what the other boots ask (init.c, init3.c, init4.c, reach.c, input.c),
 * in parts, each a process of its own with a limit; then the machine is halted. The first parts ask the units that stand in Rust first
 * (plan/WIDE.md). One static binary for B4's kernel and for Alpine's: a line's words are the same on both, and its numbers too unless the
 * kernel's configuration makes the answer; those lines are in ref/wide/kernels.tsv.
 * A line holds results alone: no address, no time, no process number, no size of the kernel's. The kernel's own messages are kept from the
 * console, so that nothing falls between; at the end the program counts the complaints in the kernel's log.
 * Any other process than 1 says so and ends: it starts, signals, mounts and halts nothing. */
#include "abi.h"

void *memset(void *p, int v, u64 n) { volatile u8 *b = p; while (n--) *b++ = v; return p; }
void *memcpy(void *p, const void *q, u64 n) { volatile u8 *b = p; const u8 *c = q; while (n--) *b++ = *c++; return p; }
int same(const void *p, const void *q, u64 n) { const u8 *a = p, *b = q; while (n--) if (*a++ != *b++) return 0; return 1; }
u64 length(const char *p) { u64 n = 0; while (p[n]) n++; return n; }

static char line[1200];
static int at;
void put(char c) { if (at < 1100) line[at++] = c; }
void s(const char *p) { while (*p) put(*p++); }
void end(void) { line[at++] = '\n'; sys(write, 1, line, at); sys(ioctl, 1, 0x5409, 1); at = 0; }        /* TCSBRK 1: until the last byte is sent */
void hex(u64 v) { int i = 60; s("0x"); while (i > 0 && !(v >> i)) i -= 4; for (; i >= 0; i -= 4) put("0123456789abcdef"[v >> i & 15]); }
void num(i64 v) { char b[24]; int n = 0; u64 u = v; if (v < 0) { put('-'); u = -u; } do b[n++] = '0' + u % 10; while (u /= 10); while (n) put(b[--n]); }
void told_(const char *w, int n, const i64 *a) { int i; s(w); put(':'); for (i = 0; i < n; i++) { put(' '); num(a[i]); } end(); }

void nap(i64 n) { ts_t t = ms(n), left; while (sys(nanosleep, &t, &left) == -4) t = left; }
i64 ns_of(int clock) { ts_t t = { 0, 0 }; sys(clock_gettime, clock, &t); return t.sec * 1000000000 + t.nsec; }
i64 now_ms(void) { return ns_of(1) / MS; }

__asm__(".text\nrestorer: mov $15, %eax\n\tsyscall\n");
extern u8 restorer[];
i64 on(int sig, void *h, u64 flags) { struct act a = { h, flags | 0x04000000, restorer, 0 }; return sys(rt_sigaction, sig, &a, 0, 8); }
i64 mask(int how_, u64 m) { return sys(rt_sigprocmask, how_, &m, 0, 8); }
i64 me(int sig) { return sys(tgkill, sys(getpid), sys(gettid), sig); }
volatile int came, came_sig, came_code; volatile i64 came_value;
void comes(int sig, info_t *i, void *c) { (void)c; came++; came_sig = sig; came_code = i->code; came_value = i->value; }
i64 take(u64 m, info_t *i, i64 lim) { ts_t t = ms(lim); return sys(rt_sigtimedwait, &m, i, &t, 8); }

i64 file(const char *p, int flags) { return sys(openat, -100, p, flags, 0644); }
i64 shut(i64 f) { if (f >= 0) sys(close, f); return f; }
i64 say(const char *p, const char *w) { i64 f = file(p, WRONLY), n; if (f < 0) return f; n = sys(write, f, w, length(w)); sys(close, f); return n; }
char text[1 << 16];
i64 read_all(const char *p)
{
	i64 f = file(p, RDONLY), n = 0, k = 0;
	text[0] = 0;
	if (f < 0) return f;
	while (n < L(sizeof text) - 1 && (k = sys(read, f, text + n, sizeof text - 1 - n)) > 0) n += k;
	sys(close, f);
	text[n] = 0;
	return n ? n : k;
}
i64 times(const char *w) { i64 k = 0; u64 n = length(w); char *p; for (p = text; *p; p++) k += *p == *w && same(p, w, n); return k; }
char *number_in(char *p, i64 n) { char b[24]; int k = 0; do b[k++] = '0' + n % 10; while (n /= 10); while (k) *p++ = b[--k]; *p = 0; return p; }
const char *of(i64 pid, const char *w) { static char p[96]; char *e; memcpy(p, "/proc/", 6); e = number_in(p + 6, pid); *e++ = '/'; memcpy(e, w, length(w) + 1); return p; }
void *map(u64 size, int prot) { return (void *)sys(mmap, 0, size, prot, 0x22, -1, 0); }
int is_bad(const void *p) { return L(p) < 0 && L(p) > -4096; }

void done(int code) { for (;;) sys(exit_group, code); }
i64 child(void (*f)(void)) { i64 p = sys(fork); if (!p) { f(); done(0); } return p; }
i64 state(i64 p, int flags) { i32 w = 0; i64 k = 0; UNTIL((k = sys(wait4, p, &w, flags | 1, 0)) != 0, 3000); return k == p ? w : k ? k : -999; }
void how(i64 st)
{
	if (st < 0) s("none, "), num(st);
	else if (st == 0xffff) s("goes on");
	else if ((st & 0xff) == 0x7f) { s("stopped by "); num(st >> 8 & 255); if (st >> 16) s(", event "), num(st >> 16); }
	else if (st & 0x7f) { s("ended by signal "); num(st & 0x7f); if (st & 0x80) s(", core"); }
	else s("ended itself, "), num(st >> 8 & 255);
}
void end_of(const char *w, i64 st) { s(w); s(": "); how(st); end(); }

/* begin_thread(flags, stack, parent's word, child's word, tls) */
__asm__(".globl begin_thread\nbegin_thread: mov %rcx, %r10\n\tmov $56, %eax\n\tsyscall\n\ttest %eax, %eax\n\tjnz 1f\n\txor %ebp, %ebp\n\tpop %rax\n\tpop %rdi\n\tcall *%rax\n1:\tret\n");
i64 begin_thread(u64 flags, void *stack, i32 *parent, i32 *own, void *tls);
static void runs(struct thread *t) { t->result = t->f(t->x); for (;;) sys(exit, 0); }
i64 start_thread(struct thread *t, i64 (*f)(i64), i64 x)
{
	void **top = (void **)(t->stack + sizeof t->stack) - 2;
	t->f = f; t->x = x; t->result = -999; t->id = 1;
	top[0] = (void *)runs; top[1] = t;
	return t->made = begin_thread(0x3d0f00 & ~0x80000u, top, &t->id, &t->id, 0);    /* memory, files, signals, one process, both numbers told */
}
int gone(struct thread *t)
{
	i64 lim = now_ms() + 10000;
	i32 v;
	while ((v = __atomic_load_n(&t->id, __ATOMIC_ACQUIRE)) && now_ms() < lim) { ts_t w = ms(1000); sys(futex, &t->id, 0, v, &w, 0, 0); }
	return !v;
}

#define PARTS X(descriptors) X(reading) X(opening) X(piping) X(lists) X(namespaces) X(mounts) X(running) X(epolls) X(futexes) X(signals) X(forks) X(clocks) X(terminals) X(port) \
	X(attributes) X(memory) X(tracing) X(users) X(classes) X(counters) X(asking) X(odds) X(tables) X(exceptions) X(processor) X(screens)
#define X(n) void n(void);
PARTS
#undef X
#define X(n) { #n, n },
static const struct { const char *name; void (*f)(void); } part[] = { PARTS };

__attribute__((used)) void start(void)
{
	u64 k;
	i64 n, r, bad = 0;
	if (sys(getpid) != 1) { s("wide: not process 1, nothing done"); end(); done(2); }
	sys(mkdir, "/dev", 0755); sys(mkdir, "/proc", 0755); sys(mkdir, "/sys", 0755); sys(mkdir, "/tmp", 01777); sys(mkdir, "/disk", 0755);
	n = sys(mount, "devtmpfs", "/dev", "devtmpfs", 0, 0);
	nap(1500);                                                             /* what the kernel had still to print is out */
	sys(syslog, 8, 0, 1);
	s("wide: begins, process 1"); end();
	for (k = 1; k < 9; k++) {                                              /* a kernel that has its disk in modules: they lie in the archive, in order */
		char m[16] = "/mod/0.ko";
		m[5] += k;
		if ((r = file(m, RDONLY)) < 0) break;
		if ((bad = sys(finit_module, r, "", 0))) tell("wide: a module refused", L(k), bad);
		shut(r);
	}
	bad = 0;
	if (k > 1) UNTIL((r = file("/dev/vda", RDONLY)) >= 0, 3000), shut(r);
	tell("wide: /dev, /proc, /sys, /tmp, the disk", n, sys(mount, "proc", "/proc", "proc", 0, 0), sys(mount, "sysfs", "/sys", "sysfs", 0, 0),
	     sys(mount, "tmpfs", "/tmp", "tmpfs", 0, "size=16m"), sys(mount, "/dev/vda", "/disk", "ext2", 0, 0));
	for (k = 0; k < LEN(part); k++) {
		i32 st = 0;
		i64 got = 0, p, in_time;
		s("wide: part "); s(part[k].name); end();
		p = child(part[k].f);
		in_time = p > 0 && UNTIL((got = sys(wait4, p, &st, 0x40000001, 0)) != 0, 60000);
		if (p > 0 && !in_time) { sys(kill, p, KILL); sys(wait4, p, &st, 0x40000000, 0); }
		while (sys(wait4, -1, 0, 0x40000001, 0) > 0) ;                 /* who was left to process 1 */
		s("wide: part "); s(part[k].name);
		if (p < 0) s(" not started, "), num(p); else if (!in_time) s(": NOT THROUGH in its time, ended"); else if (st) s(": ENDED BADLY, "), how(st); else s(": through");
		end();
		n = sys(syslog, 4, text, sizeof text - 1);                     /* read and cleared: each part's own */
		text[n > 0 ? n : 0] = 0;
		n = times("WARNING: ") + times("BUG: ") + times("Oops: ") + times("INFO: rcu") + times("INFO: task");
		if (n) tell("wide: THE KERNEL COMPLAINS OF ITSELF", n);
		bad += n;
	}
	tell("wide: the kernel's complaints of itself in its log", bad);
	tell("wide: the disk given back", (sys(sync), sys(umount2, "/disk", 0)));
	s("wide: ends"); end();
	r = sys(reboot, 0xfee1dead, 672274793, 0xcdef0123);
	tell("wide: halt refused", r);
	done(1);
}
__asm__(".globl _start\n_start: xor %ebp, %ebp\n\tand $-16, %rsp\n\tcall start\n");
