/* eventfd(2), signalfd(2). */
#include "more.h"
#define NB 0x800
struct its { ts_t every, next; };
static struct thread th; static volatile long rv; static volatile u64 rd; static int fd_;
static void reads(void *x) { u64 v = 0; rv = C3(read, fd_, &v, 8); rd = v; }
static void adds(void *x) { u64 v = L(x); rv = C3(write, fd_, &v, 8); }
static long count(int fd) { u64 v = 0; long r = C3(read, fd, &v, 8); return r == 8 ? (long)v : r; }
static long add(int fd, u64 v) { return C3(write, fd, &v, 8); }
static void counters(void) {
  int e = C2(eventfd2, 5, NB), k, g; tell("begins at 5, then empty, written twice, read", 5, count(e), count(e), add(e, 3), add(e, 4), count(e)); tell("seven bytes, the largest and one, poll empty", 3, ({ u64 v; C3(read, e, &v, 7); }), add(e, -1), poll1(e, 5)); tell("the largest, full, poll, read", 4, add(e, -2), add(e, 1), poll1(e, 5), count(e)); C1(close, e);
  e = C2(eventfd2, 2, NB | 1); tell("one at a time", 3, count(e), count(e), count(e)); tell("a wrong flag", 1, C2(eventfd2, 0, 2)); C1(close, e); fd_ = e = C2(eventfd2, 0, 0); start_thread(&th, reads, 0); k = asleep(th.id); add(e, 9); g = gone(&th); tell("a reader waits: waited, ended, value, read", 4, L(k), L(g), rv, L(rd)); add(e, -2); start_thread(&th, adds, (void *)6); k = asleep(th.id); count(e); g = gone(&th); tell("a writer waits: waited, ended, value, there", 4, L(k), L(g), rv, count(e));
  char n[60]; name(n, "/proc/self/fdinfo/", e, ""); add(e, 0x2a); load(n); tell("fdinfo: its count", 1, L(times("eventfd-count:") == 1 && times("2a") >= 1)); C1(close, e);
}
struct sfd { u32 signo; int err, code; u32 pid, uid; int fd; u32 tid, band, overrun, trapno; int status, val; u64 ptr, utime, stime, addr; u8 pad[48]; } ; _Static_assert(sizeof(struct sfd) == 128, "signalfd_siginfo");
static struct sfd si[8]; static void reads_s(void *x) { rv = C3(read, fd_, si, sizeof si); }
struct info { int signo, err, code, none; int pid, uid; union { u64 v; int i; } val; u8 pad[96]; };
static long queue(int sig, int v) { struct info i; memset(&i, 0, sizeof i); i.code = -1; i.pid = C0(getpid); i.val.i = v; return C3(rt_sigqueueinfo, C0(getpid), sig, &i); }
static void taken(void) {
  u64 m = P_(SIGUSR1) | P_(SIGUSR2) | P_(SIGRTMIN + 1) | P_(SIGCHLD), kill9 = P_(SIGKILL); mask(0, m, 0); int f = C4(signalfd4, -1, &m, 8, NB | 0x80000), k, g; tell("a wrong flag, a wrong size, no such, not one", 4, C4(signalfd4, -1, &m, 8, 1), C4(signalfd4, -1, &m, 4, 0), C4(signalfd4, 99, &m, 8, 0), C4(signalfd4, 0, &m, 8, 0)); tell("none, poll, too short a place", 3, C3(read, f, si, sizeof si), poll1(f, 1), C3(read, f, si, 100));
  me(SIGUSR2); C2(kill, C0(getpid), SIGUSR1); queue(SIGRTMIN + 1, 7); queue(SIGRTMIN + 1, 8); tell("poll", 1, poll1(f, 1)); long r = C3(read, f, si, sizeof si); tell("four at once: bytes", 1, r); for (int i = 0; i < r / 128; i++) tell("  signal, code, ours, value", 4, L(si[i].signo), L(si[i].code), L(si[i].pid == (u32)C0(getpid)), L(si[i].val));
  long p = C5(clone, SIGCHLD, 0, 0, 0, 0); if (!p) C1(exit_group, 6); UNTIL(poll1(f, 1), 2000); r = C3(read, f, si, 128); tell("a child's end: bytes, signal, code, its number, its value", 5, r, L(si[0].signo), L(si[0].code), L(si[0].pid == p), L(si[0].status)); ends(p);
  me(SIGUSR1); m = P_(SIGUSR2); tell("asks for another alone: same descriptor, none, poll", 3, L(C4(signalfd4, f, &m, 8, 0) == f), C3(read, f, si, 128), poll1(f, 1)); m |= P_(SIGUSR1) | kill9; C4(signalfd4, f, &m, 8, 0); tell("for both again: it is there still", 2, C3(read, f, si, 128), L(si[0].signo)); char n[60]; name(n, "/proc/self/fdinfo/", f, ""); load(n); tell("fdinfo: its mask, without 9", 1, times("sigmask:\t0000000000000a00")); C1(close, f);
  fd_ = f = C4(signalfd4, -1, &m, 8, 0); start_thread(&th, reads_s, 0); k = asleep(th.id); C2(kill, C0(getpid), SIGUSR2); g = gone(&th); tell("a reader waits: waited, ended, bytes, signal", 4, L(k), L(g), rv, L(si[0].signo)); C1(close, f); mask(1, m, 0);
}
void events(void) { counters(); taken(); }
