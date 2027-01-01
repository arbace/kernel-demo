/* Process 1 for Alpine's x86-64 kernel, in C or with Rust in it: parts that call what no other boot enters (plan/DEEP.md). Each part runs in a child of its own.
   Any other process than 1 says so and ends. Words on the kernel's command line: only=PART,PART and without=PART,PART. Ours. */
#include "abi.h"
#include "parts.h"
enum { LIMIT = 150000 };
#define DECLARE(n) void part_##n(void);
PARTS(DECLARE)
static const struct { const char *name; void (*f)(void); } part[] = {
#define ENTRY(n) { #n, part_##n },
  PARTS(ENTRY) };
static int named(const char *cmd, const char *word, const char *name) {
  u64 n = len(name);
  for (const char *p = cmd; *p; p++) if ((p == cmd || p[-1] == ' ') && begins(p, word)) {
    p += len(word); while (*p && *p != ' ' && *p != '\n') { if (begins(p, name) && (p[n] == ',' || p[n] == ' ' || p[n] == '\n' || !p[n])) return 1; while (*p && *p != ',' && *p != ' ' && *p != '\n') p++; if (*p == ',') p++; }
    return -1;
  }
  return 0;
}
/* what the kernel said since the last time, told by us in whole lines */
static void heard(void) {
  long n = sys(syslog, 4, text, sizeof text - 1); text[n > 0 ? n : 0] = 0;
  for (char *p = text; *p;) { char *q = p; while (*q && *q != '\n') q++; if (*p == '<') { while (p < q && *p != '>') p++; p += p < q; } s("kernel: "); while (p < q) put(*p++); end(); p = *q ? q + 1 : q; }
}
__attribute__((used)) void start(long *sp) {
  if (sys(getpid) != 1 && sp[0] == 2 && eq((char *)sp[2], "who")) { rd("/proc/self/attr/apparmor/current"); while (textn > 0 && text[textn - 1] <= ' ') textn--; s("init: run as "); sn(text, textn > 0 ? textn : 0); s(" of "); num(sys(getuid)); end(); sys(exit_group, 0); }
  if (sys(getpid) != 1) { s("init: not process 1, nothing done"); end(); sys(exit_group, 2); }
  s("init: begins"); end(); long a[8], k = 0;
  a[k++] = mounted("proc", "/proc", "proc", 0, 0); a[k++] = mounted("sysfs", "/sys", "sysfs", 0, 0); a[k++] = mounted("dev", "/dev", "devtmpfs", 0, 0); a[k++] = mounted("tmp", "/tmp", "tmpfs", 0, 0);
  a[k++] = mounted("debug", "/sys/kernel/debug", "debugfs", 0, 0); a[k++] = mounted("trace", "/sys/kernel/tracing", "tracefs", 0, 0); a[k++] = mounted("cg", "/sys/fs/cgroup", "cgroup2", 0, 0); a[k++] = mounted("sec", "/sys/kernel/security", "securityfs", 0, 0);
  told_("init: mounts", k, a);
  static char cmd[4096]; long n = rd("/proc/cmdline"); memcpy(cmd, text, n > 4095 ? 4095 : n > 0 ? n : 0);
  sys(syslog, 5, 0, 0); sys(syslog, 8, 0, 1); wr("/proc/sys/kernel/printk_ratelimit", "0");
  for (u64 i = 0; i < sizeof part / sizeof *part; i++) {
    int o = named(cmd, "only=", part[i].name), w = named(cmd, "without=", part[i].name);
    if (o < 0 || w > 0 || (!o && begins(part[i].name, "x_"))) continue;
    { char d[8]; wr("/proc/sys/kernel/ns_last_pid", dec(d, 2000 + 200 * i)); /* a part's process ids are its own, however many threads the kernel started before it */ } int st = 0; long r = 0; s("init: part "); s(part[i].name); end();
    long p = start_child(); if (!p) { sys(setpgid, 0, 0); at = 0; part[i].f(); sys(exit_group, 0); }
    int came = p > 0 && UNTIL((r = sys(wait4, p, &st, 0x40000001, 0)) != 0, LIMIT);
    if (p > 0) sys(kill, -p, 9);
    if (p > 0 && !came) { sys(kill, p, 9); UNTIL(sys(wait4, p, &st, 0x40000001, 0) != 0, 3000); }
    int z; UNTIL(sys(wait4, -1, &z, 0x40000001, 0) <= 0, 3000);
    s("init: part "); s(part[i].name); if (p < 0) s(" not started, "), num(p); else if (!came) s(": NOT THROUGH in its time, ended"); else if (st) s(": ENDED BADLY, "), how(st); else s(": through"); end(); heard();
  }
  sys(syslog, 8, 0, 7); s("init: ends"); end(); sys(sync); long r = sys(reboot, 0xfee1dead, 672274793, find(cmd, "halt=1") ? 0xcdef0123 : 0x4321fedc, 0); tell("init: power off refused", r); sys(exit_group, 1);
}
asm(".globl _start\n_start: xor %ebp, %ebp\n mov %rsp, %rdi\n and $-16, %rsp\n call start\n");
