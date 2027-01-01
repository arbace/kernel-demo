/* bare. Our own writing: lines of interrupts behind a controller of our own that notes what it is asked; levels, edges and the ones that end by a word, one arriving while the
 * line's handler still runs, lines stopped and started between. What the controller masks and what the line's state says stay the same thing, and no handler runs on a stopped line. */
#include "bare.h"
struct desc { u32 state; u8 c0[44]; u32 mask, irq; ul hw; void *common; void *chip; u8 c1[24]; void *kstat; void (*flow)(struct desc *); void *action; u32 settings, inner, depth, wake; u8 c2[32]; u32 lock; u8 c3[68]; ul oneshot; int active; u8 c4[252]; }; _Static_assert(sizeof(struct desc) == 512, ""); _Static_assert(__builtin_offsetof(struct desc, active) == 256 && __builtin_offsetof(struct desc, chip) == 72 && __builtin_offsetof(struct desc, lock) == 176, "");
void handle_level_irq(struct desc *), handle_edge_irq(struct desc *), handle_fasteoi_irq(struct desc *), handle_simple_irq(struct desc *), handle_percpu_irq(struct desc *), irq_shutdown(struct desc *), irq_disable(struct desc *), mask_irq(struct desc *), unmask_irq(struct desc *), unmask_threaded_irq(struct desc *), irq_modify_status(unsigned, ul, ul); int irq_startup(struct desc *, bool, bool), irq_activate_and_startup(struct desc *, bool), irq_set_chip(unsigned, void *), irq_set_handler_data(unsigned, void *), irq_set_chip_data(unsigned, void *); void __irq_set_handler(unsigned, void (*)(struct desc *), int, const char *);
#define N 12
static struct desc d[N]; static bool masked[N]; static int noted[8], running[N]; static u32 counts[N]; static ul action[N][16];
#define NOTE(name, k, more) static void name(void *data) { struct desc *x = (struct desc *)((u8 *)data - 48); int i = x - d; add(k * 100 + i); noted[k]++; more; }
NOTE(ack, 1, ) NOTE(mask, 2, masked[i] = 1) NOTE(unmask, 3, masked[i] = 0) NOTE(eoi, 4, ) NOTE(mask_ack, 5, masked[i] = 1) NOTE(enable, 6, masked[i] = 0) NOTE(disable, 7, masked[i] = 1) static u32 startup(void *data) { enable(data); return 0; }
static void *chips[3][35] = { { [0] = "level", [5] = ack, [6] = mask, [8] = unmask, [9] = eoi }, { [0] = "both", [5] = ack, [6] = mask, [7] = mask_ack, [8] = unmask, [9] = eoi, [3] = enable, [4] = disable }, { [0] = "starts", [1] = startup, [5] = ack, [6] = mask, [8] = unmask, [9] = eoi } };
struct desc *irq_to_desc(unsigned i) { return i < N ? &d[i] : 0; } struct desc *__irq_get_desc_lock(unsigned i, ul *f, bool bus, unsigned c) { if (i >= N) return 0; locks++; *f = 5; return &d[i]; } void __irq_put_desc_unlock(struct desc *x, ul f, bool bus) { if (f != 5) printf("other flags\n"); locks--; }
int irq_poll_cpu; u32 kstat[64]; ul __cpu_online_mask[8] = { 1 }; unsigned nr_cpu_ids = 1; u8 no_irq_chip[280]; int irq_setup_affinity(void *x) { return 0; } bool irq_pm_handle_wakeup(void *x) { return 0; } int check_irq_resend(struct desc *x, bool in) { add(77); x->inner &= ~0x200; return 0; } void clear_irq_resend(void *x) {} void handle_bad_irq(void *x) { printf("a bad one\n"); }
int __irq_set_trigger(struct desc *x, ul f) { add(f); return 0; } void irq_proc_update_chip(const void *a, void *b) {} void irq_proc_update_valid(void *x) {} void wake_threads_waitq(void *x) {} int irq_domain_activate_irq(void *x, bool r) { return 0; } void irq_domain_deactivate_irq(void *x) {} void __warn_printk(const char *f, ...) { printf("warned: %s", f); } int irq_do_set_affinity(void *a, void *b, bool f) { return 0; } void note_interrupt(void *x, int r) {} void add_interrupt_randomness(int i) {}
ul _find_first_bit(const ul *a, ul n) { return 0; } bool __bitmap_intersects(const ul *a, const ul *b, unsigned n) { return 1; }
/* a line's handler, as handle.c calls it: the lock let go, the same line perhaps asking again */
int handle_irq_event(struct desc *x) { int i = x - d; x->inner &= ~0x200; if (running[i]) printf("line %d runs twice at once\n", i); if (x->state & 1 << 16) printf("line %d runs, stopped\n", i); x->state |= 1 << 18; running[i] = 1; locks--; add(i); if (rnd() % 3 == 0) x->flow(x); if (rnd() % 9 == 0) { locks++; irq_disable(x); locks--; } if (rnd() % 11 == 0) x->oneshot = 1; locks++; running[i] = 0; x->state &= ~(1 << 18); return 1; }
int handle_irq_event_percpu(struct desc *x) { add(x - d); return 1; } int __handle_irq_event_percpu(struct desc *x) { add(x - d); return 1; }
int main(void)
{
	static void (*const flows[])(struct desc *) = { handle_level_irq, handle_edge_irq, handle_fasteoi_irq, handle_simple_irq }; int runs = 0;
	for (int i = 0; i < N; i++) { struct desc *x = &d[i]; x->irq = i; x->common = x; x->kstat = &counts[i]; x->depth = 1; x->state = 1 << 16 | 1 << 17; masked[i] = 1; add(irq_set_chip(i, chips[i % 3])); __irq_set_handler(i, flows[i % 4], 0, "line"); add(irq_set_handler_data(i, x)); add(irq_set_chip_data(i, x)); if (x->flow != flows[i % 4] || x->chip != chips[i % 3]) printf("line %d has another flow\n", i); x->action = action[i]; }
	for (int k = 0; k < 40000; k++) {
		int i = rnd() % N; struct desc *x = &d[i]; bool stopped = x->state >> 16 & 1;
		switch (rnd() % 10) {
		case 0: locks++; if (!stopped) irq_disable(x); x->depth = 1; locks--; break;
		case 1: case 2: locks++; if (stopped) { x->depth = 1; add(rnd() & 1 ? irq_startup(x, 1, 1) : irq_activate_and_startup(x, 0)); if (x->depth || x->state >> 16 & 1 || masked[i]) printf("line %d starts and doesn't\n", i); } locks--; break;
		case 3: if (rnd() % 20 == 0) { locks++; irq_shutdown(x); if (!masked[i] || !(x->state >> 16 & 1)) printf("line %d shut and open\n", i); locks--; } else if (rnd() % 20 == 0) handle_percpu_irq(x); break;
		case 4: if (rnd() & 1) { x->inner ^= 0x20; x->oneshot = 0; } else irq_modify_status(i, 1 << 9, (rnd() & 1) << 9); break;
		case 5: locks++; if (x->oneshot) { x->oneshot = 0; if (!stopped && x->state >> 17 & 1) unmask_threaded_irq(x); } locks--; break;
		default: if (masked[i] && i % 4 != 3) { add(5); break; } runs++; x->flow(x); }
		if (i % 4 != 3 && (x->state >> 17 & 1) != masked[i]) { printf("line %d: masked %d, its state %x after %d\n", i, masked[i], x->state, k); return 1; }
		add(x->state); add(x->inner); add(x->depth); add(counts[i]); if (locks) { printf("%d locks after %d\n", locks, k); return 1; }
	}
	printf("%d came; asked:", runs); for (int k = 1; k < 8; k++) printf(" %d", noted[k]); printf("\n"); said("lines"); return 0;
}
