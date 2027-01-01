/* What a program needs without a libc on arm64, and how a part of the test says what it saw. Ours, written from the manual pages of section 2 and 7. */
#include <asm/unistd.h>
#include <asm/signal.h>
#include <asm/siginfo.h>
#include <asm/sigcontext.h>
#include <asm/ucontext.h>
#include <asm/ptrace.h>
#include <linux/elf.h>
#include <linux/eventpoll.h>
#include <linux/futex.h>
#include <linux/ptrace.h>
#include <linux/sched.h>
#include <linux/time.h>
#include <linux/auxvec.h>
#include <linux/prctl.h>
#include <asm/hwcap.h>
typedef unsigned long u64;
typedef unsigned int u32;
typedef unsigned char u8;
typedef struct __kernel_timespec ts_t;
#ifndef SS_ONSTACK
#define SS_ONSTACK 1
#define SS_DISABLE 2
#endif

static inline long call6(long n, long a, long b, long c, long d, long e, long f) {
  register long x8 asm("x8") = n, x0 asm("x0") = a, x1 asm("x1") = b, x2 asm("x2") = c, x3 asm("x3") = d, x4 asm("x4") = e, x5 asm("x5") = f;
  asm volatile("svc 0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4), "r"(x5) : "memory", "cc");
  return x0;
}
#define C0(n) call6(__NR_##n, 0, 0, 0, 0, 0, 0)
#define C1(n, a) call6(__NR_##n, (long)(a), 0, 0, 0, 0, 0)
#define C2(n, a, b) call6(__NR_##n, (long)(a), (long)(b), 0, 0, 0, 0)
#define C3(n, a, b, c) call6(__NR_##n, (long)(a), (long)(b), (long)(c), 0, 0, 0)
#define C4(n, a, b, c, d) call6(__NR_##n, (long)(a), (long)(b), (long)(c), (long)(d), 0, 0)
#define C5(n, a, b, c, d, e) call6(__NR_##n, (long)(a), (long)(b), (long)(c), (long)(d), (long)(e), 0)
#define C6(n, a, b, c, d, e, f) call6(__NR_##n, (long)(a), (long)(b), (long)(c), (long)(d), (long)(e), (long)(f))

__attribute__((used, weak)) void *memset(void *p, int v, u64 n) { volatile u8 *b = p; while (n--) *b++ = v; return p; }
__attribute__((used, weak)) void *memcpy(void *p, const void *q, u64 n) { volatile u8 *b = p; const u8 *c = q; while (n--) *b++ = *c++; return p; }

/* one line at a time, by the first thread of a process alone */
static char line[1024]; static int at;
static void put(char c) { if (at < 1000) line[at++] = c; }
static void s(const char *p) { while (*p) put(*p++); }
static void end(void) { line[at++] = '\n'; C3(write, 1, line, at); at = 0; }
static void hex(u64 v) { int i = 60; s("0x"); while (i > 0 && !(v >> i)) i -= 4; for (; i >= 0; i -= 4) put("0123456789abcdef"[v >> i & 15]); }
static void num(long v) { char b[24]; int n = 0; u64 u = v; if (v < 0) { put('-'); u = -u; } do b[n++] = '0' + u % 10; while (u /= 10); while (n) put(b[--n]); }
/* tell("words", N, a, b, ..): the words, then N numbers */
static void tell(const char *w, int n, ...) {
  __builtin_va_list a; __builtin_va_start(a, n); s(w); put(':'); while (n--) { put(' '); num(__builtin_va_arg(a, long)); } __builtin_va_end(a); end();
}
#define L(x) ((long)(x))

static ts_t ms(long n) { ts_t t = { n / 1000, n % 1000 * 1000000 }; return t; }
static void nap(long n) { ts_t t = ms(n), left; while (C2(nanosleep, &t, &left) == -4) t = left; }
static long now_ms(void) { ts_t t; C2(clock_gettime, 1, &t); return t.tv_sec * 1000 + t.tv_nsec / 1000000; }
/* until C or the time N ms is over; its value: whether C came */
#define UNTIL(c, n) ({ long t_ = now_ms() + (n); int c_; while (!(c_ = !!(c)) && now_ms() < t_) nap(5); c_; })

#define MASK(n) (1UL << ((n) - 1))
struct act { void *handler; u64 flags; void *restorer; u64 mask; };
static long on(int sig, void *h, u64 flags, u64 mask) { struct act a = { h, flags, 0, mask }; return C4(rt_sigaction, sig, &a, 0, 8); }
static long mask(int how, u64 m, u64 *old) { return C4(rt_sigprocmask, how, &m, old, 8); }
/* a signal to this very thread, no other */
static long me(int sig) { return C3(tgkill, C0(getpid), C0(gettid), sig); }

/* a thread: F(ARG) on a stack of its own; its number goes to 0 when it is gone */
typedef void job(void *);
struct thread { int id; long made; u8 stack[16384] __attribute__((aligned(16))); };
long begin_thread(u64 flags, void *stack, int *parent, void *tls, int *child);
asm(".text\n.weak begin_thread\nbegin_thread: mov x8, #220\n svc 0\n cbz x0, 1f\n ret\n1: mov x29, #0\n mov x30, #0\n ldp x1, x0, [sp], #16\n blr x1\n mov x8, #93\n mov x0, #0\n svc 0\n brk #0x77\n");
_Static_assert(__NR_clone == 220 && __NR_exit == 93, "the two numbers in begin_thread");
static long start_thread(struct thread *t, job *f, void *arg) {
  u64 *top = (u64 *)(t->stack + sizeof t->stack) - 2;
  top[0] = (u64)f; top[1] = (u64)arg;
  t->id = -1;
  return t->made = begin_thread(CLONE_VM | CLONE_FS | CLONE_FILES | CLONE_SIGHAND | CLONE_THREAD | CLONE_SYSVSEM | CLONE_PARENT_SETTID | CLONE_CHILD_CLEARTID, top, &t->id, 0, &t->id);
}
static int gone(struct thread *t) { return t->made > 0 && UNTIL(!__atomic_load_n(&t->id, __ATOMIC_ACQUIRE), 2000); }

void undefined(void), breaks(void), memory(void), stacks(void), copies(void), clocks(void), states(void), settings(void), filters(void);
void registers(void), steps(void), marks(void), programs(void), files(void);
extern long *start_sp;                 /* the stack as the kernel gave it: argc, argv, environment, auxv */
extern const char *again_at, *a32_at;  /* the two other programs */
static u64 aux(u64 tag) { u64 *p = (u64 *)start_sp + 1; while (*p++) ; while (*p++) ; for (; *p; p += 2) if (*p == tag) return p[1]; return 0; }
