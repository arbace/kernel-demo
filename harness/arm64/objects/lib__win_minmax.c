#include "h.h"
struct one { u32 t, v; }; struct minmax { struct one s[3]; }; u32 minmax_running_max(struct minmax *, u32, u32, u32), minmax_running_min(struct minmax *, u32, u32, u32);
int main(void) { struct minmax a = { 0 }, b = { 0 }; u32 t = 0; for (int i = 0; i < 3000; i++) { t += rnd() % 9; u32 v = rnd() % 5000; add(minmax_running_max(&a, 100, t, v)); add(minmax_running_min(&b, 60, t, v)); adds(&a, sizeof a); } said("windows"); return 0; }
