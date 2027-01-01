/* bare. Our own writing: timers set, moved, brought forward and deleted while the time goes by; none runs before its time, each once for a setting. */
#include "bare.h"
struct timer { struct timer *next, **pprev; ul expires; void (*f)(struct timer *); u32 flags; }; void timer_init_key(struct timer *, void (*)(struct timer *), unsigned, const char *, void *), add_timer(struct timer *), add_timer_on(struct timer *, int), add_timer_local(struct timer *), timers_init(void);
int mod_timer(struct timer *, ul), mod_timer_pending(struct timer *, ul), timer_reduce(struct timer *, ul), timer_delete(struct timer *), timer_shutdown(struct timer *); ul round_jiffies(ul), round_jiffies_relative(ul), round_jiffies_up(ul);
_Alignas(64) ul jiffies = 4294892296ul; unsigned nr_cpu_ids = 1; ul __cpu_online_mask[8] = { 1 }, __cpu_possible_mask[8] = { 1 }, __per_cpu_offset[512]; bool tick_nohz_full_running; ul tick_nohz_full_mask[8];
static void (*run)(void); void open_softirq(int n, void (*f)(void)) { if (!run) run = f; } static bool raised; void __raise_softirq_irqoff(unsigned n) { raised = 1; } void wake_up_nohz_cpu(int c) {} ul _find_next_bit(const ul *a, ul n, ul i) { for (; i < n; i++) if (a[i / 64] >> (i % 64) & 1) return i; return n; }
void posix_cputimers_init_work(void) {} void __warn_printk(const char *f, ...) { printf("warned: %s", f); } bool tick_nohz_is_active(void) { return 0; } bool tmigr_requires_handle_remote(void) { return 0; } void *register_sysctl_sz(const char *p, void *t, ul n) { return t; }
#define N 300
static struct timer t[N]; static ul due[N]; static bool set[N]; static long ran; static int again;
static void fired(struct timer *x) { ul i = x - t; ran++; add(i); add(jiffies); if (!set[i]) printf("timer %lu runs unasked\n", i); if ((long)(jiffies - due[i]) < 0) printf("timer %lu runs %ld before its time\n", i, due[i] - jiffies); add(jiffies - due[i]); set[i] = 0; if (again && rnd() % 4 == 0) { set[i] = 1; due[i] = jiffies + rnd() % 300; mod_timer(x, due[i]); } }
static ul off(void) { switch (rnd() % 5) { case 0: return rnd() % 4; case 1: return rnd() % 64; case 2: return rnd() % 5000; case 3: return rnd() % 200000; default: return rnd() % 600; } }
int main(void)
{
	timers_init(); if (!run) { printf("no softirq\n"); return 1; }
	for (int i = 0; i < N; i++) timer_init_key(&t[i], fired, i % 7 == 0 ? 0x80000 : i % 11 == 0 ? 0x100000 : 0, "t", 0); again = 1;
	for (int k = 0; k < 20000; k++) {
		int i = rnd() % N, r = 0; ul at = jiffies + off();
		switch (rnd() % 8) {
		case 0: r = timer_delete(&t[i]); if (r != set[i]) printf("deleted %d\n", r); set[i] = 0; break;
		case 1: if (!set[i]) { t[i].expires = at; due[i] = at; set[i] = 1; if (k & 1) add_timer(&t[i]); else add_timer_on(&t[i], 0); } break;
		case 2: r = mod_timer_pending(&t[i], at); if (set[i]) due[i] = at; break;
		case 3: r = timer_reduce(&t[i], at); if (!set[i] || (long)(at - due[i]) < 0) due[i] = at; set[i] = 1; break;
		case 4: add(round_jiffies(at)); add(round_jiffies_relative(at & 0xffff)); add(round_jiffies_up(at)); break;
		default: r = mod_timer(&t[i], at); if (r != set[i]) printf("moved %d\n", r); due[i] = at; set[i] = 1; }
		add(r); ul n = rnd() % 50 == 0 ? rnd() % 9000 : rnd() % 3; while (n--) { jiffies++; if (rnd() % 8) run(); } run(); }
	again = 0; for (int k = 0; k < 400000; k++) { jiffies++; run(); } int left = 0; for (int i = 0; i < N; i++) { left += set[i]; add(timer_shutdown(&t[i])); add(mod_timer(&t[i], jiffies + 5)); }
	printf("%ld ran, %d left, %d locks\n", ran, left, locks); said("timers"); return 0;
}
