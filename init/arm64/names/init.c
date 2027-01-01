/* names: the lines of /proc/kallsyms for the names given to process 1 as arguments (behind `--` in the kernel's words): the first line of each name, or that there is none */
#include "../tiny.h"
static char b[1 << 16], row[600]; static long f, have, pos;
static int get(void) { if (pos == have) { have = sys(63, f, (long)b, sizeof b, 0, 0, 0); pos = 0; if (have <= 0) return -1; } return b[pos++]; }
static int is(const char *p, const char *q) { while (*p && *p == *q) p++, q++; return !*q && (!*p || *p == '\t'); }
__attribute__((used)) static void go(u64 *sp) {
  console(); proc(); char **arg = (char **)(sp + 1); u8 seen[64] = { 0 }; long all = 0; f = sys(56, -100, (long)"/proc/kallsyms", 0, 0, 0, 0);
  for (int n = 0, c; (c = get()) >= 0;) {
    if (c != '\n') { if (n < 599) row[n++] = c; continue; }
    row[n] = 0; n = 0; all++; for (u64 i = 1; i < sp[0] && i < 64; i++) if (!seen[i] && is(row + 19, arg[i])) { seen[i] = 1; s("name: "); s(row); end(); }
  }
  for (u64 i = 1; i < sp[0] && i < 64; i++) if (!seen[i]) { s("no name: "); s(arg[i]); end(); }
  t1("names in all, a thousand or more", all >= 1000); off();
}
