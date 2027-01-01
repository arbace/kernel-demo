/* Signals between processes, and one that follows another step by step: fork(2), wait(2), kill(2), waitid(2), pidfd_open(2), ptrace(2). For process 1 alone: init.c calls these, try.c does not. */
#include "parts.h"

static long child(void (*f)(void)) { long p = C5(clone, SIGCHLD, 0, 0, 0, 0); if (!p) { f(); C1(exit_group, 0); for (;;) ; } return p; }
/* the state a child has come to, or -999 after two seconds */
static long state(long p, int how) { int w = 0; long k = 0; UNTIL((k = C4(wait4, p, &w, how | 1, 0)) != 0, 2000); return k == p ? w : k ? k : -999; }
static void end_of(const char *w, long st) {
  s(w); s(": ");
  if (st < 0) s("none, "), num(st); else if (st == 0xffff) s("goes on"); else if ((st & 0xff) == 0x7f) s("stopped by "), num(st >> 8 & 255), st >> 16 ? s(", event "), num(st >> 16) : (void)0;
  else if (st & 0x7f) s("ended by signal "), num(st & 0x7f), s(st & 0x80 ? ", core" : ""); else s("ended itself, "), num(st >> 8 & 255);
  end();
}
static int *both;                /* a page that parent and child have in common */
#define READY UNTIL(__atomic_load_n(both, __ATOMIC_ACQUIRE), 2000)
static void ready(void) { __atomic_store_n(both, 1, __ATOMIC_RELEASE); }

static volatile int caught, value;
static void takes(int sig, siginfo_t *i, void *c) { caught = sig; value = i->si_value.sival_int; }
static void any(int sig) { caught = sig; }
static void sleeps(void) { ready(); for (;;) nap(1000); }
static void seven(void) { C1(exit_group, 7); }
static void waits(void) { on(SIGUSR1, takes, SA_SIGINFO, 0); mask(SIG_BLOCK, MASK(SIGUSR1), 0); ready(); u64 none = 0; C2(rt_sigsuspend, &none, 8); C1(exit_group, value); }
static void one_sleep(void) { ts_t t = ms(300), left; ready(); long a = now_ms(), k = C2(nanosleep, &t, &left); C1(exit_group, k ? 1 : now_ms() - a < 299 ? 2 : 42); }
static void on_cont(void) { on(SIGCONT, any, 0, 0); ready(); UNTIL(caught, 4000); C1(exit_group, caught); }
static void falls(void) { volatile int *volatile p = (int *)16; *p = 1; }
static void deaf(void) { on(SIGTERM, (void *)1, 0, 0); sleeps(); }
static void holds(void) {
  static struct { struct robust_list l; } n; static struct robust_list_head h; u32 *word = (u32 *)both + 16;
  h.list.next = &n.l; n.l.next = &h.list; h.futex_offset = (long)word - (long)&n.l; C2(set_robust_list, &h, sizeof h); *word = C0(gettid); sleeps();
}
static volatile int chld, chld_code, chld_status;
static void told(int sig, siginfo_t *i, void *c) { chld++; chld_code = i->si_code; chld_status = i->si_status; }

void children(void) {
  long p, a, b; both = (int *)C6(mmap, 0, 4096, 3, 0x21, -1, 0);
  p = child(seven); end_of("a child", state(p, 0)); tell("once more, and none", 2, state(p, 0), C2(kill, p, 0));
  int by[] = { SIGTERM, SIGKILL, SIGUSR2, 40 };
  for (int k = 0; k < 4; k++) { *both = 0; p = child(sleeps); READY; a = C2(kill, p, by[k]); s("signal "); num(by[k]); s(" sent, "); num(a); end_of("", state(p, 0)); }
  *both = 0; p = child(deaf); READY; C2(kill, p, SIGTERM); nap(20); tell("one that ignores SIGTERM", 1, C4(wait4, p, 0, 1, 0)); C2(kill, p, SIGKILL); end_of("SIGKILL", state(p, 0));
  *both = 0; p = child(waits); READY; siginfo_t i; memset(&i, 0, sizeof i); i.si_code = SI_QUEUE; i.si_value.sival_int = 33; a = C3(rt_sigqueueinfo, p, SIGUSR1, &i); tell("a value sent to a child", 1, a); end_of("it", state(p, 0));
  *both = 0; p = child(waits); READY; a = C2(pidfd_open, p, 0); b = C4(pidfd_send_signal, a, SIGUSR1, 0, 0); tell("by its descriptor", 2, L(a >= 0), b); end_of("it", state(p, 0)); tell("gone", 1, C4(pidfd_send_signal, a, 0, 0, 0)); C1(close, a);
  p = child(falls); end_of("a fault nobody catches", state(p, 0));

  *both = 0; p = child(one_sleep); READY; C2(kill, p, SIGSTOP); end_of("SIGSTOP", state(p, 2)); tell("nothing more to say", 1, C4(wait4, p, 0, 3, 0)); C2(kill, p, SIGCONT); end_of("SIGCONT", state(p, 8)); end_of("its sleep to the end", state(p, 0));
  *both = 0; p = child(on_cont); READY; C2(kill, p, SIGTSTP); nap(20); tell("SIGTSTP in a group with no one outside to look after it", 1, C4(wait4, p, 0, 3, 0)); C2(setpgid, p, p); C2(kill, p, SIGTSTP); end_of("SIGTSTP", state(p, 2)); C2(kill, p, SIGCONT); end_of("caught SIGCONT", state(p, 0));
  *both = 0; p = child(sleeps); READY; C2(kill, p, SIGSTOP); state(p, 2); C2(kill, p, SIGTERM); nap(20); tell("SIGTERM to one that stands", 1, C4(wait4, p, 0, 1, 0)); C2(kill, p, SIGCONT); end_of("it goes on", state(p, 0));

  *both = 0; p = child(sleeps); READY; *both = 0; long q = child(sleeps); READY; a = C2(setpgid, p, p); b = C2(setpgid, q, p); tell("a group of two", 3, a, b, C2(kill, -p, SIGINT)); end_of("the first", state(p, 0)); end_of("the second", state(q, 0)); tell("the group now", 1, C2(kill, -p, 0));

  on(SIGCHLD, told, SA_SIGINFO, 0); p = child(seven); a = UNTIL(chld, 2000); tell("SIGCHLD: caught, code, status", 3, a, L(chld_code), L(chld_status)); state(p, 0);
  chld = 0; *both = 0; p = child(sleeps); READY; C2(kill, p, SIGSTOP); a = UNTIL(chld, 2000); tell("for a stop", 3, a, L(chld_code), L(chld_status));
  chld = 0; C2(kill, p, SIGKILL); a = UNTIL(chld, 2000); tell("for an end by a signal", 3, a, L(chld_code), L(chld_status));
  memset(&i, 0, sizeof i); a = C5(waitid, 1, p, &i, 4 | 0x01000000, 0); tell("waitid, only looking: result, code, status", 3, a, L(i.si_code), L(i.si_status)); end_of("and taken", state(p, 0));
  chld = 0; on(SIGCHLD, told, SA_SIGINFO | SA_NOCLDSTOP, 0); *both = 0; p = child(sleeps); READY; C2(kill, p, SIGSTOP); state(p, 2); tell("SA_NOCLDSTOP: told of a stop", 1, L(chld)); C2(kill, p, SIGKILL); state(p, 0);
  on(SIGCHLD, 0, SA_NOCLDWAIT, 0); p = child(seven); tell("SA_NOCLDWAIT: nothing to wait for", 1, state(p, 0)); on(SIGCHLD, 0, 0, 0);

  *both = 0; p = child(holds); READY; C2(kill, p, SIGKILL); state(p, 0); tell("a lock in a common page, its owner killed", 1, L(both[16] == FUTEX_OWNER_DIED));
}

/* a child that lets itself be followed; five instructions of known effect stand at `five` */
void five(void), after_five(void), stands(void);
long five_sum(void);
asm(".text\n.globl five, after_five, stands, five_sum\nfive_sum: mov x0, #1\nfive: add x0, x0, #1\n add x0, x0, #2\n b 1f\n nop\n1: add x0, x0, #4\nafter_five: ret\nstands: brk #9\n ret\n");
static u64 cell = 5;
static void followed(void) {
  C4(ptrace, PTRACE_TRACEME, 0, 0, 0); on(SIGUSR1, any, 0, 0);
  me(SIGSTOP); long sum = five_sum();           /* stepped through */
  me(SIGUSR1); int c1 = caught; caught = 0;     /* taken away by the parent, so never caught */
  me(SIGUSR2);                                  /* the parent makes a SIGUSR1 of it */
  long pid = C0(getppid);                       /* the parent changes what it returns */
  stands();                                     /* the parent moves it over the brk */
  C1(exit_group, sum == 8 && !c1 && caught == SIGUSR1 && pid == 4321 && cell == 6 ? 42 : 1);
}
static struct user_pt_regs regs;
static long get(long p) { struct vec { void *p; u64 n; } v = { &regs, sizeof regs }; return C4(ptrace, PTRACE_GETREGSET, p, NT_PRSTATUS, &v); }
static long put_regs(long p) { struct vec { void *p; u64 n; } v = { &regs, sizeof regs }; return C4(ptrace, PTRACE_SETREGSET, p, NT_PRSTATUS, &v); }
static long go(int how, long p, long sig) { long k = C4(ptrace, how, p, 0, sig); return k ? k : state(p, 0); }

void traced(void) {
  long p = child(followed), a, b, st; u64 v = 0;
  end_of("a child that lets itself be followed", state(p, 0));
  tell("options, wrong ones", 2, C4(ptrace, PTRACE_SETOPTIONS, p, 0, PTRACE_O_TRACESYSGOOD | PTRACE_O_EXITKILL | PTRACE_O_TRACEEXIT), C4(ptrace, PTRACE_SETOPTIONS, p, 0, 1UL << 40));
  a = C4(ptrace, PTRACE_PEEKDATA, p, &cell, &v); b = C4(ptrace, PTRACE_POKEDATA, p, &cell, v + 1); tell("its memory: read, the value, written, an address that isn't", 4, a, L(v), b, C4(ptrace, PTRACE_PEEKDATA, p, 16, &v));
  siginfo_t i; a = C4(ptrace, PTRACE_GETSIGINFO, p, 0, &i); tell("why it stands: result, signal, code", 3, a, L(i.si_signo), L(i.si_code));

  /* to the five by single steps, then the path through them */
  long n = 0; st = 0; do { st = go(PTRACE_SINGLESTEP, p, 0); a = get(p); } while (!a && (st & 0xff) == 0x7f && regs.pc != L(five) && ++n < 3000);
  end_of("stepped to the place", st); tell("there", 1, L(regs.pc == L(five)));
  s("the path, in instructions, and the sum:"); for (int k = 0; k < 4; k++) { u64 was = regs.pc; st = go(PTRACE_SINGLESTEP, p, 0); get(p); put(' '); num((long)(regs.pc - was) / 4); put('/'); num(regs.regs[0]); } tell("; at the end", 1, L(regs.pc == L(after_five)));
  a = C4(ptrace, PTRACE_GETSIGINFO, p, 0, &i); tell("why it stands: result, signal, code", 3, a, L(i.si_signo), L(i.si_code));

  end_of("on to its next signal", go(PTRACE_CONT, p, 0)); end_of("that one taken away, the next", go(PTRACE_CONT, p, 0));
  st = go(PTRACE_SYSCALL, p, SIGUSR1); end_of("another put in its place, on to a call", st);
  for (n = 0; n < 40 && (st & 0xff) == 0x7f; n++) { get(p); if (regs.regs[8] == __NR_getppid && regs.regs[7] == 1) break; st = go(PTRACE_SYSCALL, p, 0); }
  a = regs.regs[0] == C0(getpid); regs.regs[0] = 4321; b = put_regs(p); tell("at the end of getppid: number, right, changed", 3, L(regs.regs[8]), a, b);
  st = go(PTRACE_CONT, p, 0); end_of("on to the brk", st); get(p); a = regs.pc == L(stands); regs.pc += 4; tell("there, moved on", 2, a, put_regs(p));
  st = go(PTRACE_CONT, p, 0); end_of("on to its end", st); a = C4(ptrace, PTRACE_GETEVENTMSG, p, 0, &v); tell("what it will say: result, state", 2, a, L(v >> 8));
  end_of("the end", go(PTRACE_CONT, p, 0)); tell("one that isn't followed", 1, C4(ptrace, PTRACE_CONT, p, 0, 0));

  both = (int *)C6(mmap, 0, 4096, 3, 0x21, -1, 0); p = child(sleeps); READY;
  a = C4(ptrace, PTRACE_SEIZE, p, 0, PTRACE_O_EXITKILL); b = C4(ptrace, PTRACE_INTERRUPT, p, 0, 0); tell("another, seized, broken off", 2, a, b); end_of("it", state(p, 0));
  a = C4(ptrace, PTRACE_DETACH, p, 0, 0); b = C2(kill, p, SIGTERM); tell("let go, ended", 2, a, b); end_of("it", state(p, 0));
}
