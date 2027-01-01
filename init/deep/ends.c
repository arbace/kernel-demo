/* Sleep, the magic keys, and the ways a machine ends: each a part that is run only when named, most of them the last thing their start does. Ours. */
#include "abi.h"
#include <linux/reboot.h>
#include <linux/kexec.h>
static void boots(void) { show("/sys/power/suspend_stats/success"); show("/sys/power/suspend_stats/fail"); }
/* asleep by each way there is: deep, woken by the clock's alarm; idle, by a byte on the serial line (WAKE=SECONDS beside the start), which no alarm of this machine's clock can do */
static void sleeps(const char *const (*way)[2], int ways, int serial) {
  rd("/proc/cmdline"); if (find(text, "loud=1")) wr("/proc/sys/kernel/printk", "8");
  static const char *const st[] = { "/sys/power/state", "/sys/power/mem_sleep", "/sys/power/disk", "/sys/power/pm_test", "/sys/power/wakeup_count", "/sys/power/sync_on_suspend", "/sys/power/pm_print_times", "/sys/power/pm_debug_messages", "/sys/power/pm_freeze_timeout", "/sys/class/rtc/rtc0/wakealarm", "/sys/devices/system/clocksource/clocksource0/current_clocksource" };
  for (int i = 0; i < sizeof st / sizeof *st; i++) show(st[i]);
  set("/sys/power/pm_print_times", "1"); set("/sys/power/pm_debug_messages", "1"); set("/sys/power/pm_freeze_timeout", "5000"); set("/sys/power/mem_sleep", "wrong"); set("/sys/power/state", "wrong");
  for (int i = 0; i < ways; i++) {
    if (*way[i][0]) set("/sys/power/mem_sleep", way[i][0]);
    struct ts r0, m0, b0, r1, m1, b1; long tf = sys(timerfd_create, 9, 04000), rf = sys(timerfd_create, 7, 04000); struct { struct ts every, at_; } al = { { 0, 0 }, { i ? 5 : 1, 0 } }; tell("sleep: alarm", tf >= 0, sys(timerfd_settime, tf, 0, &al, 0), sys(timerfd_settime, rf, 0, &al, 0));
    wr("/sys/class/rtc/rtc0/wakealarm", "0"); if (!serial && i != 2) tell("sleep: wake", wr("/sys/class/rtc/rtc0/wakealarm", "+3"));
    sys(clock_gettime, 0, &r0); sys(clock_gettime, 1, &m0); sys(clock_gettime, 7, &b0); long w = wr("/sys/power/state", way[i][1]); sys(clock_gettime, 0, &r1); sys(clock_gettime, 1, &m1); sys(clock_gettime, 7, &b1);
    long slept = (b1.sec - b0.sec) - (m1.sec - m0.sec), real = r1.sec - r0.sec, boot = b1.sec - b0.sec; u64 n = 0, n2 = 0; nap(20); long g = sys(read, tf, &n, 8), g2 = sys(read, rf, &n2, 8);
    s("sleep: "); s(way[i][0]); put(' '); s(way[i][1]); tell(" went", w, slept >= 1, real >= 1 && real <= 8, real - boot <= 1 && boot - real <= 1, g, n, g2, n2); sys(close, tf); sys(close, rf); boots(); show("/sys/devices/system/clocksource/clocksource0/current_clocksource"); show("/sys/devices/system/cpu/online"); show("/sys/power/pm_wakeup_irq");
  }
  if (serial) shown("/sys/class/tty/ttyS0/device/power/wakeup", 60);
  /* a process asleep on a clock that stands still, one on a clock that goes on */
  shown("/sys/power/suspend_stats/last_failed_step", 100); shown("/sys/power/suspend_stats/failed_freeze", 100); rd("/sys/kernel/debug/suspend_stats"); static char *l[40]; int n = lines_of(text, l, 40); for (int i = 0; i < n; i++) if (!find(l[i], "time")) { s("sleep: "); s(l[i]); end(); }
  shown("/sys/kernel/debug/sleep_time", 400);
}
static const char *const deep_[][2] = { { "deep", "mem" }, { "deep", "mem" }, { "deep", "mem" }, { "", "mem" } }, *const doze_[][2] = { { "s2idle", "mem" }, { "s2idle", "mem" }, { "", "freeze" } };
void part_x_sleep(void) { sleeps(deep_, 4, 0); }
void part_x_doze(void) { long f = sys(openat, AT, "/dev/ttyS0", 04002, 0); tell("doze: line", f >= 0); rd("/sys/class/tty/ttyS0/device/power/wakeup"); set("/sys/class/tty/ttyS0/power/wakeup", "enabled"); set("/sys/class/tty/ttyS0/device/power/wakeup", "enabled"); sleeps(doze_, 3, 1); }
/* every key that lets the machine go on */
void part_x_sysrq(void) {
  show("/proc/sys/kernel/sysrq"); set("/proc/sys/kernel/sysrq", "1"); static const char keys[] = "h0123456789lmpqrstuvwxz_?AZ"; char k[2] = { 0, 0 };
  for (int i = 0; keys[i]; i++) { k[0] = keys[i]; if (k[0] >= '0' && k[0] <= '9') { tell("key", k[0], wr("/proc/sysrq-trigger", k)); shown("/proc/sys/kernel/printk", 40); } else tell("key", k[0], wr("/proc/sysrq-trigger", k)); }
  wr("/proc/sysrq-trigger", "7"); long v = start_child(); if (!v) { static char *big; big = map(200 << 20); for (int i = 0; i < 200 << 20; i += 4096) big[i] = 1; for (;;) nap(100); } nap(700); tell("key f", wr("/proc/sysrq-trigger", "f")); int st = 0; UNTIL(sys(wait4, v, &st, 1, 0) != 0, 4000); tell("sysrq: ended", st);
  tell("key s", wr("/proc/sysrq-trigger", "_su")); nap(300); shown("/proc/self/mounts", 1200); tell("sysrq: written", wr("/tmp/after", "x")); set("/proc/sys/kernel/sysrq", "0"); set("/proc/sys/kernel/sysrq", "438");
}
/* what is started in the kernel's place: it says a line on the serial port and resets the machine */
extern const char next_[], next_end[]; asm(".pushsection .rodata\n.globl next_, next_end\nnext_:\n lea 9f(%rip), %rsi\n1: mov $0x3fd, %dx\n2: in %dx, %al\n test $0x20, %al\n jz 2b\n lodsb\n test %al, %al\n jz 3f\n mov $0x3f8, %dx\n out %al, %dx\n jmp 1b\n3: mov $0xcf9, %dx\n mov $6, %al\n out %al, %dx\n4: hlt\n jmp 4b\n9: .asciz \"\\ninit: the next one is here\\ninit: ends\\n\"\nnext_end:\n.popsection\n");
static long load(u64 to, u64 fl) { static char page[4096] __attribute__((aligned(4096))); memcpy(page, next_, next_end - next_); struct kexec_segment g[2] = { { page, 4096, (void *)to, 4096 }, { page, 4096, (void *)(to + 0x10000), 8192 } }; tell("next: loaded wrongly", sys(kexec_load, to, 17, g, fl), sys(kexec_load, to, 2, g, fl | 0x40000000), sys(kexec_load, to + 5, 1, (struct kexec_segment *)8, fl)); struct kexec_segment o[2] = { { page, 4096, (void *)to, 4096 }, { page, 4096, (void *)to, 4096 } }; tell("next: one over the other", sys(kexec_load, to, 2, o, fl)); return sys(kexec_load, to, 2, g, fl); }
void part_x_next(void) { show("/sys/kernel/kexec_loaded"); tell("next: nothing there", sys(reboot, LINUX_REBOOT_MAGIC1, LINUX_REBOOT_MAGIC2, LINUX_REBOOT_CMD_KEXEC, 0)); tell("next: loaded", load(0x2000000, KEXEC_ARCH_X86_64)); show("/sys/kernel/kexec_loaded"); tell("next: away", sys(kexec_load, 0, 0, 0, KEXEC_ARCH_X86_64)); show("/sys/kernel/kexec_loaded"); tell("next: loaded", load(0x2000000, KEXEC_ARCH_X86_64)); show("/proc/iomem"); tell("next: refused", sys(reboot, LINUX_REBOOT_MAGIC1, LINUX_REBOOT_MAGIC2, LINUX_REBOOT_CMD_KEXEC, 0)); }
/* the same for a kernel that falls: needs crashkernel=64M beside it */
static u64 hexed(const char *p) { u64 v = 0; for (; *p; p++) { int d = *p >= '0' && *p <= '9' ? *p - '0' : *p >= 'a' && *p <= 'f' ? *p - 'a' + 10 : -1; if (d < 0) break; v = v * 16 + d; } return v; }
void part_x_crash(void) {
  show("/sys/kernel/kexec/crash_loaded"); show("/sys/kernel/kexec_crash_loaded"); show("/sys/kernel/kexec_crash_size"); rd("/proc/iomem"); static char *l[400]; int n = lines_of(text, l, 400); u64 to = 0; for (int i = 0; i < n; i++) if (find(l[i], "Crash kernel")) { const char *q = l[i]; while (*q == ' ') q++; to = hexed(q); s("crash: "); s(q); end(); } u64 fl = KEXEC_ARCH_X86_64 | KEXEC_ON_CRASH;
  tell("crash: elsewhere", load(0x2000000, fl)); tell("crash: loaded", load(to + 0x100000, fl)); show("/sys/kernel/kexec_crash_loaded"); set("/sys/kernel/kexec_crash_size", "33554432"); tell("crash: away", sys(kexec_load, 0, 0, 0, fl)); set("/sys/kernel/kexec_crash_size", "33554432"); set("/sys/kernel/kexec_crash_size", "999999999"); tell("crash: loaded", load(to + 0x100000, fl)); shown("/sys/kernel/vmcoreinfo", 0); show("/sys/kernel/crash_elfcorehdr_size"); show("/sys/devices/system/cpu/cpu0/crash_notes_size"); show("/sys/devices/system/cpu/crash_hotplug"); show("/sys/devices/system/memory/crash_hotplug");
  wr("/proc/sys/kernel/printk", "8"); wr("/proc/sys/kernel/sysrq", "1"); tell("crash: still here", wr("/proc/sysrq-trigger", "c"));
}
/* begun anew: refused ways first, then the way with a word of its own */
void part_x_restart(void) {
  tell("restart: refused", sys(reboot, 1, LINUX_REBOOT_MAGIC2, LINUX_REBOOT_CMD_RESTART, 0), sys(reboot, LINUX_REBOOT_MAGIC1, 1, LINUX_REBOOT_CMD_RESTART, 0), sys(reboot, LINUX_REBOOT_MAGIC1, LINUX_REBOOT_MAGIC2A, 77, 0), sys(reboot, LINUX_REBOOT_MAGIC1, LINUX_REBOOT_MAGIC2B, LINUX_REBOOT_CMD_RESTART2, 8), sys(reboot, LINUX_REBOOT_MAGIC1, LINUX_REBOOT_MAGIC2C, LINUX_REBOOT_CMD_SW_SUSPEND, 0));
  tell("restart: keys", sys(reboot, LINUX_REBOOT_MAGIC1, LINUX_REBOOT_MAGIC2, LINUX_REBOOT_CMD_CAD_ON, 0), sys(reboot, LINUX_REBOOT_MAGIC1, LINUX_REBOOT_MAGIC2, LINUX_REBOOT_CMD_CAD_OFF, 0));
  long p = start_child(); if (!p) { sys(unshare, 0x20000000); long q = start_child(); if (!q) { sys(reboot, LINUX_REBOOT_MAGIC1, LINUX_REBOOT_MAGIC2, LINUX_REBOOT_CMD_RESTART, 0); sys(exit_group, 5); } int st = 0; sys(wait4, q, &st, 0, 0); tell("restart: a namespace's own", st); sys(exit_group, 0); } int st = 0; sys(wait4, p, &st, 0, 0);
  static const char *const r[] = { "mode", "type", "force", "cpu", "hw_protection" }; char n[80]; for (int i = 0; i < 5; i++) show(cat2(n, "/sys/kernel/reboot/", r[i])); set("/sys/kernel/reboot/mode", "warm"); set("/sys/kernel/reboot/mode", "soft"); set("/sys/kernel/reboot/mode", "none"); set("/sys/kernel/reboot/mode", "cold"); set("/sys/kernel/reboot/type", "acpi"); set("/sys/kernel/reboot/type", "none"); set("/sys/kernel/reboot/type", "kbd"); set("/sys/kernel/reboot/cpu", "77"); set("/sys/kernel/reboot/hw_protection", "reboot");
  wr("/proc/sys/kernel/printk", "8"); s("init: ends"); end(); sys(reboot, LINUX_REBOOT_MAGIC1, LINUX_REBOOT_MAGIC2, LINUX_REBOOT_CMD_RESTART2, "by a word"); tell("restart: refused", 1);
}
/* at once, by the key */
void part_x_warm(void) { wr("/proc/sys/kernel/printk", "8"); wr("/proc/sys/kernel/sysrq", "1"); set("/sys/kernel/reboot/type", "triple"); s("init: ends"); end(); nap(50); tell("warm: refused", wr("/proc/sysrq-trigger", "b")); }
/* a fault within the kernel where every fault is the end: oops=panic, or panic_on_warn */
void part_x_oops(void) { show("/proc/sys/kernel/panic_on_oops"); set("/proc/sys/kernel/panic_on_warn", "1"); set("/proc/sys/kernel/panic_print", "0x1f"); set("/proc/sys/kernel/panic_sys_info", "tasks,mem,timers,ftrace"); wr("/proc/sys/kernel/printk", "8"); tell("oops: loaded", module("deep")); long f = sys(openat, AT, "/proc/deep", 2, 0); s("init: ends"); end(); tell("oops: written", sys(write, f, "warns", 5)); }
void part_x_fall(void) { wr("/proc/sys/kernel/printk", "8"); tell("fall: loaded", module("deep")); long f = sys(openat, AT, "/proc/deep", 2, 0); show("/proc/sys/kernel/panic_on_oops"); s("init: ends"); end(); tell("fall: written", sys(write, f, "falls", 5)); }
/* what a kernel that fell left (mkcore.py, put into memory by QEMU): the header made anew from it, its notes made one, its stretches, read, sought and mapped */
void part_x_core(void) {
  static u8 b[262144] __attribute__((aligned(4096))); long f = sys(openat, AT, "/proc/vmcore", 0, 0); tell("core: opened", f >= 0 ? 0 : f); if (f < 0) return; long size = sys(lseek, f, 0, 2); tell("core: its size", size, sys(lseek, f, 0, 0)); long n = 0, r; while (n < (long)sizeof b && (r = sys(read, f, b + n, 7777)) > 0) n += r; u32 h = 2166136261u; for (long i = 0; i < n; i++) h = (h ^ b[i]) * 16777619u; tell("core: read", n, h, r); s("core: its header "); bytes(b, 64); end(); int wide = b[4] == 2, k = wide ? *(u16 *)(b + 56) : *(u16 *)(b + 44), at_ = wide ? 64 : 52, z = wide ? 56 : 32; for (int i = 0; i < k && i < 12; i++) { s("core: a part "); bytes(b + at_ + i * z, z); end(); }
  for (int i = 0; i < 12; i++) { long at = i * 9001 % (size > 0 ? size : 1); static u8 c[5000]; memset(c, 0, 5000); r = sys(pread64, f, c, 5000, at); tell("core: here and there", at, r, r > 0 && !memcmp(c, b + at, r)); } { static u8 c[16]; tell("core: beyond", sys(pread64, f, c, 10, size), sys(pread64, f, c, 10, size - 4)); }
  long len_ = (size + 4095) & ~4095l; for (int i = 0; i < 4; i++) { long l = i == 0 ? len_ : i == 1 ? 8192 : i == 2 ? 4096 : len_ + 8192, o = i == 2 ? len_ - 4096 : i == 1 ? 4096 : 0; long m = sys(mmap, 0, l, i == 3 ? 3 : 1, i == 3 ? 2 : 1, f, o); tell("core: mapped", i, m > 0 ? 0 : m); if (m <= 0) continue; long bad = 0; for (long j = 0; j < l && o + j < size; j++) bad += ((u8 *)m)[j] != b[o + j]; tell("core: the same there", bad); sys(munmap, m, l); } sys(close, f); show("/sys/kernel/kexec/crash_loaded"); show("/sys/kernel/vmcoreinfo"); }
