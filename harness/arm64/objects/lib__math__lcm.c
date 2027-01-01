#include "h.h"
ul lcm(ul, ul), lcm_not_zero(ul, ul); ul gcd(ul a, ul b) { while (b) { ul t = a % b; a = b; b = t; } return a; }
int main(void) { for (int i = 0; i < 1500; i++) { ul a = some(i) & 0xffffff, b = some(i + 1) & 0xffff; add(lcm(a, b)); add(lcm_not_zero(a, b)); } add(lcm(0, 7)); add(lcm_not_zero(0, 7)); add(lcm_not_zero(7, 0)); said("multiples"); return 0; }
