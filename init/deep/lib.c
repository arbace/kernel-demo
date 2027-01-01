/* The calls of abi.h. Ours. */
#include "abi.h"
#include <linux/stat.h>
char line[4096]; int at; char text[1 << 20]; long textn;
__attribute__((used)) void *memset(void *p, int v, u64 n) { volatile u8 *b = p; while (n--) *b++ = v; return p; }
__attribute__((used)) void *memcpy(void *p, const void *q, u64 n) { volatile u8 *b = p; const u8 *c = q; while (n--) *b++ = *c++; return p; }
__attribute__((used)) void *memmove(void *p, const void *q, u64 n) { volatile u8 *b = p; const u8 *c = q; if (b < c) while (n--) *b++ = *c++; else while (n--) b[n] = c[n]; return p; }
__attribute__((used)) int memcmp(const void *p, const void *q, u64 n) { const volatile u8 *a = p, *b = q; for (; n--; a++, b++) if (*a != *b) return *a - *b; return 0; }
u64 len(const char *p) { u64 n = 0; while (p[n]) n++; return n; }
int eq(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *a == *b; }
int begins(const char *a, const char *w) { while (*w) if (*a++ != *w++) return 0; return 1; }
const char *find(const char *h, const char *w) { for (; *h; h++) if (*h == *w && begins(h, w)) return h; return 0; }
int quiet;
void end(void) { if (quiet) { at = 0; return; } line[at++] = '\n'; int k = 0; while (k < at) { long n = sys(write, 1, line + k, at - k); if (n <= 0) break; k += n; } at = 0; }
void put(char c) {
  if (at > 3900) { line[at++] = '\\'; end(); }
  if (c == '\n') c = '|';
  if (c == '\t') c = ' ';
  if ((u8)c < 32 || (u8)c > 126) { line[at++] = '~'; line[at++] = "0123456789abcdef"[(u8)c >> 4]; line[at++] = "0123456789abcdef"[c & 15]; } else line[at++] = c;
}
void s(const char *p) { while (*p) put(*p++); }
void sn(const char *p, u64 n) { while (n--) put(*p++); }
void hex(u64 v) { int i = 60; s("0x"); while (i > 0 && !(v >> i)) i -= 4; for (; i >= 0; i -= 4) put("0123456789abcdef"[v >> i & 15]); }
void num(long v) { char b[24]; int n = 0; u64 u = v; if (v < 0) { put('-'); u = -u; } do b[n++] = '0' + u % 10; while (u /= 10); while (n) put(b[--n]); }
void bytes(const void *p, u64 n) { const u8 *b = p; while (n--) { put("0123456789abcdef"[*b >> 4]); put("0123456789abcdef"[*b++ & 15]); } }
void told_(const char *w, int n, const long *a) { s(w); put(':'); for (int i = 0; i < n; i++) { put(' '); num(a[i]); } end(); }
long rd(const char *p) {
  long f = sys(openat, AT, p, 0x800, 0), n = 0, k = 0; text[0] = 0; textn = 0; if (f < 0) return f;
  while (n < L(sizeof text) - 1 && (k = sys(read, f, text + n, sizeof text - 1 - n)) > 0) n += k;
  sys(close, f); text[n] = 0; textn = n; return n ? n : k;
}
long wrn(const char *p, const void *w, u64 n) { long f = sys(openat, AT, p, 1, 0), r; if (f < 0) return f; r = sys(write, f, w, n); sys(close, f); return r; }
long wr(const char *p, const char *w) { return wrn(p, w, len(w)); }
void shown(const char *p, long limit) { long n = rd(p); s(p); s(": "); if (n < 0) num(n); else { if (n && text[n - 1] == '\n') n--; if (n > limit) n = limit; sn(text, n); } end(); }
void show(const char *p) { shown(p, 3000); }
void set(const char *p, const char *w) { long r = wr(p, w); s(p); s(" < "); s(w); s(": "); num(r); s("; "); long n = rd(p); if (n < 0) num(n); else { if (n && text[n - 1] == '\n') n--; sn(text, n > 600 ? 600 : n); } end(); }
void sets(const char *p, const char *w) { static char was[4096]; long n = rd(p); if (n > 4000) n = 4000; if (n > 0) { memcpy(was, text, n); was[n] = 0; } set(p, w); if (n > 0 && !find(p, "dynamic_debug")) wrn(p, was, n); }
long make(const char *p, const char *w) { long f = sys(openat, AT, p, 0x241, 0644); if (f < 0) return f; long r = sys(write, f, w, len(w)); sys(close, f); return r; }
char *cat3(char *to, const char *a, const char *b, const char *c) { char *t = to; while (*a) *t++ = *a++; while (*b) *t++ = *b++; while (*c) *t++ = *c++; *t = 0; return to; }
char *cat2(char *to, const char *a, const char *b) { return cat3(to, a, b, ""); }
char *dec(char *to, long v) { char b[24]; int n = 0; char *t = to; u64 u = v; if (v < 0) { *t++ = '-'; u = -u; } do b[n++] = '0' + u % 10; while (u /= 10); while (n) *t++ = b[--n]; *t = 0; return to; }
int lines_of(char *t, char **l, int most) { int n = 0; while (*t && n < most) { l[n++] = t; while (*t && *t != '\n') t++; if (*t) *t++ = 0; } return n; }
static int later(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return (u8)*a > (u8)*b; }
void walk(const char *dir, int depth, void (*f)(const char *, int)) {
  long d = sys(openat, AT, dir, 0x10800, 0), n; if (d < 0) return; char *names = map(1 << 18), *buf = map(1 << 16); char **v = map(1 << 17); int k = 0, at_ = 0;
  while ((n = sys(getdents64, d, buf, 1 << 16)) > 0) for (long i = 0; i < n;) { u16 r = *(u16 *)(buf + i + 16); char *nm = buf + i + 19; u8 t = buf[i + 18]; i += r; if (eq(nm, ".") || eq(nm, "..") || k > 16000 || at_ > 260000 - 1024) continue; v[k++] = names + at_; names[at_++] = t; while (*nm) names[at_++] = *nm++; names[at_++] = 0; }
  sys(close, d);
  for (int i = 1; i < k; i++) { char *x = v[i]; int j = i; while (j && later(v[j - 1] + 1, x + 1)) v[j] = v[j - 1], j--; v[j] = x; }
  char *p = map(4096); for (int i = 0; i < k; i++) { if (len(dir) + len(v[i]) > 4000) continue; cat3(p, dir, "/", v[i] + 1); f(p, v[i][0]); if (v[i][0] == 4 && depth > 1) walk(p, depth - 1, f); }
  sys(munmap, p, 4096); sys(munmap, names, 1 << 18); sys(munmap, buf, 1 << 16); sys(munmap, v, 1 << 17);
}
struct ts msec(long n) { struct ts t = { n / 1000, n % 1000 * 1000000 }; return t; }
void nap(long n) { struct ts t = msec(n), left; while (sys(nanosleep, &t, &left) == -4) t = left; }
long now(void) { struct ts t; sys(clock_gettime, 1, &t); return t.sec * 1000 + t.nsec / 1000000; }
asm(".text\nback_: mov $15, %eax\n syscall\n"); extern void back_(void) __asm__("back_");
long on(int sig, void *h, u64 flags) { struct act a = { h, flags | 0x04000000, back_, 0 }; return sys(rt_sigaction, sig, &a, 0, 8); }
long mask(int how, u64 m) { return sys(rt_sigprocmask, how, &m, 0, 8); }
long start_child(void) { return sys(clone, 17, 0, 0, 0, 0); }
long child(void (*f)(void)) { long p = start_child(); if (!p) { at = 0; f(); sys(exit_group, 0); } return p; }
long state(long p, int how) { int w = 0; long k = 0; UNTIL((k = sys(wait4, p, &w, how | 1, 0)) != 0, 20000); return k == p ? w : k ? k : -999; }
void how(long st) {
  if (st < 0) s("none, "), num(st); else if (st == 0xffff) s("goes on"); else if ((st & 0xff) == 0x7f) { s("stopped by "); num(st >> 8 & 255); if (st >> 16) s(", event "), num(st >> 16); }
  else if (st & 0x7f) { s("ended by signal "); num(st & 0x7f); if (st & 0x80) s(", core"); } else s("ended itself, "), num(st >> 8 & 255);
}
void end_of(const char *w, long st) { s(w); s(": "); how(st); end(); }
void *map(u64 size) { return (void *)sys(mmap, 0, size, 3, 0x22, -1, 0); }
void *low(u64 size) { return (void *)sys(mmap, 0, size, 3, 0x62, -1, 0); }
long mounted(const char *what, const char *dir, const char *type, u64 flags, const char *data) { sys(mkdirat, AT, dir, 0755); return sys(mount, what, dir, type, flags, data); }
/* a thread: shares all but its stack */
__attribute__((naked)) static long clone_(u64 flags, void *stack, void (*f)(void *), void *a) {
  asm("push %r12\n push %r13\n mov %rdx, %r12\n mov %rcx, %r13\n mov $56, %eax\n xor %edx, %edx\n xor %r10d, %r10d\n xor %r8d, %r8d\n syscall\n test %rax, %rax\n jnz 1f\n"
      " xor %ebp, %ebp\n mov %r13, %rdi\n call *%r12\n mov $60, %eax\n xor %edi, %edi\n syscall\n1: pop %r13\n pop %r12\n ret");
}
void thread(void (*f)(void *), void *a) { char *k = map(1 << 16); clone_(0x50f00, k + (1 << 16) - 16, f, a); }
long module(const char *name) { char p[128]; long f = sys(openat, AT, cat3(p, "/mods/", name, ".ko"), 0, 0); if (f < 0) return f; long r = sys(finit_module, f, "", 0); sys(close, f); return r; }
long bpf_(int cmd, void *attr, u64 n) { return sys(bpf, cmd, attr, n); }

void fdinfo(const char *w, int fd) { char p[64], q[24]; rd(cat2(p, "/proc/self/fdinfo/", dec(q, fd))); char *l[64]; int n = lines_of(text, l, 64); s(w); s(": fdinfo "); for (int i = 0; i < n; i++) if (!begins(l[i], "ino:")) { s(l[i]); put('|'); } end(); }
