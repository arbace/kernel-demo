/* bare. Our own writing: devices of the clock's events: a frequency made a factor and a shift, states, an event asked for soon, late, already past, and by force. */
#include "bare.h"
struct dev { void (*handler)(struct dev *); int (*next)(ul, struct dev *); int (*next_ktime)(long, struct dev *); void (*coupled)(u64, struct dev *); long next_event; u64 max_ns, min_ns; u32 mult, shift; int state; unsigned features; int cs; unsigned forced; ul retries;
	int (*periodic)(struct dev *), (*oneshot)(struct dev *), (*stopped)(struct dev *), (*shutdown)(struct dev *), (*resume)(struct dev *); void (*broadcast)(const void *), (*suspend)(struct dev *), (*wake)(struct dev *); ul min_ticks, max_ticks; const char *name; int rating, irq, bound; const void *mask; void *list[2]; void *owner; } __attribute__((aligned(64)));
void clockevents_config_and_register(struct dev *, u32, ul, ul), clockevents_switch_state(struct dev *, int), clockevents_shutdown(struct dev *), clockevents_handle_noop(struct dev *), clockevents_exchange_device(struct dev *, struct dev *);
int clockevents_program_event(struct dev *, long, bool), clockevents_update_freq(struct dev *, u32), __clockevents_update_freq(struct dev *, u32), clockevents_tick_resume(struct dev *); u64 clockevent_delta2ns(ul, struct dev *);
unsigned nr_cpu_ids = 1, __num_possible_cpus = 1; ul __cpu_possible_mask[8] = { 1 }, cpu_bit_bitmap[65][8], __per_cpu_offset[512]; static long now; static int fails; long ktime_get(void) { return now += 3; }
void clocks_calc_mult_shift(u32 *m, u32 *s, u32 from, u32 to, u32 secs) { int k = 32; ul v; do { v = (((ul)to << k) + from / 2) / from; } while ((v >> 32 || (ul)secs * from >> (32 + 24 - (k > 24 ? 24 : k))) && --k > 0); *m = v; *s = k; }
void __warn_printk(const char *f, ...) { printf("warned: %s", f); }
bool try_module_get(void *m) { return 1; } void module_put(void *m) { add(9); }
void tick_check_new_device(struct dev *d) { printf("new: %s, factor %u, shift %u, %llu to %llu\n", d->name, d->mult, d->shift, d->min_ns, d->max_ns); } int tick_broadcast_update_freq(struct dev *d, u32 f) { return -19; }
#define SAY(n) static int n(struct dev *d) { printf("%s ", #n); return 0; }
SAY(periodic) SAY(oneshot) SAY(stopped) SAY(off) SAY(resumed) static int next(ul ticks, struct dev *d) { add(ticks); if (fails) { fails--; return -62; } return 0; } static int next_at(long t, struct dev *d) { add(t); return 0; } static void ring(struct dev *d) { add(1); }
int main(void)
{
	static struct dev d[5]; u32 freq[] = { 62500000, 1000000, 24000000, 999, 1000000000 };
	for (int i = 0; i < 5; i++) {
		struct dev *e = &d[i]; e->name = (const char *[]) { "a", "b", "c", "d", "e" }[i]; e->features = i == 3 ? 1 : 3; e->handler = ring; e->next = next; e->next_ktime = next_at; e->shutdown = off; e->periodic = periodic; e->oneshot = oneshot; e->stopped = i & 1 ? stopped : 0; e->resume = resumed; e->mask = __cpu_possible_mask; e->rating = 100 * i;
		e->state = 0; clockevents_config_and_register(e, freq[i], 0xf + i, i & 1 ? 0x7ffffffful : 0xfffffffffffffful);
		for (int s = 1; s < 5; s++) { if ((s == 3 || s == 4) && !(e->features & 2)) continue; if (s == 4) clockevents_switch_state(e, 3); clockevents_switch_state(e, s); printf("state %d\n", e->state); }
		for (int k = 0; k < 40; k++) add(clockevent_delta2ns(some(k) >> (k % 3 * 8), e));
		if (e->features & 2) { clockevents_switch_state(e, 3);
			for (int k = 0; k < 300; k++) { long at = now + (long)(rnd() % 5 ? rnd() % 1000000 : rnd() >> (rnd() % 40 + 2)) - (rnd() % 7 ? 0 : 5000); fails = rnd() % 6 ? 0 : rnd() % 4; int r = clockevents_program_event(e, at, rnd() & 1); add(r); add(e->next_event); add(e->retries); add(e->min_ns); add(e->forced); fails = 0; if (k % 100 == 50) { add(clockevents_update_freq(e, freq[(i + k) % 5])); add(e->mult); add(e->shift); } } }
		add(clockevents_tick_resume(e)); clockevents_shutdown(e); printf("then %d, next %lx\n", e->state, e->next_event); }
	clockevents_exchange_device(&d[0], &d[1]); clockevents_handle_noop(&d[1]); printf("%d %d %d locks\n", d[0].state, d[1].state, locks); said("events"); return 0;
}
