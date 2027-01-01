/* bare. Our own writing: a maple tree of ranges against a table: stores over what is there, inserts, erasing, gaps found from either end, walking, a copy. */
#include "bare.h"
typedef unsigned gfp_t; struct maple_tree { int lock; unsigned flags; void *root; }; void maple_tree_init(void);
int mtree_store_range(struct maple_tree *, ul, ul, void *, gfp_t), mtree_store(struct maple_tree *, ul, void *, gfp_t), mtree_insert_range(struct maple_tree *, ul, ul, void *, gfp_t), mtree_alloc_range(struct maple_tree *, ul *, void *, ul, ul, ul, gfp_t),
	mtree_alloc_rrange(struct maple_tree *, ul *, void *, ul, ul, ul, gfp_t), mtree_dup(struct maple_tree *, struct maple_tree *, gfp_t); void *mtree_load(struct maple_tree *, ul), *mtree_erase(struct maple_tree *, ul), *mt_find(struct maple_tree *, ul *, ul),
	*mt_find_after(struct maple_tree *, ul *, ul), *mt_next(struct maple_tree *, ul, ul), *mt_prev(struct maple_tree *, ul, ul); void mtree_destroy(struct maple_tree *);
static _Alignas(256) u8 room[8192][256]; static struct pieces nodes = { room[0], 256, 8192 };
struct sheaf { unsigned n; bool used; }; static struct sheaf sheaves[64];
void *__kmem_cache_create_args(const char *name, unsigned size, void *a, unsigned f) { printf("%s %u\n", name, size); return &nodes; }
void *kmem_cache_alloc_noprof(void *s, gfp_t g) { return piece(&nodes); }
struct sheaf *kmem_cache_prefill_sheaf(void *s, gfp_t g, unsigned n) { for (int i = 0; i < 64; i++) if (!sheaves[i].used) { sheaves[i] = (struct sheaf) { n, 1 }; return &sheaves[i]; } printf("no sheaf\n"); return 0; }
int kmem_cache_refill_sheaf(void *s, gfp_t g, struct sheaf **p, unsigned n) { if ((*p)->n < n) (*p)->n = n; return 0; }
void kmem_cache_return_sheaf(void *s, gfp_t g, struct sheaf *p) { p->used = 0; } unsigned kmem_cache_sheaf_size(struct sheaf *p) { return p->n; }
void *kmem_cache_alloc_from_sheaf_noprof(void *s, gfp_t g, struct sheaf *p) { if (!p->n) { printf("an empty sheaf\n"); return 0; } p->n--; return piece(&nodes); }
void kfree(const void *p) { if (p) unpiece(&nodes, (void *)p); } void kmem_cache_free_bulk(void *s, ul n, void **p) { while (n--) kfree(p[n]); }
static void gone(struct head *h) { kfree((void *)((ul)h & ~255ul)); } void kvfree_call_rcu(struct head *h, void *p) { call_rcu(h, gone); }
#define N 5000
static void *model[N]; static void *val(ul v) { return (void *)(v << 1 | 1); }
static void check(struct maple_tree *t)
{
	for (ul i = 0; i < N; i++) if (mtree_load(t, i) != model[i]) { printf("%lu holds %p, not %p\n", i, mtree_load(t, i), model[i]); break; }
	ul at = 0, n = 0; for (void *e = mt_find(t, &at, ~0ul); e; e = mt_find_after(t, &at, ~0ul)) { add(at); add((ul)e); n++; } add(n);
	for (int k = 0; k < 20; k++) { ul i = rnd() % N; add((ul)mt_next(t, i, ~0ul)); add((ul)mt_prev(t, i, 0)); } add(nodes.live); }
int main(void)
{
	maple_tree_init();
	for (unsigned flags = 0; flags < 4; flags++) {
		struct maple_tree t = { 0, flags }, u = { 0, flags }; for (int i = 0; i < N; i++) model[i] = 0;
		for (int k = 0; k < 2500; k++) {
			ul a = rnd() % N, b = a + (rnd() % 4 ? rnd() % 12 : rnd() % 600); if (b >= N) b = N - 1; void *e = val(rnd() >> 8); int r = 0;
			switch (rnd() % 8) {
			case 0: case 1: { void *was = mtree_erase(&t, a); if (was != model[a]) printf("erase %lu\n", a); if (was) { for (ul i = a; i < N && model[i] == was; i++) model[i] = 0; for (ul i = a; i-- > 0 && model[i] == was;) model[i] = 0; } break; }
			case 2: { bool free = 1; for (ul i = a; i <= b; i++) free &= !model[i]; r = mtree_insert_range(&t, a, b, e, 0xcc0); if ((r == 0) != free) printf("insert %lu %lu: %d\n", a, b, r); if (!r) for (ul i = a; i <= b; i++) model[i] = e; break; }
			case 3: case 4: if (flags & 1) { ul at = 0, size = 1 + rnd() % 40; r = rnd() & 1 ? mtree_alloc_range(&t, &at, e, size, a, N - 1, 0xcc0) : mtree_alloc_rrange(&t, &at, e, size, 0, b, 0xcc0); add(at); if (!r) for (ul i = at; i < at + size; i++) { if (model[i]) printf("%lu given twice\n", i); model[i] = e; } break; } /* fallthrough */
			case 5: r = mtree_store(&t, a, e, 0xcc0); model[a] = e; break;
			default: r = mtree_store_range(&t, a, b, k % 9 ? e : 0, 0xcc0); for (ul i = a; i <= b; i++) model[i] = k % 9 ? e : 0; }
			add(r); settle(); if (k % 250 == 249) check(&t); }
		int r = mtree_dup(&t, &u, 0xcc0); printf("copied %d\n", r); check(&u); mtree_destroy(&t); mtree_destroy(&u); settle(); said("flags"); printf("%ld nodes left\n", nodes.live); }
	return 0;
}
