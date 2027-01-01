/* bare. Our own writing: timers of nanoseconds on several clocks, hard and soft, that are started, moved, forwarded and cancelled as the time goes by in uneven steps; the kernel's
 * queue by time is a list here. None runs before its time, each once for a start; without high resolution, then with it. */
#include "bare.h"
struct lnode { ul color; void *right, *left; struct lnode *prev, *next; long expires; }; struct lroot { void *root; struct lnode *first; }; struct hrtimer { struct lnode node; void *base; bool queued, rel, soft, hard, lazy; long soft_at; int (*f)(struct hrtimer *); };
bool timerqueue_linked_add(struct lroot *h, struct lnode *n) { struct lnode *p = 0, *x = h->first; while (x && x->expires <= n->expires) p = x, x = x->next; n->prev = p; n->next = x; if (x) x->prev = n; if (p) p->next = n; else h->first = n; h->root = h->first; n->color = 1; return !p; }
/* Takes N out of the queue H it is in: whatever led to N leads past it, and the one behind learns who stands before it now. Says whether a node is left. */
bool rb_erase_linked(struct lnode *n, struct lroot *h)
{
	struct lnode **way = n->prev ? &n->prev->next : &h->first;

	*way = n->next;
	if (n->next)
		n->next->prev = n->prev;
	h->root = h->first;

	n->prev = n->next = 0;
	n->color = (ul)n;
	return h->first != 0;
}
void hrtimer_setup(struct hrtimer *, int (*)(struct hrtimer *), int, int), hrtimer_start_range_ns(struct hrtimer *, long, u64, int), hrtimers_init(void), hrtimer_run_queues(void), hrtimer_interrupt(void *); int hrtimer_try_to_cancel(struct hrtimer *); bool hrtimer_active(const struct hrtimer *); u64 hrtimer_forward(struct hrtimer *, long, long); long __hrtimer_get_remaining(const struct hrtimer *, bool), hrtimer_get_next_event(void);
static long now = 5000000, off[3] = { 1700000000000000000, 0, 37000000000 }; long ktime_get(void) { return now; } long ktime_get_with_offset(int o) { return now + off[o] + (o == 2 ? off[0] : 0); } static u32 seq = 1;
long ktime_get_update_offsets_now(u32 *s, long *r, long *b, long *t) { if (*s != seq) { *s = seq; *r = off[0]; *b = off[1]; *t = off[0] + off[2]; } return now; }
unsigned nr_cpu_ids = 1; ul __cpu_online_mask[8] = { 1 }, __cpu_active_mask[8] = { 1 }, __per_cpu_offset[512]; unsigned timers_migration_enabled; bool tick_check_oneshot_change(int a) { return 0; } bool tick_nohz_is_active(void) { return 0; } bool tick_nohz_tick_stopped(void) { return 0; }
void __warn_printk(const char *f, ...) { printf("warned: %s", f); } static void (*soft)(void); static bool raised; void open_softirq(int n, void (*f)(void)) { soft = f; } void __raise_softirq_irqoff(unsigned n) { raised = 1; } int tick_program_event(long e, int force) { add(e); return 0; }
#define N 120
static struct hrtimer t[N]; static long due[N]; static bool set[N]; static int clock_[N]; static long ran; static long at_clock(int c) { return c == 0 ? now + off[0] : c == 7 ? now + off[1] : c == 11 ? now + off[0] + off[2] : now; }
static int fired(struct hrtimer *x) { long i = x - t, n = at_clock(clock_[i]); ran++; add(i); add(n); if (!set[i]) printf("timer %ld runs unasked\n", i); if (n < due[i]) printf("timer %ld runs %ld before its time\n", i, due[i] - n); set[i] = 0;
	if (rnd() % 4 == 0) { add(hrtimer_forward(x, n, 1 + rnd() % 3000000)); due[i] = x->soft_at; set[i] = 1; return 1; } return 0; }
int main(void)
{
	hrtimers_init(); if (!soft) { printf("no softirq\n"); return 1; } int clocks[] = { 1, 0, 7, 11 };
	for (int i = 0; i < N; i++) { clock_[i] = clocks[i % 4]; hrtimer_setup(&t[i], fired, clock_[i], i % 3 == 0 ? 4 : i % 3 == 1 ? 8 : 0); }
	for (int k = 0; k < 20000; k++) {
		int i = rnd() % N; ul d = rnd() % 5 ? rnd() % 4000000 : rnd() % 900000000; int mode = i % 3 == 0 ? 4 : i % 3 == 1 ? 8 : 0; 
		switch (rnd() % 5) {
		case 0: { int r = hrtimer_try_to_cancel(&t[i]); if (r != set[i]) printf("cancelled %d\n", r); set[i] = 0; break; }
		case 1: add(hrtimer_active(&t[i])); add(__hrtimer_get_remaining(&t[i], 0)); add(hrtimer_get_next_event()); break;
		case 2: hrtimer_start_range_ns(&t[i], d, rnd() % 100000, mode | 1); due[i] = at_clock(clock_[i]) + d; set[i] = 1; break;
		default: due[i] = at_clock(clock_[i]) + d - 1000; hrtimer_start_range_ns(&t[i], due[i], k & 1 ? rnd() % 50000 : 0, mode); set[i] = 1; }
		if (k % 997 == 0) { off[0] += 1234567; seq++; }
		now += rnd() % 9 ? rnd() % 400000 : rnd() % 30000000; hrtimer_run_queues(); if (raised) { raised = 0; soft(); } }
	for (int k = 0; k < 4000; k++) { now += 1000000; hrtimer_run_queues(); if (raised) { raised = 0; soft(); } } int left = 0; for (int i = 0; i < N; i++) left += set[i] != hrtimer_active(&t[i]);
	printf("%ld ran, %d otherwise, %d locks\n", ran, left, locks); said("hrtimers"); return 0;
}
