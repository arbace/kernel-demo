/* Waiting and being told: fs/eventpoll, fs/eventfd, kernel/futex/core, syscalls, waitwake, requeue, pi, kernel/signal, kernel/fork, kernel/exit, kernel/pid,
 * fs/pidfs, kernel/time/timekeeping, posix-timers, itimer, alarmtimer. */
#include "abi.h"

static u8 buf[8192];
static struct thread th[8];
typedef struct __attribute__((packed)) { u32 bits; u64 data; } ev;
enum { ADD = 1, DEL = 2, MOD = 3, IN = 1, OUT = 4, ERRS = 8, HUPS = 16, ONCE = 1 << 30, EDGE = (int)(1u << 31), ALONE = 1 << 28 };
static i64 ctl(i64 e, int how_, i64 f, u32 bits, u64 data) { ev v = { bits, data }; return sys(epoll_ctl, e, how_, f, &v); }
static i64 ep;
static i64 late_write(i64 f) { u64 one = 1; nap(20); return sys(write, f, &one, 8); }
static i64 waits_ep(i64 lim) { ev v; return sys(epoll_wait, ep, &v, 1, lim); }
void epolls(void)
{
	i32 p[2], q[2];
	ev v[8];
	i64 e2, f, k, n;
	ts_t t = ms(3);
	u64 m, one = 1;
	ep = sys(epoll_create1, 0); e2 = sys(epoll_create, 1);
	tell("made; of no size, a flag that isn't", ok(ep), ok(e2), sys(epoll_create, 0), sys(epoll_create1, 1));
	sys(pipe2, p, 0); sys(pipe2, q, 0); f = sys(eventfd2, 0, 0);
	tell("put in: twice, one that isn't, a file, itself; out without in", ctl(ep, ADD, p[0], IN, 1), ctl(ep, ADD, p[0], IN, 1), ctl(ep, ADD, 99, IN, 1), ctl(ep, ADD, file("/tmp/ep", RDWR | CREAT), IN, 1), ctl(ep, ADD, ep, IN, 1), ctl(ep, DEL, q[0], 0, 0));
	tell("changed; one not in; a way that isn't", ctl(ep, MOD, p[0], IN, 7), ctl(ep, MOD, q[0], IN, 7), ctl(ep, 9, p[0], IN, 7));
	tell("nothing: at once, in 3 ms, by a finer clock", sys(epoll_wait, ep, v, 8, 0), sys(epoll_wait, ep, v, 8, 3), sys(epoll_pwait2, ep, v, 8, &t, 0, 8));
	sys(write, p[1], "ab", 2); n = sys(epoll_wait, ep, v, 8, -1); tell("one to read: how many, state, its word; still", n, v[0].bits, v[0].data, sys(epoll_wait, ep, v, 8, 0));
	ctl(ep, MOD, p[0], IN | EDGE, 8); n = sys(epoll_wait, ep, v, 8, 0); k = sys(epoll_wait, ep, v, 8, 0); sys(write, p[1], "c", 1); tell("told once a change: now, again, after one more byte", n, k, sys(epoll_wait, ep, v, 8, 0));
	ctl(ep, MOD, p[0], IN | ONCE, 9); n = sys(epoll_wait, ep, v, 8, 0); k = sys(epoll_wait, ep, v, 8, 0); sys(write, p[1], "d", 1); tell("told once at all: now, again, after a byte, armed anew", n, k, sys(epoll_wait, ep, v, 8, 0), (ctl(ep, MOD, p[0], IN | ONCE, 9), sys(epoll_wait, ep, v, 8, 0)));
	ctl(ep, ADD, q[1], OUT, 21); ctl(ep, ADD, f, IN | OUT, 22); ctl(ep, MOD, p[0], IN, 20); n = sys(epoll_wait, ep, v, 8, 0); tell("three: how many, the sum of their words; two at a time", n, v[0].data + v[1].data + v[2].data, sys(epoll_wait, ep, v, 2, 0), sys(epoll_wait, ep, v, 2, 0));
	ctl(ep, DEL, q[1], 0, 0); ctl(ep, MOD, f, IN, 22); sys(read, p[0], buf, 99);
	start_thread(&th[0], late_write, f); n = sys(epoll_wait, ep, v, 8, 5000); tell("waits for a counter that a thread adds to: how many, its word, over", n, v[0].data, gone(&th[0])); sys(read, f, &m, 8);
	tell("one within another: put in, ready, taken", ctl(e2, ADD, ep, IN, 30), (sys(write, f, &one, 8), sys(epoll_wait, e2, v, 8, 0)), v[0].data, (sys(read, f, &m, 8), sys(epoll_wait, e2, v, 8, 0)));
	tell("  a ring of them; five deep", ctl(ep, ADD, e2, IN, 1), ({ i64 a = e2, b, r = 0; int i; for (i = 0; i < 6 && !r; i++) { b = sys(epoll_create1, 0); r = ctl(b, ADD, a, IN, 1); a = b; } i * 1000 - r; }));
	{ struct { i32 fd; u16 a, b; } z = { (i32)ep, IN, 0 }; tell("  asked from outside", sys(poll, &z, 1, 0), (sys(write, f, &one, 8), sys(poll, &z, 1, 0)), z.b); sys(read, f, &m, 8); }
	{ static char nm[16] = "fdinfo/"; number_in(nm + 7, ep); tell("  told of in /proc", L(read_all(of(sys(getpid), nm)) > 0), times("tfd:")); }
	tell("alone among its waiters: put in, changed", ctl(ep, ADD, q[0], IN | ALONE, 40), ctl(ep, MOD, q[0], IN, 40)); sys(write, q[1], "x", 1); tell("  told", sys(epoll_wait, ep, v, 8, 0), v[0].data);
	sys(close, q[1]); n = sys(epoll_wait, ep, v, 8, 0); tell("closed by the writer: state", n, v[0].bits); sys(close, q[0]); tell("  closed: it is out by itself", sys(epoll_wait, ep, v, 8, 0));
	on(USR1, comes, SIGINFO); came = 0; mask(0, BIT(USR1)); me(USR1); m = 0; tell("a signal let in for its time; came; held", sys(epoll_pwait, ep, v, 8, 1000, &m, 8), came, (me(USR1), nap(1), came)); mask(1, BIT(USR1));
	tell("no room, less than none, an address, no such", sys(epoll_wait, ep, v, 0, 0), sys(epoll_wait, ep, v, -1, 0), (sys(write, f, &one, 8), sys(epoll_wait, ep, 16, 8, 0)), sys(epoll_wait, 1, v, 8, 0)); sys(read, f, &m, 8);
	tell("how it waits while busy: told, set, not so long", ({ struct { u32 us; u16 budget; u8 prefer, pad; } b = { 9, 9, 9, 9 }; sys(ioctl, ep, 0x80088a02, &b); }), ({ struct { u32 us; u16 budget; u8 prefer, pad; } b = { 50, 8, 0, 0 }; sys(ioctl, ep, 0x40088a01, &b); }), sys(ioctl, ep, 0x5555, 0));
	for (k = 0; k < 3; k++) start_thread(&th[k], waits_ep, 2000); nap(20); sys(write, f, &one, 8); tell("three threads wait: all told", ({ i64 a = 0; for (k = 0; k < 3; k++) a += gone(&th[k]) * th[k].result; a; }));
	tell("a counter: read, by one as a semaphore, empty, too much, by hand 8", sys(read, f, &m, 8), m, ({ i64 s1 = sys(eventfd2, 2, 1 | NONBLOCK); sys(read, s1, &m, 8); k = m; sys(read, s1, &m, 8); sys(read, s1, &m, 8); }), k, ({ m = -1; sys(write, f, &m, 8); }), sys(write, f, &m, 4));
	shut(ep); shut(e2);
}

/* ---- futexes. WAITPRIV: of this process alone */
static u32 word __attribute__((aligned(8))), word2, words[4] __attribute__((aligned(16)));
static u32 *shared;
static i64 fwait(i64 v) { ts_t t = ms(5000); return sys(futex, &word, 128, v, &t, 0, 0); }
static i64 fwait_bits(i64 b) { return sys(futex, &word, 9 | 128, 0, 0, 0, b); }
static i64 fwait2(i64 b) { ts_t t; sys(clock_gettime, 1, &t); t.sec += 5; return sys(futex_wait, &word, 0, b, 2 | 128, &t, 1); }
struct waitv { u64 val, at; u32 flags, pad; };
static i64 fwaitv(i64 n) { struct waitv v[4]; int i; for (i = 0; i < n; i++) v[i] = (struct waitv){ 0, (u64)&words[i], 2 | 128, 0 }; return sys(futex_waitv, v, n, 0, 0, 1); }
static i64 fwait_req(i64 x) { (void)x; ts_t t; sys(clock_gettime, 1, &t); t.sec += 5; return sys(futex, &word, 11 | 128, 0, &t, &word2, 0); }
static i64 fown(i64 n) { i64 r = sys(futex, &word, 6 | 128, 0, 0, 0, 0); nap(n); word2 = word; return r * 10 + sys(futex, &word, 7 | 128, 0, 0, 0, 0); }
static int sleepers(i64 n) { return UNTIL(({ i64 j, c = 0; for (j = 0; j < n; j++) { read_all(of(th[j].made, "stat")); c += times(") S ") > 0; } c == n; }), 3000); }
static i64 all_gone(i64 n) { i64 j, c = 0; for (j = 0; j < n; j++) c += gone(&th[j]); return c; }
static i64 sum(i64 n) { i64 j, c = 0; for (j = 0; j < n; j++) c += th[j].result; return c; }
struct list { struct list *next; };
static struct { struct list head; i64 off; struct list *pending; } rob;
static struct { struct list l; u32 w; } held;
static i64 dies_holding(i64 x) { rob.head.next = &held.l; held.l.next = &rob.head; rob.off = (u8 *)&held.w - (u8 *)&held.l; rob.pending = 0; held.w = sys(gettid); x = sys(set_robust_list, &rob, 24); return x; }
void futexes(void)
{
	i64 k, p, r;
	ts_t t = ms(3), at_;
	word = 0;
	tell("another value; none to wake; 3 ms over; a time that isn't; an address; a crooked one; a way that isn't", sys(futex, &word, 128, 5, 0, 0, 0), sys(futex, &word, 129, 1, 0, 0, 0), sys(futex, &word, 128, 0, &t, 0, 0), ({ ts_t b = { 0, -1 }; sys(futex, &word, 128, 0, &b, 0, 0); }), sys(futex, 16, 0, 0, 0, 0, 0), sys(futex, (u8 *)&word + 1, 128, 0, 0, 0, 0), sys(futex, &word, 99, 0, 0, 0, 0));
	sys(clock_gettime, 0, &at_); at_.nsec += 3 * MS; if (at_.nsec > 999999999) at_.nsec -= 1000000000, at_.sec++;
	tell("  to a moment by the real clock, by the other, that has been", sys(futex, &word, 9 | 128 | 256, 0, &at_, 0, -1), (at_.sec = 0, sys(futex, &word, 9 | 128, 0, &at_, 0, -1)), sys(futex, &word, 9 | 128, 0, 0, 0, 0));
	for (k = 0; k < 4; k++) start_thread(&th[k], fwait, 0);
	tell("four wait: one woken, two, the rest", sleepers(4), sys(futex, &word, 129, 1), sys(futex, &word, 129, 2), sys(futex, &word, 129, 99), all_gone(4), sum(4));
	start_thread(&th[0], fwait_bits, 1); start_thread(&th[1], fwait_bits, 2); tell("by bits: of 4, of 2, of 1", sleepers(2), sys(futex, &word, 10 | 128, 9, 0, 0, 4), sys(futex, &word, 10 | 128, 9, 0, 0, 2), sys(futex, &word, 10 | 128, 9, 0, 0, 1), all_gone(2));
	start_thread(&th[0], fwait, 0); start_thread(&th[1], fwait, 0); word2 = 5; k = sleepers(2); tell("woken and reckoned: added, more than four before", k, sys(futex, &word, 5 | 128, 1, 1, &word2, 1u << 28 | 4 << 24 | 3 << 12 | 4), word2, all_gone(1) || 1, (sys(futex, &word, 129, 9), all_gone(2)));
	tell("  set, or, and not, xor, a shift, one that isn't", ({ sys(futex, &word, 133, 0, 0, &word2, 0u << 28 | 6 << 12); (i64)word2; }), ({ sys(futex, &word, 133, 0, 0, &word2, 2u << 28 | 9 << 12); (i64)word2; }), ({ sys(futex, &word, 133, 0, 0, &word2, 3u << 28 | 1 << 12); (i64)word2; }), ({ sys(futex, &word, 133, 0, 0, &word2, 4u << 28 | 3 << 12); (i64)word2; }), ({ sys(futex, &word, 133, 0, 0, &word2, 10u << 28 | 4 << 12); (i64)word2; }), sys(futex, &word, 133, 0, 0, &word2, 7u << 28));
	for (k = 0; k < 3; k++) start_thread(&th[k], fwait, 0); k = sleepers(3); word2 = 0; tell("moved to another word: value changed; one woken, two moved; there, here", k, sys(futex, &word, 4 | 128, 1, 9, &word2, 5), sys(futex, &word, 4 | 128, 1, 9, &word2, 0), sys(futex, &word, 129, 9), sys(futex, &word2, 129, 9), all_gone(3));
	/* the calls of a later make */
	start_thread(&th[0], fwait2, 1); start_thread(&th[1], fwait2, 2); k = sleepers(2); tell("the newer: another value, woken by bits, a size it lacks, no bits", k, sys(futex_wait, &word, 7, -1, 130, 0, 1), sys(futex_wake, &word, 1, 9, 130), sys(futex_wake, &word, 2, 9, 130), all_gone(2), sys(futex_wake, &word, 1, 1, 131), sys(futex_wait, &word, 0, 0, 130, 0, 1));
	{ struct waitv v[2] = { { 0, (u64)&word, 130, 0 }, { 0, (u64)&word2, 130, 0 } }; start_thread(&th[0], fwait2, 1); start_thread(&th[1], fwait2, 1); k = sleepers(2); tell("  moved: one woken, one moved, there", k, sys(futex_requeue, v, 0, 1, 1), sys(futex_wake, &word2, 1, 9, 130), all_gone(2)); }
	memset(words, 0, 16); start_thread(&th[0], fwaitv, 4); k = sleepers(1); tell("for any of four: woken by the third, told which; one that has another value; none; too many", k, sys(futex, &words[2], 129, 1), gone(&th[0]), th[0].result, ({ words[1] = 1; fwaitv(4); }), sys(futex_waitv, 0, 0, 0, 0, 1), sys(futex_waitv, words, 200, 0, 0, 1));
	{ struct waitv v[1] = { { 0, (u64)&words[3], 130, 0 } }; sys(clock_gettime, 1, &at_); at_.nsec += 2 * MS; if (at_.nsec > 999999999) at_.nsec -= 1000000000, at_.sec++; tell("  2 ms over", sys(futex_waitv, v, 1, 0, &at_, 1)); }
	/* between processes, by memory they share and by a file */
	shared = (u32 *)sys(mmap, 0, 4096, 3, 0x21, -1, 0); p = child(({ void c(void) { ts_t l = ms(5000); done(sys(futex, shared, 0, 0, &l, 0, 0) == 0 ? 11 : 12); } c; })); UNTIL((read_all(of(p, "stat")), times(") S ")), 3000); r = sys(futex, shared, 1, 1); s("another process woken: "); num(r); s(", "); how(state(p, 0)); end();
	k = file("/tmp/fu", RDWR | CREAT); sys(ftruncate, k, 4096); shared = (u32 *)sys(mmap, 0, 4096, 3, 1, k, 0); p = child(({ void c(void) { ts_t l = ms(5000); done(sys(futex, shared, 0, 0, &l, 0, 0) == 0 ? 11 : 12); } c; })); UNTIL((read_all(of(p, "stat")), times(") S ")), 3000); r = sys(futex, shared, 1, 1); s("  by a file: "); num(r); s(", "); how(state(p, 0)); end();
	/* a wait cut short, and one that goes on by itself */
	on(CONT, 0, 0); p = child(({ void c(void) { ts_t l = ms(60); done(sys(futex, &word, 128, 0, &l, 0, 0) == -110 ? 11 : 12); } c; })); nap(15); sys(kill, p, STOP); state(p, 2); sys(kill, p, CONT); end_of("stopped in it and going on to its end", state(p, 0));
	/* owned */
	word = 0; tell("owned: taken, its number in it, again, a try, given back, by none", sys(futex, &word, 134, 0, 0, 0, 0), L(word == (u32)sys(gettid)), sys(futex, &word, 134, 0, 0, 0, 0), sys(futex, &word, 136, 0, 0, 0, 0), sys(futex, &word, 135, 0, 0, 0, 0), sys(futex, &word, 135, 0, 0, 0, 0));
	sys(futex, &word, 134, 0, 0, 0, 0); for (k = 0; k < 3; k++) start_thread(&th[k], fown, 3); k = sleepers(3); tell("  three wait for it: marked, given, each had it", k, L(word >> 31), sys(futex, &word, 135, 0, 0, 0, 0), all_gone(3), sum(3), word & 0x3fffffff);
	sys(futex, &word, 134, 0, 0, 0, 0); start_thread(&th[0], ({ i64 c(i64 x) { ts_t l; sys(clock_gettime, 0, &l); l.nsec += 5 * MS; if (l.nsec > 999999999) l.nsec -= 1000000000, l.sec++; return sys(futex, &word, 134, x, &l, 0, 0); } c; }), 0); tell("  5 ms over; an owner that isn't", gone(&th[0]), th[0].result, (sys(futex, &word, 135, 0, 0, 0, 0), word = 99999, sys(futex, &word, 134, 0, 0, 0, 0)));
	word = 0; word2 = 0; sys(futex, &word2, 134, 0, 0, 0, 0); start_thread(&th[0], fwait_req, 0); start_thread(&th[1], fwait_req, 0); k = sleepers(2); r = sys(futex, &word, 12 | 128, 1, 9, &word2, 0); tell("  moved to an owned one: both, given to each", k, r, sys(futex, &word2, 135, 0, 0, 0, 0)); 
	k = UNTIL(!(word2 & 0x3fffffff) || !th[0].id || !th[1].id, 2000); tell("  the first has it", k); { static const i32 zero; (void)zero; }
	done(({ start_thread(&th[2], dies_holding, 0); gone(&th[2]); tell("one that dies holding: its list set, its word", th[2].result, L(held.w >> 30 & 1), L(held.w & 0x3fffffff)); tell("  the list asked, another's, none's, of another size", ({ void *h; u64 n; dies_holding(0); held.w = 0; sys(get_robust_list, 0, &h, &n) * 100 + (h == &rob) * 10 + (n == 24); }), ({ void *h; u64 n; sys(get_robust_list, 1, &h, &n); }), ({ void *h; u64 n; sys(get_robust_list, 99999, &h, &n); }), sys(set_robust_list, &rob, 23));
		tell("a table of its own: how many places, set to 32, told, to 7", L(sys(prctl, 78, 2, 0, 0, 0) >= 0), sys(prctl, 78, 1, 32, 0, 0), sys(prctl, 78, 2, 0, 0, 0), sys(prctl, 78, 1, 7, 0, 0)); word = 0; start_thread(&th[3], fwait, 0); UNTIL((read_all(of(th[3].made, "stat")), times(") S ")), 3000); tell("  woken in it", sys(futex, &word, 129, 1), gone(&th[3])); 0; }));
}

/* ---- signals */
static u8 alt[16384] __attribute__((aligned(16)));
static volatile i64 where_; static volatile int depth, deepest, order[8], nth;
static void on_alt(int sig, info_t *i, void *c) { u64 a[3]; (void)sig; (void)i; (void)c; where_ = (u8 *)__builtin_frame_address(0) >= alt && (u8 *)__builtin_frame_address(0) < alt + sizeof alt; sys(sigaltstack, 0, a); came = (int)(u32)a[1]; }
static void again(int sig, info_t *i, void *c) { (void)i; (void)c; order[nth++ & 7] = sig; if (++depth > deepest) deepest = depth; if (sig == USR1 && nth == 1) me(USR1), me(USR2); depth--; }
static i64 tid_sees(i64 x) { info_t i; came = 0; mask(0, BIT(40)); word = 1; x = take(BIT(40), &i, 3000); return x * 100 + i.value; }
void signals(void)
{
	i64 k, p, r;
	u64 a[3] = { (u64)alt, 0, sizeof alt }, m;
	info_t i;
	i32 st;
	tell("a stack of its own: set, used, told there, too small, a flag, while on none", sys(sigaltstack, a, 0), (on(USR1, on_alt, SIGINFO | ONSTACK), me(USR1), where_), came, (a[2] = 100, sys(sigaltstack, a, 0)), (a[2] = sizeof alt, a[1] = 99, sys(sigaltstack, a, 0)), (a[1] = 2, sys(sigaltstack, a, 0)));
	a[1] = 1u << 31; a[2] = sizeof alt; tell("  one that lets go by itself", sys(sigaltstack, a, 0), (where_ = 9, me(USR1), where_), came);
	on(USR1, again, SIGINFO); on(USR2, again, SIGINFO); nth = 0; me(USR1); tell("sent within a handler: how many, how deep, their order", nth, deepest, order[0], order[1], order[2]);
	on(USR1, again, SIGINFO | NODEFER); nth = deepest = 0; me(USR1); tell("  one that lets itself in: how many, how deep", nth, deepest);
	on(USR1, comes, SIGINFO | RESETHAND); came = 0; me(USR1); { struct act o; sys(rt_sigaction, USR1, 0, &o, 8); tell("once, then as at first", came, L(o.f == 0)); }
	tell("refused: of KILL, of 99, of 0, a set of another size", on(KILL, comes, 0), on(99, comes, 0), on(0, comes, 0), sys(rt_sigaction, USR1, 0, 0, 4));
	on(USR1, comes, SIGINFO); mask(0, BIT(USR1) | BIT(40)); me(USR1); me(USR1); m = 0; tell("held: twice sent, told, came when let in", (sys(rt_sigpending, &m, 8), L(m == BIT(USR1))), (came = 0, mask(1, BIT(USR1)), came), sys(rt_sigpending, &m, 99));
	for (k = 0; k < 3; k++) { memset(&i, 0, sizeof i); i.code = -1; i.value = 70 + k; r = sys(rt_sigqueueinfo, sys(getpid), 40, &i); } tell("queued: three, each with its value, no more", r, (take(BIT(40), &i, 100), i.value), (take(BIT(40), &i, 100), i.value), (take(BIT(40), &i, 100), i.value), i.code, take(BIT(40), &i, 2));
	i.code = 0; tell("  one that says the kernel sent it", sys(rt_sigqueueinfo, 1, 40, &i), (i.code = -1, i.value = 5, sys(rt_tgsigqueueinfo, sys(getpid), sys(gettid), 40, &i)), (take(BIT(40), &i, 100), i.value));
	word = 0; start_thread(&th[0], tid_sees, 0); UNTIL(word, 1000); i.code = -1; i.value = 33; r = sys(rt_tgsigqueueinfo, sys(getpid), th[0].made, 40, &i); tell("  to one thread: sent, over, taken", r, gone(&th[0]), th[0].result);
	mask(0, BIT(USR1)); came = 0; start_thread(&th[0], ({ i64 c(i64 x) { nap(15); return sys(kill, x, USR1); } c; }), sys(getpid)); m = ~BIT(USR1); mask(1, BIT(USR1)); mask(0, BIT(USR1)); tell("waited for by a mask: result, came, held again", ({ m = 0; sys(rt_sigsuspend, &m, 8); }), came, (gone(&th[0]), me(USR1), came)); mask(1, BIT(USR1));
	tell("sent: to none, to a number that isn't, 0 to itself, by tkill, to a thread of another, 99", sys(kill, 99999, 0), sys(kill, 1, 99), sys(kill, sys(getpid), 0), (came = 0, sys(tkill, sys(gettid), USR1), came), sys(tgkill, 1, sys(gettid), 0), sys(tkill, 0, 0));
	/* groups */
	p = child(({ void c(void) { i64 j, n = 0; sys(setpgid, 0, 0); for (j = 0; j < 3; j++) if (!sys(fork)) for (;;) sys(pause); on(TERM, comes, SIGINFO); nap(10); sys(kill, 0, TERM); for (j = 0; j < 3; j++) { i32 w; sys(wait4, -1, &w, 0, 0); n += (w & 127) == TERM; } done(n * 10 + came); } c; })); end_of("a group: three children ended, itself told", state(p, 0));
	p = child(({ void c(void) { for (;;) sys(pause); } c; })); sys(setpgid, p, p); nap(5); r = sys(kill, -p, STOP); s("a group stopped: "); num(r); s(", "); how(state(p, 2)); s("; again: "); num(sys(wait4, p, &st, 3, 0)); s("; on: "); sys(kill, -p, CONT); how(state(p, 8)); s("; ended: "); sys(kill, -p, KILL); how(state(p, 0)); end();
	tell("  no such group", sys(kill, -99999, 0));
	/* what a child tells its parent */
	on(CHLD, comes, SIGINFO); came = 0; p = child(({ void c(void) { done(6); } c; })); UNTIL(came, 1000); tell("a child's end told: signal, code", came_sig, came_code); { info_t w; memset(&w, 0, sizeof w); r = sys(waitid, 1, p, &w, 4 | 0x01000000, 0); tell("  looked at and left; taken", r, w.code, (i64)(i32)w.value, sys(waitid, 1, p, &w, 4, 0), sys(waitid, 1, p, &w, 4, 0)); }
	on(CHLD, comes, SIGINFO | NOCLDWAIT); p = child(({ void c(void) { } c; })); nap(20); tell("  one nobody waits for", sys(wait4, p, &st, 0, 0)); on(CHLD, 0, 0);
	p = child(({ void c(void) { info_t w; mask(0, BIT(TERM)); sys(kill, sys(getpid), STOP); take(BIT(TERM), &w, 3000); done(4); } c; })); { info_t w; r = sys(waitid, 1, p, &w, 2, 0); tell("  stopped, as waitid tells it", r, w.code, (i64)(i32)w.value); sys(kill, p, CONT); r = sys(waitid, 1, p, &w, 8, 0); tell("  going on", r, w.code, (i64)(i32)w.value); sys(kill, p, TERM); end_of("  its end", state(p, 0)); }
	{ static const u8 g[] = { HUP, INT, QUIT, ILL, TRAP, ABRT, BUS, FPE, SEGV, PIPE, ALRM, TERM, XCPU, SYS, 50, CHLD, WINCH, IO, 23, TSTP }; u64 j; s("by default each of them:"); for (j = 0; j < sizeof g; j++) { static int n; n = g[j]; p = child(({ void c(void) { u64 z[2] = { 0, 0 }; sys(setrlimit, 4, z); me(n); done(0); } c; })); r = state(p, 2); put(' '); num(n); put('/'); num(r & 0x7f ? r & 0x7f : r >> 8); if ((r & 0xff) == 0x7f) sys(kill, p, KILL), state(p, 0); } end(); }
	/* a frame that isn't one */
	p = child(({ void c(void) { __asm__ volatile("mov $16, %rsp\n\tmov $15, %eax\n\tsyscall"); } c; })); end_of("a return from no handler", state(p, 0));
	p = child(({ void c(void) { u64 z[3] = { 4096, 0, 8192 }; sys(sigaltstack, z, 0); on(USR1, comes, ONSTACK); me(USR1); } c; })); end_of("a handler's stack that isn't there", state(p, 0));
	tell("restart_syscall by hand", sys(restart_syscall));
	/* as another user */
	p = child(({ void c(void) { sys(setresuid, 1000, 1000, 1000); tell("another user: to process 1, 0 to it, to itself", sys(kill, 1, TERM), sys(kill, 1, 0), sys(kill, sys(getpid), 0)); } c; })); state(p, 0);
	{ u64 lim[2] = { 0, 0 }; p = child(({ void c(void) { info_t q; u64 l[2] = { 2, 2 }; int j; i64 z = 0; sys(setrlimit, 11, l); sys(setresuid, 1000, 1000, 1000); mask(0, BIT(40)); memset(&q, 0, sizeof q); q.code = -1; for (j = 0; j < 5; j++) z += sys(rt_sigqueueinfo, sys(getpid), 40, &q) == 0; tell("  two may be queued: of five", z); } c; })); (void)lim; state(p, 0); }
}

/* ---- processes */
struct clone_args { u64 flags, pidfd, child, parent, sig, stack, size, tls, set, nset, cg; };
static i64 clone3(struct clone_args *a) { return sys(clone3, a, sizeof *a); }
void forks(void)
{
	struct clone_args a = { .sig = CHLD };
	i64 p, r, f;
	i32 fd = -1, par = 0;
	info_t w;
	u64 deep[12] = { 0 };
	p = clone3(&a); if (!p) done(12); end_of("clone3", state(p, 0));
	a.flags = 0x1000 | 0x00100000; a.pidfd = (u64)&fd; a.parent = (u64)&par; p = clone3(&a); if (!p) { nap(40); done(13); }
	tell("  with a descriptor, its number told", ok(fd), L(par == p)); { struct { i32 fd; u16 a, b; } z = { fd, 1, 0 }; tell("  waited for by it: over, state; its end", sys(poll, &z, 1, 0), sys(poll, &z, 1, 3000), z.b, (memset(&w, 0, sizeof w), sys(waitid, 3, fd, &w, 4, 0)), (i64)(i32)w.value, sys(waitid, 3, fd, &w, 4, 0)); }
	{ u64 g[12] = { 1 << 1 | 1 << 3 | 1 }; r = sys(ioctl, fd, 0xc048ff0b, g); tell("  asked of it when it is gone: result, its end", r, r ? 0 : (i64)((i32 *)g)[13]); }
	{ static char nm[16] = "fdinfo/"; number_in(nm + 7, fd); tell("  told of in /proc", L(read_all(of(sys(getpid), nm)) > 0), times("Pid:\t-1")); } shut(fd);
	{ i32 ids[1] = { 4321 }; a = (struct clone_args){ .sig = CHLD, .set = (u64)ids, .nset = 1 }; p = clone3(&a); if (!p) done(1); tell("with a number of its choice: it, again", p, clone3(&a)); state(p, 0); }
	a = (struct clone_args){ .sig = CHLD, .flags = 0x10000 }; r = clone3(&a); a.flags = 0x800; tell("refused: a thread that sends a signal, shared handlers without memory, longer than it knows, shorter, a signal that isn't", r, clone3(&a), (deep[11] = 1, sys(clone3, deep, 96)), sys(clone3, &a, 8), (a.flags = 0, a.sig = 99, clone3(&a)));
	a = (struct clone_args){ .sig = CHLD, .flags = 0x100000000UL }; on(USR1, comes, 0); p = clone3(&a); if (!p) { struct act o; sys(rt_sigaction, USR1, 0, &o, 8); done(o.f == 0 ? 7 : 8); } end_of("  its handlers as at first", state(p, 0));
	/* descriptors of processes */
	p = child(({ void c(void) { i64 g = file("/tmp/handed", RDWR | CREAT); sys(write, g, "handed", 6); sys(dup2, g, 50); on(USR1, comes, SIGINFO); for (;;) { sys(pause); if (came) done(came_code == -1 ? (int)came_value : 9); } } c; })); nap(20);
	f = sys(pidfd_open, p, 0); tell("a process's descriptor; a number that isn't, a flag, one of a thread", ok(f), sys(pidfd_open, 99999, 0), sys(pidfd_open, p, 1), sys(pidfd_open, -1, 0));
	r = sys(pidfd_getfd, f, 50, 0); tell("  its file taken: result, read at the start; one it lacks; a flag", ok(r), sys(pread, r, buf, 9, 0), sys(pidfd_getfd, f, 51, 0), sys(pidfd_getfd, f, 50, 1)); shut(r);
	memset(&w, 0, sizeof w); w.signo = USR1; w.code = -1; w.value = 44; tell("  a signal by it: 0, another's information, its own, a flag that isn't", sys(pidfd_send_signal, f, 0, 0, 0), sys(pidfd_send_signal, f, USR2, &w, 0), sys(pidfd_send_signal, f, USR1, 0, 99), sys(pidfd_send_signal, f, USR1, &w, 0)); end_of("  its end, by the value", state(p, 0));
	tell("  when it is gone; by no such descriptor", sys(pidfd_send_signal, f, 0, 0, 0), sys(pidfd_send_signal, 1, 0, 0, 0)); shut(f);
	/* another's memory */
	{ static u8 mine[9000], his[9000]; struct { void *p; u64 n; } l[2] = { { mine, 5000 }, { mine + 5000, 4000 } }, o[1] = { { his, 9000 } }, b[1] = { { (void *)16, 100 } }; memset(his, 'h', 9000); p = child(({ void c(void) { memset(his, 'c', 9000); for (;;) { nap(2); if (his[4000] == 'w') done(5); } } c; })); nap(20);
	  tell("another's memory: read, its letter, at no address, a flag, no such process", sys(process_vm_readv, p, l, 2, o, 1, 0), mine[8999], sys(process_vm_readv, p, l, 2, b, 1, 0), sys(process_vm_readv, p, l, 2, o, 1, 1), sys(process_vm_readv, 99999, l, 2, o, 1, 0)); mine[4000] = 'w'; r = sys(process_vm_writev, p, l, 1, o, 1, 0); tell("  written", r); end_of("  as it saw", state(p, 0)); }
	/* the rest of what a process is */
	tell("a process's groups: of a child, of a session's first, of another's", ({ p = child(({ void c(void) { sys(setsid); nap(60); } c; })); nap(15); sys(setpgid, p, 0); }), sys(getpgid, p) == p, sys(getsid, p) == p, sys(setpgid, 1, 0), sys(getsid, 99999), sys(setpgid, 0, 99999)); state(p, 0);
	tell("who takes the orphans: set, a grandchild's end comes here", sys(prctl, 36, 1, 0, 0, 0), ({ p = child(({ void c(void) { if (!sys(fork)) { nap(30); done(17); } } c; })); state(p, 0); { i32 z_ = 0; UNTIL(sys(wait4, -1, &z_, 1, 0) > 0, 3000); r = z_ >> 8; } r; })); (void)w;
	{ i64 st = 0; i32 z = 0; p = child(({ void c(void) { done(2); } c; })); st = UNTIL(sys(waitid, 1, p, &w, 4 | 1 | 0x01000000, 0) == 0 && w.signo, 2000); tell("told when the parent ends: set, told", sys(prctl, 1, TERM, 0, 0, 0), ({ sys(prctl, 2, &z, 0, 0, 0); (i64)z; }), st); sys(prctl, 1, 0, 0, 0, 0); state(p, 0); }
	{ u64 l[2] = { 3, 3 }; p = child(({ void c(void) { u64 q[2] = { 1, 1 }; sys(setrlimit, 6, q); sys(setresuid, 2222, 2222, 2222); sys(fork) == 0 ? done(0) : 0; done(-sys(fork)); } c; })); (void)l; end_of("no more processes than one", state(p, 0)); }
	tell("a group ended by one thread's call", ({ p = child(({ void c(void) { static struct thread z; start_thread(&z, ({ i64 q(i64 x) { sys(exit_group, x); return 0; } q; }), 23); for (;;) sys(pause); } c; })); state(p, 0) >> 8; }), ({ p = child(({ void c(void) { static struct thread z; start_thread(&z, ({ i64 q(i64 x) { nap(20); sys(exit_group, x); return 0; } q; }), 24); sys(exit, 9); } c; })); state(p, 0) >> 8; }));
	tell("the most of threads: told, set, as it was; too few", ({ r = read_all("/proc/sys/kernel/threads-max"); L(r > 0); }), L(say("/proc/sys/kernel/threads-max", text) > 0), say("/proc/sys/kernel/threads-max", "0"));
	tell("compared: memory, files, signals of its own with a child's", ({ p = child(({ void c(void) { nap(50); } c; })); L(sys(kcmp, sys(getpid), p, 1, 0, 0) != 0); }), L(sys(kcmp, sys(getpid), p, 2, 0, 0) != 0), sys(kcmp, p, p, 1, 0, 0), sys(kcmp, p, p, 9, 0, 0)); state(p, 0);
	end_of("memory taken back from one that is dying", ({ p = child(({ void c(void) { u8 *m = map(1 << 20, 3); memset(m, 1, 1 << 20); for (;;) sys(pause); } c; })); nap(20); f = sys(pidfd_open, p, 0); r = sys(process_mrelease, f, 0); sys(kill, p, KILL); sys(process_mrelease, f, 0); shut(f); state(p, 0); })); tell("  of one that lives", r);
}

/* ---- the clock set, bent, and what waits by it */
struct timex { u32 modes, p0; i64 offset, freq, maxerr, esterr; i32 status, p1; i64 constant, precision, tolerance; i64 sec, usec, tick, ppsfreq, jitter; i32 shift, p2; i64 stabil, jitcnt, calcnt, errcnt, stbcnt; i32 tai, pad[11]; };
void clocks(void)
{
	static struct timex x;
	i64 tv[2], z[2], r, real, mono, k;
	ts_t t;
	i32 id;
	struct { ts_t every, first; } i = { { 0, 0 }, { 0, 0 } };
	struct { i64 value; i32 sig, how_, tid, pad[11]; } e = { 6, USR1, 0, 0, { 0 } };
	tell("the clock's state asked: its state, its frequency, a tick", L(sys(adjtimex, &x) >= 0), x.freq, x.tick);
	x.modes = 2; x.freq = 65536 * 50; r = sys(adjtimex, &x); x.modes = 0; x.freq = 0; sys(adjtimex, &x); tell("50 parts in a million faster: set, told", L(r >= 0), x.freq);
	x.modes = 2; x.freq = 1L << 40; r = sys(adjtimex, &x); x.modes = 0; sys(adjtimex, &x); tell("  no more than", L(r >= 0), x.freq); x.modes = 2; x.freq = 0; sys(adjtimex, &x);
	x.modes = 0x4000; x.tick = 10100; r = sys(adjtimex, &x); x.tick = 5; x.modes = 0x4000; tell("  a tick longer, one that isn't", L(r >= 0), sys(adjtimex, &x)); x.modes = 0x4000; x.tick = 10000; sys(adjtimex, &x);
	x.modes = 0x10; x.status = 1; sys(adjtimex, &x); x.modes = 1; x.offset = 100; tell("  led by hand: a tenth of a thousandth", L(sys(adjtimex, &x) >= 0)); nap(1100); x.modes = 0; sys(adjtimex, &x); tell("  a second later, still some of it", L(x.offset >= 0 && x.offset < 100)); x.modes = 0x10 | 1; x.status = 0x40; x.offset = 0; sys(adjtimex, &x);
	x.modes = 0x8001; x.offset = 500; tell("  in the old way: half a thousandth", L(sys(adjtimex, &x) >= 0)); x.modes = 0x8001; x.offset = 0; sys(adjtimex, &x); x.modes = 0x80; x.constant = 37; r = sys(adjtimex, &x); x.modes = 0; sys(adjtimex, &x); tell("  the atomic clock's seconds", L(r >= 0), x.tai, L((ns_of(11) - ns_of(0) + 500 * MS) / (1000 * MS)));
	real = ns_of(0); x.modes = 0x100 | 0x2000; x.sec = 5; x.usec = 0; r = sys(adjtimex, &x); tell("moved by 5 s: result, moved", L(r >= 0), L(ns_of(0) - real >= 5000 * MS)); x.modes = 0x100; x.sec = -5; x.usec = 0; sys(adjtimex, &x); x.sec = 0; x.usec = 2000000; x.modes = 0x100; tell("  one that isn't", sys(adjtimex, &x));
	tell("  another clock bent", (x.modes = 0, sys(clock_adjtime, 0, &x) >= 0), sys(clock_adjtime, 1, &x), sys(clock_adjtime, 99, &x));
	tell("set by its two calls: a day of 2030; before the start; zones", ({ mono = ns_of(1); real = ns_of(0); tv[0] = 1900000000; tv[1] = 0; r = sys(settimeofday, tv, 0); r; }), L(ns_of(0) / 1000000000 - 1900000000 < 5), ({ t.sec = 0; t.nsec = 1; sys(clock_settime, 0, &t); }), ({ i32 zone[2] = { 60, 0 }; sys(settimeofday, 0, zone); }), ({ i32 zone[2] = { 9999, 0 }; sys(settimeofday, 0, zone); }), sys(clock_settime, 1, &t));
	r = sys(gettimeofday, tv, z); tell("asked by the calls, zone; the seconds", r, (i64)(i32)z[0], L(sys(time, z) - tv[0] <= 1), L(z[0] - tv[0] <= 1)); { i32 zone[2] = { 0, 0 }; sys(settimeofday, 0, zone); }
	/* who waits for a moment sees the clock set */
	on(USR1, comes, SIGINFO); came = 0; r = sys(timer_create, 0, &e, &id); i.first.sec = ns_of(0) / 1000000000 + 100; k = sys(timer_settime, id, 1, &i, 0); t.sec = i.first.sec + 1; t.nsec = 0; sys(clock_settime, 0, &t); tell("a timer a hundred seconds off, the clock set past it: came", r, k, L(UNTIL(came, 1000)), came_value); sys(timer_delete, id);
	t.sec = (real + ns_of(1) - mono) / 1000000000; t.nsec = (real + ns_of(1) - mono) % 1000000000; tell("  set back", sys(clock_settime, 0, &t));
	/* timers that would wake the machine */
	{ static const i32 c[] = { 8, 9 }; for (k = 0; k < 2; k++) { came = 0; r = sys(timer_create, c[k], &e, &id); i.first = ms(5); i.every = ms(0); if (!r) { struct { ts_t every, first; } o; i64 q = sys(timer_settime, id, 0, &i, 0), g = sys(timer_gettime, id, &o); tell(k ? "an alarm by the clock since the start: made, set, asked, came" : "an alarm by the real clock: made, set, asked, came", r, q, g, L(UNTIL(came, 1000))); sys(timer_delete, id); } else tell("an alarm refused", r); } }
	{ i64 f = sys(timerfd_create, 9, 0), g; u64 n = 0; i.first = ms(3); i.every = ms(2); r = sys(timerfd_settime, f, 0, &i, 0); nap(12); g = sys(read, f, &n, 8); tell("  by a file: made, set, read, more than once", ok(f), r, g, L(n > 1)); t = ms(2); tell("  a sleep by it", sys(clock_nanosleep, 9, 0, &t, 0)); shut(f); }
	{ i64 it[4] = { 0, 0, 0, 5000 }, o[4]; on(ALRM, comes, SIGINFO); came = 0; r = sys(setitimer, 0, it, o); tell("setitimer; came; asked; alarm in 9 s, what is left of it; one that isn't", r, L(UNTIL(came, 1000)), sys(getitimer, 0, o), sys(alarm, 9), sys(alarm, 0), sys(getitimer, 7, o)); }
	{ i64 it[4] = { 0, 3000, 0, 3000 }; volatile int spin = 0; on(27, comes, SIGINFO); on(26, comes, SIGINFO); came = 0; sys(setitimer, 2, it, 0); k = now_ms() + 2000; while (came < 3 && now_ms() < k) spin++; tell("by the time it works: came", L(came >= 3)); it[1] = it[3] = 0; sys(setitimer, 2, it, 0); it[3] = 3000; came = 0; sys(setitimer, 1, it, 0); while (!came && now_ms() < k + 2000) spin++; tell("  by its own time alone", L(came > 0)); }
	{ u64 l[2] = { 1, 2 }; i64 p = child(({ void c(void) { u64 q[2] = { 1, 2 }; volatile int spin = 0; on(XCPU, comes, SIGINFO); sys(setrlimit, 0, q); while (!came) spin++; done(3); } c; })); i32 st = 0; (void)l; UNTIL(sys(wait4, p, &st, 1, 0) == p, 8000); end_of("a second of work allowed: told, and ended itself", st); }
	tell("a slack of its own: told, set, told", L(sys(prctl, 30, 0, 0, 0, 0) > 0), sys(prctl, 29, 70000, 0, 0, 0), sys(prctl, 30, 0, 0, 0, 0));
	tell("a number that carries its time; a sleep of the calls' clocks; the timers told in /proc", read_all("/proc/self/timers") >= 0, sys(clock_nanosleep, 5, 0, &t, 0), sys(clock_nanosleep, 3, 0, &t, 0));
}
