/* bare. Our own writing: numbers and strings written by a format of every width, precision and flag, and read back. */
#include "bare.h"
int snprintf_(char *, ul, const char *, ...) __asm__("snprintf"), scnprintf(char *, ul, const char *, ...), sscanf(const char *, const char *, ...), sprintf_(char *, const char *, ...) __asm__("sprintf"); ul simple_strtoul(const char *, char **, unsigned); long simple_strtol(const char *, char **, unsigned); u64 simple_strtoull(const char *, char **, unsigned); long long simple_strtoll(const char *, char **, unsigned); int num_to_str(char *, int, u64, unsigned);
const char hex_asc[] = "0123456789abcdef", hex_asc_upper[] = "0123456789ABCDEF";
/* The first C in S, or the NUL that ends it. */
char *strchrnul(const char *s, int c)
{
	const char wanted = (char)c;

	for (; *s != wanted; s++)
		if (!*s)
			break;
	return (char *)s;
}
static bool space(char c) { return c == ' ' || (c >= 9 && c <= 13); } char *skip_spaces(const char *s) { while (space(*s)) s++; return (char *)s; }
u8 _ctype[256]; static int digit(char c) { return c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'z' ? (c | 32) - 'a' + 10 : 99; } void __warn_printk(const char *f, ...) { printf("warned: %s", f); }
const char *_parse_integer_fixup_radix(const char *s, unsigned *b) { if (*b == 0) *b = s[0] != '0' ? 10 : (s[1] | 32) == 'x' && digit(s[2]) < 16 ? 16 : 8; if (*b == 16 && s[0] == '0' && (s[1] | 32) == 'x') s += 2; return s; }
unsigned _parse_integer_limit(const char *s, unsigned b, u64 *r, ul max) { u64 v = 0; unsigned n = 0; while (n < max && digit(s[n]) < (int)b) v = v * b + digit(s[n++]); *r = v; return n; }
static char o[300], f[64]; static void one(int r) { add(r); adds(o, r < 299 ? r + 1 : 300); }
int main(void)
{
	for (int c = 0; c < 256; c++) _ctype[c] = (c >= 'A' && c <= 'Z' ? 1 : 0) | (c >= 'a' && c <= 'z' ? 2 : 0) | (c >= '0' && c <= '9' ? 4 : 0) | (space(c) ? 32 : 0) | (digit(c) < 16 ? 64 : 0);
	static const char *const conv[] = { "d", "i", "u", "x", "X", "o", "ld", "lu", "lx", "llX", "lld", "hd", "hu", "hhd", "hhu", "hhx", "zu", "c" };
	for (int k = 0; k < 30000; k++) {
		int n = 0; f[n++] = '<'; f[n++] = '%'; for (int i = rnd() % 4; i--;) f[n++] = "-+ #0"[rnd() % 5]; bool w = 0, p = 0; if (rnd() & 1) { if (rnd() & 1) { f[n++] = '*'; w = 1; } else { ul v = rnd() % 40; if (v > 9) f[n++] = '0' + v / 10; f[n++] = '0' + v % 10; } } if (rnd() % 3 == 0) { f[n++] = '.'; if (rnd() & 1) { f[n++] = '*'; p = 1; } else if (rnd() % 5) f[n++] = '0' + rnd() % 10; }
		for (const char *c = conv[rnd() % 18]; *c; c++) f[n++] = *c; f[n++] = '>'; f[n] = 0; ul v = some(k), size = rnd() % 5 ? 300 : rnd() % 20; int a = (int)(rnd() % 50) - 10, b = (int)(rnd() % 20) - 2; if (f[n - 2] == 'c') v = 'a' + v % 26; memset(o, 7, 300);
		add(w && p ? snprintf_(o, size, f, a, b, v) : w ? snprintf_(o, size, f, a, v) : p ? snprintf_(o, size, f, b, v) : snprintf_(o, size, f, v)); adds(o, 300); if (k % 3000 == 0) printf("%s %lx: %s\n", f, v, size ? o : "-"); }
	said("numbers"); for (int k = 0; k < 2000; k++) { const char *s = (const char *[]) { "", "a", "some words", "a longer text of forty letters, or so it is" }[rnd() % 4]; one(sprintf_(o, "%*s|%-*.*s|%.3s|%%|%s", (int)(rnd() % 30), s, (int)(rnd() % 30) - 9, (int)(rnd() % 30) - 1, s, s, k % 50 ? s : 0)); one(scnprintf(o, rnd() % 30, "%s%d", s, k)); one(num_to_str(o, 300, some(k), rnd() % 25)); }
	said("strings"); for (int k = 0; k < 4000; k++) { ul v = some(k); int x = 0; u8 b = 0; short h = 0; long l = 0; u64 q = 0; char s[20] = "", e, *end; sprintf_(o, "  %d,0x%lx %u:%lo-%s %ld", (int)v, v, (u8)v, v, "word", (long)(v >> 3)); add(sscanf(o, "%d,%lx %hhu:%lo-%19[a-z]%c%ld", &x, &l, &b, &q, s, &e, &v)); add(x); add(l); add(b); add(q); adds(s, 20); add(v); add(sscanf(o, " %3hd%*d %5s%n", &h, s, &x)); add(h); adds(s, 20); add(x);
		sprintf_(o, k & 1 ? "0x%lxg" : "-%luz", v); add(simple_strtoul(o, &end, 0)); add(end - o); add(simple_strtol(o, &end, 10)); add(end - o); add(simple_strtoll(o, &end, k & 1 ? 16 : 0)); add(simple_strtoull(o + (~k & 1), &end, 0)); }
	said("read"); return 0;
}
