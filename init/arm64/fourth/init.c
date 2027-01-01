/* A fourth process 1 for an arm64 kernel: time and timers, futexes with owners, unix sockets, softirqs and a second processor. Each part is a process of its
   own with a limit; then power off. Any other process than 1 says so and ends: it starts, signals, mounts and powers off nothing. */
#include "abi.h"
#define LIMIT 100000 /* ms for one part */
u64 hwcap, hwcap2;
static const struct { const char *name; void (*f)(void); } part[] = { { "timers", timers }, { "many", many }, { "futexes", futexes }, { "inherit", inherit }, { "requeues", requeues }, { "pairs", pairs }, { "named", named }, { "passing", passing }, { "full", full }, { "mapped", mapped }, { "processors", processors }, { "traces", traces }, { "marks", marks }, { "rest", rest }, { "beyond", beyond } };
asm(".globl begin_thread\nbegin_thread: mov x8, #220\n svc 0\n cbnz x0, 1f\n mov x29, #0\n mov x30, #0\n ldp x1, x0, [sp]\n blr x1\n1: ret\n");
static void runs(struct thread *t) { t->result = t->f(t->x); sys(exit, 0); for (;;) ; }
long start_thread(struct thread *t, long (*f)(long), long x) { t->f = f; t->x = x; t->result = -999; t->id = 1; void **top = (void **)(t->stack + sizeof t->stack) - 2; top[0] = (void *)runs; top[1] = t; return t->made = begin_thread(0x100 | 0x200 | 0x400 | 0x800 | 0x10000 | 0x40000 | 0x100000 | 0x200000, top, &t->id, 0, &t->id); }
int gone(struct thread *t) { long lim = now_ms() + 10000; int v; while ((v = __atomic_load_n(&t->id, __ATOMIC_ACQUIRE)) && now_ms() < lim) { ts_t w = ms(1000); sys(futex, &t->id, 0, v, &w, 0, 0); } return !v; }
__attribute__((used)) void start(long *sp) {
  if (sys(getpid) != 1) { s("init: not process 1, nothing done"); end(); sys(exit_group, 2); for (;;) ; }
  u64 *a = (u64 *)sp + 1 + *sp + 1; while (*a) a++; for (a++; *a; a += 2) if (*a == 16) hwcap = a[1]; else if (*a == 26) hwcap2 = a[1];
  s("init: begins, process 1"); end(); sys(mkdirat, -100, "/proc", 0755); sys(mkdirat, -100, "/sys", 0755); tell("init: /proc, /sys", sys(mount, "proc", "/proc", "proc", 0, 0), sys(mount, "sysfs", "/sys", "sysfs", 0, 0));
  for (u64 k = 0; k < sizeof part / sizeof *part; k++) {
    int st = 0; long got = 0; s("init: part "); s(part[k].name); end(); long p = child(part[k].f), came = p > 0 && UNTIL((got = sys(wait4, p, &st, 0x40000001, 0)) != 0, LIMIT);
    if (p > 0 && !came) { sys(kill, p, KILL); sys(wait4, p, &st, 0x40000000, 0); }
    s("init: part "); s(part[k].name); if (p < 0) s(" not started, "), num(p); else if (!came) s(": NOT THROUGH in its time, ended"); else if (st) s(": ENDED BADLY, "), how(st); else s(": through"); end();
  }
  long n = sys(syslog, 3, text, sizeof text - 1); text[n > 0 ? n : 0] = 0; tell("init: the kernel's complaints of itself in its log's end", L(times("WARNING: ") + times("BUG: ") + times("Internal error") + times("Unable to handle")));
  s("init: ends"); end(); long r = sys(reboot, 0xfee1dead, 672274793, 0x4321fedc, 0); tell("init: power off refused", r); sys(exit_group, 1); for (;;) ;
}
asm(".globl _start\n_start: mov x29, #0\n mov x30, #0\n mov x0, sp\n bl start\n");
