/* The kernel asked through its files: proc(5), sysfs(5), the tracing files, perf_event_open(2). It mounts them, turns a processor off and on, moves interrupts: for process 1's own child alone (init.c), never linked into try. */
#include "follow.h"
#include <linux/perf_event.h>
#include <linux/hw_breakpoint.h>
static char text[262144]; static long len;
static long open_(const char *p, int how) { return C4(openat, -100, p, how, 0); }
static long load(const char *p) { long f = open_(p, 0); len = 0; text[0] = 0; if (f < 0) return f; long k; while (len < (long)sizeof text - 1 && (k = C3(read, f, text + len, sizeof text - 1 - len)) > 0) len += k; C1(close, f); text[len] = 0; return len; }
static long size(const char *t) { long n = 0; while (t[n]) n++; return n; }
static long store(const char *p, const char *t) { long f = open_(p, 1); if (f < 0) return f; long k = C3(write, f, t, size(t)); C1(close, f); return k < 0 ? k : 0; }
static const char *find(const char *in, const char *w) { long n = size(w); for (; *in; in++) { long i = 0; while (i < n && in[i] == w[i]) i++; if (i == n) return in; } return 0; }
static long times(const char *w) { long n = 0; for (const char *p = text; (p = find(p, w)); p++) n++; return n; }
static void name(char *to, const char *a, long n, const char *b) { char d[24]; int k = 0; while (*a) *to++ = *a++; do d[k++] = '0' + n % 10; while (n /= 10); while (k) *to++ = d[--k]; while (*b) *to++ = *b++; *to = 0; }
static long read_num(const char *p) { long v = 0; if (load(p) < 0) return -1; for (char *c = text; *c >= '0' && *c <= '9'; c++) v = v * 10 + *c - '0'; return v; }
static void sleeps(void) { nap(20000); }
static void falls(void) { on(SIGSEGV, 0, 0, 0); asm volatile("str xzr, [%0]" :: "r"(16UL)); }
static void undef(void) { on(SIGILL, 0, 0, 0); asm volatile("udf #7"); }
static void traps_(void) { on(SIGTRAP, 0, 0, 0); asm volatile("brk #7"); }
static void odd_pc(void) { on(SIGBUS, 0, 0, 0); asm volatile("br %0" :: "r"(3UL)); }
static long untraced(void (*f)(void)) { long p = C5(clone, SIGCHLD, 0, 0, 0, 0); if (!p) { f(); C1(exit_group, 0); for (;;) ; } return p; }
static long how_ended(long p) { int st = 0; C4(wait4, p, &st, 0, 0); return st & 0x7f ? -(st & 0x7f) : st >> 8; }
static long a32_with(const char *arg) { long p = C5(clone, SIGCHLD, 0, 0, 0, 0); if (!p) { const char *av[] = { a32_at, arg, 0 }, *ev[] = { 0 }; C3(execve, a32_at, av, ev); C1(exit_group, 99); for (;;) ; } return how_ended(p); }

static void tracing(void) {
#define T "/sys/kernel/tracing/"
  char n[24]; long f, k; tell("tracing: mounted", 1, C5(mount, "tracefs", "/sys/kernel/tracing", "tracefs", 0, 0)); if (load(T "events/raw_syscalls/sys_enter/id") < 0) { s("no events of calls here"); end(); return; }
  load(T "events/raw_syscalls/sys_enter/format"); tell("the event's own words name id and args", 2, L(times("long id;") > 0), L(times("args[6]") > 0));
  tell("only getppid: enter, exit", 2, store(T "events/raw_syscalls/sys_enter/filter", "id == 173"), store(T "events/raw_syscalls/sys_exit/filter", "id == 173")); name(n, "", C0(getpid), ""); tell("only us", 1, store(T "set_event_pid", n));
  k = store(T "events/raw_syscalls/enable", "1"); for (int i = 0; i < 3; i++) C6(getppid, 1 + i, 2, 3, -1, 5, 6); long k2 = store(T "events/raw_syscalls/enable", "0"); tell("on, three calls, off", 2, k, k2); load(T "trace");
  for (const char *p = text; (p = find(p, ": sys_e")); ) { p += 2; s("  "); while (*p && *p != '\n') put(*p++); end(); }
  store(T "trace", ""); store(T "events/raw_syscalls/sys_enter/filter", "0"); store(T "events/raw_syscalls/sys_exit/filter", "0"); store(T "set_event_pid", "");
  for (int e = 0; e < 2; e++) {
    long id = read_num(e ? T "events/raw_syscalls/sys_exit/id" : T "events/raw_syscalls/sys_enter/id"); struct perf_event_attr a; memset(&a, 0, sizeof a); a.type = PERF_TYPE_TRACEPOINT; a.size = sizeof a; a.config = id; a.sample_period = 1; a.sample_type = PERF_SAMPLE_RAW; a.disabled = 1;
    f = C5(perf_event_open, &a, 0, -1, -1, 0); if (f < 0) { tell("perf's event", 1, f); continue; } struct perf_event_mmap_page *m = (void *)C6(mmap, 0, 5 * 4096, 3, 1, f, 0); long there = (u64)m < -4095UL, flt = C3(ioctl, f, PERF_EVENT_IOC_SET_FILTER, "id == 173"); C3(ioctl, f, PERF_EVENT_IOC_ENABLE, 0);
    for (int i = 0; i < 5; i++) C6(getppid, 7, 8, 9, 10, 11, 12); C3(ioctl, f, PERF_EVENT_IOC_DISABLE, 0); u64 count = 0; C3(read, f, &count, 8); tell(e ? "perf, five calls left: mapped, filter, counted, records" : "perf, five calls entered: mapped, filter, counted, records", 4, there, flt, count, L(there && m->data_head > 0));
    if (there && m->data_head) { u32 *r = (u32 *)((u8 *)m + 4096); u8 *raw = (u8 *)r + 8 + 4; long id_, v; memcpy(&id_, raw + 8, 8); memcpy(&v, raw + 16, 8); tell("the first one: a sample, its call, its first argument or result", 3, L(r[0] == PERF_RECORD_SAMPLE), id_, v); } C1(close, f);
  }
  struct perf_event_attr a; static volatile u64 cell __attribute__((aligned(8))); for (int e = 0; e < 2; e++) { memset(&a, 0, sizeof a); a.type = PERF_TYPE_BREAKPOINT; a.size = sizeof a; a.bp_type = e ? HW_BREAKPOINT_X : HW_BREAKPOINT_W; a.bp_addr = e ? (u64)falls : (u64)&cell; a.bp_len = e ? 4 : 8; a.exclude_kernel = 1; a.exclude_hv = 1;
    f = C5(perf_event_open, &a, 0, -1, -1, 0); u64 count = 0; if (f >= 0) { if (!e) for (int i = 0; i < 7; i++) cell = i; C3(read, f, &count, 8); C1(close, f); } tell(e ? "perf's own breakpoint, not reached" : "perf's own watchpoint, seven writes", 2, L(f >= 0), count); }
}

#define CPU1 "/sys/devices/system/cpu/cpu1/online"
static void processors(void) {
  u64 all = 0, two = 2, one = 1; C3(sched_getaffinity, 0, 8, &all); long k = load(CPU1); if (k < 0) { tell("a second processor", 1, 0); return; } tell("a second processor", 1, 1);
  for (int i = 0; i < 2; i++) {
    long p = untraced(sleeps); C3(sched_setaffinity, p, 8, &two); k = store(CPU1, "0"); tell("off: result, says so", 2, k, read_num(CPU1)); tell("a process that was bound to it lives", 1, C2(kill, p, 0)); C2(kill, p, SIGKILL); how_ended(p); tell("bound to one that is off", 1, C3(sched_setaffinity, 0, 8, &two));
    k = store(CPU1, "1"); tell("on: result, says so", 2, k, read_num(CPU1)); k = C3(sched_setaffinity, 0, 8, &two); u32 cpu = 9; C3(getcpu, &cpu, 0, 0); long t = now_ms(); nap(20); tell("we run on it, sleep on it", 3, k, L(cpu), L(now_ms() - t >= 20)); C3(sched_setaffinity, 0, 8, &all);
  }
}

void files(void) {
  if (C0(getppid) != 1) { s("not a child of process 1, nothing done"); end(); return; } catch_all();
  C3(mkdirat, -100, "/proc", 0755); C3(mkdirat, -100, "/sys", 0755); tell("proc and sys mounted", 2, C5(mount, "proc", "/proc", "proc", 0, 0), C5(mount, "sysfs", "/sys", "sysfs", 0, 0));
  long k = load("/proc/interrupts"); tell("/proc/interrupts: there, a timer's line, the controller's name, calls between processors", 4, L(k > 100), L(times("arch_timer") > 0), L(times("GIC") > 0), L(times("IPI0") > 0));
  long yes = 0; char n[80]; for (int i = 1; i < 256; i++) { name(n, "/proc/irq/", i, "/smp_affinity"); if (load(n) < 0) continue; yes += store(n, "1") == 0; } tell("interrupts sent to the first processor: some could", 1, L(yes > 0));
  yes = 0; for (int i = 1; i < 256; i++) { name(n, "/proc/irq/", i, "/smp_affinity"); if (load(n) < 0) continue; yes += store(n, "2") == 0; store(n, "1"); } u64 all = 0; C3(sched_getaffinity, 0, 8, &all); tell("to the second: some could, as there is one", 1, L((yes > 0) == !!(all & 2))); nap(20);
  load("/sys/devices/system/clocksource/clocksource0/current_clocksource"); s("the clock's source: "); s(find(text, "arch_sys_counter") ? "arch_sys_counter" : "another"); end(); k = store("/sys/devices/system/clocksource/clocksource0/current_clocksource", "arch_sys_counter"); tell("chosen again", 1, k);
  load("/proc/timer_list"); tell("/proc/timer_list: names the timer", 1, L(times("arch_sys_timer") > 0)); load("/proc/cpuinfo"); tell("/proc/cpuinfo: processors as many as we may use", 1, L(times("processor\t") == !!(all & 1) + !!(all & 2) + !!(all & 4) + !!(all & 8)));

  long p = untraced(sleeps); nap(30); name(n, "/proc/", p, "/wchan"); k = load(n); tell("where a sleeper waits: a name", 1, L(k > 1)); name(n, "/proc/", p, "/syscall"); load(n); s("its call: "); for (int i = 0; text[i] && text[i] != ' '; i++) put(text[i]); end();
  name(n, "/proc/", p, "/stack"); k = load(n); tell("its stack: lines, one of them a call's entry", 2, L(times("\n") >= 3), L(times("el0t_64_sync") > 0)); name(n, "/proc/", p, "/stat"); tell("its stat", 1, L(load(n) > 50)); C2(kill, p, SIGKILL); how_ended(p);
  k = load("/proc/self/stack"); tell("our own stack", 1, L(k > 0)); k = load("/proc/self/auxv"); tell("our auxv: pairs of 16", 1, L(k > 0 && k % 16 == 0)); load("/proc/self/maps"); tell("our maps: the vdso, the stack", 2, times("[vdso]"), times("[stack]")); k = load("/proc/self/smaps"); tell("smaps", 1, L(k > 1000));

  tracing();
  s("32-bit: swp left alone and done by the kernel; barriers left alone, done by the kernel, done by the machine"); end(); static const struct { const char *file, *v, *arg; } set[] = { { "/proc/sys/abi/swp", "0", "swp" }, { "/proc/sys/abi/swp", "1", "swp" }, { "/proc/sys/abi/cp15_barrier", "0", "barriers" }, { "/proc/sys/abi/cp15_barrier", "1", "barriers" }, { "/proc/sys/abi/cp15_barrier", "2", "barriers" } };
  for (int i = 0; i < 5; i++) { k = store(set[i].file, set[i].v); long r = a32_with(set[i].arg); s(set[i].file + 14); s(" = "); s(set[i].v); tell(": written, its end", 2, k, r); }

  s("shown: what the kernel says next of four that fall is its own, with numbers of a run"); end(); k = store("/proc/sys/debug/exception-trace", "1"); void (*f[])(void) = { falls, undef, traps_, odd_pc }; long got[4]; for (int i = 0; i < 4; i++) got[i] = how_ended(untraced(f[i])); store("/proc/sys/debug/exception-trace", "0"); s("shown: told to, "); num(k); s(", signals"); for (int i = 0; i < 4; i++) put(' '), num(-got[i]); end();
  tell("told not to", 1, -how_ended(untraced(falls)));
  processors();
}
