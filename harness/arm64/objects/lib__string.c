#include "h.h"
char *strcpy(char *, const char *), *stpcpy(char *, const char *), *strcat(char *, const char *), *strncat(char *, const char *, ul), *strchr(const char *, int), *strchrnul(const char *, int), *strrchr(const char *, int), *strnchr(const char *, ul, int), *strpbrk(const char *, const char *), *strsep(char **, const char *), *strstr(const char *, const char *), *strnstr(const char *, const char *, ul);
int strcasecmp(const char *, const char *), strncasecmp(const char *, const char *, ul); ul strlcat(char *, const char *, ul), strspn(const char *, const char *), strcspn(const char *, const char *); void *memscan(void *, int, ul), *memchr_inv(const void *, int, ul); void *memset16(u16 *, u16, ul), *memset32(u32 *, u32, ul), *memset64(ul *, ul, ul);
const u8 _ctype[256] = { ['A' ... 'Z'] = 1, ['a' ... 'z'] = 2 };
int main(void)
{
	static char t[24][64]; static ul room[12]; char b[300];
	for (int i = 0; i < 24; i++) { int n = rnd() % 50; for (int j = 0; j < n; j++) t[i][j] = "abAB xyz,;"[rnd() % 10]; }
	for (int i = 0; i < 24; i++) for (int j = 0; j < 24; j++) {
		const char *x = t[i], *y = t[j], *p;
#define AT(e) (p = (e), add(p ? p - x : -1))
		strcpy(b, x); add(stpcpy(b + 100, y) - b); strcat(b, y); strncat(b, x, j); adds(b, 200); add(strlcat(b, y, 300)); adds(b, 200); b[20] = 0; add(strlcat(b, y, 40)); adds(b, 200);
		int c = strcasecmp(x, y); add((c > 0) - (c < 0)); c = strncasecmp(x, y, j); add((c > 0) - (c < 0)); add(strspn(x, y)); add(strcspn(x, y + 40)); add(strcspn(x, ",;"));
		AT(strchrnul(x, y[0])); AT(strnchr(x, j, y[0])); AT(strpbrk(x, ";z")); char k[4] = { y[0], y[1] }; AT(strstr(x, k)); AT(strnstr(x, k, 30)); AT(memscan((void *)x, y[1], 50)); AT(memchr_inv(x, x[0], 40 + j));
		strcpy(b, x); char *at = b, *w; while ((w = strsep(&at, " ,"))) add(w - b);
	}
	memset16((u16 *)room, 0x1234, 9); memset32((u32 *)room + 5, 0x9abcdef0, 7); memset64(room + 8, 0x1122334455667788, 3); adds(room, sizeof room); said("strings"); return 0;
}
