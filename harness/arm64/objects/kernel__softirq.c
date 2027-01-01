/* bare. Our own writing: interrupts that nest, soft interrupts asked in them, in tasks and in each other, sections that hold them back, tasklets that ask for themselves again, are
 * held or are taken away. Each runs after an asking and no more often than asked, none inside another, in an interrupt or in a section that holds it back; the count of who may be disturbed ends as it began. */
#include "bare.h"
struct tl { struct tl *next; ul state; int count; bool cb; void *f; ul data; }; extern ul irq_stat[];
void irq_enter(void), irq_exit(void), irq_enter_rcu(void), irq_exit_rcu(void), open_softirq(int, void (*)(void)), raise_softirq(unsigned), raise_softirq_irqoff(unsigned), softirq_init(void), __local_bh_enable_ip(ul, unsigned), _local_bh_enable(void), tasklet_init(struct tl *, void (*)(ul), ul), tasklet_setup(struct tl *, void (*)(struct tl *)), __tasklet_schedule(struct tl *), __tasklet_hi_schedule(struct tl *), tasklet_kill(struct tl *), __do_softirq(void); int early_irq_init(void); extern const char *const softirq_to_name[];
ul jiffies, __per_cpu_offset[512], kstat[64], __cpu_online_mask[8] = { 1 }, __cpu_possible_mask[8] = { 1 }, tick_nohz_full_mask[8]; unsigned nr_cpu_ids = 1; bool tick_nohz_full_running; int sched_core_idle_cpu(int c) { return 0; }
void do_softirq_own_stack(void) { __do_softirq(); } void rcu_softirq_qs(void) {} void tick_irq_enter(void) { add(1); } void tick_nohz_irq_exit(void) { add(2); } void ct_irq_enter(void) {} void ct_irq_exit(void) {} void wake_up_bit(ul *w, int b) {} int wake_up_process(void *t) { printf("a task woken\n"); return 0; } void workqueue_softirq_action(bool h) {} void __warn_printk(const char *f, ...) { printf("warned: %s", f); } int dynamic_cond_resched(void) { return 0; }
ul _find_next_bit(const ul *a, ul n, ul i) { for (; i < n; i++) if (a[i / 64] >> i % 64 & 1) return i; return n; } int __cpuhp_setup_state(int s, const char *n, bool i, void *u, void *d, bool m) { return 0; } int smpboot_register_percpu_thread(void *t) { return 0; }
static u32 *count(void) { return (u32 *)task(0) + 2; } static int in_irq, in_soft, held, asked[10], want[10], ran[10]; static void irqs(bool on) { if (on) __asm__ volatile("msr daifclr, #2"); else __asm__ volatile("msr daifset, #2"); }
int out_of_line_wait_on_bit_lock(ul *w, int b, void *a, unsigned m) { while (*w >> b & 1) { irqs(0); irq_enter(); irq_exit(); irqs(1); } *w |= 1ul << b; return 0; } int out_of_line_wait_on_bit(ul *w, int b, void *a, unsigned m) { while (*w >> b & 1) { irqs(0); irq_enter(); irq_exit(); irqs(1); } return 0; }
static void ask(int n) { ul f; __asm__ volatile("mrs %0, daif" : "=r"(f)); irqs(0); want[n] = 1; asked[n]++; if (rnd() & 1) raise_softirq_irqoff(n); else raise_softirq(n); if (!(f & 128)) irqs(1); }
static void on(int n) { if (in_irq || in_soft || held) printf("soft %d runs in %d %d %d\n", n, in_irq, in_soft, held); if (++ran[n] > asked[n]) printf("soft %d unasked\n", n); want[n] = 0; /* (asked again before it runs, it may run twice or once) */ add(n); add(*count()); in_soft++; if (rnd() % 5 == 0) ask(1 + rnd() % 4); jiffies += rnd() % 50 == 0; in_soft--; }
static void s1(void) { on(1); } static void s2(void) { on(2); } static void s3(void) { on(3); } static void s4(void) { on(4); }
#define N 24
static struct tl t[N]; static int due[N], did[N], times[N]; static void tl(int i) { add(100 + i); if (in_irq || held) printf("tasklet %d runs in %d %d\n", i, in_irq, held); if (t[i].count) printf("tasklet %d runs held\n", i); if (!due[i]) printf("tasklet %d unasked\n", i); due[i] = 0; did[i]++; }
static void again(int i) { if (!due[i]) due[i] = 1, times[i]++; if (!(t[i].state & 1)) { t[i].state |= 1; if (i % 3) __tasklet_schedule(&t[i]); else __tasklet_hi_schedule(&t[i]); } } static void old(ul d) { tl(d); if (rnd() % 6 == 0) again(rnd() % N); } static void new(struct tl *x) { tl(x - t); if (rnd() % 6 == 0) again(x - t); }
static void irq(int deep) { bool rcu = rnd() & 1; irqs(0); in_irq++; if (rcu) irq_enter_rcu(); else irq_enter(); add(*count()); if (rnd() % 2) ask(1 + rnd() % 4); if (rnd() % 3 == 0) again(rnd() % N); if (deep < 3 && rnd() % 3 == 0) irq(deep + 1); in_irq--; if (rcu) irq_exit_rcu(); else irq_exit(); if (!in_irq) irqs(1); }
int main(void)
{
	count()[1] = 1; softirq_init(); open_softirq(1, s1); open_softirq(2, s2); open_softirq(3, s3); open_softirq(4, s4); u32 first = *count(); irqs(1);
	for (int i = 0; i < N; i++) if (i & 1) tasklet_init(&t[i], old, i); else tasklet_setup(&t[i], new);
	for (int k = 0; k < 30000; k++) {
		int i = rnd() % N;
		switch (rnd() % 6) {
		case 0: case 1: irq(0); break;
		case 2: { int n = 1 + rnd() % 3; for (int j = 0; j < n; j++) *count() += 0x200, held++; irq(0); if (rnd() & 1) ask(1 + rnd() % 4); for (int j = 0; j < n; j++) { held--; __local_bh_enable_ip(0, 0x200); } break; }
		case 3: again(i); break;
		case 4: if (t[i].count) t[i].count--; else if (rnd() % 9 == 0) t[i].count++; break;
		default: if (!t[i].count && rnd() % 20 == 0) { int c[N]; for (int j = 0; j < N; j++) c[j] = t[j].count, t[j].count = 0; tasklet_kill(&t[i]); if (due[i]) printf("tasklet %d taken away before its run\n", i); for (int j = 0; j < N; j++) t[j].count = c[j]; } }
		if (*count() != first) { printf("the count is %x after %d\n", *count(), k); return 1; }
	}
	for (int i = 0; i < N; i++) t[i].count = 0; for (int k = 0; k < 20; k++) { irqs(0); irq_enter(); irq_exit(); irqs(1); }
	for (int i = 0; i < N; i++) if (did[i] != times[i]) printf("tasklet %d: %d of %d\n", i, did[i], times[i]); for (int i = 1; i < 5; i++) { if (want[i]) printf("soft %d asked and never run\n", i); add(ran[i]); }
	printf("%d %d %d %d ran\n", ran[1], ran[2], ran[3], ran[4]); said("softirqs"); return 0;
}
