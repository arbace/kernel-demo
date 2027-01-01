/* bare. Our own writing: what a line of interrupts has to run, one to four handlers that share it: each called once, in its order, with its own word; the ones that ask for their
 * thread get it woken once until it has run; the line says it is being served while its lock is let go, and no longer. */
#include "bare.h"
struct act { int (*f)(int, void *); void *dev, *percpu; struct act *next; int (*thread_fn)(int, void *); void *thread, *second; unsigned irq, flags; ul tflags, tmask; const char *name; u8 more[40]; }; _Static_assert(sizeof(struct act) == 128 && __builtin_offsetof(struct act, tmask) == 72, "");
struct desc { u32 state; u8 c0[44]; u32 mask, irq; ul hw; void *common; void *chip; u8 c1[24]; void *kstat; void (*flow)(struct desc *); struct act *action; u32 settings, inner, depth, wake; u8 c2[32]; u32 lock; u8 c3[68]; ul oneshot; int active; u8 c4[252]; }; _Static_assert(sizeof(struct desc) == 512, "");
int handle_irq_event(struct desc *), handle_irq_event_percpu(struct desc *), __handle_irq_event_percpu(struct desc *), no_action(int, void *); void __irq_wake_thread(struct desc *, struct act *), handle_bad_irq(struct desc *);
static struct desc d[4]; static struct act a[4][4]; static int calls, woken, noted, next_; static ul mix; u32 kstat[64]; ul irq_err_count; ul __cpu_online_mask[8] = { 1 };
int wake_up_state(void *t, unsigned s) { woken++; add(t == 0); add(s); return 1; } void note_interrupt(struct desc *x, int r) { noted++; add(r); } void add_interrupt_randomness(int i) { mix += i; } void __warn_printk(const char *f, ...) { printf("warned: %s", f); } u64 sched_clock(void) { return calls; } int ___ratelimit(void *r, const char *f) { return 0; }
static int serve(int irq, void *w) { struct act *x = w; int i = x - a[0]; if (i / 4 != irq || i % 4 != next_++) printf("handler %d of line %d in the place of %d\n", i, irq, next_ - 1); if (locks) printf("the lock is held\n"); if (!(d[irq].state & 1 << 18)) printf("line %d not in service\n", irq); calls++; add(i); int r = rnd() % 3; if (r == 2 && !x->thread_fn) r = 1; add(r); return r; }
static int thread(int i, void *w) { return 1; }
int main(void)
{
	for (int i = 0; i < 4; i++) { d[i].irq = i; d[i].common = &d[i]; d[i].action = a[i]; for (int j = 0; j <= i; j++) a[i][j] = (struct act) { .f = serve, .dev = &a[i][j], .next = j < i ? &a[i][j + 1] : 0, .thread_fn = j & 1 ? thread : 0, .thread = task(j + 1), .irq = i, .tmask = 1ul << j, .name = "a" }; }
	for (int k = 0; k < 20000; k++) {
		int i = rnd() % 4, was = calls; struct desc *x = &d[i]; next_ = 0; x->inner |= 0x200; locks++; if (rnd() % 50 == 0) x->settings ^= 1 << 17; int r = handle_irq_event(x); add(r); add(x->state); add(x->inner); add(x->oneshot); add(x->active);
		if (calls - was != i + 1 || !locks || x->state & 1 << 18 || x->inner & 0x200) printf("line %d: %d of %d called, state %x\n", i, calls - was, i + 1, x->state); locks--;
		for (int j = 0; j <= i; j++) { if (!!(a[i][j].tflags & 1) != !!(x->oneshot >> j & 1)) printf("the thread of %d %d\n", i, j); if (a[i][j].tflags & 1 && rnd() & 1) { a[i][j].tflags &= ~1ul; x->oneshot &= ~a[i][j].tmask; x->active--; } }
	}
	if (no_action(3, 0)) printf("no action acts\n"); int left = d[0].active + d[1].active + d[2].active + d[3].active; printf("%d called, %d woken, %d noted, %d threads still to run\n", calls, woken, noted, left); add(mix); said("handlers"); return 0;
}
