#include "h.h"
typedef int (*cmp_t)(const void *, const void *); typedef void (*swap_t)(void *, void *, int);
void sort(void *, ul, ul, cmp_t, swap_t), sort_r(void *, ul, ul, int (*)(const void *, const void *, const void *), void (*)(void *, void *, int, const void *), const void *);
static long calls; static int up(const void *a, const void *b) { calls++; return *(const int *)a < *(const int *)b ? -1 : *(const int *)a > *(const int *)b; }
static int by(const void *a, const void *b, const void *p) { calls++; const u8 *x = a, *y = b; int k = *(const int *)p; return x[k] - y[k]; }
static int ulong_up(const void *a, const void *b) { ul x = *(const ul *)a, y = *(const ul *)b; return (x > y) - (x < y); }
static void swap5(void *a, void *b, int n) { u8 *x = a, *y = b; while (n--) { u8 t = x[n]; x[n] = y[n]; y[n] = t; } calls += 1000; }
int main(void)
{
	static int v[300]; static u8 r[200][5]; static ul w[128];
	for (int n = 0; n < 300; n += 1 + n / 7) { for (int i = 0; i < n; i++) v[i] = some(i); sort(v, n, 4, up, 0); adds(v, 4 * n); for (int i = 1; i < n; i++) if (v[i - 1] > v[i]) printf("out of order at %d of %d\n", i, n); }
	said("ints"); for (int k = 0; k < 5; k++) { for (int i = 0; i < 200; i++) for (int j = 0; j < 5; j++) r[i][j] = rnd(); sort_r(r, 200, 5, by, 0, &k); adds(r, 1000); }
	said("records"); for (int i = 0; i < 200; i++) r[i][0] = rnd(); int z = 0; sort(r, 200, 5, (cmp_t)up, swap5); adds(r, 1000); (void)z;
	for (int i = 0; i < 128; i++) w[i] = some(i); sort(w, 128, 8, ulong_up, 0); adds(w, 1024); add(calls); said("words"); return 0;
}
