/* What the kernel tells of itself: tracefs' events by name (trace, enable, id) and perf_event_open(2) on the same. */
#include "six.h"
#define T "/sys/kernel/tracing/"
static char b_[33000]; static const char *path(const char *dir, const char *e, const char *f) { static char p[160]; char *t = p; const char *q[] = { T "events/", dir, "/", e, f }; for (int i = 0; i < 5; i++) for (const char *c = q[i]; *c; ) *t++ = *c++; *t = 0; return p; }
/* whether the trace has the event's own line "NAME: " */
static int in_trace(const char *e) { long f = open_(T "trace", 0), n = 0, k; if (f < 0) return 0; int got = 0; char w[64]; char *t = w; *t++ = ' '; for (const char *c = e; *c; ) *t++ = *c++; *t++ = ':'; *t++ = ' '; *t = 0; while (!got && (k = C3(read, f, b_ + n, 32000 - n)) > 0) { n += k; for (long i = 0; i < n; i++) if (!b_[i]) b_[i] = ' '; b_[n] = 0; got = !!find(b_, w); long keep = n > 200 ? 200 : n; memcpy(b_, b_ + n - keep, keep); n = keep; } C1(close, f); return got; }
static struct thread th[2]; static int log_f, both; static long read1;
static void reader(void *x) { static char r[2][4000]; long k = C3(read, x ? both : log_f, r[!!x], 4000); if (!x) read1 = k; }
static void does_child(void) { long p = C5(clone, SIGCHLD, 0, 0, 0, 0); if (!p) { C1(exit_group, 0); for (;;) ; } C4(wait4, p, 0, 0, 0); }
static void does_name(void) { C5(prctl, 15, "renamed", 0, 0, 0); }
static void does_prctl(void) { C5(prctl, 9999, 1, 2, 3, 4); }
static void does_log(void) { long f = open_("/dev/kmsg", 1); C3(write, f, "<6>arbace: for the console\n", 27); C1(close, f); nap(20); }
static void does_work(void) { nap(2500); C0(sync); }
/* /proc/kmsg read by one with an empty log holds the file's place; a second reader of the same open file waits for it */
static void does_wait(void) {
  log_f = open_("/proc/kmsg", 0x800); if (log_f < 0) return; while (C3(read, log_f, b_, 32000) > 0) ; C3(fcntl, log_f, 4, 0); both = C1(dup, log_f); start_thread(&th[0], reader, 0); asleep(th[0].id); start_thread(&th[1], reader, (void *)1); asleep(th[1].id); long f = open_("/dev/kmsg", 1); for (int i = 0; i < 20 && (th[0].id || th[1].id); i++) { C3(write, f, "<7>arbace: a line\n", 18); nap(20); } gone(&th[0]); gone(&th[1]); C1(close, f); C1(close, log_f); C1(close, both);
}
static volatile int stop_; static void turns(void *x) { u64 m = 2; C3(sched_setaffinity, 0, 8, &m); while (!stop_) ; }
static void does_ask(void) { u64 m = 1; C3(sched_setaffinity, 0, 8, &m); C3(membarrier, 16, 0, 0); stop_ = 0; start_thread(&th[0], turns, 0); nap(50); for (int i = 0; i < 20; i++) { C3(membarrier, 8, 0, 0); nap(2); } stop_ = 1; gone(&th[0]); m = 3; C3(sched_setaffinity, 0, 8, &m); }
static void does_alarm(void) { int f = open_("/dev/rtc0", 0); if (f < 0) return; alarm_in(f, 2); told(f); C1(close, f); }
static const struct { const char *dir, *e[4]; void (*f)(void); int two; } of[] = {
  { "task", { "task_newtask" }, does_child }, { "task", { "task_rename" }, does_name }, { "task", { "task_prctl_unknown" }, does_prctl }, { "printk", { "console" }, does_log },
  { "workqueue", { "workqueue_queue_work", "workqueue_activate_work", "workqueue_execute_start", "workqueue_execute_end" }, does_work }, { "lock", { "contention_begin", "contention_end", "contended_release" }, does_wait },
  { "irq", { "irq_handler_entry", "irq_handler_exit" }, does_alarm }, { "timer", { "tick_stop" }, does_work }, { "csd", { "csd_queue_cpu", "csd_function_entry", "csd_function_exit" }, does_ask, 1 } };
static long count_of(const char *dir, const char *e, int cpu) { long id = read_num(path(dir, e, "/id")); if (id <= 0) return -1; struct perf_event_attr a; memset(&a, 0, sizeof a); a.type = 2; a.size = sizeof a; a.config = id; a.sample_period = 1; a.sample_type = PERF_SAMPLE_RAW; return C5(perf_event_open, &a, -1, cpu, -1, 0); }
void traced(void) {
  long m = C5(mount, "tracefs", "/sys/kernel/tracing", "tracefs", 0, 0); tell("tracefs mounted, or there already", 1, L(m == 0 || m == -16)); long l = last_cpu(); set(T "tracing_on", "0"); set(T "events/enable", "0");
  for (u64 k = 0; k < sizeof of / sizeof *of; k++) {
    if (of[k].two && !l) continue; int n = 0; while (n < 4 && of[k].e[n]) n++;
    long f = C4(openat, -100, T "trace", 0x201, 0); C1(close, f); s("  traced:"); for (int i = 0; i < n; i++) set(path(of[k].dir, of[k].e[i], "/enable"), "1"); set(T "tracing_on", "1"); of[k].f(); set(T "tracing_on", "0"); for (int i = 0; i < n; i++) set(path(of[k].dir, of[k].e[i], "/enable"), "0");
    for (int i = 0; i < n; i++) { int g = in_trace(of[k].e[i]); put(' '); s(of[k].e[i]); put(' '); num(g); } end();
    long d[4][8]; int c = l > 7 ? 7 : l; s("  counted:"); for (int i = 0; i < n; i++) for (int j = 0; j <= c; j++) d[i][j] = count_of(of[k].dir, of[k].e[i], j); of[k].f(); for (int i = 0; i < n; i++) { u64 t = 0, v; long bad = 0; for (int j = 0; j <= c; j++) { if (d[i][j] < 0) { bad = d[i][j]; continue; } v = 0; C3(read, d[i][j], &v, 8); t += v; C1(close, d[i][j]); } put(' '); s(of[k].e[i]); put(' '); if (bad) num(bad); else num(t > 0); } end();
  }
  tell("a wrong word, no such event", 2, set(path("task", "task_newtask", "/enable"), "moon"), set(path("task", "task_moon", "/enable"), "1")); C5(prctl, 15, "init", 0, 0, 0);
}
