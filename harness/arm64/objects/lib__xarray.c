/* bare. Our own writing: an xarray against a table of the same entries: stores of one index and of ranges, marks, finding, giving numbers. */
#include "bare.h"
typedef unsigned gfp_t, xa_mark_t; struct xarray { int lock; gfp_t flags; void *head; }; struct xa_limit { u32 max, min; };
void *xa_load(struct xarray *, ul), *xa_store(struct xarray *, ul, void *, gfp_t), *xa_erase(struct xarray *, ul), *xa_store_range(struct xarray *, ul, ul, void *, gfp_t), *xa_find(struct xarray *, ul *, ul, xa_mark_t), *xa_find_after(struct xarray *, ul *, ul, xa_mark_t),
	*__xa_cmpxchg(struct xarray *, ul, void *, void *, gfp_t); bool xa_get_mark(struct xarray *, ul, xa_mark_t); void xa_set_mark(struct xarray *, ul, xa_mark_t), xa_clear_mark(struct xarray *, ul, xa_mark_t), xa_destroy(struct xarray *);
int __xa_insert(struct xarray *, ul, void *, gfp_t), __xa_alloc(struct xarray *, u32 *, void *, struct xa_limit, gfp_t), __xa_alloc_cyclic(struct xarray *, u32 *, void *, struct xa_limit, u32 *, gfp_t); unsigned xa_extract(struct xarray *, void **, ul, ul, unsigned, xa_mark_t);
struct node { u8 b[4]; void *up; void *array; void *list[2]; void *slots[64]; ul marks[3]; };
static _Alignas(256) u8 room[4096][768]; static struct pieces nodes = { room[0], 768, 4096 };
void *radix_tree_node_cachep;
void *kmem_cache_alloc_lru_noprof(void *s, void *lru, gfp_t g) { struct node *n = piece(&nodes); if (n) n->list[0] = n->list[1] = &n->list; return n; }
void radix_tree_node_rcu_free(struct head *h) { unpiece(&nodes, (char *)h - 24); }
ul _find_next_bit(const ul *a, ul n, ul i) { for (; i < n; i++) if (a[i / 64] >> (i % 64) & 1) return i; return n; } ul _find_first_bit(const ul *a, ul n) { return _find_next_bit(a, n, 0); }
void __bitmap_clear(ul *m, unsigned at, int n) { while (n--) m[at / 64] &= ~(1ul << at % 64), at++; }
#define N 6000
static void *model[N]; static u8 marks[N]; static void *val(ul v) { return (void *)(v << 1 | 1); }
static void check(struct xarray *x, const char *what)
{
	for (ul i = 0; i < N; i++) { void *e = xa_load(x, i); if (e != model[i]) printf("%s: %lu holds %p, not %p\n", what, i, e, model[i]); if (e) for (int m = 0; m < 3; m++) if (xa_get_mark(x, i, m) != (marks[i] >> m & 1)) printf("%s: mark %d of %lu\n", what, m, i); }
	for (unsigned f = 0; f < 4; f++) { ul at = 0, seen = 0; for (void *e = xa_find(x, &at, ~0ul, f == 3 ? 8 : f); e; e = xa_find_after(x, &at, ~0ul, f == 3 ? 8 : f)) { add(at); add((ul)e); seen++; } add(seen); }
	void *some_[100]; unsigned n = xa_extract(x, some_, rnd() % N, N, 100, 8); adds(some_, n * 8); add(n); add(nodes.live); }
int main(void)
{
	struct xarray x = { 0 }; ul far[] = { 1ul << 20, 1ul << 40, ~0ul, 1ul << 63, 70000 };
	for (int r = 0; r < 40; r++) {
		for (int k = 0; k < 150; k++) { ul i = rnd() % N, v = rnd() >> 4; void *e = v % 5 ? val(v) : 0, *old;
			switch (rnd() % 8) {
			case 0: old = xa_erase(&x, i); if (old != model[i]) printf("erase %lu\n", i); model[i] = 0; marks[i] = 0; break;
			case 1: add(__xa_insert(&x, i, val(v), 1)); if (!model[i]) model[i] = val(v), marks[i] = 0; break;
			case 2: old = __xa_cmpxchg(&x, i, v & 32 ? model[i] : val(3), e, 1); add((ul)old); if (v & 32) { model[i] = e; if (!e) marks[i] = 0; } else if (old == val(3)) { model[i] = e; if (!e) marks[i] = 0; } break;
			case 3: case 4: { unsigned m = v % 3; if (v & 64) { xa_set_mark(&x, i, m); if (model[i]) marks[i] |= 1 << m; } else { xa_clear_mark(&x, i, m); marks[i] &= ~(1 << m); } break; }
			default: old = xa_store(&x, i, e, 1); if (old != model[i]) printf("store %lu\n", i); model[i] = e; if (!e) marks[i] = 0; }
			settle(); }
		if (r % 4 == 0) for (int k = 0; k < 5; k++) { ul f = far[rnd() % 5]; add((ul)xa_store(&x, f, val(f >> 1), 1)); add((ul)xa_load(&x, f)); add((ul)xa_erase(&x, f)); settle(); }
		check(&x, "one"); }
	said("entries"); xa_destroy(&x); settle(); printf("%ld nodes left\n", nodes.live);
	struct xarray y = { 0 }; for (int k = 0; k < 60; k++) { ul a = rnd() % 3000, b = a + rnd() % 900; void *e = k % 4 ? val(k) : 0; add((ul)xa_store_range(&y, a, b, e, 1)); settle(); for (ul i = 0; i < 4000; i += 1 + i % 7) add((ul)xa_load(&y, i)); add(nodes.live); }
	said("ranges"); xa_destroy(&y); settle(); printf("%ld nodes left\n", nodes.live);
	struct xarray z = { 0, 4 | 1u << 24 }; u32 id, next = 0; struct xa_limit l = { 900, 5 };
	for (int k = 0; k < 1500; k++) { id = 0; int r = k % 3 ? __xa_alloc(&z, &id, val(k), l, 1) : __xa_alloc_cyclic(&z, &id, val(k), l, &next, 1); add(r); add(id); add(next); if (rnd() % 3 == 0) add((ul)xa_erase(&z, 5 + rnd() % 900)); settle(); }
	said("numbers"); xa_destroy(&z); settle(); printf("%ld nodes left\n", nodes.live); return 0;
}
