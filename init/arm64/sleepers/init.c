/* sleepers: what /proc/PID/wchan and /proc/PID/stack say of children that sleep in six ways, as process 1: proc(5), clone(2), futex(2), ppoll(2). The stacks are the kernel's own words. */
#include "../tiny.h"
static u8 b[2000];
static long read_all(const char *p) { long f = sys(56, -100, (long)p, 0, 0, 0, 0); if (f < 0) return f; long n = sys(63, f, (long)b, 1500, 0, 0, 0); sys(57, f, 0, 0, 0, 0, 0); b[n > 0 ? n : 0] = 0; return n; }
static void path(char *o, long p, const char *e) { const char *a = "/proc/"; while (*a) *o++ = *a++; char t[12]; int i = 0; do t[i++] = '0' + p % 10; while (p /= 10); while (i) *o++ = t[--i]; while ((*o++ = *e++)) ; }
static u32 word; static int fd[2];
static void sleep_in(int i) {
  u64 none = 0; struct { int f; short e, r; } q = { fd[0], 1, 0 };
  switch (i) {
  case 0: nap(9000000); break;
  case 1: sys(98, (long)&word, 0, 0, 0, 0, 0); break;
  case 2: sys(63, fd[0], (long)b, 1, 0, 0, 0); break;
  case 3: if (!child()) nap(9000000); sys(260, -1, 0, 0, 0, 0, 0); break;
  case 4: sys(133, (long)&none, 8, 0, 0, 0, 0); break;
  case 5: sys(73, (long)&q, 1, 0, 0, 8, 0);
  }
  leave(0);
}
__attribute__((used)) static void go(void) {
  console(); proc(); sys(59, (long)fd, 0, 0, 0, 0, 0);
  static const char *how[] = { "nanosleep", "a futex", "a pipe", "a child's end", "a signal", "poll" };
  for (int i = 0; i < 6; i++) {
    long c = child(); if (!c) sleep_in(i);
    nap(100); char p[40]; path(p, c, "/wchan"); long n = read_all(p); s(how[i]); s(": wchan: "); s(n > 0 ? (char *)b : "?"); end();
    path(p, c, "/stack"); n = read_all(p); s(how[i]); s(": stack:"); end(); if (n > 0) sys(64, 1, (long)b, n, 0, 0, 0); sys(129, c, 9, 0, 0, 0, 0);
  }
  off();
}
