/* Our own writing: what a unit of the kernel's asks of the rest of it, for the harnesses that run at EL1 without Linux below (bare.s): locks that count, memory from one place, and
 * what is freed after a grace period freed when the harness says so (`settle`). */
#include "h.h"
typedef unsigned long long u64;
static int locks; void _raw_spin_lock(void *l) { locks++; } void _raw_spin_unlock(void *l) { locks--; } void _raw_spin_lock_irq(void *l) { locks++; } void _raw_spin_unlock_irq(void *l) { locks--; }
void _raw_spin_lock_bh(void *l) { locks++; } void _raw_spin_unlock_bh(void *l) { locks--; } ul _raw_spin_lock_irqsave(void *l) { locks++; return 77; } void _raw_spin_unlock_irqrestore(void *l, ul f) { if (f != 77) printf("other flags\n"); locks--; }

#ifndef MUTEX
void mutex_lock(void *m) { locks++; } void mutex_unlock(void *m) { locks--; }
#else /* (the unit's own) */
void mutex_lock(void *), mutex_unlock(void *);
#endif
static int readers; void __rcu_read_lock(void) { readers++; } void __rcu_read_unlock(void) { readers--; }
void dynamic_might_resched(void) {} void dynamic_preempt_schedule(void) {} void dynamic_preempt_schedule_notrace(void) {}
/* pieces of one size, 256 bytes' steps; a freed one is given again, filled with what no program may read */
struct pieces { u8 *room; ul size, n, used; void *spare; long live; };
static void *piece(struct pieces *p) { u8 *b = p->spare; if (b) p->spare = *(void **)b; else { if (p->used == p->n) { printf("no room\n"); return 0; } b = p->room + p->size * p->used++; } for (ul i = 0; i < p->size; i++) b[i] = 0; p->live++; return b; }
static void unpiece(struct pieces *p, void *b) { for (ul i = 0; i < p->size; i++) ((u8 *)b)[i] = 0xdb; *(void **)b = p->spare; p->spare = b; p->live--; }
struct head { struct head *next; void (*f)(struct head *); }; static struct head *later;
void call_rcu(struct head *h, void (*f)(struct head *)) { h->f = f; h->next = later; later = h; }
static void settle(void) { while (later) { struct head *h = later; later = h->next; h->f(h); } if (locks || readers) printf("%d locks, %d readers left\n", locks, readers); }
/* who runs: eight tasks of zeros, the first the one the start gave */
extern u8 a_task[]; static _Alignas(4096) u8 tasks[7][16384];
static void *task(int k) { return k ? tasks[k - 1] : a_task; } static int me(void) { ul p; __asm__ volatile("mrs %0, sp_el0" : "=r"(p)); for (int k = 0; k < 8; k++) if (task(k) == (void *)p) return k; return -1; }
static void be(int k) { __asm__ volatile("msr sp_el0, %0" : : "r"(task(k)) : "memory"); }
bool __list_add_valid_or_report(void *a, void *b, void *c) { return 1; } bool __list_del_entry_valid_or_report(void *a) { return 1; } void refcount_warn_saturate(void *r, int t) { add(t); } /* (the tasks are zeros: no count of theirs is right) */
void osq_unlock(void *l) {} bool osq_lock(void *l) { return 0; } void __trace_set_current_state(int s) {}
