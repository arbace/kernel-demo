/* One processor or two; the kernel's trace points for calls and signals; signals the other programs leave out. */
#include "abi.h"

/* ---- processors */
static volatile u32 where_is; static volatile int stop, over; static struct thread ot[8];
static int cpu(void) { u32 c = 99; sys(getcpu, &c, 0, 0); return c; }
static long only(u64 m) { return sys(sched_setaffinity, 0, 8, &m); }
/* two threads that hand a word to each other N times; X is the side, and the processor when there are two */
static u32 ball; static long rounds, both;
static long plays(long x) { if (both) only(1UL << x); for (long k = 0; k < rounds; k++) { while (__atomic_load_n(&ball, __ATOMIC_ACQUIRE) != x) sys(futex, &ball, 128, !x, 0, 0, 0); __atomic_store_n(&ball, !x, __ATOMIC_RELEASE); sys(futex, &ball, 129, 1, 0, 0, 0); } return cpu(); }
/* a file's timer set by a thread on processor X, which then leaves it */
static long tfd; static long sets(long x) { only(1UL << x); struct { ts_t every, first; } o = { { 0, 0 }, { 0, 60000000 } }; long r = sys(timerfd_settime, tfd, 0, &o, 0); only(1); return r; }
static long waits_long(long x) { only(1UL << x); long a = now_ms(); nap(80); a = now_ms() - a; return a >= 79 && a < 5000; }
static long soft(const char *w) { if (read_all("/proc/softirqs") < 0) return -1; u64 n = length(w); for (char *p = text; *p; p++) if (same(p, w, n)) { long v = 0; for (p += n; *p && *p != 10; ) { long k = 0; while (*p >= '0' && *p <= '9') k = 10 * k + *p++ - '0'; v += k; if (*p && *p != 10) p++; } return v; } return -1; }
static void softirqs(void) {
  long a = soft("TIMER:"), b = soft("SCHED:"), c = soft("RCU:"), d = soft("NET_RX:"); int v[2]; sys(socketpair, 1, 1, 0, v); long lim[2] = { 0, 40000 }; sys(setsockopt, v[0], 1, 20, lim, 16); sys(read, v[0], v, 1); tell("softirqs of timers, of the scheduler, of RCU: there; timers' go on", L(a >= 0), L(b >= 0), L(c >= 0), L(soft("TIMER:") > a)); int s_ = sys(socket, 2, 1, 0), u; if (s_ < 0) { tell("no network", s_); return; }
  struct { char name[16]; u16 flags; char pad[22]; } q = { "lo", 0x41 }; long k = sys(ioctl, s_, 0x8914, &q); struct { u16 af, port; u32 at; u64 z; } to = { 2, 0x3930, 0x0100007f, 0 }; u = sys(socket, 2, 2, 0); long r = sys(bind, u, &to, 16), sent = 0, came = 0; static char m[1024]; for (int n = 0; n < 5000; n++) { sent += sys(sendto, u, m, 100, 0x40, &to, 16) == 100; came += sys(recvfrom, u, m, 1024, 0, 0, 0) == 100; }
  tell("to itself by the loopback: up, bound, sent, come, softirqs of it at least as many as one in a hundred", k, r, sent, came, L(soft("NET_RX:") - d >= 50)); sys(close, s_); sys(close, u);
}
static long other(long x) { u64 m = 2; sys(sched_setaffinity, 0, 8, &m); u32 c = 9; sys(getcpu, &c, 0, 0); where_is = c; __atomic_store_n(&over, 1, __ATOMIC_RELEASE); while (!stop) sys(sched_yield); return 0; }
static void sleeper(void) { for (;;) nap(1000); }
static void ill(void) { asm volatile("udf #0"); }
static void bus(void) { asm volatile("adr x0, .\n add x0, x0, #2\n br x0" ::: "x0"); }
static void segv(void) { *(volatile int *)16 = 1; }
static char *number_in(char *p, long n) { char b[24]; int k = 0; do b[k++] = '0' + n % 10; while (n /= 10); while (k) *p++ = b[--k]; *p = 0; return p; }
void processors(void) {
  sys(syslog, 8, 0, 1); /* what the kernel says of processors that go and come has process numbers in it */
  u64 m[16] = { 0 }, one = 1, none = 0, far = 1UL << 40; u32 c = 9, node = 9; long n = sys(sched_getaffinity, 0, sizeof m, m), cpus = 0; for (u64 v = m[0]; v; v &= v - 1) cpus++;
  tell("processors, bytes of the mask", cpus, n); tell("on the first alone: asked, there, node", sys(sched_setaffinity, 0, 8, &one), (sys(getcpu, &c, &node, 0), L(c)), L(node)); tell("refused: on none, on one that isn't", sys(sched_setaffinity, 0, 8, &none), sys(sched_setaffinity, 0, 8, &far)); sys(sched_setaffinity, 0, 8, m);
  tell("barriers of all threads: asked before told, told, now", sys(membarrier, 8, 0, 0), sys(membarrier, 16, 0, 0), sys(membarrier, 8, 0, 0)); tell("of all processors; of the instructions", sys(membarrier, 1, 0, 0), sys(membarrier, 64, 0, 0), sys(membarrier, 32, 0, 0));
  long k = read_all("/proc/interrupts"); tell("interrupts: read, the clock's line, lines between processors", L(k > 0), L(times("arch_timer") > 0), L(times("IPI")));
  if (cpus > 1) {
    over = 0; stop = 0; start_thread(&ot[0], other, 0); k = UNTIL(over, 2000); tell("a thread on the second: made, there", L(ot[0].made > 0), k, L(where_is));
    tell("  a barrier with both running", sys(membarrier, 8, 0, 0)); u8 *p = map(4096, 3); p[0] = 1; tell("  a page made read only, taken away, with both running", sys(mprotect, p, 4096, 1), sys(munmap, p, 4096));
    k = say("/sys/devices/system/cpu/cpu1/online", "0"); m[0] = 0; sys(sched_getaffinity, 0, sizeof m, m); u32 was = where_is; stop = 1; tell("the second taken away: result, left", k, L(m[0])); gone(&ot[0]);
    tell("on it", only(2)); k = say("/sys/devices/system/cpu/cpu1/online", "1"); u64 two = 2; long b = sys(sched_setaffinity, 0, 8, &two); c = 9; sys(getcpu, &c, 0, 0); tell("and back: result, on it, there", k, b, L(c)); sys(sched_setaffinity, 0, 8, m);
    /* what a thread leaves behind on a processor: a timer that comes; sleepers whose processor is taken away under them */
    tfd = sys(timerfd_create, 1, 0); u64 n1 = 0; k = now_ms(); start_thread(&ot[0], sets, 1); long g = gone(&ot[0]); b = sys(read, tfd, &n1, 8); k = now_ms() - k; tell("a timer set on the second by one that left it: set, read, once, fair", ot[0].result, b, L(n1), L(k >= 59 && k < 5000));
    only(1); k = now_ms(); start_thread(&ot[0], sets, 1); gone(&ot[0]); for (int j = 1; j < 5; j++) start_thread(&ot[j], waits_long, 1); nap(10); b = say("/sys/devices/system/cpu/cpu1/online", "0"); n1 = 0; long e = sys(read, tfd, &n1, 8); k = now_ms() - k; g = 0; for (int j = 1; j < 5; j++) g += gone(&ot[j]) + 10 * ot[j].result;
    tell("the second taken away under a timer and four sleepers: result; the timer, once, fair; over and fair (44)", b, e, L(n1), L(k >= 59 && k < 9000), g); tell("  and back", say("/sys/devices/system/cpu/cpu1/online", "1")); sys(sched_setaffinity, 0, 8, m); sys(close, tfd);
  } else tell("one processor; a second to take away", say("/sys/devices/system/cpu/cpu1/online", "0"));
  both = cpus > 1; rounds = 50000; ball = 0; for (int j = 0; j < 2; j++) start_thread(&ot[j], plays, j); k = 0; for (int j = 0; j < 2; j++) { long lim = now_ms() + 90000; while (!gone(&ot[j]) && now_ms() < lim) { } k += !ot[j].id; } tell("two that wake each other a hundred thousand times: over, the word at last", k, L(ball)); softirqs();
  long p = child(sleeper); nap(50); static char path[64]; memcpy(path, "/proc/", 6); char *e = number_in(path + 6, p);
  memcpy(e, "/wchan", 7); k = read_all(path); tell("what a sleeper waits in: told, by name", L(k > 0), L(k > 1 && text[0] > '9')); memcpy(e, "/syscall", 9); read_all(path); s("the call it is in: "); for (char *q = text; *q > ' '; q++) put(*q); end(); memcpy(e, "/stack", 7); k = read_all(path); tell("its stack: told, asleep in a call", L(k > 0), L(times("nanosleep") > 0)); sys(kill, p, KILL); state(p, 0);
  /* the kernel's own words about faults that nobody catches and about its processors go to its log, not to the console */
  tell("told to speak of faults", say("/proc/sys/debug/exception-trace", "1"), say("/proc/sys/kernel/print-fatal-signals", "1")); end_of("  a fault", state(child(segv), 0)); end_of("  no instruction", state(child(ill), 0)); end_of("  no place for one", state(child(bus), 0));
  say("/proc/sys/debug/exception-trace", "0"); say("/proc/sys/kernel/print-fatal-signals", "0"); tell("every processor asked where it is", say("/proc/sysrq-trigger", "l")); nap(100); n = sys(syslog, 3, text, sizeof text - 1); text[n > 0 ? n : 0] = 0; tell("in the log: faults, states of a program", L(times("unhandled ")), L(times("potentially unexpected fatal signal"))); sys(syslog, 5, 0, 0); sys(syslog, 8, 0, 7);
}

/* ---- trace points: the kernel's text of them, perf_event_open(2), bpf(2) */
struct perf { u32 type, size; u64 config, period, sample, read, flags; u32 wake, bp; u64 at, len, more[8]; };
static volatile int took; static void takes(int sig) { took++; }
static long number_of(const char *p) { long n = 0; if (read_all(p) < 0) return -1; for (char *q = text; *q >= '0' && *q <= '9'; q++) n = 10 * n + *q - '0'; return n; }
struct bpf { u8 op, regs; short off; int imm; };
void traces(void) {
  sys(mkdirat, -100, "/t", 0755); long a = sys(mount, "tracefs", "/t", "tracefs", 0, 0); tell("the place of trace points", a); if (a) return;
  static const char *ev[] = { "raw_syscalls/sys_enter", "raw_syscalls/sys_exit", "signal/signal_generate", "signal/signal_deliver" }; static char path[4][64], pid[24]; on(USR1, takes, 0); number_in(pid, sys(getpid)); say("/t/set_event_pid", pid);
  for (int k = 0; k < 4; k++) { memcpy(path[k], "/t/events/", 10); memcpy(path[k] + 10, ev[k], length(ev[k])); memcpy(path[k] + 10 + length(ev[k]), "/enable", 8); say(path[k], "1"); }
  for (int k = 0; k < 3; k++) sys(getppid); me(USR1); for (int k = 0; k < 4; k++) say(path[k], "0"); read_all("/t/trace"); s("three calls and a signal, in the kernel's text: in, out, sent, taken: "); num(times("sys_enter: NR 173 ")); put(' '); num(times("sys_exit: NR 173 = ")); put(' '); num(times("signal_generate: sig=10 ")); put(' '); num(times("signal_deliver: sig=10 ")); end();
  int f[4]; for (int k = 0; k < 4; k++) { memcpy(path[k] + 10 + length(ev[k]), "/id", 4); struct perf e = { .type = 2, .size = 64, .config = number_of(path[k]), .period = 1, .sample = 0x400 }; f[k] = sys(perf_event_open, &e, 0, -1, -1, 8); if (f[k] >= 0) sys(mmap, 0, 8192, 3, 1, f[k], 0); }
  u64 b[4], c[4]; for (int k = 0; k < 4; k++) memcpy(path[k] + 10 + length(ev[k]), "/enable", 8), say(path[k], "1"); sys(getppid); me(USR1); for (int k = 0; k < 4; k++) say(path[k], "0"); /* two that listen at each */
  for (int k = 0; k < 4; k++) sys(read, f[k], &b[k], 8); for (int k = 0; k < 3; k++) sys(getppid); me(USR1); for (int k = 0; k < 4; k++) sys(read, f[k], &c[k], 8);
  tell("the same counted, with the counting's own calls", L(c[0] - b[0]), L(c[1] - b[1]), L(c[2] - b[2]), L(c[3] - b[3])); for (int k = 0; k < 4; k++) sys(close, f[k]);
  /* a program at the same places: it counts this process's getppid, or its signals */
  static u32 mk[32] = { 2, 4, 8, 1 }; int map_ = sys(bpf, 0, mk, 72); tell("a map", L(map_ >= 0)); static const char *raw[] = { "sys_enter", "sys_exit", "signal_generate", "signal_deliver" }; int pr[4], at[4]; long good = 0;
  for (int k = 0; k < 4; k++) {
    struct bpf i[] = { { 0x79, 0x16, 8, 0 }, { 0x55, 0x06, 13, k ? 0 : N_getppid }, { 0x85, 0, 0, 14 }, { 0x77, 0, 0, 32 }, { 0x55, 0, 10, (int)sys(getpid) }, { 0x62, 0x0a, -4, 0 }, { 0xbf, 0xa2, 0, 0 }, { 0x07, 0x02, 0, -4 }, { 0x18, 0x11, 0, map_ }, { 0 }, { 0x85, 0, 0, 1 }, { 0x15, 0, 2, 0 }, { 0xb7, 1, 0, 1 }, { 0xdb, 0x10, 0, 0 }, { 0xb7, 0, 0, 0 }, { 0x95 } };
    if (k) i[1] = (struct bpf){ 0xb7, 6, 0, 0 }; i[4].off = 9; if (!k) i[1].off = 12; /* both to the last but one */
    static struct { u32 type, n; u64 insn, license; u32 level, size; u64 log; u32 more[24]; } ld; memset(&ld, 0, sizeof ld); ld.type = 17; ld.n = sizeof i / 8; ld.insn = (u64)i; ld.license = (u64)"GPL"; pr[k] = sys(bpf, 5, &ld, 120); if (pr[k] < 0) { tell("  not taken", L(k), L(pr[k])); continue; }
    struct { u64 name; u32 prog, pad; u64 cookie; } o = { (u64)raw[k], pr[k] }; at[k] = sys(bpf, 17, &o, 24); good += at[k] >= 0; if (k) sys(close, at[k]);
  }
  for (int k = 0; k < 3; k++) sys(getppid); u32 key = 0; u64 v = 0; struct { u32 fd, pad; u64 key, value, flags; } l = { map_, 0, (u64)&key, (u64)&v, 0 }; sys(bpf, 1, &l, 32); sys(close, at[0]); u64 w = v; sys(getppid); sys(bpf, 1, &l, 32); tell("programs at the four places", good);
  tell("getppid counted by the first: at least three; none after it is gone", L(w >= 3), L(v == w));
  for (int k = 2; k < 4; k++) { struct { u64 name; u32 prog, pad; u64 cookie; } o = { (u64)raw[k], pr[k] }; at[k] = sys(bpf, 17, &o, 24); } sys(bpf, 1, &l, 32); w = v; me(USR1); sys(bpf, 1, &l, 32); tell("a signal by the last two", L(v - w)); sys(close, at[2]); sys(close, at[3]); tell("signals taken in all", L(took));
}

/* the trace points of timers, interrupts and softirqs, by all three ways: the kernel's text, a count, a program; each event only as "seen" */
static const char *names[] = { "timer/timer_init", "timer/timer_start", "timer/timer_expire_entry", "timer/timer_expire_exit", "timer/timer_cancel", "timer/timer_base_idle", "timer/hrtimer_setup", "timer/hrtimer_start", "timer/hrtimer_expire_entry", "timer/hrtimer_expire_exit", "timer/hrtimer_cancel", "timer/hrtimer_rearm", "timer/hrtimer_start_expired", "timer/itimer_state", "timer/itimer_expire",
  "timer/tick_stop", "irq/irq_handler_entry", "irq/irq_handler_exit", "irq/softirq_entry", "irq/softirq_exit", "irq/softirq_raise", "irq/tasklet_entry", "irq/tasklet_exit" }; enum { NAMES = sizeof names / sizeof *names };
static void hears(int sig) { }
static void bustle(void) { on(ALRM, hears, 0); long it[4] = { 0, 3000, 0, 3000 }, no[4] = { 0 }, lim[2] = { 0, 9000 }; int v[2]; sys(socketpair, 1, 1, 0, v); sys(setsockopt, v[0], 1, 20, lim, 16); sys(setitimer, 0, it, 0); for (int k = 0; k < 6; k++) nap(4); sys(setitimer, 0, no, 0); for (int k = 0; k < 5; k++) { char c; sys(read, v[0], &c, 1); } /* these run out: nothing disturbs them now */ sys(close, v[0]); sys(close, v[1]); }
static const char *event_file(const char *ev, const char *what) { static char p[96]; u64 n = length(ev); memcpy(p, "/t/events/", 10); memcpy(p + 10, ev, n); p[10 + n] = '/'; memcpy(p + 11 + n, what, length(what) + 1); return p; }
void marks(void) {
  sys(mkdirat, -100, "/t", 0755); long a = sys(mount, "tracefs", "/t", "tracefs", 0, 0); if (a && a != -16) { tell("the place of trace points", a); return; }
  only(1); /* the counting below is the first processor's */ sys(close, file("/t/set_event_pid", 01001)); sys(close, file("/t/trace", 01001)); on(USR1, hears, 0); for (int g = 0; g < 2; g++) for (int k = 0; k < NAMES; k++) if ((names[k][0] == 'i') == g) say(event_file(names[k], "enable"), "1"); bustle(); for (int k = 0; k < NAMES; k++) say(event_file(names[k], "enable"), "0");
  long seen[NAMES] = { 0 }, f = file("/t/trace", 0), n, all = 0; u64 have = 0; while ((n = sys(read, f, text + have, sizeof text - 1 - have)) > 0) { text[have + n] = 0; all += n; for (int k = 0; k < NAMES; k++) { const char *w = names[k]; while (*w++ != '/') { } static char q[40]; q[0] = ' '; u64 m = length(w); memcpy(q + 1, w, m); q[m + 1] = ':'; q[m + 2] = 0; seen[k] += times(q); } have = 0; }
  sys(close, f); static int fd[NAMES]; for (int k = 0; k < NAMES; k++) { struct perf e = { .type = 2, .size = 64, .config = number_of(event_file(names[k], "id")), .period = 1, .sample = 0x400 }; fd[k] = sys(perf_event_open, &e, -1, 0, -1, 8); if (fd[k] >= 0) sys(mmap, 0, 8192, 3, 1, fd[k], 0); } bustle(); /* and once with two that listen at each place */ for (int k = 0; k < NAMES; k++) say(event_file(names[k], "enable"), "1"); bustle(); for (int k = 0; k < NAMES; k++) say(event_file(names[k], "enable"), "0"); u64 c[NAMES] = { 0 }; for (int k = 0; k < NAMES; k++) { sys(read, fd[k], &c[k], 8); sys(close, fd[k]); }
  static u32 mk[32] = { 2, 4, 8, NAMES }; int map_ = sys(bpf, 0, mk, 72); static int at[NAMES]; long loaded[NAMES]; for (int k = 0; k < NAMES; k++) { struct bpf i[] = { { 0x62, 0x0a, -4, k }, { 0xbf, 0xa2, 0, 0 }, { 0x07, 0x02, 0, -4 }, { 0x18, 0x11, 0, map_ }, { 0 }, { 0x85, 0, 0, 1 }, { 0x15, 0, 2, 0 }, { 0xb7, 1, 0, 1 }, { 0xdb, 0x10, 0, 0 }, { 0xb7, 0, 0, 0 }, { 0x95 } };
    static struct { u32 type, n; u64 insn, license; u32 level, size; u64 log; u32 more[24]; } ld; memset(&ld, 0, sizeof ld); ld.type = 17; ld.n = sizeof i / 8; ld.insn = (u64)i; ld.license = (u64)"GPL"; int p = sys(bpf, 5, &ld, 120); const char *w = names[k]; while (*w++ != '/') { } struct { u64 name; u32 prog, pad; u64 cookie; } o = { (u64)w, p }; at[k] = sys(bpf, 17, &o, 24); loaded[k] = at[k] >= 0; }
  bustle(); for (u32 k = 0; k < NAMES; k++) { u64 v = 0; struct { u32 fd, pad; u64 key, value, flags; } l = { map_, 0, (u64)&k, (u64)&v, 0 }; sys(bpf, 1, &l, 32); if (at[k] >= 0) sys(close, at[k]); s("  "); s(names[k]); tell(": in the text, counted, by a program", L(seen[k] > 0), L(c[k] > 0), loaded[k] ? L(v > 0) : at[k]); }
}

/* ---- signals the second leaves out: timers', a terminal's, a frozen process's, one that listens */
static volatile int ticks; static void tick(int sig) { ticks++; }
static void in_terminal(void) { sys(setsid); long f = file("/pts/0", 2); (void)f; for (;;) nap(1000); }
static void waits(void) { for (;;) nap(20); }
typedef struct __attribute__((packed)) { u32 bits, pad; u64 data; } ev;
void rest(void) {
  long a, b, p, st; int id = -1; u64 e[8] = { 5, USR1, 0 }, every[4] = { 0, 10000000, 0, 10000000 }, none[4] = { 0 };
  on(USR1, tick, 0); a = sys(timer_create, 1, e, &id); b = sys(timer_settime, id, 0, every, 0); tell("a timer's signal: made, set, came", a, b, L(UNTIL(ticks >= 3, 2000)));
  mask(0, 1UL << 9); nap(40); on(USR1, (void *)1, 0); nap(40); mask(1, 1UL << 9); int was = ticks; nap(30); b = ticks - was; on(USR1, tick, 0); tell("ignored, then heard again", b, L(UNTIL(ticks > was + 2, 2000))); tell("away", sys(timer_settime, id, 0, none, 0), sys(timer_delete, id)); was = ticks; nap(40); tell("silent then", L(ticks - was));
  was = ticks; a = sys(tkill, sys(gettid), USR1); tell("tkill: result, came; to none", a, L(ticks - was), sys(tkill, -1, USR1));
  sys(mkdirat, -100, "/pts", 0755); a = sys(mount, "devpts", "/pts", "devpts", 0, 0); if (!a) { long m = file("/pts/ptmx", 2 | 0400); int zero = 0; b = sys(ioctl, m, 0x40045431, &zero); p = child(in_terminal); nap(100); long w = sys(write, m, "\003", 1); tell("a terminal: made, unlocked, its interrupt written", L(m >= 0), b, w); end_of("  its process", state(p, 0)); sys(close, m); } else tell("no terminals", a);
  p = child(waits); a = sys(ptrace, SEIZE, p, 0, 0); sys(kill, p, STOP); end_of("one followed without a stop, its signal", state(p, 0)); end_of("  handed to it, stopped", go(GO, p, STOP)); b = sys(ptrace, LISTEN, p, 0, 0); sys(kill, p, CONT); tell("listened to", a, b); end_of("  told that it goes on", state(p, 0)); end_of("  the signal itself", go(GO, p, 0)); sys(ptrace, GO, p, 0, CONT); sys(kill, p, KILL); end_of("  its end", state(p, 0));
  sys(mkdirat, -100, "/cg", 0755); a = sys(mount, "cgroup2", "/cg", "cgroup2", 0, 0); if (!a) { static char n[24]; sys(mkdirat, -100, "/cg/cold", 0755); p = child(waits); number_in(n, p); a = say("/cg/cold/cgroup.procs", n); b = say("/cg/cold/cgroup.freeze", "1"); long k = UNTIL((read_all("/cg/cold/cgroup.events"), times("frozen 1")), 2000); tell("a group made cold: into it, asked, it is", L(a > 0), b, k);
    say("/cg/cold/cgroup.freeze", "0"); k = UNTIL((read_all("/cg/cold/cgroup.events"), times("frozen 0")), 2000); say("/cg/cold/cgroup.kill", "1"); s("  warm again: "); num(k); s(", ended as a group: "); how(state(p, 0)); end(); }
  /* epoll and futexes: what the second leaves out */
  long q = sys(epoll_create1, 0), o = sys(epoll_create1, 0), f = sys(eventfd2, 1, 0); struct { u32 bits, pad; u64 data; } v = { 1, 0, 7 }, w = { 0, 0, 0 }; a = sys(epoll_ctl, q, 1, f, &v); v.data = 8; b = sys(epoll_ctl, o, 1, q, &v); tell("a watcher watched: into, into, found, its word", a, b, sys(epoll_pwait, o, &w, 1, 0, 0, 8), L(w.data));
  static char path[40] = "/proc/self/fdinfo/"; number_in(path + 18, q); read_all(path); struct { int fd; short want, got; } look = { (int)o, 1, 0 }; ts_t at_once = { 0, 0 }; tell("  the outer one looked at from outside", sys(ppoll, &look, 1, &at_once, 0, 8), L(look.got)); tell("what the kernel tells of it: one watched", L(times("tfd:"))); struct { u32 us; u16 budget; u8 prefer, pad; } par = { 100, 8, 0, 0 }; a = sys(ioctl, q, 0x40088a01, &par); memset(&par, 0, 8); b = sys(ioctl, q, 0x80088a02, &par); tell("how long it may look by itself: set, asked, 100, 8", a, b, L(par.us), L(par.budget)); par.us = 0; par.budget = 0; sys(ioctl, q, 0x40088a01, &par); tell("  no such request", sys(ioctl, q, 0x8a77, 0));
  static u32 word[2] __attribute__((aligned(8))) = { 5, (u32)-1 }; tell("futexes with a node; by the memory's rule; no such size", sys(futex_wake, word, ~0u, 1, 2 | 4 | 128), sys(futex_wake, word, ~0u, 1, 2 | 8 | 128), sys(futex_wake, word, ~0u, 1, 3 | 64)); tell("a table of futexes of one's own: slots asked, set, asked", sys(prctl, 78, 2, 0, 0, 0), sys(prctl, 78, 1, 16, 0, 0), sys(prctl, 78, 2, 0, 0, 0));
}

