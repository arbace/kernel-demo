/* The program that the parts start anew: say WHAT: a number ends with it; other words tell what it was given. */
#include "parts.h"
long *start_sp; const char *say_at;
static int is(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *a == *b; }
static long length(const char *p) { long n = 0; while (p[n]) n++; return n; }
static void state_(void) {
  u64 m = 0, p = 0; mask(0, 0, &m); C2(rt_sigpending, &p, 8); struct act a[4]; int k[] = { SIGUSR1, SIGUSR2, SIGPIPE, SIGALRM }; for (int i = 0; i < 4; i++) C4(rt_sigaction, k[i], 0, &a[i], 8); stack_t st; C2(sigaltstack, 0, &st); char c[16] = ""; C5(prctl, 16, c, 0, 0, 0); struct { u64 a, b, c, d; } it = { 0 }; C2(getitimer, 0, &it); int id = 0;
  s("  say: held back "); hex(m); s(", waiting "); hex(p); s(", handlers"); for (int i = 0; i < 4; i++) put(' '), num((long)a[i].handler); s(", other stack "); num(st.ss_flags); s(", name "); s(c); s(", the first thread "); num(C0(getpid) == C0(gettid)); end(); s("  say: interval timer runs "); num(it.d > 0 || it.c > 0); s(", a timer by number "); ts_t t[2]; num(C2(timer_gettime, id, t)); s(", open"); for (int i = 3; i < 20; i++) if (C3(fcntl, i, 1, 0) >= 0) put(' '), num(i); s(", dump "); num(C5(prctl, 3, 0, 0, 0, 0)); s(", stack a multiple of 16 "); num((u64)start_sp % 16 == 0); end();
}
__attribute__((used)) void start(long *sp) {
  start_sp = sp; long n = sp[0]; char **v = (char **)sp + 1, **e = v + n + 1; long ne = 0; while (e[ne]) ne++; const char *w = n > 1 ? v[1] : "";
  if (*w >= '0' && *w <= '9') { long k = 0; while (*w >= '0' && *w <= '9') k = k * 10 + *w++ - '0'; C1(exit_group, k); }
  if (is(w, "args") || (n > 2 && !is(w, "state") && !is(w, "long"))) { s("  say: "); num(n); s(" words, "); num(ne); s(" of the environment:"); for (int i = 0; i < n && i < 9; i++) put(' '), s(v[i]); for (int i = 0; i < ne && i < 3; i++) put(' '), s(e[i]); end(); C1(exit_group, 0); }
  if (is(w, "long")) { long t = 0; for (long i = 0; i < n; i++) t += length(v[i]); for (long i = 0; i < ne; i++) t += length(e[i]); s("  say: "); num(n); s(" words, "); num(ne); s(" of the environment, letters "); num(t); end(); C1(exit_group, 0); }
  if (is(w, "state")) { state_(); C1(exit_group, 0); }
  C1(exit_group, n == 1 && !v[0][0] ? 61 : 60); for (;;) ;
}
asm(".globl _start\n_start: mov x29, #0\n mov x30, #0\n mov x0, sp\n bl start\n");
