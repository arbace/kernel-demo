/* bare. Our own writing: the kernel's clocks over two counters of our own, one of 56 bits and one of 32 that comes round every three minutes: the time goes by in uneven steps, the
 * accumulation comes late or not at all for a while, the frequency is steered, the day's time is set, the counter changed, the system put to sleep. No clock but the day's goes
 * back, none is far from the time that went by. */
#include "bare.h"
struct ts { long s, ns; }; struct src { u64 (*read)(struct src *); u64 mask; u32 mult, shift; u64 idle; u32 maxadj; u64 max_cycles, max_raw; const char *name; void *l[2]; u32 khz; int rating, id, vdso; ul flags; void *base; u64 (*snap)(struct src *, void *); int (*enable)(struct src *); void (*disable)(struct src *), (*suspend)(struct src *), (*resume)(struct src *), (*unstable)(struct src *), (*stable)(struct src *); void *owner; };
void timekeeping_init(void), update_wall_time(void), do_timer(ul), timekeeping_inject_sleeptime64(const struct ts *), ktime_get_ts64(struct ts *), ktime_get_real_ts64(struct ts *), ktime_get_raw_ts64(struct ts *), ktime_get_coarse_ts64(struct ts *), ktime_get_coarse_real_ts64(struct ts *), getboottime64(struct ts *), timekeeping_resume(void);
int do_settimeofday64(const struct ts *), timekeeping_notify(struct src *), timekeeping_suspend(void); long ktime_get(void), ktime_get_raw(void), ktime_get_coarse_with_offset(int), ktime_get_with_offset(int), ktime_mono_to_any(long, int), ktime_get_real_seconds(void), ktime_get_seconds(void), ktime_get_update_offsets_now(u32 *, long *, long *, long *);
u32 ktime_get_resolution_ns(void); u64 timekeeping_max_deferment(void), ktime_get_mono_fast_ns(void), ktime_get_boot_fast_ns(void), ktime_get_tai_fast_ns(void), ktime_get_real_fast_ns(void), ktime_get_raw_fast_ns(void);
#define S 1000000000l
static u64 now = 12345; static u64 read_a(struct src *c) { return now / 16 & c->mask; } static u64 read_b(struct src *c) { return now * 3 / 125 & c->mask; }
static int on; static int enable(struct src *c) { on++; return 0; } static void disable(struct src *c) { on--; }
static struct src a = { .read = read_a, .mask = (1ul << 56) - 1, .mult = 16 << 24, .shift = 24, .idle = 200 * S, .maxadj = (16 << 24) / 9, .max_cycles = 1ul << 35, .max_raw = 1ul << 55, .name = "a", .rating = 100, .flags = 0x21, .enable = enable, .disable = disable }, b = { .read = read_b, .mask = 0xffffffff, .mult = 699050667, .shift = 24, .idle = 60 * S, .maxadj = 699050667 / 9, .max_cycles = 0xffffffff, .max_raw = 0x7fffffff, .name = "b", .rating = 200, .flags = 0x21, .enable = enable, .disable = disable };
struct src *clocksource_default_clock(void) { return &a; } ul jiffies_64, timekeeping_mg_floor_swaps; struct { int w, d; } sys_tz; bool try_module_get(void *m) { return 1; } void module_put(void *m) {} bool capable(int c) { return 1; }
void clockevents_resume(void) {} void clockevents_suspend(void) {} void clocksource_resume(void) {} void clocksource_suspend(void) {} void clocksource_start_suspend_timing(struct src *c, u64 n) {} u64 clocksource_stop_suspend_timing(struct src *c, u64 n) { return 0; } void register_syscore(void *s) {} void tick_clock_notify(void) {} void tick_resume(void) {} void tick_suspend(void) {} void timerfd_resume(void) {} void tk_debug_account_sleep_time(const void *t) {} void touch_softlockup_watchdog(void) {} void __audit_tk_injoffset(struct ts t) {}
static long steer; void calc_global_load(void) {} void add_device_randomness(const void *p, ul n) {} u64 ntp_tick_length(unsigned id) { return (1000000ul << 32) + steer; } long ntp_get_skew_delta(unsigned id) { return 0; } long ntp_drain_skew(unsigned id, long n, unsigned s) { return n; } void ntp_clear(unsigned id, long n) { add(n); } void ntp_init(void) {} int second_overflow(unsigned id, long s) { add(s); return 0; } long ntp_get_next_leap(unsigned id) { return 0x7fffffffffffffff; } void ntp_notify_cmos_timer(bool o) {}
void set_normalized_timespec64(struct ts *t, long s, long ns) { while (ns >= S) ns -= S, s++; while (ns < 0) ns += S, s--; t->s = s; t->ns = ns; } struct ts ns_to_timespec64(long n) { struct ts t = { n / S, n % S }; if (t.ns < 0) t.ns += S, t.s--; return t; }
int stop_machine(int (*f)(void *), void *d, const void *c) { return f(d); } static int set_; void clock_was_set(unsigned n) { add(n); set_++; } void clock_was_set_delayed(void) { set_++; } static int shown; void update_vsyscall(void *t) { shown++; } int raw_notifier_call_chain(void *h, ul v, void *d) { add(v); return 0; }
static struct ts day = { 1700000000, 5 }; void read_persistent_clock64(struct ts *t) { *t = day; } void read_persistent_wall_and_boot_offset(struct ts *w, struct ts *o) { *w = day; *o = ns_to_timespec64(now); } u64 sched_clock(void) { return now; }
static void look(struct ts *t, void (*f)(struct ts *)) { f(t); if (t->ns < 0 || t->ns >= S) printf("%ld ns of a second\n", t->ns); add(t->s); add(t->ns); }
int main(void)
{
	timekeeping_init(); long last = 0, raw = 0, boot = 0, coarse = 0, slept = 0, from = ktime_get() - (long)now; struct ts t; u32 seq = 0; long off[3]; struct src *cur = &a; u64 upd = now;
	for (int k = 0; k < 60000; k++) {
		now += rnd() % 7 ? rnd() % 1500000 : rnd() % 40000000; if (rnd() % 3000 == 0) now += rnd() % (20 * S); 
		if (rnd() % 4 || now - upd > 30 * S) { do_timer(1); update_wall_time(); upd = now; }
		long m = ktime_get(), r = ktime_get_raw(), o = ktime_get_with_offset(1), c = ktime_get_coarse_with_offset(1); add(m); add(r); add(o); add(c);
		if (m < last || r < raw || o < boot || c < coarse || c > o) printf("back at %d: %ld %ld %ld %ld\n", k, m - last, r - raw, o - boot, c - coarse); last = m; raw = r; boot = o; coarse = c;
		long far = m - (long)now - from; if (far < 0) far = -far; if (far > (long)(now / 200) + 1000) { printf("%ld ns away at %d\n", far, k); return 1; }
		if (o - m != slept && k > 9) { if (o - m < slept) printf("asleep %ld, not %ld\n", o - m, slept); slept = o - m; }
		add(ktime_get_mono_fast_ns()); add(ktime_get_boot_fast_ns()); add(ktime_get_tai_fast_ns()); add(ktime_get_real_fast_ns()); add(ktime_get_raw_fast_ns());
		look(&t, ktime_get_ts64); if (t.s * S + t.ns != m) printf("two clocks at %d\n", k); look(&t, ktime_get_real_ts64); if (t.s * S + t.ns != ktime_mono_to_any(m, 0)) printf("two days at %d\n", k); look(&t, ktime_get_raw_ts64); look(&t, ktime_get_coarse_ts64); look(&t, ktime_get_coarse_real_ts64); look(&t, getboottime64);
		add(ktime_get_real_seconds()); add(ktime_get_seconds()); add(ktime_get_update_offsets_now(&seq, off, off + 1, off + 2)); add(off[0] + off[1] * 3 + off[2] * 5 + seq);
		switch (rnd() % 4000) {
		case 0 ... 9: steer = (long)(rnd() % 4000000000000ul) - 2000000000000l; break;
		case 10 ... 12: t = (struct ts) { rnd() % 3000000000ul, rnd() % S }; add(do_settimeofday64(&t)); break;
		case 13 ... 15: cur = cur == &a ? &b : &a; update_wall_time(); add(timekeeping_notify(cur)); add(ktime_get_resolution_ns()); add(timekeeping_max_deferment()); upd = now; break;
		case 16: { update_wall_time(); add(timekeeping_suspend()); long n = 1 + rnd() % 5000; day.s += n; timekeeping_resume(); upd = now; break; }
		case 17: t = (struct ts) { rnd() % 100, 0 }; timekeeping_inject_sleeptime64(&t); }
	}
	printf("%ld s, %ld asleep, %d set, %d shown, %d on, %d locks, jiffies %lu\n", last / S, slept / S, set_, shown, on, locks, jiffies_64); said("clocks"); return 0;
}
