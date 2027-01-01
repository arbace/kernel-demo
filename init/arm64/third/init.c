/* A third process 1 for an arm64 kernel: undefined instructions and brk, faults, bad addresses, clocks, a thread's state, prctl's settings, filters, register sets, steps, breakpoints, programs of 64 and 32 bits, and the kernel's files, each part in a
   process of its own with a limit, then power off. Any other process than 1 says so and ends: it starts, signals, mounts and powers off nothing. */
#include "parts.h"
long *start_sp; const char *again_at = "/again", *a32_at = "/a32";
static const struct { const char *name; void (*f)(void); } part[] = {
#include "list.h"
  { "files", files } };

__attribute__((used)) void start(long *sp) {
  if (C0(getpid) != 1) { s("init: not process 1, nothing done"); end(); C1(exit_group, 2); for (;;) ; }
  start_sp = sp; s("init: begins, process 1"); end();
  for (u64 k = 0; k < sizeof part / sizeof *part; k++) {
    int st = 0; long got = 0; s("init: part "); s(part[k].name); end();
    long p = C5(clone, SIGCHLD, 0, 0, 0, 0);
    if (!p) { part[k].f(); C1(exit_group, 0); for (;;) ; }
    int came = p > 0 && UNTIL((got = C4(wait4, p, &st, 1, 0)) != 0, 60000);
    if (p > 0 && !came) { C2(kill, p, SIGKILL); C4(wait4, p, &st, 0, 0); }
    while (C4(wait4, -1, 0, 1, 0) > 0) ;
    s("init: part "); s(part[k].name); if (p < 0) s(" not started, "), num(p); else if (!came) s(": NOT THROUGH after 60 s, ended"); else if (st) s(": ENDED BADLY, "), hex(st); else s(": through"); end();
  }
  s("init: ends"); end();
  long r = C4(reboot, 0xfee1dead, 672274793, 0x4321fedc, 0); tell("init: power off refused", 1, r);
  C1(exit_group, 1); for (;;) ;
}
asm(".globl _start\n_start: mov x29, #0\n mov x30, #0\n mov x0, sp\n bl start\n");
