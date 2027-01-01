/* pipe(7), pipe2(2), fcntl(2), splice(2), tee(2), vmsplice(2), fifo(7), ioctl_pipe's FIONREAD. */
#include "more.h"
#define SETSZ 1031
#define GETSZ 1032
#define NB 0x800
#define PACKETS 0x10000
struct iov { void *p; u64 n; };
static struct thread th; static volatile long rv; static int hand[2]; static u8 buf[65536], buf2[65536];
static void reads(void *x) { rv = C3(read, hand[0], buf, L(x)); }
static void writes(void *x) { rv = say_n(hand[1], L(x)); }
static void opens(void *x) { rv = open_("t4/fifo", L(x)); }
static long sum(const u8 *p, long n) { long t = 0; for (long i = 0; i < n; i++) t += p[i]; return t; }
static int left(int fd) { int n = -1; C3(ioctl, fd, 0x541b, &n); return n; }

static void sizes(void) {
  PAIR(p, NB); tell("a wrong flag, a bad place", 2, C2(pipe2, buf, 1), C2(pipe2, 8, 0)); tell("size; set to 1, 5000, none, 262144, 2 GiB and one", 6, C3(fcntl, p[0], GETSZ, 0), C3(fcntl, p[0], SETSZ, 1), C3(fcntl, p[1], SETSZ, 5000), C3(fcntl, p[1], SETSZ, 0), C3(fcntl, p[1], SETSZ, 262144), C3(fcntl, p[1], SETSZ, 0x80000001u));
  tell("filled: 100000, 200000, more", 3, say_n(p[1], 100000), say_n(p[1], 200000), say_n(p[1], 1)); tell("there; smaller than what is in it; read 65536; again; now smaller", 5, L(left(p[0])), C3(fcntl, p[1], SETSZ, 4096), hear_n(p[0], 65536), hear_n(p[0], 65536), C3(fcntl, p[1], SETSZ, 131072)); tell("the rest", 3, hear_n(p[0], 65536), hear_n(p[0], 65536), hear_n(p[0], 65536)); tell("poll: read end, write end", 2, poll1(p[0], 1), poll1(p[1], 4));
  for (int i = 0; i < 3; i++) { buf[0] = 'a' + i; C3(write, p[1], buf, 1); } struct iov v[3] = { { buf, 1 }, { buf2, 1 }, { buf + 1, 5 } }; long r = C3(readv, p[0], v, 3); tell("three small writes in one page, read in parts", 4, r, L(buf[0]), L(buf2[0]), L(buf[1])); tell("none left, a wrong end to read, to write, a seek, a read of nothing", 5, hear_n(p[0], 1), hear_n(p[1], 1), say_n(p[0], 1), C3(lseek, p[0], 0, 0), hear_n(p[0], 0));
  C3(write, p[1], buf, 5000); tell("a bad place: read, write, then what is left", 3, C3(read, p[0], 8, 10), C3(write, p[1], 8, 10), L(left(p[0]))); hear_n(p[0], 65536); note(SIGPIPE, 0); came_n = 0; C1(close, p[0]); r = say_n(p[1], 1); tell("no reader: value, signal, poll", 3, r, L(came_n == 1 && came_sig[0] == SIGPIPE), poll1(p[1], 4)); C1(close, p[1]);
  PAIR(q, NB); say_n(q[1], 10); C1(close, q[1]); long a = hear_n(q[0], 100), b = hear_n(q[0], 100); tell("no writer: what was left, the end, poll", 3, a, b, poll1(q[0], 1)); C1(close, q[0]);
}
static void packets(void) {
  PAIR(p, NB | PACKETS); say_n(p[1], 100); say_n(p[1], 200); say_n(p[1], 5000); tell("in packets: 100, 200, 4096 and the rest, each read whole", 4, hear_n(p[0], 9000), hear_n(p[0], 50), hear_n(p[0], 9000), hear_n(p[0], 9000)); tell("none", 1, hear_n(p[0], 1)); C3(fcntl, p[1], 4, NB); say_n(p[1], 3); say_n(p[1], 4); tell("the flag taken away: together", 1, hear_n(p[0], 100)); C1(close, p[0]); C1(close, p[1]);
}
static void waits(void) {
  C2(pipe2, hand, 0); start_thread(&th, reads, (void *)100); int k = asleep(th.id); say_n(hand[1], 7); int g = gone(&th); tell("a reader waits, seven come: waited, ended, value", 3, L(k), L(g), rv); rv = -9; start_thread(&th, writes, (void *)70000); k = asleep(th.id); long t = 0; while (t < 70000) { long n = hear_n(hand[0], 65536); if (n <= 0) break; t += n; } g = gone(&th); tell("a writer waits for room: waited, all read, ended, value", 4, L(k), t, L(g), rv);
  rv = -9; start_thread(&th, writes, (void *)300000); k = asleep(th.id); long r = C3(fcntl, hand[1], SETSZ, 1048576); g = gone(&th); tell("room made by the size: waited, size, ended, value, there", 5, L(k), r, L(g), rv, L(left(hand[0]))); C1(close, hand[0]); C1(close, hand[1]);
  C2(pipe2, hand, 0); on(SIGUSR1, noted, SA_SIGINFO, 0); start_thread(&th, reads, (void *)10); k = asleep(th.id); C3(tgkill, C0(getpid), th.id, SIGUSR1); g = gone(&th); tell("a signal ends a read: waited, ended, value", 3, L(k), L(g), rv); on(SIGUSR1, noted, SA_SIGINFO | SA_RESTART, 0); came_n = 0; start_thread(&th, reads, (void *)10); k = asleep(th.id); C3(tgkill, C0(getpid), th.id, SIGUSR1); UNTIL(came_n, 2000); k += asleep(th.id); say_n(hand[1], 3); g = gone(&th); tell("or it goes on: waited twice, ended, value", 3, L(k), L(g), rv);
  C3(fcntl, hand[0], 8, C0(getpid)); C3(fcntl, hand[0], 10, SIGRTMIN); C3(fcntl, hand[0], 4, 0x2000 | NB); note(SIGRTMIN, 0); came_n = 0; say_n(hand[1], 1); r = UNTIL(came_n, 1000); tell("told by a signal: came, which, code", 3, r, L(came_sig[0]), came_code[0]); C1(close, hand[0]); C1(close, hand[1]);
}
static void moved(void) {
  PAIR(p, NB); PAIR(q, NB); int m = C2(memfd_create, "f", 0); for (int i = 0; i < 20000; i++) buf[i] = i * 7; C3(write, m, buf, 20000); long want = sum(buf + 100, 9000), off = 100;
  long r = C6(splice, m, &off, p[1], 0, 9000, 0); tell("a file into a pipe: moved, its place now, there", 3, r, off, L(left(p[0]))); r = C4(tee, p[0], q[1], 65536, 0); tell("shown to a second: value, there, in the first still", 3, r, L(left(q[0])), L(left(p[0]))); r = C3(read, q[0], buf2, 65536); tell("the second's sum is right", 2, r, L(sum(buf2, r) == want));
  int o = C2(memfd_create, "o", 0); off = 5; r = C6(splice, p[0], 0, o, &off, 65536, 1); C3(lseek, o, 5, 0); long n = C3(read, o, buf2, 65536); tell("a pipe into a file: moved, read back, right, left", 4, r, n, L(sum(buf2, n) == want), L(left(p[0])));
  tell("none to move: from an empty pipe, two files, the same pipe, tee to itself, a wrong flag, a seek in a pipe", 6, C6(splice, p[0], 0, q[1], 0, 10, 2), C6(splice, m, 0, o, 0, 10, 0), C6(splice, p[0], 0, p[1], 0, 10, 0), C4(tee, p[0], p[1], 10, 0), C6(splice, m, 0, p[1], 0, 10, 64), C6(splice, m, 0, p[1], &off, 10, 0));
  say_n(p[1], 5000); r = C6(splice, p[0], 0, q[1], 0, 4500, 2); tell("pipe to pipe, a page and a part of one: moved, there, left", 3, r, L(left(q[0])), L(left(p[0]))); hear_n(p[0], 65536); hear_n(q[0], 65536);
  u8 *g = PAGES(4, 3, 0x22); for (int i = 0; i < 16384; i++) g[i] = i; struct iov v[2] = { { g, 8192 }, { g + 8192, 100 } }; r = C4(vmsplice, p[1], v, 2, 8); tell("our own pages given: value, there", 2, r, L(left(p[0]))); r = C6(splice, p[0], 0, o, 0, 65536, 1 | 4); n = C4(vmsplice, p[0], v, 1, 2); tell("into a file; taken back when empty", 2, r, n); say_n(p[1], 300); v[0].n = 1000; tell("taken into our memory", 1, C4(vmsplice, p[0], v, 1, 0)); C2(munmap, g, 16384);
  int a[2]; C4(socketpair, 1, 1, 0, a); say_n(p[1], 6000); r = C6(splice, p[0], 0, a[0], 0, 6000, 0); n = hear_n(a[1], 65536); tell("a pipe into a socket: moved, read", 2, r, n); say_n(a[0], 3000); r = C6(splice, a[1], 0, p[1], 0, 3000, 0); n = hear_n(p[0], 65536); tell("a socket into a pipe: moved, read", 2, r, n); off = 0; r = C4(sendfile, a[0], m, &off, 20000); long t = 0; while (t < 20000 && (n = hear_n(a[1], 65536)) > 0) t += n; tell("sendfile: sent, its place, read", 3, r, off, t);
  for (int i = 0; i < 2; i++) C1(close, a[i]), C1(close, p[i]), C1(close, q[i]); C1(close, m); C1(close, o);
}
static void named(void) {
  C3(mkdirat, -100, "t4", 0755); tell("a fifo: made, again", 2, C4(mknodat, -100, "t4/fifo", 010644, 0), C4(mknodat, -100, "t4/fifo", 010644, 0)); long w = open_("t4/fifo", 1 | NB), r = open_("t4/fifo", NB); tell("opened to write with no reader, to read", 2, w, L(r > 0)); w = open_("t4/fifo", 1 | NB); tell("now to write; three bytes through", 3, L(w > 0), say_n(w, 3), hear_n(r, 10)); C1(close, w); C1(close, r);
  rv = -9; start_thread(&th, opens, (void *)0); int k = asleep(th.id); w = open_("t4/fifo", 1); int g = gone(&th); tell("the reader waits for a writer: waited, opened, ended, its", 4, L(k), L(w > 0), L(g), L(rv > 0)); C1(close, w); tell("the end", 1, hear_n(rv, 1)); C1(close, rv); rv = -9; start_thread(&th, opens, (void *)1); k = asleep(th.id); r = open_("t4/fifo", 0); g = gone(&th); tell("the writer for a reader", 4, L(k), L(r > 0), L(g), L(rv > 0)); C1(close, r); C1(close, rv);
  r = open_("t4/fifo", 2); tell("both at once: opened, written, read", 3, L(r > 0), say_n(r, 5), hear_n(r, 10)); C1(close, r); on(SIGUSR1, noted, SA_SIGINFO, 0); start_thread(&th, opens, (void *)0); k = asleep(th.id); C3(tgkill, C0(getpid), th.id, SIGUSR1); g = gone(&th); tell("a signal ends an opening: waited, ended, value", 3, L(k), L(g), rv); tell("gone", 1, C3(unlinkat, -100, "t4/fifo", 0));
}
void pipes(void) { sizes(); packets(); waits(); moved(); named(); }
