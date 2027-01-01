/* tiny.h: what the small programs of init/arm64 (random, sleepers, names, faults, smash) share: a system call, a line to the console, the start. No libc, no header of the kernel: numbers and layouts from the manual pages, the ELF specification and the AAPCS64. */
typedef unsigned char u8; typedef unsigned int u32; typedef unsigned long u64; typedef unsigned short u16;
static long sys(long n, long a, long b, long c, long d, long e, long f) { register long x8 asm("x8") = n, x0 asm("x0") = a, x1 asm("x1") = b, x2 asm("x2") = c, x3 asm("x3") = d, x4 asm("x4") = e, x5 asm("x5") = f; asm volatile("svc 0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4), "r"(x5) : "memory", "cc"); return x0; }
static char line[400]; static int at, to = 1;                                             /* to: the descriptor a line goes to */
static void s(const char *p) { while (*p) line[at++] = *p++; }
static void num(long v) { char b[24]; int i = 0; u64 u = v < 0 ? -(u64)v : v; if (v < 0) line[at++] = '-'; do b[i++] = '0' + u % 10; while (u /= 10); while (i) line[at++] = b[--i]; }
static void end(void) { line[at++] = '\n'; sys(64, to, (long)line, at, 0, 0, 0); at = 0; }
static void t1(const char *w, long a) { s(w); s(": "); num(a); end(); }
static void t3(const char *w, long a, long b, long c) { s(w); s(": "); num(a); s(" "); num(b); s(" "); num(c); end(); }
static void leave(long n) { sys(93, n, 0, 0, 0, 0, 0); for (;;) ; }
/* first of all: only process 1 of a machine where nobody has mounted /proc goes on. Elsewhere nothing is done */
static void console(void) { if (sys(172, 0, 0, 0, 0, 0, 0) != 1 || sys(56, -100, (long)"/proc/cmdline", 0, 0, 0, 0) >= 0) leave(2); sys(56, -100, (long)"/dev/console", 2, 0, 0, 0); s("init: begins, process 1"); end(); }
static void off(void) { s("init: ends"); end(); sys(142, 0xfee1dead, 672274793, 0x4321fedc, 0, 0, 0); for (;;) ; }
static void proc(void) { sys(34, -100, (long)"/proc", 0755, 0, 0, 0); sys(40, (long)"p", (long)"/proc", (long)"proc", 0, 0, 0); }
static long child(void) { return sys(220, 17, 0, 0, 0, 0, 0); }                       /* clone, SIGCHLD alone */
static long ended(long c) { u32 st = 0; sys(260, c, (long)&st, 0, 0, 0, 0); return st; }
static void nap(long ms) { long t[2] = { ms / 1000, ms % 1000 * 1000000 }; sys(101, (long)t, 0, 0, 0, 0, 0); }
asm(".globl _start\n_start: mov x0, sp\n and sp, x0, #-16\n b go\n");
