/* A process 1 for an x86-64 kernel (the eighth, first written for arm64): the network, inside one machine without a net card. Each part runs in a child of its own, most of them in networks of their own (unshare), over lo and over pairs of netkit devices.
   Any other process than 1 says so and ends. No line holds an address of memory, a time, a port the kernel drew or a count that varies. A refusal is printed as its number (-22 is EINVAL). Words: only=PART,PART and without=PART,PART. Ours. */
#include "net.h"
enum { LIMIT = 240000 };
#ifndef PARTS                                    /* (init/devs has parts of its own) */
#define PARTS(X) X(links) X(addresses) X(routes) X(hops) X(queues) X(neighbours) X(tcp4) X(tcp6) X(ways) X(across) X(pipes) X(mptcp) X(datagrams) X(groups) X(pings) X(local_) X(families) X(tool) X(options4) X(options6) X(options) X(knobs) X(turned) X(files) X(marks) X(tests) X(frames) X(sockets) X(hooks) X(raw_frames) X(losses) X(mplosses) X(around) X(old32) X(loaded) X(simulated) X(driver) X(classes) X(secured) X(tables) X(stacked) X(traced) X(helped) X(asked) X(typed) X(others) X(noticed) X(shown_)
#endif
#define DECLARE(n) void n(void);
PARTS(DECLARE)
static const struct { const char *name; void (*f)(void); } part[] = {
#define ENTRY(n) { #n, n },
  PARTS(ENTRY) };
static int starts(const char *a, const char *w) { while (*w) if (*a++ != *w++) return 0; return 1; }
static int named(const char *cmd, const char *word, const char *name) {
  u64 n = length(name); for (const char *p = cmd; *p; p++) if ((p == cmd || p[-1] == ' ') && starts(p, word)) { p += length(word); while (*p && *p != ' ' && *p != '\n') { if (starts(p, name) && (p[n] == ',' || p[n] == ' ' || p[n] == '\n' || !p[n])) return 1; while (*p && *p != ',' && *p != ' ' && *p != '\n') p++; if (*p == ',') p++; } return -1; }
  return 0;
}
/* what the kernel said since the last time, told by us in whole lines: two printers on one line can't run into each other then */
static long complaints;
static void heard(void) { long n = sys(syslog, 4, text, sizeof text - 1); text[n > 0 ? n : 0] = 0; sys(syslog, 5, 0, 0); complaints += times("WARNING: ") + times("BUG: ") + times("Internal error") + times("Unable to handle"); for (char *p = text; *p;) { char *q = p; while (*q && *q != '\n') q++; if (*p == '<') { while (p < q && *p != '>') p++; p += p < q; if (*p == '[') { while (p < q && *p != ']') p++; p += p < q ? 2 : 0; } } s("kernel: "); while (p < q) put(*p++); end(); p = *q ? q + 1 : q; } }
__attribute__((used)) void start(long *sp) {
  if (sys(getpid) != 1) { s("init: not process 1, nothing done"); end(); sys(exit_group, 2); for (;;) ; }
  s("init: begins, process 1"); end(); sys(mkdirat, -100, "/proc", 0755); sys(mkdirat, -100, "/sys", 0755); sys(mkdirat, -100, "/tmp", 0755); tell("init: /proc, /sys, /tmp, bpf, cgroup", sys(mount, "proc", "/proc", "proc", 0, 0), sys(mount, "sysfs", "/sys", "sysfs", 0, 0), sys(mount, "tmp", "/tmp", "tmpfs", 0, 0), sys(mount, "bpf", "/sys/fs/bpf", "bpf", 0, 0), sys(mount, "cg", "/sys/fs/cgroup", "cgroup2", 0, 0));
  on(13, (void *)1, 0);
  static char cmd[4096]; read_all("/proc/cmdline"); memcpy(cmd, text, 4095); for (u64 i = 0; i < sizeof big; i++) big[i] = i * 7 + (i >> 8) * 13 + (i >> 15);
  sys(syslog, 5, 0, 0); sys(syslog, 8, 0, 1);
  for (u64 k = 0; k < sizeof part / sizeof *part; k++) {
    if (named(cmd, "only=", part[k].name) < 0 || named(cmd, "without=", part[k].name) > 0) { s("init: part "); s(part[k].name); s(" left out"); end(); continue; }
    int st = 0; long r = 0; s("init: part "); s(part[k].name); end(); long p = child(part[k].f), came = p > 0 && UNTIL((r = sys(wait4, p, &st, 0x40000001, 0)) != 0, LIMIT);
    if (p > 0 && !came) { sys(kill, p, KILL); UNTIL(sys(wait4, p, &st, 0x40000001, 0) != 0, 3000); }
    s("init: part "); s(part[k].name); if (p < 0) s(" not started, "), num(p); else if (!came) s(": NOT THROUGH in its time, ended"); else if (st) s(": ENDED BADLY, "), how(st); else s(": through"); end(); heard();
  }
  tell("init: the kernel's complaints of itself in its log", complaints); sys(syslog, 8, 0, 7);
  s("init: ends"); end(); long r = sys(reboot, 0xfee1dead, 672274793, 0x4321fedc, 0); tell("init: power off refused", r); sys(exit_group, 1); for (;;) ;
}
asm(".globl _start\n_start: xor %ebp, %ebp\n mov %rsp, %rdi\n and $-16, %rsp\n call start\n");
