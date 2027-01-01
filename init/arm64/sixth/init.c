/* A sixth process 1 for an arm64 kernel: a clock chip and a serial line that interrupt, what the kernel tells by tracefs and perf, files of /sys, adjtimex, a processor away and back, the machine asleep, a driver taken
   and given back, an image of the machine; each part in a process of its own with a limit, then power off. Any other process than 1 says so and ends: it starts, signals, mounts, sets and powers off nothing.
   In its environment (a word of the kernel's command line): without=PART,PART leaves parts out, only=PART,PART all others. */
#include "parts.h"
long *start_sp; const char *say_at = "/say";
static const struct { const char *name; void (*f)(void); } part[] = { { "alarm", alarm_ }, { "line", line_ }, { "traced", traced }, { "files", files_ }, { "clocks", clocks }, { "logs", logs }, { "processor", processor }, { "sleep", sleep_ }, { "unbound", unbound }, { "image", image } };
static const char *word_of(const char *k) { u64 *p = (u64 *)start_sp + 1; while (*p++) ; for (; *p; p++) { const char *a = (const char *)*p, *b = k; while (*b && *a == *b) a++, b++; if (!*b) return a; } return 0; }
static int among(const char *l, const char *w) { while (l && *l) { const char *b = w; while (*b && *l == *b) l++, b++; if (!*b && (!*l || *l == ',')) return 1; while (*l && *l != ',') l++; if (*l) l++; } return 0; }

__attribute__((used)) void start(long *sp) {
  if (C0(getpid) != 1) { s("init: not process 1, nothing done"); end(); C1(exit_group, 2); for (;;) ; }
  start_sp = sp; s("init: begins, process 1"); end(); const char *no = word_of("without="), *only = word_of("only=");
  C3(mkdirat, -100, "/proc", 0755); C3(mkdirat, -100, "/sys", 0755); C3(mkdirat, -100, "/dev", 0755); long a = C5(mount, "proc", "/proc", "proc", 0, 0), b = C5(mount, "sysfs", "/sys", "sysfs", 0, 0), c = C5(mount, "devtmpfs", "/dev", "devtmpfs", 0, 0); tell("init: proc, sys, dev mounted", 3, a, b, c);
  for (u64 k = 0; k < sizeof part / sizeof *part; k++) {
    if (among(no, part[k].name) || (only && !among(only, part[k].name))) { s("init: part "); s(part[k].name); s(": left out as asked"); end(); continue; }
    int st = 0; long got = 0; s("init: part "); s(part[k].name); end();
    long p = C5(clone, SIGCHLD, 0, 0, 0, 0);
    if (!p) { part[k].f(); C1(exit_group, 0); for (;;) ; }
    int came = p > 0 && UNTIL((got = C4(wait4, p, &st, 1, 0)) != 0, 400000);
    if (p > 0 && !came) { C2(kill, p, SIGKILL); C4(wait4, p, &st, 0, 0); }
    while (C4(wait4, -1, 0, 1, 0) > 0) ;
    s("init: part "); s(part[k].name); if (p < 0) s(" not started, "), num(p); else if (!came) s(": NOT THROUGH after 400 s, ended"); else if (st) s(": ENDED BADLY, "), hex(st); else s(": through"); end();
  }
  s("init: ends"); end();
  long r = C4(reboot, 0xfee1dead, 672274793, 0x4321fedc, 0); tell("init: power off refused", 1, r);
  C1(exit_group, 1); for (;;) ;
}
asm(".globl _start\n_start: mov x29, #0\n mov x30, #0\n mov x0, sp\n bl start\n");
