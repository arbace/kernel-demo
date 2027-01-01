/* bare. Our own writing: a lock of many readers or one writer among eight tasks: who waits is asked again after another task has let go. */
#include "bare.h"
struct sem { long count; void *owner; u32 osq, lock; void *first; ul more[4]; }; void __init_rwsem(struct sem *, const char *, void *), down_read(struct sem *), down_write(struct sem *), up_read(struct sem *), up_write(struct sem *), downgrade_write(struct sem *); int down_read_trylock(struct sem *), down_write_trylock(struct sem *), down_read_killable(struct sem *), down_write_killable(struct sem *);
ul jiffies; static struct sem s; static int holds[8]; /* 1 reads, 2 writes */ static bool waits[8]; static int slept, woken;
unsigned long long sched_clock(void) { return jiffies * 4000000; } void wake_q_add(void *q, void *t) { woken++; for (int k = 0; k < 8; k++) if (task(k) == t) { add(k); if (!waits[k]) printf("task %d woken, which does not wait\n", k); return; } printf("no task\n"); } void wake_q_add_safe(void *q, void *t) { wake_q_add(q, t); } void wake_up_q(void *q) {}
static void state(const char *what) { int r = 0, w = 0; for (int k = 0; k < 8; k++) r += holds[k] == 1, w += holds[k] == 2; if (w > 1 || (w && r)) printf("%s: %d readers, %d writers\n", what, r, w); add(r * 9 + w); add(s.count); }
static void let_go(int k) { int was = me(); be(k); int h = holds[k]; holds[k] = 0; if (h == 1) up_read(&s); else if (rnd() & 1) { holds[k] = 1; downgrade_write(&s); state("downgraded"); holds[k] = 0; up_read(&s); } else up_write(&s); be(was); }
static void take(int k) { int was = me(); be(k); waits[k] = 1; int r = 0; switch (rnd() % 6) { case 0: down_write(&s); r = 2; break; case 1: r = down_write_killable(&s) ? 0 : 2; break; case 2: r = down_read_killable(&s) ? 0 : 1; break; case 3: r = down_read_trylock(&s); break; case 4: r = down_write_trylock(&s) * 2; break; default: down_read(&s); r = 1; } waits[k] = 0; holds[k] = r; state("taken"); add(r); be(was); }
void schedule_preempt_disabled(void) { slept++; jiffies += rnd() % 3; int k = rnd() % 8; for (int n = 0; n < 8; n++, k = (k + 1) % 8) if (holds[k]) { let_go(k); return; } for (k = 0; k < 8; k++) if (!waits[k] && !holds[k] && rnd() & 1) { take(k); return; } if (slept > 100000) { printf("stuck\n"); exit(1); } }
int main(void)
{
	__init_rwsem(&s, "s", 0); add(s.count);
	for (int i = 0; i < 6000; i++) { int k = rnd() % 8; if (holds[k]) let_go(k); else take(k); state("after"); if (me()) printf("another task\n"); }
	for (int k = 0; k < 8; k++) if (holds[k]) let_go(k); printf("count %ld, %d slept, %d woken, first %p, locks %d\n", s.count, slept, woken, s.first, locks); said("sem"); return 0;
}
