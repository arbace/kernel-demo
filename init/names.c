/* names.c: process 1 of a small guest: what a program sees of the kernel's names. Our own.
   /proc/kallsyms: how many names, how many of them weak, how many end in .c2r_weak. Then for each name asked for: its lines there, and what the
   kernel calls its address: a kprobe is set at the address (and at the 11 bytes behind it: which are the start of an instruction), and
   /sys/kernel/debug/kprobes/list read back. Not under kdvmm's -trace: that puts a breakpoint at each function's first byte, and the kernel then
   refuses the probe there. */
typedef unsigned long u; typedef long l;
static l sc(l n, l a, l b, l c, l d, l e) { l r; register l r10 __asm__("r10") = d; register l r8 __asm__("r8") = e;
  __asm__ volatile("syscall" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8) : "rcx", "r11", "memory"); return r; }
static l len(const char *s) { l n = 0; while (s[n]) n++; return n; }
static void put(const char *s, l n) { sc(1, 1, (l)s, n, 0, 0); }
static void say(const char *s) { put(s, len(s)); }
static void num(l v) { char b[24]; int i = 24; if (v < 0) { say("-"); v = -v; } do b[--i] = '0' + v % 10; while (v /= 10); put(b + i, 24 - i); }
static int same(const char *a, const char *b, l n) { while (n--) if (*a++ != *b++) return 0; return 1; }
static char big[24 << 20], buf[1 << 16];
static l all(const char *p, char *t, l max) { l f = sc(2, (l)p, 0, 0, 0, 0), n = 0, r; if (f < 0) return f; while (n < max && (r = sc(0, f, (l)t + n, max - n, 0, 0)) > 0) n += r; sc(3, f, 0, 0, 0, 0); return n; }
static l wr(const char *p, const char *t, l n) { l f = sc(2, (l)p, 1 | 02000, 0, 0, 0), r; if (f < 0) return f; r = sc(1, f, (l)t, n, 0, 0); sc(3, f, 0, 0, 0, 0); return r; }
static const char *ask[] = { "__x64_sys_sysfs", "__x64_sys_map_shadow_stack", "__x64_sys_rseq_slice_yield", "vma_mmu_pagesize", "__x64_sys_getpid" };
static l n; static const char tail[] = ".c2r_weak";
static void one(const char *w, int k) {
  l i = 0, wl = len(w), r; char at[17]; at[0] = 0;
  say("asked: "); say(w); say("\n");
  while (i < n) { l e = i, s; while (e < n && big[e] != '\n') e++; s = i + 19;               /* ADDR T NAME */
    if (e - s >= wl && same(big + s, w, wl) && (e - s == wl || (e - s == wl + 9 && same(big + s + wl, tail, 9)))) { say("  kallsyms: "); put(big + i, e - i); say("\n"); if (e - s == wl) for (r = 0; r < 16; r++) at[r] = big[i + r], at[16] = 0; }
    i = e + 1; }
  if (!at[0]) { say("  not there\n"); return; }
  { char c[64]; const char *a = "p:own/n0 0x"; l m = 0; while (a[m]) { c[m] = a[m]; m++; } c[7] = '0' + k; for (r = 0; r < 16; r++) c[m++] = at[r]; c[m++] = '\n'; r = wr("/t/kprobe_events", c, m); say("  the probe at the address: "); num(r); say("\n"); { l h; for (h = 0; h < 12; h++) { l v = 0, q, z = 0; for (q = 0; q < 16; q++) v = v * 16 + (at[q] <= '9' ? at[q] - '0' : at[q] - 'a' + 10); (void)v; char d[80]; const char *b = "p:own/m00 0x"; while (b[z]) { d[z] = b[z]; z++; } d[7] = '0' + k; d[8] = 'a' + h; v += h; for (q = 15; q >= 0; q--) { d[z + q] = "0123456789abcdef"[v & 15]; v = (long)((unsigned long)v >> 4); } z += 16; d[z++] = '\n'; say(" +"); num(h); say(":"); num(wr("/t/kprobe_events", d, z)); } say("\n"); } if (r != m) { say("  the probe: "); num(r); say("\n"); return; } }
  r = all("/d/kprobes/list", buf, sizeof buf);
  for (i = 0; i < r;) { l e = i; while (e < r && buf[e] != '\n') e++; if (e - i > 16 && same(buf + i, at, 15)) { say("  its address is called: "); put(buf + i, e - i); say("\n"); } i = e + 1; }
}
void start(void) {
  l i, lines = 0, weak = 0, own = 0; say("init: begins\n");
  sc(83, (l)"/proc", 0755, 0, 0, 0); sc(83, (l)"/d", 0755, 0, 0, 0); sc(83, (l)"/t", 0755, 0, 0, 0);
  num(sc(165, (l)"proc", (l)"/proc", (l)"proc", 0, 0)); say(" "); num(sc(165, (l)"d", (l)"/d", (l)"debugfs", 0, 0)); say(" "); num(sc(165, (l)"t", (l)"/t", (l)"tracefs", 0, 0)); say(" mounts\n");
  n = all("/proc/kallsyms", big, sizeof big); if (n >= (l)sizeof big) say("CUT\n");
  for (i = 0; i < n;) { l e = i; while (e < n && big[e] != '\n') e++; lines++; if (big[i + 17] == 'W' || big[i + 17] == 'V' || big[i + 17] == 'w' || big[i + 17] == 'v') weak++; if (e - i > 9 && same(big + e - 9, tail, 9)) own++; i = e + 1; }
  say("kallsyms: names "); num(lines); say(", weak "); num(weak); say(", ending in .c2r_weak "); num(own); say("\n");
  for (i = 0; i < (l)(sizeof ask / sizeof *ask); i++) one(ask[i], (int)i);
  say("init: ends\n"); sc(162, 0, 0, 0, 0, 0); sc(169, 0xfee1dead, 672274793, 0x4321fedc, 0, 0); for (;;) sc(34, 0, 0, 0, 0, 0);
}
__asm__(".globl _start\n_start: xor %ebp,%ebp; and $-16,%rsp; call start\n");
