/* bare. Our own writing: regions of memory added, taken away and reserved in any order against a map of pages, and room found among them. */
#include "bare.h"
typedef ul phys_addr_t; struct region { phys_addr_t base, size; unsigned flags; int nid; }; struct type { ul cnt, max; phys_addr_t total; struct region *r; char *name; };
extern struct memblock { bool bottom_up; phys_addr_t limit; struct type memory, reserved; } memblock;
int memblock_add_node(ul, ul, int, unsigned), memblock_remove(ul, ul), __memblock_reserve(ul, ul, int, unsigned), memblock_phys_free(ul, ul), memblock_mark_hotplug(ul, ul), memblock_clear_hotplug(ul, ul), memblock_mark_nomap(ul, ul), memblock_clear_nomap(ul, ul), memblock_search_pfn_nid(ul, ul *, ul *);
ul memblock_phys_alloc_range(ul, ul, ul, ul), memblock_phys_mem_size(void), memblock_reserved_size(void), memblock_start_of_DRAM(void), memblock_end_of_DRAM(void); bool memblock_is_memory(ul), memblock_is_reserved(ul), memblock_is_map_memory(ul), memblock_is_region_memory(ul, ul), memblock_is_region_reserved(ul, ul);
int _printk(const char *f, ...) { printf("said: %s", f); return 0; } void panic(const char *f, ...) { printf("panic: %s\n", f); for (;;) ; }
bool movable_node_enabled, mirrored_kernelcore; long memstart_addr;
#define N 1200
static u8 map[N]; enum { MEM = 1, HELD = 2, HOT = 4, NOMAP = 8 };
static void check(void)
{
	struct type *t[2] = { &memblock.memory, &memblock.reserved };
	for (int k = 0; k < 2; k++) { ul sum_ = 0; for (ul i = 0; i < t[k]->cnt; i++) { struct region *r = &t[k]->r[i]; sum_ += r->size; add(r->base); add(r->size); add(r->flags); add(r->nid); if (i && r[-1].base + r[-1].size > r->base) printf("regions in no order\n"); } if (sum_ != t[k]->total) printf("the total %lu, not %lu\n", t[k]->total, sum_); add(t[k]->cnt); }
	ul mem = 0; for (ul i = 0; i < N; i++) { ul a = i << 12; mem += map[i] & MEM; if (memblock_is_memory(a) != (map[i] & MEM)) printf("page %lu: memory\n", i); if (memblock_is_reserved(a) != !!(map[i] & HELD)) printf("page %lu: reserved\n", i); if (memblock_is_map_memory(a) != ((map[i] & (MEM | NOMAP)) == MEM)) printf("page %lu: map\n", i); }
	if (memblock_phys_mem_size() != mem << 12) printf("the size\n"); add(memblock_reserved_size()); if (mem) { add(memblock_start_of_DRAM()); add(memblock_end_of_DRAM()); }
	for (int k = 0; k < 20; k++) { ul a = rnd() % N << 12, n = (1 + rnd() % 20) << 12, s = 0, e = 0; add(memblock_is_region_memory(a, n)); add(memblock_is_region_reserved(a, n)); add(memblock_search_pfn_nid(a >> 12, &s, &e)); add(s); add(e); } }
int main(void)
{
	for (int k = 0; k < 3000; k++) {
		ul a = rnd() % N, n = 1 + rnd() % (rnd() % 5 ? 9 : 200); if (a + n > N) n = N - a; ul b = a << 12, s = n << 12; int r = 0; u8 on = 0, off = 0, only = 0;
		if (memblock.memory.cnt > 90 || memblock.reserved.cnt > 90) { memblock_remove(0, N / 2 << 12); memblock_phys_free(0, N / 2 << 12); for (int i = 0; i < N / 2; i++) map[i] = 0; }
		switch (rnd() % 10) {
		case 0: case 1: case 2: { bool any = 0; for (ul i = a; i < a + n; i++) any |= map[i] & MEM; if (any && rnd() % 2) break; r = memblock_add_node(b, s, 0, 0); on = MEM; break; }
		case 3: r = memblock_remove(b, s); off = MEM | HOT | NOMAP; break;
		case 4: r = __memblock_reserve(b, s, -1, 0); on = HELD; break;
		case 5: r = memblock_phys_free(b, s); off = HELD; break;
		case 6: r = memblock_mark_hotplug(b, s); on = HOT; only = MEM; break;
		case 7: r = rnd() & 1 ? (on = NOMAP, only = MEM, memblock_mark_nomap(b, s)) : (off = NOMAP, memblock_clear_nomap(b, s)); break;
		default: { memblock.bottom_up = rnd() & 1; ul align = 4096ul << rnd() % 5, at = memblock_phys_alloc_range(s, align, 4096, rnd() % 3 ? 0 : (N / 2) << 12); add(at); n = 0;
			if (at) { if (at % align) printf("aligned to less\n"); a = at >> 12; n = s >> 12; on = HELD; for (ul i = a; i < a + n; i++) if ((map[i] & (MEM | HELD | NOMAP)) != MEM) printf("page %lu given, which is %d\n", i, map[i]); } } }
		add(r); for (ul i = a; i < a + n; i++) if (!only || map[i] & only) map[i] = (map[i] | on) & ~off;
		if (k % 60 == 0) check(); }
	said("regions"); return 0;
}
