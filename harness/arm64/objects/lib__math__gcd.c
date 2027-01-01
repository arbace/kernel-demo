#include "h.h"
ul gcd(ul, ul);
int main(void) { for (int i = 0; i < 1500; i++) { ul k = rnd() & 0xfff, a = some(i) % 100000 * k, b = some(i + 1) % 100000 * k, g = gcd(a, b); add(g); if (g && (a % g || b % g)) printf("%lu of %lu, %lu\n", g, a, b); } add(gcd(0, 7)); add(gcd(7, 0)); add(gcd(~0ul, 2)); said("divisors"); return 0; }
