/* random: getrandom by the vDSO, as process 1. The function is found by the vDSO's ELF tables, asked for its state's shape, then used: getrandom(2), vdso(7), getauxval(3), seccomp(2).
   Under seccomp's strict mode the system call would end the process with signal 9, so there the vDSO's own way is what answers. It must make the call when the kernel has renewed its key just then: such a try is made again.
   No line holds a random byte: each says whether what must hold does. */
#include "../tiny.h"
struct eh { u8 id[16]; u16 type, mach; u32 ver; u64 entry, phoff, shoff; u32 flags; u16 ehsize, phsize, phnum; };
struct ph { u32 type, flags; u64 off, va, pa, fsz, msz, al; }; struct dy { long tag; u64 v; }; struct sy { u32 name; u8 info, other; u16 shndx; u64 value, size; };
static int same(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *a == *b; }
static void *find(u8 *b, const char *want) {
  struct eh *e = (void *)b; struct ph *h = (void *)(b + e->phoff); u64 load = 0; struct dy *d = 0; int got = 0;
  for (int i = 0; i < e->phnum; i++) if (h[i].type == 1 && !got) load = (u64)b + h[i].off - h[i].va, got = 1; else if (h[i].type == 2) d = (void *)(b + h[i].off);
  struct sy *y = 0; const char *n = 0; for (; d && d->tag; d++) if (d->tag == 6) y = (void *)(load + d->v); else if (d->tag == 5) n = (void *)(load + d->v);
  if (!y || !n) return 0;
  for (y++; (void *)y < (void *)n; y++) if (same(n + y->name, want)) return (void *)(load + y->value);
  return 0;
}
typedef long gr(void *, u64, u32, void *, u64); struct shape { u32 size, prot, flags, more[13]; };      /* what a state is, told for a length of ~0 */
static u8 buf[9000]; static long used[256];
static long beside(gr *g, void *st, u64 n, u64 len) {                                /* bytes touched round the LEN asked for; -1: the result is not LEN */
  for (int i = 0; i < 9000; i++) buf[i] = 0xa5;
  long r = g(buf + 100, len, 0, st, n), bad = 0; if (r != (long)len) return -1;
  for (int i = 0; i < 100; i++) bad += buf[i] != 0xa5;
  for (u64 i = 100 + len; i < 9000; i++) bad += buf[i] != 0xa5;
  return bad;
}
static void uses(gr *g, u8 *st, u64 n, const char *how) {
  s(how); end(); static const u64 lens[] = { 0, 1, 7, 8, 31, 32, 33, 63, 64, 65, 95, 96, 97, 127, 128, 129, 1000, 4096, 8000 };
  s("  lengths, bytes beside touched:"); for (int i = 0; i < 19; i++) { s(" "); num(beside(g, st, n, lens[i])); } end();
  u64 last[4] = { 0 }; long twice = 0, less = 0;
  for (int i = 0; i < 20000; i++) { u64 v[4] = { 0 }; less += g(v, 32, 0, st, n) != 32; for (int j = 0; j < 4; j++) twice += v[j] == last[j] || v[j] == v[(j + 1) & 3], last[j] = v[j]; }
  s("  20000 times 32 bytes, too few or the same twice: "); num(less); s(" "); num(twice); end();
  for (int i = 0; i < 256; i++) used[i] = 0;
  for (int k = 0; k < 64; k++) { g(buf, 8192, 0, st, n); for (int i = 0; i < 8192; i++) used[buf[i]]++; }
  long low = 1 << 30, high = 0; for (int i = 0; i < 256; i++) { if (used[i] < low) low = used[i]; if (used[i] > high) high = used[i]; }
  s("  524288 bytes, each value 1700 to 2400 times: "); num(low >= 1700); s(" "); num(high <= 2400); end();
  long left = 0; for (u64 i = 0; i + 8 <= n; i += 8) left += *(u64 *)(st + i) != 0; t1("  the state holds something", left > 0);
}
__attribute__((used)) static void go(u64 *sp) {
  console(); u64 *p = sp + 1 + sp[0] + 1; while (*p) p++; p++; u8 *v = 0; for (; p[0]; p += 2) if (p[0] == 33) v = (u8 *)p[1];
  gr *g = v ? find(v, "__kernel_getrandom") : 0; t1("the vdso has getrandom", g != 0); if (!g) off();
  struct shape h = { 0 }; long r = g(0, 0, 0, &h, ~0ul), more = 0; for (int i = 0; i < 13; i++) more |= h.more[i];
  s("its state: result, size, protection, flags, the rest: "); num(r); s(" "); num(h.size); s(" "); num(h.prot); s(" "); num(h.flags); s(" "); num(more); end();
  u8 *m = (u8 *)sys(222, 0, 4096, h.prot, h.flags, -1, 0); t1("a place for it", (long)m > 0); if (r || (long)m <= 0) off();
  uses(g, m, h.size, "used:");
  t3("a state one byte short, one that crosses a page's end, a place that is none", g(buf, 32, 0, m, h.size - 1), g(buf, 32, 0, m + 4096 - 8, h.size), g((void *)16, 32, 0, 0, 0));
  t3("flags: none such, not blocking, both kinds at once", g(buf, 32, 8, m, h.size), g(buf, 32, 1, m, h.size), g(buf, 32, 6, m, h.size)); t1("no state: 32 bytes by the call", g(buf, 32, 0, 0, 0));
  for (int i = 0;; i++) {                                                          /* what the child says is shown only when it came to its end, or at the fifth try */
    int fd[2]; sys(59, (long)fd, 0, 0, 0, 0, 0); long c = child();
    if (!c) { to = fd[1]; t1("a child: the state wiped, so again from the call", g(buf, 32, 0, m, h.size)); sys(167, 22, 1, 0, 0, 0, 0); uses(g, m, h.size, "under strict seccomp, where the call would end us:"); leave(7); }
    sys(57, fd[1], 0, 0, 0, 0, 0); long n = 0, k; while ((k = sys(63, fd[0], (long)(buf + n), 8000 - n, 0, 0, 0)) > 0) n += k; sys(57, fd[0], 0, 0, 0, 0, 0);
    long st = ended(c); if (st != 7 << 8 && i < 4) continue; sys(64, 1, (long)buf, n, 0, 0, 0); s("its end: status, signal: "); num(st >> 8); s(" "); num(st & 127); end(); break;
  }
  long c = child(); if (!c) { sys(167, 22, 1, 0, 0, 0, 0); g(buf, 32, 0, 0, 0); leave(7); }
  long st = ended(c); s("one that makes the call there: status, signal: "); num(st >> 8); s(" "); num(st & 127); end(); off();
}
