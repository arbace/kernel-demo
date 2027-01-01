/* Every file of /proc, /sys and the kernel's own debugging file system read once, a line a file; then those that take a value given one, read again and put back. Ours. */
#include "abi.h"
static const char *const never[] = { "/proc/kcore", "/proc/kmsg", "/proc/kpage", "/proc/sysrq-trigger", "/proc/acpi/event", "/trace_pipe", "/proc/vmcore", "/sys/kernel/debug/tracing", "/sys/kernel/tracing", "/proc/self", "/proc/thread-self", "dynamic_debug/control", "/kfence/objects", "/random/", "/proc/keys", "/boot_params/data", "/proc/iomem", "/proc/loadavg", "timer_list", "multigrain_timestamps", "/autoprobe", "/sys/firmware/acpi/tables", "/sys/kernel/btf",
  "/sys/module/", "/sys/kernel/notes", "/sys/kernel/slab/", "/sys/devices/virtual/tty/", "/sys/devices/platform/serial8250/", "/sys/kernel/debug/sleep_time", "/sys/kernel/debug/kmemleak", "/proc/kallsyms", "/sys/class/", "/sys/bus/", "/sys/dev/", "/vpd", "/rom", "/sys/kernel/debug/x86/pti_scan", "/resource0", "/resource1", "/config", "/edid", "/nvmem", 0 };
static int skipped(const char *p) { for (int i = 0; never[i]; i++) if (find(p, never[i])) return 1; return 0; }
/* a long file: its first lines, how many there are, and a sum of the letters alone */
static void brief(const char *p, long limit) {
  long n = rd(p); s(p); s(": "); if (n < 0) { num(n); end(); return; }
  if (n && text[n - 1] == '\n') n--;
  if (n <= limit) { sn(text, n); end(); return; }
  u32 h = 2166136261u; long l = 0; for (long i = 0; i < n; i++) { u8 c = text[i]; if (c == '\n') l++; if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_') h = (h ^ c) * 16777619u; }
  sn(text, limit); s(" ... "); num(l); s(" lines, letters "); hex(h); end();
}
static void one(const char *p, int t) { if (t == 8 && !skipped(p)) brief(p, 240); }
void part_sysfiles(void) { walk("/sys", 14, one); }
static void any(const char *p, int t) { if (t == 8 && !skipped(p) && !(p[6] >= '0' && p[6] <= '9')) brief(p, 400); }
void part_procfiles(void) {
  for (int i = 0; i < 3; i++) { long f = sys(openat, AT, "/tmp/some", 0x42, 0600); sys(write, f, "some text", 9); }
  walk("/proc", 9, any);
  static const char *const own[] = { "arch_status", "attr/current", "attr/prev", "attr/exec", "attr/fscreate", "attr/keycreate", "attr/sockcreate", "attr/apparmor/current", "attr/apparmor/exec", "attr/apparmor/prev", "auxv", "autogroup", "cgroup", "children", "clear_refs", "cmdline", "comm", "coredump_filter", "cpu_resctrl_groups", "cpuset", "environ", "io", "ksm_merging_pages", "ksm_stat", "latency", "limits", "loginuid", "maps", "mem", "mountinfo", "mounts", "mountstats", "numa_maps", "oom_adj", "oom_score", "oom_score_adj", "patch_state", "personality", "projid_map", "gid_map", "uid_map", "sched", "schedstat", "seccomp_cache", "sessionid", "setgroups", "smaps", "smaps_rollup", "stack", "stat", "statm", "status", "syscall", "timens_offsets", "timers", "timerslack_ns", "wchan", "task/1/children", "net/dev", "fdinfo/1", "map_files", 0 };
  char p[256]; for (int i = 0; own[i]; i++) brief(cat2(p, "/proc/self/", own[i]), 600);
  for (int i = 0; own[i]; i++) brief(cat2(p, "/proc/2/", own[i]), 300);
}
static void dbg(const char *p, int t) { if (t == 8 && !find(p, "/sys/kernel/debug/tracing") && !skipped(p + (begins(p, "/sys/kernel/debug") ? 17 : 0)) && !find(p, "sleep_time") && !find(p, "/dri/") && !find(p, "sched/debug")) brief(p, 300); }
void part_debugfiles(void) { walk("/sys/kernel/debug", 12, dbg); shown("/sys/kernel/debug/sched/debug", 200); }

/* a value given to each, the answer, what is read then; the old value back */
static const char *const given[][2] = {
#include "given.h"
};
void part_given(void) { for (u64 i = 0; i < sizeof given / sizeof *given; i++) sets(given[i][0], given[i][1]); }
/* every number under /proc/sys that can be read and written: the same number written back, then a word that is none */
static void knob(const char *p, int t) {
  if (t != 8 || skipped(p) || find(p, "drop_caches") || find(p, "compact_memory") || find(p, "/net/") || find(p, "stat_refresh") || find(p, "sysrq") || find(p, "kernel/panic") || find(p, "random") || find(p, "printk")) return;
  long n = rd(p); if (n <= 0 || n > 2000) return; static char was[2001]; memcpy(was, text, n); was[n] = 0;
  long a = wrn(p, was, n), b = wr(p, "x!\n"), c = wr(p, "-1\n"), d = wr(p, "99999999999999999999\n"), e; long k = rd(p); s(p); s(":"); long v[] = { a == n, b, c, d }; for (int i = 0; i < 4; i++) { put(' '); num(v[i]); } s(" then "); sn(text, k > 0 ? k - 1 : 0); e = wrn(p, was, n); if (e != n) s(" NOT BACK"); end();
}
void part_knobs(void) { walk("/proc/sys", 8, knob); }
