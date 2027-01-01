#include "h.h"
ul int_sqrt(ul); u32 int_sqrt64(ul);
int main(void) { for (int i = 0; i < 4000; i++) { ul v = some(i), r = int_sqrt(v); add(r); if (r * r > v || (r < 0xffffffff && (r + 1) * (r + 1) <= v)) printf("%lu of %lu\n", r, v); } said("roots"); return 0; }
