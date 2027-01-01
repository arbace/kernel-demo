#include "h.h"
int __ctzsi2(int), __clzsi2(int), __clzdi2(ul), __ctzdi2(ul);
int main(void) { for (int i = 0; i < 500; i++) { ul v = some(i) | 1ul << (i & 31); add(__ctzsi2(v)); add(__clzsi2(v)); add(__clzdi2(v)); add(__ctzdi2(v)); if (v >> __ctzdi2(v) << __ctzdi2(v) != v || v >> (63 - __clzdi2(v)) != 1) printf("%lx\n", v); } said("ends"); return 0; }
