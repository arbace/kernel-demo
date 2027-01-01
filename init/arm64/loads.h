/* loads.h: what a program needs that loads a module of ours into the kernel of its guest. The module does nothing unless the word behind its MAGIC was written, and that is done here alone, once guest() has found
   arbace.guest among the words that the kernel was started with. */
#define MAGIC 0x9e5a5c0de5a5c0de
static u8 ko[1 << 17];
static void guest(void) {
  static const char word[] = "arbace.guest"; proc(); long f = sys(56, -100, (long)"/proc/cmdline", 0, 0, 0, 0), n = f < 0 ? 0 : sys(63, f, (long)ko, 4096, 0, 0, 0), j; sys(57, f, 0, 0, 0, 0, 0);
  for (long i = 0; i < n; i++) { for (j = 0; word[j] && i + j < n && ko[i + j] == word[j]; j++) ; if (!word[j]) return; }
  s("no arbace.guest among the kernel's words: nothing done"); end(); leave(2);
}
static u64 *take(const char *name, long *size) {                                     /* the file into ko; the place of its MAGIC there */
  long f = sys(56, -100, (long)name, 0, 0, 0, 0), n = 0, k; while ((k = sys(63, f, (long)(ko + n), sizeof ko - n, 0, 0, 0)) > 0) n += k;
  sys(57, f, 0, 0, 0, 0, 0); u64 *a = 0; for (long i = 0; i + 160 <= n; i += 8) if (*(u64 *)(ko + i) == MAGIC) a = (u64 *)(ko + i);
  *size = n; if (!a) { s("no module, or not ours: "); s(name); end(); off(); } return a;
}
static long load(long n) { return sys(105, (long)ko, n, (long)"", 0, 0, 0); }
