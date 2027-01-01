/* epoll(7), epoll_ctl(2), epoll_wait(2), with pipe(7), eventfd(2) and timerfd_create(2). */
#include "parts.h"

typedef struct epoll_event ev;
static long set(int e, int op, int f, u32 bits, u64 data) { ev v = { bits, data }; return C4(epoll_ctl, e, op, f, &v); }
static ev r[8];
static long waitfor(int e, int n, long limit) { memset(r, 0, sizeof r); return C6(epoll_pwait, e, r, n, limit, 0, 8); }
/* how many, and of each its data and its bits */
static void show(const char *w, int e, int n, long limit) {
  long k = waitfor(e, n, limit); s(w); s(": "); num(k); for (long i = 0; i < k; i++) { s(i ? ", " : "; "); num(r[i].data); s(" has "); hex(r[i].events); } end();
}
static long give(int f, u64 n) { return C3(write, f, &n, 8); }
static long take(int f) { u64 n = 0; long k = C3(read, f, &n, 8); return k < 0 ? k : L(n); }
static int fired; static void only(int sig) { fired++; }

static struct thread t[2]; static volatile long got[2]; static int ex[2];
static void exclusive(void *a) { ev v; long k = L(a); got[k] = C6(epoll_pwait, ex[k], &v, 1, 400, 0, 8); }
static int shared_e; static void waits(void *a) { ev v; got[0] = C6(epoll_pwait, shared_e, &v, 1, 2000, 0, 8) * 100 + v.data; }

void polls(void) {
  int e = C1(epoll_create1, 0x80000), p[2], q[2], n; long a, b;
  C2(pipe2, p, 04000); C2(pipe2, q, 04000); n = C2(eventfd2, 0, 04000);
  int plain = C2(memfd_create, "a64", 0);
  tell("made; wrong flags", 2, L(e >= 0), C1(epoll_create1, 1));
  a = set(e, EPOLL_CTL_ADD, p[0], EPOLLIN, 1); b = set(e, EPOLL_CTL_ADD, p[0], EPOLLIN, 1); tell("added, twice", 2, a, b);
  tell("refused: changed or taken out what isn't in, itself, no file, a plain file, no such operation, no event", 7, set(e, EPOLL_CTL_MOD, q[0], EPOLLIN, 1), set(e, EPOLL_CTL_DEL, q[0], 0, 0),
       set(e, EPOLL_CTL_ADD, e, EPOLLIN, 1), set(e, EPOLL_CTL_ADD, 999, EPOLLIN, 1), set(e, EPOLL_CTL_ADD, plain, EPOLLIN, 1), set(e, 9, p[0], EPOLLIN, 1), C4(epoll_ctl, e, EPOLL_CTL_ADD, q[0], 0));
  tell("wait refused: room for none, another file, an address that isn't", 3, waitfor(e, 0, 0), waitfor(p[0], 1, 0), (give(p[1], 1), C6(epoll_pwait, e, 16, 1, 0, 0, 8)));
  show("a pipe with something in it", e, 8, 0); show("and again", e, 8, 0); take(p[0]); show("read empty", e, 8, 0);
  a = now_ms(); b = waitfor(e, 8, 60); a = now_ms() - a; tell("60 ms: result, not too early, not much too late", 3, b, L(a >= 59), L(a < 2000));
  { ts_t d = ms(20); tell("20 ms by epoll_pwait2", 1, C6(epoll_pwait2, e, r, 8, &d, 0, 8)); }

  set(e, EPOLL_CTL_MOD, p[0], EPOLLIN | EPOLLET, 2); give(p[1], 1); show("edge: written", e, 8, 0); show("again", e, 8, 0); give(p[1], 1); show("written once more", e, 8, 0); take(p[0]); take(p[0]);
  set(e, EPOLL_CTL_MOD, p[0], EPOLLIN | EPOLLONESHOT, 3); give(p[1], 1); show("one shot: written", e, 8, 0); give(p[1], 1); show("written once more", e, 8, 0);
  set(e, EPOLL_CTL_MOD, p[0], EPOLLIN | EPOLLONESHOT, 4); show("armed again", e, 8, 0); take(p[0]); take(p[0]);

  set(e, EPOLL_CTL_MOD, p[0], EPOLLIN, 1); set(e, EPOLL_CTL_ADD, q[0], EPOLLIN, 2); set(e, EPOLL_CTL_ADD, n, EPOLLIN, 3);
  give(q[1], 1); give(n, 5); give(p[1], 1); show("three, two at a time", e, 2, 0); show("the next two", e, 2, 0); show("the next two", e, 2, 0);
  tell("read: eventfd's sum, nothing left", 2, take(n), take(n)); take(q[0]); show("the pipe alone", e, 8, 0); take(p[0]);
  set(e, EPOLL_CTL_ADD, q[1], EPOLLOUT, 4); show("room to write", e, 8, 0); C1(close, q[0]); show("no reader any more", e, 8, 0); C1(close, q[1]); show("closed", e, 8, 0);
  C1(close, p[1]); show("no writer any more", e, 8, 0); a = set(e, EPOLL_CTL_DEL, p[0], 0, 0); tell("taken out", 1, a); show("nothing", e, 8, 0);

  n = C2(eventfd2, 3, 04001); a = take(n); b = take(n); tell("a semaphore of 3: 1, 1, 1, none; its top refused", 5, a, b, take(n), take(n), give(n, ~0UL)); C1(close, n);
  int c = C2(timerfd_create, 1, 04000); struct __kernel_itimerspec one = { { 0, 0 }, { 0, 40000000 } }; set(e, EPOLL_CTL_ADD, c, EPOLLIN, 6);
  a = C4(timerfd_settime, c, 0, &one, 0); show("a clock of 40 ms", e, 8, 2000); tell("set, how often, once more", 3, a, take(c), take(c)); C1(close, c);

  int in = C1(epoll_create1, 0); n = C2(eventfd2, 0, 04000); set(in, EPOLL_CTL_ADD, n, EPOLLIN, 7);
  a = set(e, EPOLL_CTL_ADD, in, EPOLLIN, 8); b = set(in, EPOLL_CTL_ADD, e, EPOLLIN, 9); tell("one in the other, and back", 2, a, b);
  show("nothing yet", e, 8, 0); give(n, 1); show("from outside", e, 8, 0); show("from inside", in, 8, 0); take(n); show("empty again", e, 8, 0); C1(close, in);

  shared_e = e; set(e, EPOLL_CTL_ADD, n, EPOLLIN, 11); start_thread(&t[0], waits, 0); nap(60); give(n, 1); a = gone(&t[0]); tell("a thread that waited: gone, 100 and the data", 2, a, got[0]); take(n); set(e, EPOLL_CTL_DEL, n, 0, 0);
  for (long k = 0; k < 2; k++) ex[k] = C1(epoll_create1, 0), got[k] = -999;
  a = set(ex[0], EPOLL_CTL_ADD, n, EPOLLIN | EPOLLEXCLUSIVE | EPOLLET, 1); b = set(ex[1], EPOLL_CTL_ADD, n, EPOLLIN | EPOLLEXCLUSIVE | EPOLLET, 1);
  tell("exclusive: added, changed, with one shot", 4, a, b, set(ex[0], EPOLL_CTL_MOD, n, EPOLLIN, 1), set(e, EPOLL_CTL_ADD, n, EPOLLIN | EPOLLEXCLUSIVE | EPOLLONESHOT, 1));
  for (long k = 0; k < 2; k++) start_thread(&t[k], exclusive, (void *)k);
  nap(60); give(n, 1); a = gone(&t[0]) + gone(&t[1]); tell("gone, at least one woken, none broken off", 3, a, L(got[0] == 1 || got[1] == 1), L(got[0] >= 0 && got[1] >= 0));

  on(SIGUSR1, only, 0, 0); mask(SIG_BLOCK, MASK(SIGUSR1), 0); me(SIGUSR1); u64 none = 0; tell("a signal let in while it waits: result, caught", 2, C6(epoll_pwait, e, r, 8, 2000, &none, 8), L(fired)); mask(SIG_SETMASK, 0, 0);
  C1(close, n); C1(close, plain); C1(close, ex[0]); C1(close, ex[1]); C1(close, p[0]); a = C1(close, e); tell("closed, used after", 2, a, waitfor(e, 1, 0));
}
