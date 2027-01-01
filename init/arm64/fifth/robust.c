/* get_robust_list(2), and what futex(2) says of a holder that ends. */
#include "more.h"
#define F(a, op, v, t, b, v3) C6(futex, a, op, v, t, b, v3)
enum { WAIT, WAKE, FDX, REQUEUE, CMP_REQUEUE, WAKE_OP, LOCK_PI, UNLOCK_PI, TRYLOCK_PI, WAIT_BITSET, WAKE_BITSET, WAIT_REQUEUE_PI, CMP_REQUEUE_PI, LOCK_PI2, PRIV = 128, REAL = 256 };
#define OWNED 0x3fffffff
struct w { struct thread t; u32 *a; int op; u32 v; ts_t *time; u32 *b; u32 v3; volatile long r; int let; volatile int go; };
static struct w w[4]; 
static void waits(void *x) { struct w *q = x; q->r = F(q->a, q->op, q->v, q->time, q->b, q->v3); if (q->let) { for (int i = 0; !q->go && i < 5000; i++) nap(2); F(q->b ? q->b : q->a, UNLOCK_PI | PRIV, 0, 0, 0, 0); } }
static int begin(int i, u32 *a_, int op, u32 v, ts_t *t, u32 *b_, u32 v3, int let) { w[i].a = a_; w[i].op = op; w[i].v = v; w[i].time = t; w[i].b = b_; w[i].v3 = v3; w[i].r = -999; w[i].let = let; w[i].go = 0; start_thread(&w[i].t, waits, &w[i]); return asleep(w[i].t.id); }
static long done(int i) { return gone(&w[i].t) ? w[i].r : -998; }
static int got_it(int i) { return UNTIL(w[i].r != -999, 2000); }

struct rl { void *next; long off; void *pending; }; struct held { void *next; u32 word; u32 pad; };
static struct rl heads[2]; static struct held h1, h2, h3; static volatile int stay; static volatile long said;
static void lingers(void) { for (int i = 0; stay && i < 5000; i++) nap(2); }
static void dies_holding(void *x) { struct rl *h = &heads[0]; u32 my = C0(gettid); h1.word = my; h2.word = my | 0x80000000; h3.word = my; h->off = 8; h->next = &h1; h1.next = &h2; h2.next = h; h->pending = &h3; said = C2(set_robust_list, h, sizeof *h); lingers(); }
static void dies_holding_pi(void *x) { struct rl *h = &heads[1]; h->off = 8; h->pending = 0; h->next = (void *)((u64)&h1 | 1); h1.next = h; C2(set_robust_list, h, sizeof *h); said = F(&h1.word, LOCK_PI | PRIV, 0, 0, 0, 0); lingers(); }
/* the newer way: one call gives the word back, wakes one and forgets what was about to be done (FUTEX_ROBUST_UNLOCK) */
static void in_one_call(void) {
  static u32 x; static u64 pend, small; u32 my = C0(gettid); x = my; pend = small = 0x1122334455667788; int k = begin(0, &x, WAIT | PRIV, my, 0, 0, 0, 0); long r = F(&x, WAKE | PRIV | 512, 1, 0, &pend, 0); tell("given back in one call: waited, woken, the word, what was pending, its own", 5, L(k), r, L(x), L(pend), done(0)); x = my; pend = 5; r = F(&x, UNLOCK_PI | PRIV | 512, 0, 0, &pend, 0); tell("a lending one", 3, r, L(x), L(pend)); x = my; r = F(&x, WAKE_BITSET | PRIV | 512, 1, 0, &pend, -1); tell("by bits", 3, r, L(x), L(pend)); x = my; r = F(&x, WAKE | PRIV | 512 | 1024, 1, 0, &small, 0); s("a pending word of 32 bits: "); num(r); put(' '); num(x); put(' '); hex(small); end(); x = my; pend = 5; tell("a bad place; a call that gives nothing back; the word is ours still, what was pending", 4, F(&x, WAKE | PRIV | 512, 1, 0, 8, 0), F(&x, WAIT | PRIV | 512, 1, 0, &pend, 0), L(x == my), L(pend)); 
}
void robust(void) {
  static struct thread t; void *got = 0; u64 n = 0; said = -9; stay = 1; start_thread(&t, dies_holding, 0); UNTIL(said != -9, 2000); int k = begin(0, &h2.word, WAIT, h2.word, 0, 0, 0, 0); long g = C3(get_robust_list, t.id, &got, &n); tell("a list of words held: set, asked for, right, a wrong size, no such thread", 5, said, g, L(got == &heads[0] && n == 24), C2(set_robust_list, &heads[0], 23), C3(get_robust_list, 0x3ffffff0, &got, &n)); stay = 0; gone(&t);
  long r = done(0); tell("its holder gone: who waited, value, each word's mark", 5, L(k), r, L(h1.word >> 30), L(h2.word >> 30 & 1), L(h3.word >> 30));
  h1.word = 0; said = -9; stay = 1; start_thread(&t, dies_holding_pi, 0); UNTIL(said != -9, 2000); k = begin(0, &h1.word, LOCK_PI | PRIV, 0, 0, 0, 0, 1); stay = 0; gone(&t); got_it(0); tell("a lending lock's holder gone: waited, value, the waiter's now, the mark", 4, L(k), w[0].r, L((h1.word & OWNED) == w[0].t.id), L(h1.word >> 30 & 1)); w[0].go = 1; done(0);
  in_one_call();
}
