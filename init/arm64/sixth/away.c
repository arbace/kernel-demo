/* A processor taken away and given back; the machine asleep until the clock chip wakes it; an image of the machine made and thrown away. */
#include "six.h"
#define CPU "/sys/devices/system/cpu/"
static struct thread w_; static volatile int at_, quit_; static void wanders(void *x) { while (!quit_) { u32 c = 0; C3(getcpu, &c, 0, 0); at_ = c + 1; nap(10); } }
void processor(void) {
  long l = last_cpu(); if (!l) { s("one processor: this part is left out"); end(); return; }
  char p[80], m[24]; name(p, CPU "cpu", l, "/online"); u64 b = 1UL << l; quit_ = 0; start_thread(&w_, wanders, 0); long r = C3(sched_setaffinity, w_.id, 8, &b); tell("a thread bound to the last processor: bound, there", 2, r, L(UNTIL(at_ == l + 1, 3000)));
  long c = irqs("rtc-pl031", -1); char q[64]; of_irq(q, "/proc/irq/", "/smp_affinity"); name(m, "", 1 << l, ""); tell("the clock chip's interrupt there too", 1, set(q, m)); int e = C2(timerfd_create, 1, 0); struct { ts_t i, v; } it = { ms(50), ms(50) }; C4(timerfd_settime, e, 0, &it, 0);
  for (int i = 0; i < 3; i++) {
    long a = set(p, "0"); tell("taken away: value, those left", 2, a, last_cpu()); at_ = 0; tell("  the thread goes on elsewhere", 1, L(UNTIL(at_ && at_ != l + 1, 3000))); u64 v = 0; C3(read, e, &v, 8); tell("  a timer too", 1, L(v > 0)); if (!i) { int f = open_("/dev/rtc0", 0); long b0 = irqs("rtc-pl031", -1), t = alarm_in(f, 2), k = told(f); tell("  an alarm: set, came, counted", 3, t, k & 255, L(irqs("rtc-pl031", -1) > b0)); C1(close, f); tell("  bound to it now, taken away again", 2, C3(sched_setaffinity, 0, 8, &b), set(p, "0")); C0(sync); C3(membarrier, 1, 0, 0); }
    a = set(p, "1"); tell("given back: value, again, all there", 3, a, set(p, "1"), L(last_cpu() == l)); r = C3(sched_setaffinity, w_.id, 8, &b); at_ = 0; tell("  the thread there again", 2, r, L(UNTIL(at_ == l + 1, 3000)));
  }
  quit_ = 1; tell("the thread ends", 1, L(gone(&w_))); C1(close, e); set(q, "1");
}
static long gap(void) { ts_t a, b; C2(clock_gettime, 7, &a); C2(clock_gettime, 1, &b); return (a.tv_sec - b.tv_sec) * 1000 + (a.tv_nsec - b.tv_nsec) / 1000000; }
static long boot(void) { ts_t a; C2(clock_gettime, 7, &a); return a.tv_sec * 1000 + a.tv_nsec / 1000000; }
void sleep_(void) {
  long r = load("/sys/power/state"); tell("the machine can sleep: read, freeze, disk", 3, L(r > 0), L(!!find(text, "freeze")), L(!!find(text, "disk"))); tell("no such sleep", 1, set("/sys/power/state", "moon")); tell("how often something woke it: can be read", 1, L(load("/sys/power/wakeup_count") > 0)); char p[64]; if (irqs("rtc-pl031", -1) >= 0) { of_irq(p, "/sys/kernel/irq/", "/wakeup"); line_of("the clock chip's interrupt wakes", p); }
  int f = open_("/dev/rtc0", 0); long b = boot(), a = alarm_in(f, 4); if (a) { tell("no alarm, no sleep", 1, a); return; } r = set("/sys/power/state", "freeze"); long d = boot() - b; tell("asleep until an alarm in 4 s: value, slept, by an alarm", 3, r, L(d >= 2000 && d < 60000), told(f)); C1(close, f);
  int e = C2(timerfd_create, 9, 0); struct { ts_t i, v; } it = { ms(0), ms(5000) }; r = C4(timerfd_settime, e, 0, &it, 0); if (e < 0 || r) { tell("no timer that wakes", 2, L(e), r); return; } b = boot(); r = set("/sys/power/state", "freeze"); d = boot() - b; u64 v = 0; long k = ready(e, 20000); C3(read, e, &v, 8); tell("asleep until a timer in 5 s: value, slept, came", 4, r, L(d >= 2000 && d < 60000), k, L(v)); it.v = ms(1000); C4(timerfd_settime, e, 0, &it, 0); r = set("/sys/power/state", "freeze"); k = ready(e, 20000); tell("a timer too near: refused, then came", 2, r, k); C1(close, e); long n = now_ms(); nap(30); tell("time goes on", 1, L(now_ms() - n >= 29));
}
static void nothing_(void) { }
void image(void) { long g = gap(), r = load("/sys/power/disk"); tell("an image: its way can be read", 1, L(r > 0)); r = set("/sys/power/state", "disk"); tell("made, with no place to write it", 1, r); long n = now_ms(); nap(30); tell("time goes on, the clocks no further back", 2, L(now_ms() - n >= 29), L(gap() >= g)); tell("a program begins and ends", 1, ends(untraced(nothing_))); }
