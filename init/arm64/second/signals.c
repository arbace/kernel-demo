/* Signals a process sends to itself, and faults it catches: sigaction(2), sigprocmask(2), sigpending(2), sigtimedwait(2), sigqueue(3), sigaltstack(2), sigsuspend(2), signal(7). */
#include "parts.h"

static volatile int count, last_code, last_value, own_pid, on_stack, depth, deepest;
static volatile u64 fault_at, again;
static u8 other[16384] __attribute__((aligned(16)));

static void plain(int sig) { count += sig == SIGUSR1 ? 1 : 100; }
static void told(int sig, siginfo_t *i, void *c) { count++; last_code = i->si_code; last_value = i->si_value.sival_int; own_pid = i->si_pid == C0(getpid); }
static int way[2];
static void writes(int sig) { count++; C3(write, way[1], "x", 1); }
static void only(int sig) { count++; }
static void where(int sig) {
  u8 here; stack_t st; C2(sigaltstack, 0, &st);
  on_stack = (&here >= other && &here < other + sizeof other) * 10 + (st.ss_flags == SS_ONSTACK);
}
static void nests(int sig) { if (++depth > deepest) deepest = depth; if (++count < 3) me(sig); depth--; }

/* the mask of what waits, but for the signals below 34 as they are and the first one above */
static u64 waiting(void) { u64 p = 0; C2(rt_sigpending, &p, 8); return p; }

void signals(void) {
  u64 old, all = MASK(SIGUSR1) | MASK(SIGUSR2) | MASK(34) | MASK(35);
  siginfo_t i; ts_t t = ms(50), none = ms(0);

  on(SIGUSR1, plain, 0, 0); on(SIGUSR2, plain, 0, 0);
  long a = me(SIGUSR1), b = me(SIGUSR2); tell("two signals caught", 3, a, b, L(count));
  tell("actions refused: SIGKILL, SIGSTOP, 65, a mask of 4 bytes", 4, on(SIGKILL, plain, 0, 0), on(SIGSTOP, plain, 0, 0), on(65, plain, 0, 0), C4(rt_sigaction, SIGUSR1, 0, 0, 4));
  { struct act o = { 0 }; C4(rt_sigaction, SIGUSR1, 0, &o, 8); tell("the action read back", 2, L(o.handler == plain), L(o.flags & ~0x04000000UL)); }

  count = 0; on(SIGUSR1, told, SA_SIGINFO, 0);
  C2(kill, C0(getpid), SIGUSR1); tell("SA_SIGINFO by kill: caught, code, own process", 3, L(count), L(last_code), L(own_pid));
  me(SIGUSR1); tell("by tgkill", 3, L(count), L(last_code), L(own_pid));
  memset(&i, 0, sizeof i); i.si_code = SI_QUEUE; i.si_pid = C0(getpid); i.si_value.sival_int = 77;
  a = C3(rt_sigqueueinfo, C0(getpid), SIGUSR1, &i); tell("by sigqueue: result, caught, code, value", 4, a, L(count), L(last_code), L(last_value));
  i.si_value.sival_int = 78; a = C4(rt_tgsigqueueinfo, C0(getpid), C0(gettid), SIGUSR1, &i); tell("to the thread", 4, a, L(count), L(last_code), L(last_value));

  /* held back: a standard signal waits once, a real-time one as often as sent; the lowest number comes first */
  mask(SIG_BLOCK, all, &old); tell("the mask before", 1, L(old));
  count = 0;
  for (int n = 1; n <= 3; n++) { i.si_value.sival_int = n; C3(rt_sigqueueinfo, C0(getpid), 35, &i); C3(rt_sigqueueinfo, C0(getpid), 34, &i); C2(kill, C0(getpid), SIGUSR1); }
  me(SIGUSR2); s("held back: caught "); num(count); s(", waiting "); hex(waiting()); end();
  s("taken by sigtimedwait:");
  for (int n = 0; n < 20; n++) { memset(&i, 0, sizeof i); a = C4(rt_sigtimedwait, &all, &i, &t, 8); put(' '); num(a); if (a < 0) break; if (a >= 34) { put('/'); num(i.si_value.sival_int); } }
  s(", waiting "); hex(waiting()); end();
  a = now_ms(); t = ms(120); b = C4(rt_sigtimedwait, &all, 0, &t, 8); a = now_ms() - a; tell("nothing for 120 ms: result, not too early, not much too late", 3, b, L(a >= 119), L(a < 2000));
  tell("no time at all", 1, C4(rt_sigtimedwait, &all, 0, &none, 8));
  me(SIGUSR1); { u64 m = 0; a = C2(rt_sigsuspend, &m, 8); } tell("sigsuspend: result, caught, waiting", 3, a, L(count), L(waiting()));
  me(SIGUSR2); on(SIGUSR2, (void *)1, 0, 0); tell("one ignored while it waits", 1, L(waiting()));
  mask(SIG_SETMASK, 0, &old); s("the mask, now taken away "); hex(old); end();

  /* a read that a signal breaks into */
  C2(pipe2, way, 0); char c;
  struct __kernel_old_itimerval one = { { 0, 0 }, { 0, 40000 } };
  count = 0; on(SIGALRM, only, 0, 0); C3(setitimer, 0, &one, 0); a = C3(read, way[0], &c, 1); tell("a read broken off: result, caught", 2, a, L(count));
  count = 0; on(SIGALRM, writes, SA_RESTART, 0); C3(setitimer, 0, &one, 0); a = C3(read, way[0], &c, 1); tell("with SA_RESTART", 2, a, L(count));
  count = 0; on(SIGALRM, only, SA_RESTART, 0); C3(setitimer, 0, &one, 0); { ts_t r = ms(90), left = ms(0); a = C2(nanosleep, &r, &left); tell("a sleep broken off: result, caught, time left", 3, a, L(count), L(left.tv_sec > 0 || left.tv_nsec > 0)); }

  /* another stack, and an action's other flags */
  stack_t st = { other, 0, sizeof other }, got; a = C2(sigaltstack, &st, 0);
  on(SIGUSR1, where, SA_ONSTACK, 0); me(SIGUSR1); tell("SA_ONSTACK: result, there and said so", 2, a, L(on_stack));
  on(SIGUSR1, where, 0, 0); me(SIGUSR1); tell("without it", 1, L(on_stack));
  st.ss_size = 100; a = C2(sigaltstack, &st, 0); C2(sigaltstack, 0, &got); tell("a stack too small, the old one kept", 2, a, L(got.ss_size));
  st.ss_flags = SS_DISABLE; C2(sigaltstack, &st, 0); C2(sigaltstack, 0, &got); tell("taken away", 1, L(got.ss_flags));
  count = 0; on(SIGUSR1, nests, SA_NODEFER, 0); me(SIGUSR1); tell("SA_NODEFER: caught, deepest", 2, L(count), L(deepest));
  count = deepest = 0; on(SIGUSR1, nests, 0, 0); me(SIGUSR1); tell("without it", 3, L(count), L(deepest), L(waiting()));
  on(SIGUSR1, plain, SA_RESETHAND, 0); me(SIGUSR1); { struct act o; C4(rt_sigaction, SIGUSR1, 0, &o, 8); tell("SA_RESETHAND: the action after", 1, L(o.handler)); }

  /* a file that reads signals */
  mask(SIG_BLOCK, all, 0); u64 m = MASK(SIGUSR1) | MASK(34); int f = C4(signalfd4, -1, &m, 8, 04000);
  u32 r[32]; a = C3(read, f, r, 128); i.si_value.sival_int = 5; C3(rt_sigqueueinfo, C0(getpid), 34, &i); me(SIGUSR1);
  b = C3(read, f, r, 128); tell("signalfd: empty, a record, its signal", 3, a, b, L(r[0])); b = C3(read, f, r, 128); tell("the next: a record, its signal, its value", 3, b, L(r[0]), L(r[11]));
  C1(close, f); mask(SIG_SETMASK, 0, 0);
}

/* what the processor makes of a wrong instruction: signal, code, address, and the program goes on at `again` */
static volatile int sig_seen, code_seen;
static void fell(int sig, siginfo_t *i, void *c) {
  struct ucontext *u = c; sig_seen = sig; code_seen = i->si_code; fault_at = (u64)i->si_addr; count++;
  if (!again) C1(exit_group, 99);
  u->uc_mcontext.pc = again; again = 0;
}
#define TRY(text, ...) do { sig_seen = code_seen = fault_at = 0; asm volatile("adr x9, 1f\n\tstr x9, %0\n\t" text "\n1:" : "=Q"(again) : __VA_ARGS__ : "x9", "x10", "memory"); } while (0)
static void fault(const char *w, u64 want) { s(w); s(": signal "); num(sig_seen); s(", code "); num(code_seen); s(want == fault_at ? ", the address right" : ", another address"); end(); }

void faults(void) {
  static const int one = 1; u8 *page;
  int all[] = { SIGSEGV, SIGILL, SIGTRAP, SIGBUS, SIGFPE };
  for (int k = 0; k < 5; k++) on(all[k], fell, SA_SIGINFO, 0);
  count = 0;
  TRY("str wzr, [%1]", "r"(16UL)); fault("a write to address 16", 16);
  TRY("ldr w10, [%1]", "r"(24UL)); fault("a read of address 24", 24);
  page = (u8 *)C6(mmap, 0, 8192, 1, 0x22, -1, 0);
  TRY("str wzr, [%1]", "r"(page + 8)); fault("a write to a page to read", (u64)page + 8);
  C3(mprotect, page, 4096, 0); TRY("ldr w10, [%1]", "r"(page + 4)); fault("a read of a page closed", (u64)page + 4);
  C3(mprotect, page, 4096, 3); TRY("str %w2, [%1]", "r"(page + 8), "r"(one)); tell("the page open again: signal, value", 2, L(sig_seen), L(*(int *)(page + 8)));
  TRY("br %1", "r"(page)); fault("a jump into data", (u64)page);
  TRY("br %1", "r"(page + 2)); fault("a jump to an odd place", (u64)page + 2);
  TRY("adr x10, .\n\tudf #7", "r"(0)); s("no instruction: signal "); num(sig_seen); s(", code "); num(code_seen); end();
  TRY("brk #0x123", "r"(0)); s("a breakpoint: signal "); num(sig_seen); s(", code "); num(code_seen); end();
  TRY("mrs x10, sctlr_el1", "r"(0)); s("a register of the system's: signal "); num(sig_seen); s(", code "); num(code_seen); end();
  static u8 st[16384]; stack_t o = { st, 0, sizeof st }; C2(sigaltstack, &o, 0); on(SIGBUS, fell, SA_SIGINFO | SA_ONSTACK, 0); sig_seen = code_seen = 0;
  asm volatile("adr x9, 1f\n\tstr x9, %0\n\tmov x10, sp\n\tsub x11, x10, #8\n\tmov sp, x11\n\tldr w12, [sp]\n1:\tmov sp, x10" : "=Q"(again) : : "x9", "x10", "x11", "x12", "memory"); tell("a crooked stack: signal, code", 2, L(sig_seen), L(code_seen));
  on(SIGFPE, plain, 0, 0); count = 0; me(SIGFPE); tell("SIGFPE sent", 1, L(count));
  tell("a call to the system that it doesn't have", 2, call6(9999, 1, 2, 3, 4, 5, 6), call6(-1, 0, 0, 0, 0, 0, 0));
  tell("one with an address that isn't", 2, C2(rt_sigpending, 8, 8), C3(write, 1, 16, 4));
}
