/* What process 1 needs of Linux on x86-64, without a libc and without a header: the numbers are those of the manual pages (section 2). Ours. */
typedef unsigned long u64; typedef unsigned int u32; typedef unsigned short u16; typedef unsigned char u8;
enum { N_fcntl = 72, N_unshare = 272, N_splice = 275, N_ppoll = 271, N_timerfd_create = 283, N_timerfd_settime = 286, N_timerfd_gettime = 287, N_set_robust_list = 273, N_getitimer = 36, N_setitimer = 38, N_timer_gettime = 224, N_timer_getoverrun = 225, N_clock_settime = 227,
  N_clock_getres = 229, N_clock_nanosleep = 230, N_sched_setscheduler = 144, N_rt_sigtimedwait = 128, N_socket = 41, N_socketpair = 53, N_bind = 49, N_listen = 50, N_accept = 43, N_connect = 42, N_getsockname = 51, N_getpeername = 52, N_sendto = 44,
  N_recvfrom = 45, N_setsockopt = 54, N_getsockopt = 55, N_shutdown = 48, N_sendmsg = 46, N_recvmsg = 47, N_dup = 32, N_waitid = 247, N_futex_waitv = 449, N_futex_wait = 455, N_futex_requeue = 456, N_eventfd2 = 290, N_epoll_create1 = 291, N_epoll_ctl = 233, N_epoll_pwait = 281, N_ioctl = 16, N_mkdirat = 258, N_unlinkat = 263, N_mount = 165, N_ftruncate = 77, N_openat = 257, N_close = 3, N_pipe2 = 293, N_read = 0,
  N_write = 1, N_personality = 135, N_exit = 60, N_exit_group = 231, N_futex = 202, N_nanosleep = 35, N_timer_create = 222, N_timer_settime = 223, N_timer_delete = 226, N_clock_gettime = 228, N_syslog = 103, N_ptrace = 101,
  N_sched_setaffinity = 203, N_sched_getaffinity = 204, N_sched_yield = 24, N_kill = 62, N_tkill = 200, N_tgkill = 234, N_sigaltstack = 131, N_rt_sigaction = 13, N_rt_sigprocmask = 14, N_rt_sigreturn = 15,
  N_reboot = 169, N_setpgid = 109, N_setsid = 112, N_uname = 63, N_setrlimit = 160, N_prctl = 157, N_getcpu = 309, N_getpid = 39, N_getppid = 110, N_gettid = 186, N_munmap = 11, N_clone = 56, N_execve = 59,
  N_mmap = 9, N_mprotect = 10, N_madvise = 28, N_perf_event_open = 298, N_wait4 = 61, N_seccomp = 317, N_memfd_create = 319, N_bpf = 321, N_membarrier = 324, N_pkey_mprotect = 329, N_pkey_alloc = 330,
  N_clone3 = 435, N_futex_wake = 454 };
enum { N_mknodat = 259, N_getdents64 = 217, N_lseek = 8, N_pread64 = 17, N_readlinkat = 267, N_faccessat = 269, N_sync = 162, N_fsync = 74, N_sendfile = 40, N_vmsplice = 278, N_tee = 276, N_accept4 = 288, N_recvmmsg = 299, N_setns = 308, N_sendmmsg = 307, N_pidfd_getfd = 438, N_setuid = 105, N_finit_module = 313, N_keyctl = 250, N_add_key = 248, N_request_key = 249, N_io_setup = 206, N_writev = 20, N_readv = 19, N_pwrite64 = 18, N_umount2 = 166, N_setgid = 106, N_pidfd_open = 434, N_chdir = 80, N_symlinkat = 266 };
static inline long call6(long n, long a, long b, long c, long d, long e, long f) {
  register long r10 asm("r10") = d, r8 asm("r8") = e, r9 asm("r9") = f; long r;
  asm volatile("syscall" : "=a"(r) : "0"(n), "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8), "r"(r9) : "rcx", "r11", "memory", "cc");
  return r;
}
#define L(x) ((long)(x))
#define PICK(a0, a, b, c, d, e, f, name, ...) name
#define C_0(n) call6(N_##n, 0, 0, 0, 0, 0, 0)
#define C_1(n, a) call6(N_##n, L(a), 0, 0, 0, 0, 0)
#define C_2(n, a, b) call6(N_##n, L(a), L(b), 0, 0, 0, 0)
#define C_3(n, a, b, c) call6(N_##n, L(a), L(b), L(c), 0, 0, 0)
#define C_4(n, a, b, c, d) call6(N_##n, L(a), L(b), L(c), L(d), 0, 0)
#define C_5(n, a, b, c, d, e) call6(N_##n, L(a), L(b), L(c), L(d), L(e), 0)
#define C_6(n, a, b, c, d, e, f) call6(N_##n, L(a), L(b), L(c), L(d), L(e), L(f))
/* sys(name, arguments...) */
#define sys(...) PICK(__VA_ARGS__, C_6, C_5, C_4, C_3, C_2, C_1, C_0)(__VA_ARGS__)

__attribute__((used, weak)) void *memset(void *p, int v, u64 n) { volatile u8 *b = p; while (n--) *b++ = v; return p; }
__attribute__((used, weak)) void *memcpy(void *p, const void *q, u64 n) { volatile u8 *b = p; const u8 *c = q; while (n--) *b++ = *c++; return p; }
static int same(const void *p, const void *q, u64 n) { const u8 *a = p, *b = q; while (n--) if (*a++ != *b++) return 0; return 1; }
static u64 length(const char *p) { u64 n = 0; while (p[n]) n++; return n; }

/* one line at a time, by the first thread of a process alone */
extern char line[4096]; extern int at, silent;                    /* silent: what is told goes nowhere */
static void put(char c) { if (at < 4000) line[at++] = c; }
static void s(const char *p) { while (*p) put(*p++); }
static void end(void) { line[at++] = '\n'; if (!silent) sys(write, 1, line, at); at = 0; }
static void hex(u64 v) { int i = 60; s("0x"); while (i > 0 && !(v >> i)) i -= 4; for (; i >= 0; i -= 4) put("0123456789abcdef"[v >> i & 15]); }
static void num(long v) { char b[24]; int n = 0; u64 u = v; if (v < 0) { put('-'); u = -u; } do b[n++] = '0' + u % 10; while (u /= 10); while (n) put(b[--n]); }
/* tell("words", a, b, ...): the words, then each number */
static void told_(const char *w, int n, const long *a) { s(w); put(':'); for (int i = 0; i < n; i++) { put(' '); num(a[i]); } end(); }
#define tell(w, ...) ({ long a_[] = { __VA_ARGS__ }; told_(w, sizeof a_ / sizeof *a_, a_); })

typedef struct { long sec, nsec; } ts_t;
static ts_t ms(long n) { ts_t t = { n / 1000, n % 1000 * 1000000 }; return t; }
static void nap(long n) { ts_t t = ms(n), left; while (sys(nanosleep, &t, &left) == -4) t = left; }
static long now_ms(void) { ts_t t; sys(clock_gettime, 1, &t); return t.sec * 1000 + t.nsec / 1000000; }
#define UNTIL(c, n) ({ long t_ = now_ms() + (n); int c_; while (!(c_ = !!(c)) && now_ms() < t_) nap(5); c_; })

enum { ILL = 4, TRAP = 5, ABRT = 6, BUS = 7, FPE = 8, KILL = 9, USR1 = 10, SEGV = 11, USR2 = 12, ALRM = 14, TERM = 15, CHLD = 17, CONT = 18, STOP = 19, SIGSYS_ = 31 };
typedef struct { int signo, err, code, pad; union { u64 addr; struct { int pid, uid; long value; }; struct { u64 a; short lsb; }; }; u64 rest[12]; } info_t;
struct act { void *f; u64 flags; void *restorer; u64 mask; };
enum { SIGINFO = 4, ONSTACK = 0x08000000, NODEFER = 0x40000000 };
asm(".text\nback_: mov $15, %eax\n syscall\n"); extern void back_(void) __asm__("back_");
static long on(int sig, void *h, u64 flags) { struct act a = { h, flags | 0x04000000, back_, 0 }; return sys(rt_sigaction, sig, &a, 0, 8); }
static long mask(int how, u64 m) { return sys(rt_sigprocmask, how, &m, 0, 8); }
static long me(int sig) { return sys(tgkill, sys(getpid), sys(gettid), sig); }

static long file(const char *p, int how) { return sys(openat, -100, p, how, 0644); }
static long say(const char *p, const char *w) { long f = file(p, 1), n; if (f < 0) return f; n = sys(write, f, w, length(w)); sys(close, f); return n; }
static char text[1 << 16];
static long read_all(const char *p) { long f = file(p, 0), n = 0, k; if (f < 0) return f; while (n < L(sizeof text) - 1 && (k = sys(read, f, text + n, sizeof text - 1 - n)) > 0) n += k; sys(close, f); text[n] = 0; return n; }
/* how often W stands in TEXT */
static long times(const char *w) { long k = 0; u64 n = length(w); for (char *p = text; *p; p++) k += *p == *w && same(p, w, n); return k; }
static void *map(u64 size, int prot) { return (void *)sys(mmap, 0, size, prot, 0x22, -1, 0); }

static long child(void (*f)(void)) { long p = sys(clone, CHLD, 0, 0, 0, 0); if (!p) { f(); sys(exit_group, 0); for (;;) ; } return p; }
/* the state a child has come to, or -999 after three seconds */
static long state(long p, int how) { int w = 0; long k = 0; UNTIL((k = sys(wait4, p, &w, how | 1, 0)) != 0, 3000); return k == p ? w : k ? k : -999; }
static void how(long st) {
  if (st < 0) s("none, "), num(st); else if (st == 0xffff) s("goes on"); else if ((st & 0xff) == 0x7f) { s("stopped by "); num(st >> 8 & 255); if (st >> 16) s(", event "), num(st >> 16); }
  else if (st & 0x7f) { s("ended by signal "); num(st & 0x7f); if (st & 0x80) s(", core"); } else s("ended itself, "), num(st >> 8 & 255);
}
static void end_of(const char *w, long st) { s(w); s(": "); how(st); end(); }
