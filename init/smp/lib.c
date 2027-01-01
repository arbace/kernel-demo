/* The library of init/smp. Ours. */
#include "smp.h"
int cpus, W, go_; struct w who[MOST]; static int came_[2], turn_;
void there(void) { u64 m = 0; long r = sys(sched_getaffinity, 0, 8, &m); cpus = 0; for (u64 x = m; r > 0 && x; x &= x - 1) cpus++; if (cpus < 1) cpus = 1; W = cpus < 2 ? 2 : cpus > MOST ? MOST : cpus; }
long pin(int c) { u64 m = c < 0 ? ~0UL : 1UL << c; return sys(sched_setaffinity, 0, 8, &m); }
int here(void) { u32 c = -1; sys(getcpu, &c, 0, 0); return c; }
/* a thread that shares all but its stack; the kernel puts 0 into *LIVE and wakes who waits there when it is gone */
__attribute__((naked)) static long clone_(u64 flags, void *stack, void (*f)(void *), void *a, int *live) {
  asm("push %r12\n push %r13\n mov %rdx, %r12\n mov %rcx, %r13\n mov %r8, %r10\n mov $56, %eax\n xor %edx, %edx\n xor %r8d, %r8d\n syscall\n test %rax, %rax\n jnz 1f\n"
      " xor %ebp, %ebp\n mov %r13, %rdi\n call *%r12\n mov $60, %eax\n xor %edi, %edi\n syscall\n1: pop %r13\n pop %r12\n ret");
}
static void run_(void *a) { struct w *w = a; if (w->cpu >= 0) pin(w->cpu); w->pid = sys(gettid); ADD(&go_, 1); while (GET(&go_) < W) sys(sched_yield); w->f(w); }
void begin(void (*f)(struct w *), int pinned) {
  PUT(&go_, 0); came_[0] = came_[1] = 0;
  for (int i = 0; i < W; i++) { struct w *w = who + i; char *k = map(1 << 16, 3); memset(w, 0, sizeof *w); w->live = 1; w->me = i; w->cpu = pinned ? i % cpus : -1; w->f = f; w->stack = k; long r = clone_(0x250f00, k + (1 << 16) - 16, run_, w, &w->live); if (r < 0) tell("a thread refused", r); }
}
void joined(void) { for (int i = 0; i < W; i++) { int v; while ((v = GET(&who[i].live))) futex(&who[i].live, 0, v, 0); sys(munmap, who[i].stack, 1 << 16); } }
void all(void (*f)(struct w *)) { begin(f, 1); joined(); }
void meet(int *p) { int turn = GET(p + 1); if (ADD(p, 1) == W) { PUT(p, 0); ADD(p + 1, 1); futex(p + 1, 1, MOST); } else while (GET(p + 1) == turn) futex(p + 1, 0, turn, 0); }      /* (two words: how many came, which meeting) */
long total(int k) { long n = 0; for (int i = 0; i < W; i++) n += who[i].r[k]; return n; }
void each(const char *t, int k) { for (int i = 0; i < W; i++) { s("cpu "); num(who[i].cpu); s(": "); s(t); s(": "); num(who[i].r[k]); end(); } }
/* the lock of futex(2)'s page: 0 free, 1 held, 2 held and somebody waits */
void lock(u32 *l) { u32 c = 0; if (__atomic_compare_exchange_n(l, &c, 1, 0, __ATOMIC_ACQUIRE, __ATOMIC_ACQUIRE)) return; if (c != 2) c = SWAP(l, 2); while (c) { futex(l, 0, 2, 0); c = SWAP(l, 2); } }
void unlock(u32 *l) { if (__atomic_fetch_sub(l, 1, __ATOMIC_RELEASE) != 1) { PUT(l, 0); futex(l, 1, 1); } }
