/* bare. Our own writing: words that programs wait on, eight tasks deep: who waits sleeps, and in its sleep others change words, wake by a number and by bits, wake by what a word
 * becomes, wait on one word or on several, until the sleeper goes on, woken, out of time, by a signal or by nothing; who is woken, in what order and how many, against a list of ours. */
#include "bare.h"
struct links { struct links *next, *prev; }; struct bucket { int waiters; u32 lock; struct links chain; u8 a[40]; }; struct key { ul ptr, word; unsigned off, node; };
struct q { int prio; struct links same, all; void *task; u32 *lock; void (*wake)(void *, struct q *); void *data; struct key key; void *pi, *rt; struct key *to; u32 bits; int state; void *hash; }; struct many { u64 val, at; u32 flags, none; struct q q; }; struct sleeper { u8 a[80]; void *task; };
_Static_assert(sizeof(struct q) == 136 && sizeof(struct many) == 160 && sizeof(struct bucket) == 64 && sizeof(struct sleeper) == 88 && __builtin_offsetof(struct q, bits) == 120, ""); struct place { struct bucket *b; void *own; };
extern ul l1[]; static void lend(void) { l1[2 - 512] = 0x0060000040000745; __asm__ volatile("dsb ishst; isb"); }
#define USER(p) ((ul)(p) + 0x40000000)
#define AT(p, o, t) (*(t *)((u8 *)(p) + (o)))
#define W 6
#define SHARED 0x10
int futex_wait(u32 *, unsigned, u32, long *, u32), futex_wake(u32 *, unsigned, void *, int, u32), futex_wake_op(u32 *, unsigned, u32 *, int, int, int), futex_wait_multiple(struct many *, unsigned, struct sleeper *); void futex_wake_mark(void *, struct q *);
const struct q futex_q_init = { .prio = 100, .wake = futex_wake_mark, .bits = ~0u, .key = { 0 } }; static _Alignas(64) struct bucket buckets[3]; static u32 words[W];
/* our list: who waits, on which word, with which bits, in the order they came */
static struct waiter { int who, word; u32 bits; int nth; } line[64]; static int waiting; static int woken_[8]; static int depth; static long waits, wakes, ops, late, signals, nothing, manys, changed, turns; static int due[64], ndue, got[64], ngot;
static void drop(int i) { for (waiting--; i < waiting; i++) line[i] = line[i + 1]; } static int slot(struct q *q) { return ((ul)q->key.word + q->key.off - USER(words)) / 4; }
/* who a wake of a word by a number and bits must reach */
static int reach(int word, int n, u32 bits) { int m = 0; for (int i = 0; i < waiting; i++) if (line[i].word == word && line[i].bits & bits) { due[ndue++] = line[i].who; if (woken_[line[i].who] < 0) woken_[line[i].who] = line[i].nth; drop(i--); if (++m >= n) break; } return m; }
/* what the unit asks of futex's core */
struct place futex_hash(struct key *k) { return (struct place) { &buckets[(k->word >> 2 ^ k->off >> 2) % 3], 0 }; } void *futex_private_hash(void *m) { return 0; } void futex_private_hash_put(void *h) {} bool futex_robust_list_clear_pending(void *p, unsigned f) { return 1; } int fault_in_user_writeable(u32 *u) { return 0; } long do_no_restart_syscall(void *r) { return -4; }
int get_futex_key(u32 *u, unsigned fl, struct key *k, int rw) { if ((ul)u & 3) return -22; *k = (struct key) { fl & SHARED ? 7 : 5, (ul)u & ~4095ul, (ul)u & 4095 }; return 0; }
void futex_q_lock(struct q *q, struct bucket *b) { b->waiters++; q->lock = &b->lock; _raw_spin_lock(&b->lock); } void futex_q_unlock(struct bucket *b) { _raw_spin_unlock(&b->lock); b->waiters--; }
void __futex_queue(struct q *q, struct bucket *b, void *t) { struct links *l = &q->all, *h = &b->chain; q->same.next = q->same.prev = &q->same; l->next = h; l->prev = h->prev; h->prev->next = l; h->prev = l; q->task = t; }
void __futex_unqueue(struct q *q) { struct links *l = &q->all; if (l->next == l) printf("not in the line\n"); if (!locks) printf("without the lock\n"); struct bucket *b = (void *)((u8 *)q->lock - 4); l->prev->next = l->next; l->next->prev = l->prev; l->next = l->prev = l; b->waiters--; } int futex_unqueue(struct q *q) { u32 *l = q->lock; if (!l) return 0; _raw_spin_lock(l); __futex_unqueue(q); _raw_spin_unlock(l); return 1; }
struct sleeper *futex_setup_timer(long *t, struct sleeper *s, int fl, ul r) { if (!t) return 0; s->task = task(me()); return s; } static struct sleeper *clocks[8]; void hrtimer_sleeper_start_expires(struct sleeper *s, int m) { clocks[me()] = s; if (rnd() % 30 == 0) s->task = 0; } int hrtimer_cancel(void *t) { return 0; } void __put_task_struct_rcu_cb(void *r) { printf("a task gone\n"); }
void wake_q_add_safe(void *h, void *t) { for (int i = 0; i < 8; i++) if (task(i) == t) got[ngot++] = i; AT(t, 40, int)--; } void wake_up_q(void *h) { if (locks) printf("woken under a lock\n"); } int ___ratelimit(void *r, const char *f) { return 0; } int _printk(const char *f, ...) { return 0; } void __warn_printk(const char *f, ...) { printf("warned\n"); }
static void told(const char *s, int r, int m) { add(r); if (r != m) printf("%s: %d woken, not %d\n", s, r, m); if (ngot != ndue) printf("%s: %d of %d\n", s, ngot, ndue); else for (int i = 0; i < ndue; i++) if (got[i] != due[i]) printf("%s: task %d in place of %d\n", s, got[i], due[i]); ngot = ndue = 0; }
static int one(int op, int arg, int old) { switch (op) { case 0: return arg; case 1: return old + arg; case 2: return old | arg; case 3: return old & ~arg; default: return old ^ arg; } }
static bool than(int c, int a, int b) { switch (c) { case 0: return a == b; case 1: return a != b; case 2: return a < b; case 3: return a <= b; case 4: return a > b; default: return a >= b; } }
static void step(void);
void schedule(void) { int i = me(); if (locks) printf("sleeps with a lock\n"); if (depth < 7) { depth++; for (int n = rnd() % 6; n-- >= 0;) { be(depth); step(); if (rnd() % 3 == 0 && woken_[i] >= 0) break; } depth--; be(i); } if (clocks[i] && rnd() % 6 == 0) clocks[i]->task = 0; else if (rnd() % 8 == 0) *(ul *)task(i) |= 1; else if (woken_[i] < 0) nothing++; }
static void leave(int i) { for (int k = 0; k < waiting; k++) if (line[k].who == i) drop(k--); }
/* a wait seen from outside: the unit puts the waiter in the line by itself, so ours goes in before it, and out when it says that it did not wait */
static void step(void)
{
	int i = me(), a = rnd() % W, what = rnd() % 10; u32 *u = (u32 *)USER(&words[a]); unsigned fl = 0; turns++; *(ul *)task(i) &= ~1ul; clocks[i] = 0; woken_[i] = -1;
	if (what < 4 && depth < 7) { u32 v = words[a], bits = rnd() % 3 ? ~0u : 1u << rnd() % 4; if (rnd() % 8 == 0) { int r = futex_wait(u, fl, v + 1, 0, bits); add(r); if (r != -11) printf("waited for another value: %d\n", r); return; } if (rnd() % 50 == 0) { int r = futex_wait(u, fl, v, 0, 0); if (r != -22) printf("waited for no bits: %d\n", r); return; }
		long when = 5; bool t = rnd() & 1; line[waiting++] = (struct waiter) { i, a, bits, 0 }; int r = futex_wait(u, fl, v, t ? &when : 0, bits); waits++; add(r); leave(i); bool w = woken_[i] >= 0;
		if (r == 0 ? !w : w) printf("%d, but woken %d\n", r, w); if (r == -110) { late++; if (!t || clocks[i]->task) printf("too late too early\n"); } else if (r == -512 || r == -516) { signals++; if ((r == -516) != t || !(*(ul *)task(i) & 1)) printf("no signal: %d\n", r); if (t && (AT(task(i), 2048 + 8, ul) == 0)) printf("nothing to start again\n"); } else if (r == -11) { if (words[a] == v) printf("the value was right\n"); } else if (r) printf("waited: %d\n", r); }
	else if (what == 4 && depth < 7) { static struct many ms[8][4]; struct many *m = ms[i]; int n = 1 + rnd() % 4; u32 v[4]; int ws[4]; struct sleeper s = { .task = task(i) }; bool t = rnd() & 1; for (int k = 0; k < n; k++) { ws[k] = (a + k) % W; v[k] = words[ws[k]]; m[k] = (struct many) { .val = v[k], .at = USER(&words[ws[k]]), .q = futex_q_init }; line[waiting++] = (struct waiter) { i, ws[k], ~0u, k }; } int r = futex_wait_multiple(m, n, t ? &s : 0); manys++; add(r); leave(i); bool w = woken_[i] >= 0;
		if (r >= 0 ? r >= n || !w : w) printf("one of %d: %d, woken %d\n", n, r, w); if (r < 0 && r != -110 && r != -512 && r != -11) printf("waited for several: %d\n", r); }
	else if (what < 7) { int n = 1 + rnd() % 3; u32 bits = rnd() % 3 ? ~0u : rnd() & 15; if (!bits) { int r = futex_wake(u, fl, 0, n, 0); if (r != -22) printf("woken by no bits\n"); return; } int m = reach(a, n, bits), r = futex_wake(u, fl, 0, n, bits); wakes++; told("woken", r, m); }
	else if (what < 9) { int b = rnd() % W, op = rnd() % 5, cmp = rnd() % 6, arg = rnd() % 5, with = (int)(rnd() % 9) - 2, n = 1 + rnd() % 2, n2 = 1 + rnd() % 2; bool shift = rnd() % 3 == 0; int old = words[b], e = (op | shift << 3) << 28 | cmp << 24 | arg << 12 | (with & 0xfff); int to = one(op, shift ? 1 << arg : arg, old); int m = reach(a, n, ~0u); if (than(cmp, old, with)) m += reach(b, n2, ~0u); int r = futex_wake_op(u, fl, (u32 *)USER(&words[b]), n, n2, e); ops++; if ((int)words[b] != to) printf("operation %d: %d, not %d\n", op, words[b], to); told("by an operation", r, m); }
	else { words[a] += rnd() % 3; changed++; }
	if (locks || readers) { printf("%d locks left\n", locks); locks = 0; }
}
int main(void)
{
	lend(); be(0); for (int i = 0; i < 8; i++) AT(task(i), 40, int) = 1000000; for (int b = 0; b < 3; b++) buckets[b].chain.next = buckets[b].chain.prev = &buckets[b].chain;
	while (turns < 60000) step(); for (int b = 0; b < 3; b++) if (buckets[b].waiters || buckets[b].chain.next != &buckets[b].chain) printf("%d still in line %d\n", buckets[b].waiters, b); for (int i = 0; i < 8; i++) if (AT(task(i), 40, int) != 1000000) printf("task %d held\n", i);
	printf("%ld turns: %ld waits, %ld for one of several, %ld wakes, %ld by an operation, %ld changes; %ld too late, %ld signals, %ld for nothing\n", turns, waits, manys, wakes, ops, changed, late, signals, nothing); said("words"); return 0;
}
