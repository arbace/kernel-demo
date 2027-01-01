/* One that follows a child of its own: ptrace(2), wait(2). */
#include "tries.h"
#include "fp.h"
static long child(void (*f)(void)) { long p = C5(clone, SIGCHLD, 0, 0, 0, 0); if (!p) { C4(ptrace, PTRACE_TRACEME, 0, 0, 0); f(); C1(exit_group, 0); for (;;) ; } return p; }
static long state(long p) { int w = 0; long k = 0; UNTIL((k = C4(wait4, p, &w, 1 | 0x40000000, 0)) != 0, 2000); return k == p ? w : k ? k : -999; }
static void state_of(long st) {
  if (st < 0) s("none, "), num(st); else if ((st & 0xff) == 0x7f) { s("stopped by "); num(st >> 8 & 255); if (st >> 16) s(", event "), num(st >> 16); }
  else if (st & 0x7f) s("ended by signal "), num(st & 0x7f); else s("ended itself, "), num(st >> 8 & 255);
}
static void end_of(const char *w, long st) { s(w); s(": "); state_of(st); end(); }
struct vec { void *p; u64 n; };
static u64 got_n; static long get_set(long p, long nt, void *to, u64 n) { struct vec v = { to, n }; long k = C4(ptrace, PTRACE_GETREGSET, p, nt, &v); got_n = v.n; return k; }
static long put_set(long p, long nt, const void *from, u64 n) { struct vec v = { (void *)from, n }; long k = C4(ptrace, PTRACE_SETREGSET, p, nt, &v); got_n = v.n; return k; }
static struct user_pt_regs regs;
static long get(long p) { return get_set(p, NT_PRSTATUS, &regs, sizeof regs); }
static long put_regs(long p) { return put_set(p, NT_PRSTATUS, &regs, sizeof regs); }
static long go(int how, long p, long sig) { long k = C4(ptrace, how, p, 0, sig); return k ? k : state(p); }
static void finish(long p) { C2(kill, p, SIGKILL); long st; while ((st = state(p)) >= 0 && (st & 0xff) == 0x7f) ; }
