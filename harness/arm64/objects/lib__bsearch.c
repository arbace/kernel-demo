#include "h.h"
void *bsearch(const void *, const void *, ul, ul, int (*)(const void *, const void *)); static int calls; static int by(const void *k, const void *e) { calls++; return *(const int *)k - *(const int *)e; }
int main(void) { static int v[200]; for (int i = 0; i < 200; i++) v[i] = i * 3; for (int n = 0; n < 200; n += 11) for (int k = -2; k < 3 * n + 3; k++) { const int *p = bsearch(&k, v, n, 4, by); if ((p != 0) != (k >= 0 && k < 3 * n && k % 3 == 0) || (p && *p != k)) printf("%d of %d\n", k, n); add(p ? p - v : -1); } add(calls); said("found"); return 0; }
