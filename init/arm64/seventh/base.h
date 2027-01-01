/* What the seventh process 1 needs of Linux without a libc, on arm64 and on x86-64: the numbers are those of the manual pages (section 2) and of each machine's table of calls. Ours. */
typedef unsigned long u64; typedef unsigned int u32; typedef unsigned short u16; typedef unsigned char u8;
#ifdef __x86_64__
enum { N_read = 0, N_write = 1, N_close = 3, N_mmap = 9, N_nanosleep = 35, N_getpid = 39, N_recvfrom = 45, N_socketpair = 53, N_setsockopt = 54, N_clone = 56, N_wait4 = 61, N_kill = 62, N_syslog = 103, N_setgroups = 116, N_setresuid = 117, N_setresgid = 119, N_capset = 126,
  N_mount = 165, N_reboot = 169, N_sched_setaffinity = 203, N_clock_gettime = 228, N_exit_group = 231, N_openat = 257, N_mkdirat = 258, N_dup3 = 292, N_prlimit64 = 302, N_bpf = 321, N_ppoll = 271 };
static inline long call6(long n, long a, long b, long c, long d, long e, long f) {
  register long r10 asm("r10") = d, r8 asm("r8") = e, r9 asm("r9") = f; long r;
  asm volatile("syscall" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8), "r"(r9) : "rcx", "r11", "memory", "cc"); return r;
}
asm(".globl _start\n_start: xor %ebp, %ebp\n mov %rsp, %rdi\n and $-16, %rsp\n call start\n");
#else
enum { N_dup3 = 24, N_mkdirat = 34, N_mount = 40, N_openat = 56, N_close = 57, N_read = 63, N_write = 64, N_capset = 91, N_exit_group = 94, N_nanosleep = 101, N_clock_gettime = 113, N_syslog = 116, N_sched_setaffinity = 122, N_kill = 129, N_reboot = 142, N_setresuid = 147, N_setresgid = 149,
  N_setgroups = 159, N_getpid = 172, N_socketpair = 199, N_recvfrom = 207, N_setsockopt = 208, N_clone = 220, N_mmap = 222, N_wait4 = 260, N_prlimit64 = 261, N_bpf = 280, N_ppoll = 73 };
static inline long call6(long n, long a, long b, long c, long d, long e, long f) {
  register long x8 asm("x8") = n, x0 asm("x0") = a, x1 asm("x1") = b, x2 asm("x2") = c, x3 asm("x3") = d, x4 asm("x4") = e, x5 asm("x5") = f;
  asm volatile("svc 0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4), "r"(x5) : "memory", "cc"); return x0;
}
asm(".globl _start\n_start: mov x29, #0\n mov x30, #0\n mov x0, sp\n bl start\n");
#endif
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
/* one line at a time */
static char line[1200]; static int at;
static void put(char c) { if (at < 1100) line[at++] = c; }
static void s(const char *p) { while (*p) put(*p++); }
static void end(void) { line[at++] = '\n'; sys(write, 1, line, at); at = 0; }
static void hex(u64 v) { int i = 60; s("0x"); while (i > 0 && !(v >> i)) i -= 4; for (; i >= 0; i -= 4) put("0123456789abcdef"[v >> i & 15]); }
static void num(long v) { char b[24]; int n = 0; u64 u = v; if (v < 0) { put('-'); u = -u; } do b[n++] = '0' + u % 10; while (u /= 10); while (n) put(b[--n]); }
static void told_(const char *w, int n, const long *a) { s(w); put(':'); for (int i = 0; i < n; i++) { put(' '); num(a[i]); } end(); }
#define tell(w, ...) ({ long a_[] = { __VA_ARGS__ }; told_(w, sizeof a_ / sizeof *a_, a_); })
static void nap(long n) { long t[2] = { n / 1000, n % 1000 * 1000000 }; sys(nanosleep, t, 0); }
static long now_ms(void) { long t[2]; sys(clock_gettime, 1, t); return t[0] * 1000 + t[1] / 1000000; }
#define UNTIL(c, n) ({ long t_ = now_ms() + (n); int c_; while (!(c_ = !!(c)) && now_ms() < t_) nap(5); c_; })
static long file(const char *p, int how) { return sys(openat, -100, p, how, 0644); }
static long say(const char *p, const char *w) { long f = file(p, 1), n; if (f < 0) return f; n = sys(write, f, w, length(w)); sys(close, f); return n; }
static char text[1 << 16];
static long read_all(const char *p) { long f = file(p, 0), n = 0, k; if (f < 0) return f; while (n < L(sizeof text) - 1 && (k = sys(read, f, text + n, sizeof text - 1 - n)) > 0) n += k; sys(close, f); text[n] = 0; return n; }
static long times(const char *w) { long k = 0; u64 n = length(w); for (char *p = text; *p; p++) k += *p == *w && same(p, w, n); return k; }
static void *map(u64 size, int prot) { return (void *)sys(mmap, 0, size, prot, 0x22, -1, 0); }
static long child(void (*f)(void)) { long p = sys(clone, 17, 0, 0, 0, 0); if (!p) { f(); sys(exit_group, 0); for (;;) ; } return p; }
static void how(long st) { if (st & 0x7f) s("ended by signal "), num(st & 0x7f); else s("ended itself, "), num(st >> 8 & 255); }
