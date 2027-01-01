/* smash: a child of process 1 loads smash.ko five times, each time told what to do and where some functions of the kernel stand (/proc/kallsyms); what became of the child. The last one should end the machine. */
#include "../tiny.h"
#include "../loads.h"
static char b[1 << 16], row[600];
static const char *want[] = { "kallsyms_on_each_symbol", "gcd", "lcm", "int_pow", "int_sqrt", "reciprocal_value", "hex_to_bin" }; enum { N = 7 }; static u64 at_[N];
static int is(const char *p, const char *q) { while (*p && *p == *q) p++, q++; return !*q && !*p; }
static void look(void) {
  long f = sys(56, -100, (long)"/proc/kallsyms", 0, 0, 0, 0), n; int k = 0;
  while ((n = sys(63, f, (long)b, sizeof b, 0, 0, 0)) > 0) for (long i = 0; i < n; i++) {
    if (b[i] != '\n') { if (k < 599) row[k++] = b[i]; continue; }
    row[k] = 0; k = 0; for (int j = 0; j < N; j++) if (!at_[j] && is(row + 19, want[j])) for (int d = 0; d < 16; d++) at_[j] = at_[j] << 4 | (row[d] <= '9' ? row[d] - '0' : row[d] - 'a' + 10);
  }
  sys(57, f, 0, 0, 0, 0, 0);
}
__attribute__((used)) static void go(void) {
  console(); guest(); look(); if (!at_[0]) { s("no such function"); end(); off(); }
  for (int j = 0; j < N; j++) if (!at_[j]) { s("not in this kernel: "); s(want[j]); end(); }
  static const char *how[] = { "registers", "signatures", "the array filled", "a return address changed", "written over the array's end" };
  for (int i = 1; i <= 5; i++) {
    long n; u64 *a = take(i == 4 ? "/smash2.ko" : "/smash.ko", &n); a[2] = 0; a[3] = at_[0]; for (int j = 0; j < N; j++) if (at_[j]) a[4 + a[2]++] = at_[j];
    a[1] = i; s("smash: "); s(how[i - 1]); end(); nap(100); long c = child(); if (!c) { t1("the call came back", load(n)); leave(5); }
    long st = ended(c); nap(200); s("its end: status, signal: "); num(st >> 8); s(" "); num(st & 127); end();
  }
  off();
}
