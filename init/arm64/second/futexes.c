/* Threads and futexes: futex(2), futex(7), set_robust_list(2), futex_waitv's documentation. The words: `gate` is waited on, `side` is where waiters are moved. */
#include "parts.h"

static struct thread t[3];
static u32 gate, side, pi, two[2];
static volatile long got[3];
#define P FUTEX_PRIVATE_FLAG
#define F(op, w, v, t4, w2, v3) C6(futex, w, op, v, t4, w2, v3)
static long wake(u32 *w, long n) { return F(FUTEX_WAKE | P, w, n, 0, 0, 0); }
/* moves waiters from `gate` to `side`, wakes none, until N have come: so all N are known to wait */
static long moved(long n) { long k = 0; UNTIL((k += F(FUTEX_CMP_REQUEUE | P, &gate, 0, 10, &side, gate)) >= n, 2000); return k; }

static void waits(void *a) { got[L(a)] = F(FUTEX_WAIT | P, &gate, 0, 0, 0, 0); }
static void waits_for_2(void *a) { got[0] = F(FUTEX_WAIT_BITSET | P, &gate, 0, 0, 0, 2); }
static void waits_for_two(void *a) {
  struct futex_waitv v[2] = { { 0, L(&two[0]), FUTEX_32 | P, 0 }, { 0, L(&two[1]), FUTEX_32 | P, 0 } };
  got[0] = C5(futex_waitv, v, 2, 0, 0, 0);
}
static void waits_shared(void *a) { got[0] = F(FUTEX_WAIT, a, 0, 0, 0, 0); }
static void breaks(int sig) { }

struct node { struct robust_list l; u32 word; };
static struct node held; static struct robust_list_head head;
static void dies_holding(void *a) {
  head.list.next = &held.l; held.l.next = &head.list; head.futex_offset = L(&held.word) - L(&held.l); head.list_op_pending = 0;
  got[0] = C2(set_robust_list, &head, sizeof head); held.word = C0(gettid) | FUTEX_WAITERS;
  F(FUTEX_WAIT | P, &gate, 0, 0, 0, 0);
}
static void waits_for_heir(void *a) { u32 v; UNTIL((v = __atomic_load_n(&held.word, __ATOMIC_ACQUIRE)) & FUTEX_WAITERS, 2000); got[1] = F(FUTEX_WAIT, &held.word, v, 0, 0, 0); }

static void wants_pi(void *a) {
  got[0] = F(FUTEX_TRYLOCK_PI | P, &pi, 0, 0, 0, 0);
  ts_t until; C2(clock_gettime, 0, &until); until.tv_nsec += 60000000; if (until.tv_nsec >= 1000000000) until.tv_nsec -= 1000000000, until.tv_sec++;
  got[1] = F(FUTEX_LOCK_PI | P, &pi, 0, &until, 0, 0);
  got[2] = F(FUTEX_UNLOCK_PI | P, &pi, 0, 0, 0, 0);
}
static void takes_pi(void *a) {
  got[0] = a ? F(FUTEX_WAIT_REQUEUE_PI | P, &gate, 0, 0, &pi, 0) : F(FUTEX_LOCK_PI | P, &pi, 0, 0, 0, 0);
  got[1] = (__atomic_load_n(&pi, __ATOMIC_ACQUIRE) & FUTEX_TID_MASK) == C0(gettid);
  got[2] = F(FUTEX_UNLOCK_PI | P, &pi, 0, 0, 0, 0);
}
static void clear(void) { gate = side = pi = 0; got[0] = got[1] = got[2] = -999; }

void futexes(void) {
  ts_t d = ms(60), past = ms(1); long a, b;
  clear();
  tell("another value, no waiter, an odd address, address 0, no such operation", 5, F(FUTEX_WAIT | P, &gate, 1, 0, 0, 0), wake(&gate, 1),
       F(FUTEX_WAIT | P, (char *)&gate + 1, 0, 0, 0, 0), F(FUTEX_WAIT | P, 0, 0, 0, 0, 0), F(99, &gate, 0, 0, 0, 0));
  a = now_ms(); b = F(FUTEX_WAIT | P, &gate, 0, &d, 0, 0); a = now_ms() - a; tell("60 ms: result, not too early, not much too late", 3, b, L(a >= 59), L(a < 2000));
  tell("a time gone by, no bit", 2, F(FUTEX_WAIT_BITSET | P, &gate, 0, &past, 0, ~0), F(FUTEX_WAIT_BITSET | P, &gate, 0, 0, 0, 0));

  start_thread(&t[0], waits, 0); a = UNTIL(wake(&gate, 1) == 1, 2000); tell("one thread: started, woken, gone, its result", 4, L(t[0].made > 0), a, L(gone(&t[0])), got[0]);

  clear(); for (long k = 0; k < 3; k++) start_thread(&t[k], waits, (void *)k);
  a = moved(3); tell("three threads moved, one woken there", 2, a, wake(&side, 1));
  b = F(FUTEX_CMP_REQUEUE | P, &side, 1, 10, &gate, 9); a = F(FUTEX_CMP_REQUEUE | P, &side, 1, 10, &gate, 0); tell("moved back: another value, one woken and one moved", 2, b, a);
  a = wake(&side, 10); b = wake(&gate, 10); tell("left there, left here", 2, a, b);
  a = gone(&t[0]) + gone(&t[1]) + gone(&t[2]); tell("gone, their results", 4, a, got[0], got[1], got[2]);

  clear(); start_thread(&t[0], waits_for_2, 0); a = moved(1);
  b = F(FUTEX_WAKE_BITSET | P, &side, 10, 0, 0, 1); tell("bits: waits, woken by another bit, by its own", 3, a, b, F(FUTEX_WAKE_BITSET | P, &side, 10, 0, 0, 2)); tell("gone, its result", 2, L(gone(&t[0])), got[0]);

  clear(); start_thread(&t[0], waits, 0); a = moved(1);
  b = F(FUTEX_WAKE_OP | P, &gate, 1, 1, &side, FUTEX_OP(FUTEX_OP_ADD, 5, FUTEX_OP_CMP_GT, 0)); tell("add 5, wake if it was more than 0: waits, woken, the word", 3, a, b, L(side));
  b = F(FUTEX_WAKE_OP | P, &gate, 1, 1, &side, FUTEX_OP(FUTEX_OP_XOR, 1, FUTEX_OP_CMP_EQ, 5)); tell("flip 1, wake if it was 5: woken, the word, gone", 3, b, L(side), L(gone(&t[0])));

  clear(); start_thread(&t[0], waits_for_two, 0); a = UNTIL(wake(&two[1], 1) == 1, 2000); tell("two words: woken, gone, which", 3, a, L(gone(&t[0])), got[0]);
  { struct futex_waitv v = { 1, L(&two[0]), FUTEX_32 | P, 0 }; a = C5(futex_waitv, &v, 1, 0, 0, 0); v.val = 0; b = C5(futex_waitv, &v, 1, 0, &past, 1); tell("another value, a time gone by, none", 3, a, b, C5(futex_waitv, &v, 0, 0, 0, 0)); }

  clear(); int f = C2(memfd_create, "a64", 0); C2(ftruncate, f, 4096);
  u32 *x = (u32 *)C6(mmap, 0, 4096, 3, 1, f, 0), *y = (u32 *)C6(mmap, 0, 4096, 3, 1, f, 0);
  start_thread(&t[0], waits_shared, x); a = UNTIL(F(FUTEX_WAKE, y, 1, 0, 0, 0) == 1, 2000); tell("one page at two places: two, woken, gone, its result", 4, L(x != y), a, L(gone(&t[0])), got[0]);
  C1(close, f);

  clear(); on(SIGUSR2, breaks, 0, 0); start_thread(&t[0], waits, 0);
  a = UNTIL(got[0] != -999 || (C3(tgkill, C0(getpid), t[0].made, SIGUSR2), 0), 2000); tell("a signal to the waiting thread: came back, gone, its result", 3, a, L(gone(&t[0])), got[0]);

  /* a lock whose owner ends */
  clear(); start_thread(&t[1], waits_for_heir, 0); start_thread(&t[0], dies_holding, 0);
  UNTIL(got[0] != -999, 2000); nap(60); UNTIL(wake(&gate, 1) == 1, 2000); a = gone(&t[0]); u32 w = __atomic_load_n(&held.word, __ATOMIC_ACQUIRE);
  tell("a robust list: set, owner gone, the word says so, no owner in it", 4, got[0], a, L(!!(w & FUTEX_OWNER_DIED)), L(w & FUTEX_TID_MASK));
  b = UNTIL(got[1] != -999, 1000); if (!b) F(FUTEX_WAKE, &held.word, 1, 0, 0, 0); tell("the one waiting came back, gone, its result", 3, b, L(gone(&t[1])), got[1]);
  { struct robust_list_head *h = &head; u64 n = 0; tell("its length, a wrong one", 2, C3(get_robust_list, 0, &h, &n) ? -1 : L(n), C2(set_robust_list, &head, 8)); }

  /* locks that lend their priority */
  clear(); u32 self = C0(gettid);
  a = F(FUTEX_LOCK_PI | P, &pi, 0, 0, 0, 0); tell("a PI lock: taken, ours, once more", 3, a, L(pi == self), F(FUTEX_LOCK_PI | P, &pi, 0, 0, 0, 0));
  start_thread(&t[0], wants_pi, 0); a = gone(&t[0]); tell("another thread: gone, tries, waits 60 ms, gives back what it hasn't", 4, a, got[0], got[1], got[2]);
  got[0] = got[1] = got[2] = -999; start_thread(&t[0], takes_pi, 0); a = UNTIL(__atomic_load_n(&pi, __ATOMIC_ACQUIRE) & FUTEX_WAITERS, 2000); nap(20);
  b = F(FUTEX_UNLOCK_PI | P, &pi, 0, 0, 0, 0); tell("a waiter, given up, gone", 3, a, b, L(gone(&t[0]))); tell("it took it, was the owner, gave it up, the word", 4, got[0], got[1], got[2], L(pi));
  clear(); F(FUTEX_LOCK_PI | P, &pi, 0, 0, 0, 0); start_thread(&t[0], takes_pi, &t);
  a = UNTIL((b = F(FUTEX_CMP_REQUEUE_PI | P, &gate, 1, 0, &pi, 0)) != 0, 2000); tell("moved to a PI lock: came, how many", 2, a, b);
  b = F(FUTEX_UNLOCK_PI | P, &pi, 0, 0, 0, 0); tell("given up, gone", 2, b, L(gone(&t[0]))); tell("its result, was the owner, gave it up, the word", 4, got[0], got[1], got[2], L(pi));
}
