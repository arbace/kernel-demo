#include "h.h"
unsigned __sw_hweight32(unsigned), __sw_hweight16(unsigned), __sw_hweight8(unsigned); ul __sw_hweight64(ul);
int main(void) { for (int i = 0; i < 3000; i++) { ul v = some(i); add(__sw_hweight8(v)); add(__sw_hweight16(v)); add(__sw_hweight32(v)); add(__sw_hweight64(v)); if (__sw_hweight64(v) != __sw_hweight32(v) + __sw_hweight32(v >> 32)) printf("halves of %lx\n", v); } said("bits"); return 0; }
