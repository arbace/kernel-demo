/* bare. Our own writing: a mutex among eight tasks: who waits is asked again after another task has let go. */
#define MUTEX
#include "bare.h"
struct mutex_ { void *owner; u32 lock, osq; void *first; ul more[4]; }; void mutex_init_generic(struct mutex_ *); int mutex_trylock(struct mutex_ *), mutex_lock_interruptible(struct mutex_ *), mutex_lock_killable(struct mutex_ *); bool mutex_is_locked(struct mutex_ *);
static struct mutex_ m; static int holder = -1, slept, woken; static bool waits[8];
void wake_q_add(void *q, void *t) { for (int k = 0; k < 8; k++) if (task(k) == t) { woken++; add(k); if (!waits[k]) printf("task %d woken, which does not wait\n", k); return; } printf("no task\n"); } void wake_up_q(void *q) {} int wake_up_process(void *t) { wake_q_add(0, t); return 1; }
static void let_go(void) { int was = me(); be(holder); holder = -1; mutex_unlock(&m); be(was); }
/* (a task that finds another waiting may only try: it stands on the same stack) */
static int deep; static void take(int k) { int was = me(); be(k); waits[k] = 1; bool got = 1; switch (deep++ ? 0 : rnd() % 4) { case 0: got = mutex_trylock(&m); break; case 1: got = !mutex_lock_interruptible(&m); break; case 2: got = !mutex_lock_killable(&m); break; default: mutex_lock(&m); } waits[k] = 0; deep--; if (got) { if (holder >= 0) printf("%d and %d hold it\n", holder, k); holder = k; } add(got); add(mutex_is_locked(&m)); add((ul)m.owner & 7); be(was); }
void schedule_preempt_disabled(void) { slept++; if (holder >= 0 && rnd() & 3) { let_go(); return; } int k = rnd() % 8; if (!waits[k] && holder != k && rnd() % 7 == 0) take(k); if (slept > 100000) { printf("stuck: held by %d, owner %p, tasks %p %p, woken %d\n", holder, m.owner, task(0), task(1), woken); exit(1); } }
int main(void)
{
	mutex_init_generic(&m);
	for (int i = 0; i < 6000; i++) { int k = rnd() % 8; if (holder == k || rnd() % 3 == 0) { if (holder >= 0) let_go(); } else if (holder != k) take(k); if (me()) printf("another task\n"); }
	if (holder >= 0) let_go(); printf("owner %p, %d slept, %d woken, first %p, locks %d\n", m.owner, slept, woken, m.first, locks); said("mutex"); return 0;
}
