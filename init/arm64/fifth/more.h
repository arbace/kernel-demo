/* What the parts of the fifth program share: a look at a thread's state by proc(5), files by name, calls the headers may not name yet. */
#pragma once
#include "follow.h"
#define P_(m) (1UL << ((m) - 1))
#define NEG(x) (-(long)(x))
static long size(const char *t) { long n = 0; while (t[n]) n++; return n; }
static const char *find(const char *in, const char *w) { long n = size(w); for (; *in; in++) { long i = 0; while (i < n && in[i] == w[i]) i++; if (i == n) return in; } return 0; }
static void name(char *to, const char *a, long n, const char *b) { char d[24]; int k = 0; while (*a) *to++ = *a++; do d[k++] = '0' + n % 10; while (n /= 10); while (k) *to++ = d[--k]; while (*b) *to++ = *b++; *to = 0; }
static long open_(const char *p, int how) { return C4(openat, -100, p, how, 0755); }
static char text[65536]; static long len;
static long load(const char *p) { long f = open_(p, 0); len = 0; text[0] = 0; if (f < 0) return f; long k; while (len < (long)sizeof text - 1 && (k = C3(read, f, text + len, sizeof text - 1 - len)) > 0) len += k; C1(close, f); text[len] = 0; return len; }
static long store(const char *p, const char *t) { long f = open_(p, 1); if (f < 0) return f; long k = C3(write, f, t, size(t)); C1(close, f); return k < 0 ? k : 0; }
static long make(const char *p, const char *t, int mode) { long f = C4(openat, -100, p, 0x241, mode); if (f < 0) return f; long k = C3(write, f, t, size(t)); C3(fchmod, f, mode, 0); C1(close, f); return k; }
static long times(const char *w) { long n = 0; for (const char *p = text; (p = find(p, w)); p++) n++; return n; }
static long read_num(const char *p) { long v = 0; if (load(p) < 0) return -1; for (char *c = text; *c >= '0' && *c <= '9'; c++) v = v * 10 + *c - '0'; return v; }
/* the letter of proc(5)'s state */
static int letter(long tid) { char n[40], b[400]; name(n, "/proc/", tid, "/stat"); long f = open_(n, 0); if (f < 0) return 0; long k = C3(read, f, b, 399), at_ = -1; C1(close, f); for (long i = 0; i < k; i++) if (b[i] == ')') at_ = i; return at_ < 0 || at_ + 2 >= k ? 0 : b[at_ + 2]; }
/* it waits in a call: seen twice */
static int asleep(long tid) { int k = 0; return UNTIL((k = letter(tid) == 'S' ? k + 1 : 0) >= 2, 3000); }
static long untraced(void (*f)(void)) { long p = C5(clone, SIGCHLD, 0, 0, 0, 0); if (!p) { f(); C1(exit_group, 0); for (;;) ; } return p; }
static long ends(long p) { int w = 0; long k = 0; if (!UNTIL((k = C4(wait4, p, &w, 0x40000001, 0)) != 0, 10000)) { C2(kill, p, SIGKILL); C4(wait4, p, &w, 0x40000000, 0); return -999; } return k == p ? w : k; }
static ts_t in(int clock, long n) { ts_t t; C2(clock_gettime, clock, &t); t.tv_nsec += n % 1000 * 1000000; t.tv_sec += n / 1000 + t.tv_nsec / 1000000000; t.tv_nsec %= 1000000000; return t; }
static volatile int came_n; static volatile int came_sig[64]; static volatile long came_val[64], came_code[64];
static void noted(int sig, siginfo_t *i, void *v) { int k = came_n; if (k < 64) { came_sig[k] = sig; came_code[k] = i->si_code; came_val[k] = i->si_int; } came_n = k + 1; }
static void note(int sig, u64 flags) { on(sig, noted, SA_SIGINFO | flags, 0); }
#define PAIR(f, flags) int f[2]; C2(pipe2, f, flags)
static long say_n(int fd, long n) { static u8 b[65536]; long t = 0; while (n > 0) { long k = C3(write, fd, b, n > 65536 ? 65536 : n); if (k < 0) return t ? t : k; t += k; n -= k; } return t; }
static long hear_n(int fd, long n) { static u8 b[65536]; return C3(read, fd, b, n > 65536 ? 65536 : n); }
struct pfd { int fd; short events, revents; };
static long poll1(int fd, int ev) { struct pfd p = { fd, ev, 0 }; ts_t z = { 0, 0 }; long k = C5(ppoll, &p, 1, &z, 0, 8); return k < 0 ? k : k ? p.revents : 0; }
static void sleeps(void) { nap(20000); }
