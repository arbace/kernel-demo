/* bare. Our own writing: the numbers of tasks in three nested spaces, against plain tables: given in turn or asked for by name, found again, shared by a group and a session, handed over,
 * held by others after their task has gone, and free again when nobody names them. */
#include "bare.h"
struct link { struct link *next, **at; }; struct ids { int count; u32 level, lock, p0; u8 more[32]; struct link *tasks[4], *inodes; u8 q[24]; struct head rcu; struct { int nr, pad; u8 *ns; } n[3]; }; _Static_assert(__builtin_offsetof(struct ids, n) == 128 && __builtin_offsetof(struct ids, tasks) == 48, "");
struct ids *alloc_pid(u8 *, int *, ul), *find_pid_ns(int, u8 *), *find_vpid(int), *find_get_pid(int), *find_ge_pid(int, u8 *), *get_task_pid(void *, int); void free_pid(struct ids *), free_pids(struct ids **), put_pid(struct ids *), attach_pid(void *, int), detach_pid(struct ids **, void *, int), change_pid(struct ids **, void *, int, struct ids *),
	exchange_tids(void *, void *), transfer_pid(void *, void *, int), disable_pid_allocation(u8 *); void *pid_task(struct ids *, int), *get_pid_task(struct ids *, int), *find_task_by_pid_ns(int, u8 *), *find_task_by_vpid(int), *find_get_task_by_vpid(int); int pid_nr_ns(struct ids *, u8 *), pid_vnr(struct ids *), __task_pid_nr_ns(void *, int, u8 *); u8 *task_active_pid_ns(void *);
#define AT(p, o, t) (*(t *)((u8 *)(p) + (o))) /* (the places of the text's own structures) */
#define OWN(k) AT(task(k), 2208, struct ids *)
#define NR(k) AT(task(k), 2104, int)
#define HOLDS(k) AT(task(k), 40, int)
#define SHARED(k) (&AT(signals[k], 376, struct ids *))
#define ADDING (1u << 31)
extern u8 init_pid_ns[]; _Alignas(64) u8 init_task[4992], init_user_ns[960]; static _Alignas(64) u8 more_ns[2][640], signals[8][1152], room[400 * 192]; static struct pieces jar = { room, 192, 400 }; static u8 *ns(int i) { return i ? more_ns[i - 1] : init_pid_ns; }
#define MAX 480
static void *table[3][MAX]; static bool taken_[3][MAX]; static long active, woken, prepared, added, removed; static bool may = 1; static int ns_of(const void *n) { for (int i = 0; i < 3; i++) if (n == ns(i)) return i; printf("no space\n"); return 0; }
void *kmem_cache_alloc_noprof(void *c, unsigned g) { return rnd() % 40 ? piece(&jar) : 0; } void kmem_cache_free(void *c, void *p) { unpiece(&jar, p); }
void idr_preload(unsigned g) { readers++; } void dynamic_preempt(void) {} /* (its end is the text's own: preemption on again) */
int idr_alloc(void *i, void *p, int from, int to, unsigned g) { int n = ns_of(i); for (int k = from; k < to && k < MAX; k++) if (!taken_[n][k]) { taken_[n][k] = 1; table[n][k] = p; return k; } return -28; }
int idr_alloc_cyclic(void *i, void *p, int from, int to, unsigned g) { if (rnd() % 60 == 0) return -12; u32 *next = &AT(i, 20, u32); int k = idr_alloc(i, p, (int)*next > from ? *next : from, to, g); if (k == -28) k = idr_alloc(i, p, from, to, g); if (k >= 0) *next = k + 1; return k; }
void *idr_find(const void *i, ul k) { int n = ns_of(i); return k < MAX ? table[n][k] : 0; } void *idr_get_next(void *i, int *k) { int n = ns_of(i); for (int j = *k; j < MAX; j++) if (j >= 0 && table[n][j]) { *k = j; return table[n][j]; } return 0; }
void *idr_remove(void *i, ul k) { int n = ns_of(i); if (!taken_[n][k]) printf("%lu was free\n", k); void *p = table[n][k]; taken_[n][k] = 0; table[n][k] = 0; return p; } void *idr_replace(void *i, void *p, ul k) { int n = ns_of(i); if (!taken_[n][k]) printf("%lu is free\n", k); void *w = table[n][k]; table[n][k] = p; return w; }
int pidfs_add_pid(void *p) { added++; return rnd() % 50 ? 0 : -17; } void pidfs_free_pid(void *p) {} void pidfs_prepare_pid(void *p) { prepared++; } void pidfs_remove_pid(void *p) { removed++; } void __ns_ref_active_get(void *n) { active++; } void __ns_ref_active_put(void *n) { active--; }
void put_pid_ns(u8 *n) { int i = ns_of(n); if (i && --AT(n, 256, int) < 1000) printf("a space let go twice\n"); } bool ns_capable(void *u, int c) { add(c); return may; } bool ns_capable_noaudit(void *u, int c) { return may; } int wake_up_process(void *t) { woken++; return 1; } void __put_task_struct_rcu_cb(void *h) { printf("a task gone\n"); }
void __init_waitqueue_head(void *q, const char *n, void *k) {}
static struct ids *want[8][4], *held[6]; static void turn(int k) { be(k); }
static void check(int k)
{
	struct ids *all[60]; int n = 0; for (int i = 0; i < 8; i++) for (int j = 0; j < 4; j++) if (want[i][j]) { int o = 0; while (o < n && all[o] != want[i][j]) o++; if (o == n) all[n++] = want[i][j]; }
	int in[3] = { 1, 1, 1 }; /* (the first of each space) */ for (int o = 0; o < n; o++) { struct ids *p = all[o]; int holds = 1; for (int h = 0; h < 6; h++) holds += held[h] == p; if (p->count != holds) printf("turn %d: %d holds, not %d\n", k, p->count, holds); for (u32 l = 0; l <= p->level; l++) { in[l]++; if (find_pid_ns(p->n[l].nr, ns(l)) != p || pid_nr_ns(p, ns(l)) != p->n[l].nr) printf("turn %d: %d not found\n", k, p->n[l].nr); }
		for (int j = 0; j < 4; j++) { int m = 0, w = 0; for (struct link **at = &p->tasks[j], *x = *at; x; at = &x->next, x = x->next) { m++; if (x->at != at) printf("turn %d: a chain broken\n", k); bool ours = 0; for (int i = 0; i < 8; i++) ours |= x == &AT(task(i), 2216 + 16 * j, struct link) && want[i][j] == p; if (!ours) printf("turn %d: another's link\n", k); } for (int i = 0; i < 8; i++) w += want[i][j] == p; if (m != w) printf("turn %d: %d in the chain of %d, not %d\n", k, m, j, w); if (!pid_task(p, j) != !w) printf("turn %d: nobody\n", k); } }
	for (int l = 0; l < 3; l++) { int t = 0; for (int i = 0; i < MAX; i++) t += taken_[l][i]; if (t != in[l] || (AT(ns(l), 40, u32) & ~ADDING) != in[l]) printf("turn %d: %d and %d numbers in space %d, not %d\n", k, t, AT(ns(l), 40, u32) & ~ADDING, l, in[l]); }
}
static void leave(int k) { struct ids *gone[4] = { 0 }; for (int j = 0; j < 4; j++) { detach_pid(gone, task(k), j); want[k][j] = 0; } int n = 0; for (int j = 0; j < 4; j++) n += !!gone[j]; add(n); free_pids(gone); NR(k) = 0; }
int main(void)
{
	AT(init_pid_ns, 180, int) = 470; AT(init_pid_ns, 40, u32) = ADDING; for (int i = 1; i < 3; i++) { AT(ns(i), 176, u32) = i; AT(ns(i), 180, int) = i == 1 ? 330 : 30; AT(ns(i), 184, u8 *) = ns(i - 1); AT(ns(i), 200, u8 *) = init_user_ns; AT(ns(i), 256, int) = 1000; AT(ns(i), 256 + 96, ul) = 1000 + i; AT(ns(i), 40, u32) = ADDING; AT(ns(i), 160, void *) = init_task; }
	for (int i = 0; i < 8; i++) { AT(task(i), 2752, void *) = signals[i]; HOLDS(i) = 100; } int one[3] = { 1, 1, 1 }; struct ids *first; do first = alloc_pid(ns(2), one, 3); while ((ul)first > -4096ul); int born = 0, named = 0, refused = 0; ul nr = 0;
	for (int k = 0; k < 30000; k++) {
		int m = me(), i = rnd() % 8, o = rnd() % 8, t = rnd() % 3, h = rnd() % 6;
		switch (rnd() % 12) {
		case 0: case 1: case 2: case 3: if (OWN(i)) break; { int set[4], n = rnd() % 4 ? 0 : 1 + rnd() % 4; for (int j = 0; j < 4; j++) set[j] = rnd() % 40; may = rnd() % 9 > 0; struct ids *p = alloc_pid(ns(t), set, n); if ((ul)p > -4096ul) { add((ul)p); refused++; if (locks) printf("the lock is kept\n"); break; }
			if (!p || p->level != t || p->count != 1) printf("not made\n"); for (int j = 0; j < n; j++) if (p->n[t - j].nr != set[j]) printf("%d for %d\n", p->n[t - j].nr, set[j]); for (int j = 0; j <= t; j++) add(p->n[j].nr); born++; named += n > 0;
			OWN(i) = p; NR(i) = p->n[0].nr; bool alone = !OWN(o) || o == i || rnd() % 3 == 0; SHARED(i)[1] = p; SHARED(i)[2] = alone ? p : SHARED(o)[2]; SHARED(i)[3] = alone ? p : SHARED(o)[3]; for (int j = 0; j < 4; j++) { attach_pid(task(i), j); want[i][j] = j < 2 || alone ? p : want[o][j]; } break; }
		case 4: case 5: if (OWN(i) && i != m) leave(i); break;
		case 6: if (OWN(i) && OWN(o)) { struct ids *gone[4] = { 0 }; int j = 2 + (rnd() & 1); if (want[i][j] != want[o][j]) { change_pid(gone, task(i), j, want[o][j]); want[i][j] = want[o][j]; free_pids(gone); } } break;
		case 7: if (OWN(i)) { struct ids *p = get_task_pid(task(i), rnd() & 3); put_pid(held[h]); held[h] = p; } else { put_pid(held[h]); held[h] = 0; } break;
		case 8: if (OWN(i) && OWN(o) && i != o) { exchange_tids(task(i), task(o)); struct ids *x = want[i][0]; want[i][0] = want[o][0]; want[o][0] = x; if (OWN(i) != want[i][0] || OWN(o) != want[o][0] || NR(i) != OWN(i)->n[0].nr) printf("not exchanged\n"); } break;
		case 9: if (OWN(i) && !OWN(o)) { int j; /* its number handed to another task, as an exec from a thread does, one kind after the other */ OWN(o) = 0; struct ids *own = OWN(i); struct ids *gone[4] = { 0 }; get_task_pid(task(i), 0); for (j = 1; j < 4; j++) { SHARED(o)[j] = SHARED(i)[j]; transfer_pid(task(i), task(o), j); want[o][j] = want[i][j]; want[i][j] = 0; SHARED(i)[j] = 0; } OWN(o) = own; attach_pid(task(o), 0); want[o][0] = own; detach_pid(gone, task(i), 0); want[i][0] = 0; if (gone[0]) printf("it is still used\n"); NR(o) = NR(i); NR(i) = 0; put_pid(own); if (i == m) turn(o); } break;
		case 10: if (OWN(m)) { u8 *n = task_active_pid_ns(task(m)); int l = ns_of(n), a = rnd() % 50; struct ids *p = find_ge_pid(a, n), *q = find_vpid(a); if (p) { nr += pid_vnr(p); if (pid_vnr(p) < a) printf("a smaller one\n"); } if (q && p != q) printf("two of one number\n"); void *x = find_task_by_vpid(a), *y = find_get_task_by_vpid(a), *z = find_task_by_pid_ns(a, ns(l)); if (x != y || x != z) printf("another task\n"); if (y) AT(y, 40, int)--;
			struct ids *g = find_get_pid(a); if (g != q) printf("another number\n"); put_pid(g); if (OWN(i)) for (int j = 0; j < 4; j++) { int v = __task_pid_nr_ns(task(i), j, rnd() & 1 ? n : 0), w = want[i][j]->level >= l ? want[i][j]->n[l].nr : 0; if (v != w) printf("known as %d, not %d\n", v, w); add(v); void *s = get_pid_task(want[i][j], j); if (!s) printf("nobody has it\n"); else AT(s, 40, int)--; } } break;
		default: if (OWN(o)) turn(o); break;
		}
		if (rnd() % 400 == 0) { disable_pid_allocation(ns(2)); struct ids *p = alloc_pid(ns(2), 0, 0); if ((ul)p < -4096ul) printf("made in a closed space\n"); AT(ns(2), 40, u32) |= ADDING; }
		if (k % 8 == 0) { readers = 0; settle(); check(k); }
	}
	for (int i = 0; i < 8; i++) if (OWN(i)) leave(i); for (int h = 0; h < 6; h++) put_pid(held[h]), held[h] = 0; readers = 0; settle(); check(-1); for (int i = 0; i < 8; i++) if (HOLDS(i) != 100) printf("task %d is held %d times\n", i, HOLDS(i));
	for (int i = 0; i < 3; i++) AT(ns(i), 160, void *) = 0; free_pid(first); readers = 0; settle(); printf("%d born, %d by name, %d refused, %ld woken, %ld %ld %ld, %ld active, %d %d held, %ld left\n", born, named, refused, woken, prepared, added, removed, active, AT(ns(1), 256, int), AT(ns(2), 256, int), jar.live); add(nr); said("numbers"); return 0;
}
