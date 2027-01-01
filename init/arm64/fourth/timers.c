/* Time: nanosleep(2), clock_nanosleep(2), timerfd_create(2), timer_create(2), setitimer(2), and the order in which what is due comes. No time stands in a line, only whether something came too early or much too late. */
#include "abi.h"

static long ns_of(int clock) { ts_t t = { 0 }; sys(clock_gettime, clock, &t); return t.sec * 1000000000 + t.nsec; }
static ts_t at_ns(long n) { ts_t t = { n / 1000000000, n % 1000000000 }; return t; }
#define MS 1000000L
#define LATE (3000 * MS)
/* what a wait of N by clock C did: not too early, not much too late */
#define FAIR(from, n) L(ns_of(1) - (from) >= (n)), L(ns_of(1) - (from) < (n) + LATE)
static volatile int came, value, code; static volatile long came_in; static void comes(int sig, info_t *i, void *c) { came++; value = i->value; code = i->code; came_in = sys(gettid); }
static struct thread th[80];
static long interrupts(long pid) { nap(20); return sys(kill, pid, USR1); }
static volatile int spin; static long burns(long x) { while (!spin) { } return 0; }
struct its { ts_t every, first; };

static void sleeps(void) {
  ts_t z = { 0, 0 }, t = ms(5), left = { 7, 7 }, bad = { 0, 1000000000 }, neg = { -1, 0 }; long a = ns_of(1), r = sys(nanosleep, &t, 0); tell("5 ms: result, not too early, not much too late", r, FAIR(a, 5 * MS));
  tell("none at all; too many nanoseconds, less than none, an address that isn't", sys(nanosleep, &z, 0), sys(nanosleep, &bad, 0), sys(nanosleep, &neg, 0), sys(nanosleep, 16, 0));
  static const int clock[] = { 0, 1, 7, 11, 2, 3, 4, 5, 6, 8, 9, 10, 16, 99 }; static const char *name[] = { "real", "monotonic", "since the start", "atomic", "the process's own", "the thread's own", "raw", "real, coarse", "monotonic, coarse", "real, waking", "since the start, waking", "one long gone", "auxiliary", "none such" };
  for (int k = 0; k < 14; k++) {
    s("the clock "); s(name[k]); s(": resolution, goes on; asleep: result, fair; to a moment: result, fair; to one that has been:"); ts_t res; long q = sys(clock_getres, clock[k], &res), x = ns_of(clock[k]); q = q ? q : 0; put(' '); num(q); long y = ns_of(clock[k]); put(' '); num(y >= x);
    if (clock[k] == 2) spin = 0, start_thread(&th[0], burns, 0); /* its time goes on only while someone works, and twice as fast while two do */
    t = ms(5); a = ns_of(1); r = sys(clock_nanosleep, clock[k], 0, &t, 0); put(' '); num(r); if (!r) { put(' '); num(ns_of(1) - a >= (clock[k] == 2 ? 2 : 4) * MS); put(' '); num(ns_of(1) - a < LATE); }
    a = ns_of(1); t = at_ns(ns_of(clock[k]) + 5 * MS); r = sys(clock_nanosleep, clock[k], 1, &t, 0); put(' '); num(r); if (!r) { put(' '); num(ns_of(1) - a >= (clock[k] == 2 ? 2 : 4) * MS); put(' '); num(ns_of(1) - a < LATE); } t = at_ns(1); put(' '); num(sys(clock_nanosleep, clock[k], 1, &t, 0)); end();
    if (clock[k] == 2) spin = 1, gone(&th[0]);
  }
  on(USR1, comes, SIGINFO); long p = sys(getpid); start_thread(&th[0], interrupts, p); mask(1, 0); t = ms(5000); r = sys(nanosleep, &t, &left); tell("broken off by a signal: result, some left, less than all", r, L(left.sec * 1000000000 + left.nsec > 0), L(left.sec < 5)); gone(&th[0]);
  start_thread(&th[0], interrupts, p); left.sec = 77; t = at_ns(ns_of(1) + 5000 * MS); r = sys(clock_nanosleep, 1, 1, &t, &left); tell("the same to a moment: nothing said of the rest", r, L(left.sec == 77)); gone(&th[0]);
  on(CONT, 0, 0); /* a stop in the midst of a sleep: the call goes on by itself */
  a = ns_of(1); p = sys(clone, CHLD, 0, 0, 0, 0); if (!p) { t = ms(200); a = ns_of(1); r = sys(nanosleep, &t, 0); sys(exit_group, r ? 1 : ns_of(1) - a < 200 * MS ? 2 : 42); } nap(30); sys(kill, p, STOP); state(p, 2); nap(30); sys(kill, p, CONT); end_of("a sleep with a stop in it (42)", state(p, 0));
}
static void by_file(void) {
  struct its o = { { 0, 0 }, { 0, 10 * MS } }, i = { { 0, 5 * MS }, { 0, 5 * MS } }, none = { { 0 } }, was = { { 0 } }, now; u64 n = 0; int f = sys(timerfd_create, 1, 04000), g = sys(timerfd_create, 0, 0); struct { int fd; short want, got; } p = { f, 1, 0 };
  tell("refused: a clock, a flag, no timer, a time, an address", sys(timerfd_create, 99, 0), sys(timerfd_create, 1, 1), sys(timerfd_settime, 1, 0, &o, 0), sys(timerfd_settime, f, 0, (&(struct its){ { 0, 0 }, { 0, -1 } }), 0), sys(timerfd_settime, f, 0, 16, 0)); tell("  a flag of its setting, a short read", sys(timerfd_settime, f, 8, &o, 0), sys(read, f, &n, 4));
  tell("read before it is set", sys(read, f, &n, 8)); long a = ns_of(1), r = sys(timerfd_settime, f, 0, &o, 0); sys(timerfd_gettime, f, &now); long k = sys(read, f, &n, 8); tell("once in 10 ms: set, something left, no more than that; read too early", r, L(now.first.nsec > 0), L(now.first.nsec <= 10 * MS), k);
  ts_t lim = ms(4000); r = sys(ppoll, &p, 1, &lim, 0, 8); long e = L(p.got); n = 0; k = sys(read, f, &n, 8); tell("  waited for: files, state, read, times, fair", r, e, k, L(n), FAIR(a, 10 * MS)); tell("  once more", sys(read, f, &n, 8)); sys(timerfd_gettime, f, &now); tell("  nothing left", L(now.first.nsec), L(now.first.sec));
  a = ns_of(1); r = sys(timerfd_settime, g, 0, &i, 0); long sum = 0, reads = 0; while (sum < 6) { sys(read, g, &n, 8); sum += n; reads++; } tell("every 5 ms, read as they come: set, fair", r, FAIR(a, 30 * MS)); nap(42); n = 0; sys(read, g, &n, 8); tell("  left alone for 42 ms: at least eight at once", L(n >= 8), L(n < 700));
  r = sys(timerfd_settime, g, 0, &none, &was); tell("  put off: result, what it was: every, left", r, L(was.every.nsec == 5 * MS), L(was.first.nsec <= 5 * MS)); i.every.nsec = 0; i.first = at_ns(1); a = ns_of(1); r = sys(timerfd_settime, f, 1, &i, 0); nap(1); n = 0; k = sys(read, f, &n, 8); tell("to a moment that has been", r, k, L(n));
  i.every = at_ns(10 * MS); i.first = at_ns(ns_of(1) - 105 * MS); r = sys(timerfd_settime, f, 1, &i, 0); nap(1); n = 0; k = sys(read, f, &n, 8); tell("  every 10 ms since 105 ms: eleven times at least", r, k, L(n >= 11), L(n < 400)); sys(timerfd_settime, f, 0, &none, 0);
  u64 ticks = 9; r = sys(ioctl, f, 0x40085400, &ticks); n = 0; k = sys(read, f, &n, 8); tell("times put in by hand", r, k, L(n)); tell("  a request that isn't", sys(ioctl, f, 0x5499, 0));
  /* a clock set anew: whoever asked is told, whoever waits by it to a moment sees it come */
  long real = ns_of(0); i.every = at_ns(0); i.first = at_ns(real + 50000 * MS); r = sys(timerfd_settime, g, 3, &i, 0); int h = sys(timerfd_create, 0, 0); long q = sys(timerfd_settime, h, 1, &i, 0); long mono = ns_of(1); ts_t t = at_ns(real + 100000 * MS); k = sys(clock_settime, 0, &t);
  n = 0; tell("the real clock set 100 s on: two timers set, the clock; the one that asked, the other: result, times", r, q, k, sys(read, g, &n, 8), sys(read, h, &n, 8), L(n)); t = at_ns(real + (ns_of(1) - mono)); tell("  set back", sys(clock_settime, 0, &t)); tell("  a clock that can't be set, a wrong time", sys(clock_settime, 1, &t), sys(clock_settime, 0, (&(ts_t){ 0, -5 })));
  static char path[40] = "/proc/self/fdinfo/", *q0 = path + 18; *q0 = '0' + f % 10; read_all(path); tell("what the kernel tells of it", L(times("clockid: 1")), L(times("it_interval"))); sys(close, f); sys(close, g); sys(close, h);
}
struct event { long value; int sig, how, tid, pad[11]; };
static long tid_waits(long x) { value = 0; mask(1, 1UL << (USR1 - 1)); x = UNTIL(came, 3000); return x && came_in == sys(gettid); }
static long take(u64 m, info_t *i, long lim) { ts_t t = ms(lim); return sys(rt_sigtimedwait, &m, i, &t, 8); }
static void by_signal(void) {
  int id = -1, no = -1; info_t i; struct its o = { { 0, 0 }, { 0, 10 * MS } }, many_ = { { 0, 2 * MS }, { 0, 2 * MS } }, none = { { 0 } }, now; struct event e = { 77, USR1, 0 }, w = { 0, 99, 0 }, h = { 0, USR1, 9 }, t = { 0, USR1, 4, 1 }, q = { 0, 0, 1 }; u64 u1 = 1UL << (USR1 - 1);
  tell("refused: a clock, a signal, a way, a thread of another, no such timer: set, asked, away", sys(timer_create, 99, &e, &no), sys(timer_create, 1, &w, &no), sys(timer_create, 1, &h, &no), sys(timer_create, 1, &t, &no), sys(timer_settime, 4711, 0, &o, 0), sys(timer_gettime, 4711, &now), sys(timer_delete, 4711));
  on(USR1, comes, SIGINFO); came = 0; long a = ns_of(1), r = sys(timer_create, 1, &e, &id), k = sys(timer_settime, id, 0, &o, 0); long b = UNTIL(came, 3000); tell("a signal in 10 ms: made, set, came, once, its value, its code, fair", r, k, b, L(came), L(value), L(code), FAIR(a, 10 * MS)); sys(timer_delete, id);
  sys(timer_create, 0, 0, &id); on(ALRM, comes, SIGINFO); came = 0; sys(timer_settime, id, 1, (&(struct its){ { 0, 0 }, at_ns(ns_of(0) + 10 * MS) }), 0); b = UNTIL(came, 3000); tell("one that names no signal, to a moment: SIGALRM came, its value its number", b, L(value == id)); sys(timer_delete, id);
  mask(0, u1); came = 0; start_thread(&th[0], tid_waits, 0); struct event me_ = { 5, USR1, 4, (int)th[0].made }; r = sys(timer_create, 1, &me_, &id); sys(timer_settime, id, 0, &o, 0); b = gone(&th[0]); tell("to one thread alone: made, over, taken by that one", r, b, th[0].result); sys(timer_delete, id);
  r = sys(timer_create, 1, &e, &id); sys(timer_settime, id, 0, &many_, 0); nap(41); k = take(u1, &i, 1000); long more = sys(timer_getoverrun, id); b = sys(timer_gettime, id, &now); tell("every 2 ms while nobody listens for 41: signal, the count of the missed at least nineteen, fair", k, L(more >= 19), L(more < 2000)); tell("  asked: result, every, left", b, L(now.every.nsec == 2 * MS), L(now.first.nsec > 0 && now.first.nsec <= 2 * MS));
  nap(10); r = sys(timer_delete, id); tell("taken away with its signal under way: result, the signal", r, take(u1, &i, 20)); r = sys(timer_create, 1, &e, &id); sys(timer_settime, id, 0, &many_, 0); nap(10); sys(timer_settime, id, 0, &none, 0); tell("put off with its signal under way: the signal", take(u1, &i, 20)); sys(timer_delete, id);
  r = sys(timer_create, 1, &q, &id); sys(timer_settime, id, 0, &many_, 0); nap(9); sys(timer_gettime, id, &now); tell("one that tells nobody: made, goes on", r, L(now.first.nsec > 0)); sys(timer_delete, id); mask(1, u1);
  /* the process's own time and the thread's */
  static const int own[] = { 2, 3 }; for (k = 0; k < 2; k++) { came = 0; r = sys(timer_create, own[k], &e, &id); a = ns_of(own[k]); sys(timer_settime, id, 0, &o, 0); while (!came && ns_of(own[k]) - a < LATE) { } tell(k ? "after 10 ms of the thread's work: made, came, fair" : "after 10 ms of the process's work: made, came, fair", r, L(came), L(ns_of(own[k]) - a >= 10 * MS), L(ns_of(own[k]) - a < LATE)); sys(timer_delete, id); }
  long all[4] = { 0, 10000, 0, 10000 }, was[4], no_[4] = { 0 }; static const int of[] = { ALRM, 26, 27 }; for (k = 0; k < 3; k++) { on(of[k], comes, SIGINFO); came = 0; a = ns_of(k ? 2 : 1); r = sys(setitimer, k, all, 0); while (came < 2 && ns_of(k ? 2 : 1) - a < LATE) { } long g = sys(getitimer, k, was); s(k == 0 ? "setitimer, the real clock's" : k == 1 ? "  the program's own" : "  with the kernel's for it"); tell(": set, came twice, not too early, told", r, L(came >= 2), L(ns_of(k ? 2 : 1) - a >= (k ? 12 : 20) * MS), g, L(was[1] == 10000)); sys(setitimer, k, no_, 0); }
  long s1[4] = { 0, 0, 100, 0 }, s2[4] = { 0, 0, 200, 0 }; sys(setitimer, 0, s1, 0); r = sys(setitimer, 0, s2, was); tell("an alarm in 100 s, another in its place: what the first had left, rounded up", r, was[2] + (was[3] > 0)); sys(setitimer, 0, no_, was); tell("  none, a wrong kind, a wrong time", L(was[2] + (was[3] > 0)), sys(setitimer, 3, all, 0), sys(setitimer, 0, ((long[]){ 0, 0, 0, 1000000 }), 0));
}
/* six timers, set out of order; then six for the same moment: a signal that queues tells them in the order in which they came */
static void in_order(void) {
  int id[6]; info_t i; u64 m = 1UL << 39; mask(0, m); static const int due[] = { 4, 1, 5, 0, 3, 2 }; for (int same_ = 0; same_ < 2; same_++) { long t0 = ns_of(1) + 30 * MS; for (int k = 0; k < 6; k++) { struct event e = { same_ ? k : due[k], 40, 0 }; sys(timer_create, 1, &e, &id[k]); }
    for (int k = 0; k < 6; k++) { struct its o = { { 0, 0 }, at_ns(t0 + (same_ ? 0 : due[k] * 3 * MS)) }; sys(timer_settime, id[k], 1, &o, 0); } nap(80); s(same_ ? "six for one moment, in the order set:" : "six set out of order, as they came:"); for (int k = 0; k < 6; k++) { long g = take(m, &i, 1000); put(' '); num(g < 0 ? g : i.value); } end(); for (int k = 0; k < 6; k++) sys(timer_delete, id[k]); }
}
void timers(void) {
  sleeps(); by_file(); by_signal(); in_order();
  static const char *mig = "/proc/sys/kernel/timer_migration"; long a = read_all(mig), was = text[0] - '0'; tell("timers that may move to a busy processor: told, as it was, off, on, neither", a, was, say(mig, "0"), say(mig, "1"), say(mig, "7")); nap(5);
}

/* ---- many at once: 3000 by file, a third taken back, a third moved; 1500 by signal; and waits with a limit in the kernel's coarse way, a socket's SO_RCVTIMEO, some cut short by what they wait for */
static int pair_[64][2]; static long receives(long k) { u8 c; long a = ns_of(1), lim = (k % 8 + 1) * (k % 3 == 2 ? 50 : 10); long tv[2] = { 0, lim * 1000 }; sys(setsockopt, pair_[k][0], 1, 20, tv, 16); long r = sys(recvfrom, pair_[k][0], &c, 1, 0, 0, 0), t = ns_of(1) - a; return r == 1 ? 1 : r != -11 ? 5 : t < (lim - 10) * MS ? 3 /* it counts in ticks: one tick less is in order */ : t >= lim * MS + LATE ? 4 : 2; }
static int fd[3000], tid[1500];
void many(void) {
  long lim[2] = { 4096, 4096 }, r = sys(setrlimit, 7, lim), made = 0, set = 0; for (int k = 0; k < 3000; k++) made += (fd[k] = sys(timerfd_create, 1, 04000)) >= 0; long t0 = ns_of(1) + 200 * MS; tell("many: allowed, made", r, made); if (made < 3000) return;
  for (int k = 0; k < 3000; k++) { struct its o = { { 0, 0 }, at_ns(t0 + k * 7919 % 3000 * 20000L) }; set += !sys(timerfd_settime, fd[k], 1, &o, 0); } for (int k = 0; k < 3000; k++) if (k % 3 == 1) { struct its o = { { 0 } }; sys(timerfd_settime, fd[k], 0, &o, 0); } else if (k % 3 == 2) { struct its o = { { 0, 0 }, at_ns(t0 + 100 * MS + k * 104729 % 3000 * 20000L) }; sys(timerfd_settime, fd[k], 1, &o, 0); }
  long early = 0; u64 n; for (int k = 0; k < 3000; k++) { long e = sys(read, fd[k], &n, 8); early += e == 8 && ns_of(1) < t0; } nap(t0 / MS - ns_of(1) / MS + 180); long got[3] = { 0 }, sum = 0; for (int k = 0; k < 3000; k++) if (sys(read, fd[k], &n, 8) == 8) got[k % 3]++, sum += n; tell("set; come too early; of a third each: left, taken back, moved; in all", set, early, got[0], got[1], got[2], sum); for (int k = 0; k < 3000; k++) sys(close, fd[k]);
  on(ALRM, (void *)1, 0); mask(0, 1UL << 39); made = 0; struct event e = { 0, 40, 0 }; for (int k = 0; k < 1500; k++) { e.value = k; made += !sys(timer_create, k % 2 ? 0 : 1, &e, &tid[k]); } t0 = ns_of(1) + 100 * MS; long shift = ns_of(0) - ns_of(1); set = 0; for (int k = 0; k < 1500; k++) { struct its o = { { 0, 0 }, at_ns(t0 + (k % 2 ? shift : 0) + k * 7919 % 1500 * 20000L) }; set += !sys(timer_settime, tid[k], 1, &o, 0); }
  long gone_ = 0; for (int k = 0; k < 1500; k += 5) gone_ += !sys(timer_delete, tid[k]); nap(400); info_t i; long c = 0, v = 0; while (take(1UL << 39, &i, 0) == 40) c++, v += i.value; tell("by signal, two clocks: made, set, taken away, came, the sum of their numbers", made, set, gone_, c, v); for (int k = 0; k < 1500; k++) if (k % 5) sys(timer_delete, tid[k]);
  long ok = 0; for (int k = 0; k < 64; k++) ok += !sys(socketpair, 1, 1, 0, pair_[k]); for (int k = 0; k < 64; k++) ok += start_thread(&th[k], receives, k) > 0; nap(5); for (int k = 0; k < 64; k += 3) if (k % 3 == 0) sys(write, pair_[k][1], "x", 1); long over = 0, by[6] = { 0 }; for (int k = 0; k < 64; k++) { over += gone(&th[k]); by[th[k].result > 0 ? th[k].result : 0]++; } tell("64 that wait by the coarse clock: ready, over; some served, served or out of time as asked; too early, much too late, otherwise", ok, over, by[1] >= 1, by[1] + by[2], by[3], by[4], by[0] + by[5]);
}
