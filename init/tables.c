/* tables: process 1 of a small guest: the order of the kernel's tables as a program sees it. For each file: lines, a sum over them in their order, and a sum that doesn't know the order;
   the ids of all trace events in the order of available_events. kprobes/blacklist without its addresses. */
typedef unsigned long u; typedef long l;
static l sc(l n, l a, l b, l c, l d, l e) { l r; register l r10 __asm__("r10") = d; register l r8 __asm__("r8") = e;
  __asm__ volatile("syscall" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8) : "rcx", "r11", "memory"); return r; }
static l len(const char *s) { l n = 0; while (s[n]) n++; return n; }
static void put(const char *s, l n) { sc(1, 1, (l)s, n, 0, 0); }
static void say(const char *s) { put(s, len(s)); }
static void num(u v) { char b[24]; int i = 24; do b[--i] = '0' + v % 10; while (v /= 10); put(b + i, 24 - i); }
static char big[24 << 20], id[64];
static l all(const char *p, char *t, l max) { l f = sc(2, (l)p, 0, 0, 0, 0), n = 0, r; if (f < 0) return f; while (n < max && (r = sc(0, f, (l)t + n, max - n, 0, 0)) > 0) n += r; sc(3, f, 0, 0, 0, 0); return n; }
static u fnv(u h, const char *p, l n) { while (n--) h = (h ^ (unsigned char)*p++) * 1099511628211ul; return h; }
static l file(const char *p, l skip) {                                             /* SKIP: so many words of each line are left out */
  l n = all(p, big, sizeof big), i, lines = 0, k; u a = 14695981039346656037ul, b = 0;
  say(p); if (n >= (l)sizeof big) say(" CUT"); if (n < 0) { say(": error "); num(-n); say("\n"); return 0; }
  for (i = 0; i < n;) { l e = i, s = i; while (e < n && big[e] != '\n') e++; for (k = 0; k < skip; k++) { while (s < e && big[s] != ' ' && big[s] != '\t') s++; while (s < e && (big[s] == ' ' || big[s] == '\t')) s++; }
    lines++; a = fnv(a, big + s, e - s + 1); b += fnv(14695981039346656037ul, big + s, e - s + 1); if (lines <= 2) { say("\n  "); put(big + s, e - s > 90 ? 90 : e - s); } i = e + 1; }
  say("\n  lines "); num(lines); say(", in their order "); num(a); say(", in any order "); num(b); say("\n"); return n;
}
void start(void) {
  l n, i, c = 0, bad = 0, first = 0, last = 0; u a = 14695981039346656037ul; say("init: begins\n");
  sc(83, (l)"/proc", 0755, 0, 0, 0); sc(83, (l)"/d", 0755, 0, 0, 0); sc(83, (l)"/t", 0755, 0, 0, 0);
  sc(165, (l)"proc", (l)"/proc", (l)"proc", 0, 0); sc(165, (l)"d", (l)"/d", (l)"debugfs", 0, 0); sc(165, (l)"t", (l)"/t", (l)"tracefs", 0, 0);
  file("/proc/kallsyms", 1); file("/d/dynamic_debug/control", 0); file("/d/kprobes/blacklist", 1); file("/t/eval_map", 0); file("/t/printk_formats", 2);
  n = file("/t/available_events", 0);
  for (i = 0; i < n;) { char p[256]; const char *q = "/t/events/"; l e = i, m = 0, r; while (e < n && big[e] != '\n') e++; while (*q) p[m++] = *q++; for (; i < e; i++) p[m++] = big[i] == ':' ? '/' : big[i]; q = "/id"; while (*q) p[m++] = *q++; p[m] = 0;
    r = all(p, id, sizeof id); if (r <= 0) bad++; else { a = fnv(a, id, r); c++; last = 0; for (l z = 0; id[z] >= '0' && id[z] <= '9'; z++) last = last * 10 + id[z] - '0'; if (!first) first = last; } i = e + 1; }
  say("ids of trace events: "); num(c); say(", without one "); num(bad); say(", the first "); num(first); say(", the last "); num(last); say(", in their order "); num(a); say("\n");
  say("init: ends\n"); sc(162, 0, 0, 0, 0, 0); sc(169, 0xfee1dead, 672274793, 0x4321fedc, 0, 0); for (;;) sc(34, 0, 0, 0, 0, 0);
}
__asm__(".globl _start\n_start: xor %ebp,%ebp; and $-16,%rsp; call start\n");
