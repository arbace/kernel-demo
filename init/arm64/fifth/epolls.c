/* epoll_create1(2), epoll_ctl(2), epoll_wait(2), kcmp(2), epoll(7). */
#include "more.h"
#define ONESHOT 0x40000000u
#define EDGE 0x80000000u
#define WAKEUP 0x20000000u
#define EXCL 0x10000000u
static struct epoll_event got[32];
static long set(int e, int op, int fd, u32 ev, u64 d) { struct epoll_event v = { ev, d }; return C4(epoll_ctl, e, op, fd, &v); }
static long ask(int e, int max, long t) { return C6(epoll_pwait, e, got, max, t, 0, 8); }
static void look(const char *w, int e) { long n = ask(e, 32, 0); s(w); s(": "); num(n); for (long i = 0; i < n; i++) put(' '), num(got[i].data), put('='), hex(got[i].events); end(); }
static int thread_e; static long thread_got, thread_data; static void waits(void *a) { struct epoll_event v; thread_got = C6(epoll_pwait, thread_e, &v, 1, 5000, 0, 8); thread_data = v.data; }
static struct thread th;
static void singles(int e) {
  PAIR(p, 0x800); PAIR(q, 0x800); long k; tell("a wrong flag", 1, C1(epoll_create1, 1));
  tell("add, again, another, take a third away, a wrong operation, no descriptor, itself", 7, set(e, 1, p[0], 1, 10), set(e, 1, p[0], 1, 10), set(e, 1, q[0], 1, 20), set(e, 2, p[1], 0, 0), set(e, 9, p[0], 1, 1), set(e, 1, 99, 1, 1), set(e, 1, e, 1, 1));
  tell("not an epoll, no room, a bad place for the change", 3, set(p[0], 1, q[0], 1, 1), ask(e, 0, 0), C4(epoll_ctl, e, 3, p[0], 8));
  look("nothing written", e); say_n(p[1], 3); look("level: once", e); look("and again", e); say_n(q[1], 1); look("both", e); tell("a bad place for the answers", 1, C6(epoll_pwait, e, 8, 4, 0, 0, 8)); hear_n(q[0], 1); look("the second read empty", e);
  tell("edge", 1, set(e, 3, p[0], 1 | EDGE, 11)); look("told once", e); look("not twice", e); say_n(p[1], 1); look("for each new write", e); hear_n(p[0], 2); look("not for what is left", e);
  tell("one shot", 1, set(e, 3, p[0], 1 | ONESHOT, 12)); look("one", e); say_n(p[1], 1); look("no more", e); set(e, 3, p[0], 1 | ONESHOT, 13); look("asked for anew", e);
  set(e, 1, q[1], 4, 30); look("room to write", e); long full = 0; while ((k = say_n(q[1], 4096)) > 0) full += k; set(e, 3, q[0], 0, 20); look("none when full", e); tell("full at", 1, full); hear_n(q[0], 4096); look("a page read", e); while (hear_n(q[0], 65536) > 0) ;
  C1(close, p[1]); set(e, 3, p[0], 1, 14); C1(close, q[0]); look("one end closed of each: hung up, error", e); C1(close, p[0]); C1(close, q[1]); look("the other ends too: gone from the set", e);
}
static void kinds(int e) {
  { PAIR(a, 0); int d = C1(dup, a[0]); set(e, 1, a[0], 1, 40); C1(close, a[0]); say_n(a[1], 1); look("closed, but a second name holds it", e); tell("taken away by the closed name", 1, set(e, 2, a[0], 0, 0)); C1(close, d); look("the second name closed", e); C1(close, a[1]); }
  { PAIR(a, 0); int x = C1(epoll_create1, 0); long r[4]; r[0] = set(e, 1, a[0], 1 | EXCL, 50); r[1] = set(e, 3, a[0], 1, 50); r[2] = set(e, 1, a[1], 4 | EXCL | ONESHOT, 51); r[3] = set(e, 1, x, 1 | EXCL, 52); C1(close, x); tell("exclusive: add, change, with one shot, of an epoll", 4, r[0], r[1], r[2], r[3]); say_n(a[1], 1); look("exclusive", e); C1(close, a[0]); C1(close, a[1]); }
  { PAIR(a, 0); long r[4]; r[0] = set(e, 1, a[0], 1 | WAKEUP, 60); r[1] = set(e, 3, a[0], 1, 60); r[2] = set(e, 3, a[0], 1 | WAKEUP, 60); r[3] = set(e, 2, a[0], 0, 0); tell("keeps the machine awake: add, change to not, back, take away", 4, r[0], r[1], r[2], r[3]); C1(close, a[0]); C1(close, a[1]); }
  { int m = C2(memfd_create, "m", 0); tell("a file that is always ready", 1, set(e, 1, m, 1, 1)); C1(close, m); }
  { int sv[2]; C4(socketpair, 1, 1, 0, sv); set(e, 1, sv[0], 1 | 0x2000, 90); C2(shutdown, sv[1], 1); look("a stream's other side has finished", e); C1(close, sv[1]); look("and gone", e); C1(close, sv[0]); }
}
static void nested(void) {
  int a[7], b = C1(epoll_create1, 0); for (int i = 0; i < 7; i++) a[i] = C1(epoll_create1, 0); PAIR(z, 0x800); set(a[0], 1, z[0], 1, 70); s("one in the other, six deep:"); for (int i = 1; i < 7; i++) put(' '), num(set(a[i], 1, a[i - 1], 1, 70 + i)); end();
  tell("a ring", 1, set(a[0], 1, a[2], 1, 1)); look("a chain of three, empty", a[2]); say_n(z[1], 1); look("full", a[2]); look("the middle one", a[1]); tell("poll sees them", 2, poll1(a[0], 1), poll1(a[3], 1)); hear_n(z[0], 1); tell("and not when empty", 2, poll1(a[0], 1), poll1(a[3], 1));
  set(b, 1, a[1], 1 | EDGE, 80); say_n(z[1], 1); look("edge on an epoll", b); look("not twice", b); for (int i = 0; i < 7; i++) C1(close, a[i]); look("closed", b); C1(close, b); C1(close, z[0]); C1(close, z[1]);
}
static void waiting(int e) {
  { int f[24][2]; long sum = 0, rounds = 0; for (int i = 0; i < 24; i++) { C2(pipe2, f[i], 0); set(e, 1, f[i][0], 1, i + 1); say_n(f[i][1], 1); } for (int r = 0; r < 6; r++) { long n = ask(e, 4, 0); rounds += n; for (long i = 0; i < n; i++) sum += got[i].data; } tell("24 ready, four at a time, six times: how many, their sum", 2, rounds, sum); for (int i = 0; i < 24; i++) { C1(close, f[i][0]); C1(close, f[i][1]); } }
  long k, t = now_ms(); k = ask(e, 1, 30); tell("30 ms with nothing: value, not early", 2, k, L(now_ms() - t >= 29)); ts_t w = { 0, 20000000 }, bad = { 0, 2000000000 }; t = now_ms(); k = C6(epoll_pwait2, e, got, 1, &w, 0, 8); tell("20 ms by the second call: value, not early, a wrong time", 3, k, L(now_ms() - t >= 19), C6(epoll_pwait2, e, got, 1, &bad, 0, 8));
  note(SIGUSR1, 0); mask(0, P_(SIGUSR1), 0); me(SIGUSR1); u64 none = 0; k = C6(epoll_pwait, e, got, 1, 2000, &none, 8); u64 now = 0; mask(0, 0, &now); tell("a signal let in for the wait: value, handled, held back again, a wrong mask size", 4, k, L(came_n), L(!!(now & P_(SIGUSR1))), C6(epoll_pwait, e, got, 1, 0, &none, 4)); mask(1, P_(SIGUSR1), 0);
  { PAIR(a, 0); set(e, 1, a[0], 1, 95); thread_e = e; start_thread(&th, waits, 0); int in_ = asleep(th.id); say_n(a[1], 1); int g = gone(&th); tell("a thread that waited: waited, ended, value, what", 4, L(in_), L(g), thread_got, thread_data); C1(close, a[0]); C1(close, a[1]); }
  { PAIR(a, 0); set(e, 1, a[0], 1 | ONESHOT, 5); long c = C5(clone, SIGCHLD, 0, 0, 0, 0); if (!c) { say_n(a[1], 1); C1(exit_group, ask(e, 4, 1000)); } long st = ends(c); tell("a child uses the set: its end; the one shot is spent for us too", 2, st >> 8, ask(e, 4, 0)); C1(close, a[0]); C1(close, a[1]); }
}
static void asked(int e) {
  PAIR(a, 0); PAIR(b, 0); set(e, 1, a[0], 1, 1); set(e, 1, b[0], 1, 2); struct { u32 e, fd, off; } x = { e, a[0], 0 }, y = { e, 98, 0 }; long me_ = C0(getpid), r0 = C5(kcmp, me_, me_, 7, a[0], &x), r1 = C5(kcmp, me_, me_, 7, b[0], &x), r2 = C5(kcmp, me_, me_, 7, a[0], &y); y.e = a[0]; long r3 = C5(kcmp, me_, me_, 7, a[0], &y); tell("kcmp: the set's file, another, none such, not a set", 4, r0, L(r1 > 0), r2, r3);
  char n[60]; name(n, "/proc/self/fdinfo/", e, ""); load(n); tell("fdinfo: descriptors in the set", 1, times("tfd:")); u64 par = 0; tell("busy polling: asked, a wrong ioctl", 2, C3(ioctl, e, 0x80088a02, &par), C3(ioctl, e, 0x1234, 0)); C1(close, a[0]); C1(close, a[1]); C1(close, b[0]); C1(close, b[1]);
}
void epolls(void) { int e = C1(epoll_create1, 0x80000); singles(e); kinds(e); nested(); waiting(e); asked(e); C1(close, e); }
