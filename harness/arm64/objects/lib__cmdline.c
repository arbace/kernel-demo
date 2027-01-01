#include "h.h"
int get_option(char **, int *); char *get_options(const char *, int, int *), *next_arg(char *, char **, char **); ul memparse(const char *, char **);
const u8 _ctype[256] = { [9 ... 13] = 0x20, [' '] = 0xa0, ['0' ... '9'] = 4, ['A' ... 'F'] = 0x41, ['G' ... 'Z'] = 1, ['a' ... 'f'] = 0x42, ['g' ... 'z'] = 2 };
/* the kernel's own reader of a number is another unit's: this one stands for it */
ul simple_strtoull(const char *s, char **end, unsigned base) { ul v = 0; if (!base) { base = 10; if (*s == '0') { base = 8; if ((s[1] | 32) == 'x') base = 16, s += 2; } } for (;; s++) { unsigned d = *s >= '0' && *s <= '9' ? *s - '0' : (*s | 32) >= 'a' && (*s | 32) <= 'f' ? (*s | 32) - 'a' + 10 : 99; if (d >= base) break; v = v * base + d; } if (end) *end = (char *)s; return v; }
long simple_strtol(const char *s, char **end, unsigned base) { return *s == '-' ? -simple_strtoull(s + 1, end, base) : simple_strtoull(s, end, base); }
char *skip_spaces(const char *s) { while (*s && _ctype[(u8)*s] & 0x20) s++; return (char *)s; }
int main(void)
{
	static const char *const l[] = { "1,2,3", "4-9,1", "7", "x", "-3,5", "1,2,3,4,5,6,7,8,9,10,11,12", "" }, *const m[] = { "12", "4K", "3m", "0x10G", "1T", "2p", "1E", "9q" };
	for (int i = 0; i < 7; i++) { int v[9] = { 0 }; char *e = get_options(l[i], 9, v); printf("%ld:", e - l[i]); for (int j = 0; j < 9; j++) printf(" %d", v[j]); printf("\n"); get_options(l[i], 0, v); printf("%d\n", v[0]); }
	for (int i = 0; i < 8; i++) { char *e; ul v = memparse(m[i], &e); printf("%lx+%ld ", v, e - m[i]); } printf("\n");
	char t[] = "one two=3 \"three four\"=\"five six\" seven=\"8 9\"  ten= eleven"; char *p = t, *k, *v; while (*p) { p = next_arg(p, &k, &v); printf("[%s|%s]", k, v ? v : "-"); } printf("\n"); return 0;
}
