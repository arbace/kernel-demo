// SPDX-License-Identifier: MIT OR GPL-2.0-only
/* A module of the demo's own, for the guest only: a thread bound to each processor, all at once at one thing the kernel keeps for several: locks, RCU, references, sums, calls between processors, timers, queues, wake-ups. /proc/races: a name written runs that test, what is read then is its report. Each answer is the same whatever the order. Ours. */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/kthread.h>
#include <linux/slab.h>
#include <linux/delay.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>
#include <linux/spinlock.h>
#include <linux/bit_spinlock.h>
#include <linux/seqlock.h>
#include <linux/mutex.h>
#include <linux/rwsem.h>
#include <linux/percpu-rwsem.h>
#include <linux/semaphore.h>
#include <linux/rcupdate.h>
#include <linux/srcu.h>
#include <linux/percpu-refcount.h>
#include <linux/percpu_counter.h>
#include <linux/refcount.h>
#include <linux/smp.h>
#include <linux/irq_work.h>
#include <linux/stop_machine.h>
#include <linux/timer.h>
#include <linux/hrtimer.h>
#include <linux/workqueue.h>
#include <linux/completion.h>
#include <linux/wait.h>
#include <linux/cpuhotplug.h>
static char *said; static size_t saidn; enum { ROOM = 1 << 15 };
static void o(const char *f, ...) __printf(1, 2);
static void o(const char *f, ...) { va_list a; va_start(a, f); saidn += vscnprintf(said + saidn, ROOM - saidn, f, a); va_end(a); }

/* the threads */
struct k { struct task_struct *t; int cpu, me; void (*f)(struct k *); long r[4]; struct completion done; };
static struct k ks[NR_CPUS]; static int n; static atomic_t came; static int over; static long plain;
static int run_(void *a) {
	struct k *k = a; atomic_inc(&came); while (atomic_read(&came) < n) cond_resched(); k->f(k); complete(&k->done);
	set_current_state(TASK_INTERRUPTIBLE); while (!kthread_should_stop()) { schedule(); set_current_state(TASK_INTERRUPTIBLE); } __set_current_state(TASK_RUNNING); return 0;
}
static int all(void (*f)(struct k *)) {
	int c, i = 0; atomic_set(&came, 0); over = 0; plain = 0; n = 0;
	for_each_online_cpu(c) { struct k *k = ks + i; memset(k, 0, sizeof *k); init_completion(&k->done); k->cpu = c; k->me = i++; k->f = f; k->t = kthread_create_on_cpu(run_, k, c, "races/%u"); if (IS_ERR(k->t)) { o("no thread: %ld\n", PTR_ERR(k->t)); while (--i > 0) kthread_stop(ks[i - 1].t); return -1; } }
	n = i; for (i = 0; i < n; i++) wake_up_process(ks[i].t); for (i = 0; i < n; i++) wait_for_completion(&ks[i].done); for (i = 0; i < n; i++) kthread_stop(ks[i].t); return 0;
}
static long total(int j) { long s = 0; for (int i = 0; i < n; i++) s += ks[i].r[j]; return s; }
static void rest(int i) { if (!(i & 255)) cond_resched(); }
static void more_(void) { long v = READ_ONCE(plain); barrier(); WRITE_ONCE(plain, v + 1); }      /* an addition that two at once would lose */

/* one at a time */
static DEFINE_SPINLOCK(sp); static DEFINE_RAW_SPINLOCK(rs); static DEFINE_RWLOCK(rw); static DEFINE_SEQLOCK(sq); static DEFINE_MUTEX(mu); static DECLARE_RWSEM(se); static DEFINE_SEMAPHORE(dn, 1); DEFINE_STATIC_PERCPU_RWSEM(pr); static unsigned long bits[1024];
#define UNDER(name, times, take, give) static void u_##name(struct k *k) { unsigned long fl = 0; for (int i = 0; i < times; i++) { take; more_(); give; k->r[0]++; rest(i); } }
UNDER(spin, 100000, spin_lock(&sp), spin_unlock(&sp)) UNDER(irq, 100000, spin_lock_irqsave(&sp, fl), spin_unlock_irqrestore(&sp, fl)) UNDER(bh, 50000, spin_lock_bh(&sp), spin_unlock_bh(&sp)) UNDER(raw, 100000, raw_spin_lock(&rs), raw_spin_unlock(&rs))
UNDER(try_, 50000, while (!spin_trylock(&sp)) cpu_relax(), spin_unlock(&sp)) UNDER(write_, 50000, write_lock(&rw), write_unlock(&rw)) UNDER(bit, 50000, bit_spin_lock(3, bits), bit_spin_unlock(3, bits)) UNDER(seq, 50000, write_seqlock(&sq), write_sequnlock(&sq))
UNDER(mutex, 50000, mutex_lock(&mu), mutex_unlock(&mu)) UNDER(sem, 50000, down_write(&se), up_write(&se)) UNDER(down_, 20000, down(&dn), up(&dn)) UNDER(per, 100, percpu_down_write(&pr), percpu_up_write(&pr)) UNDER(mtry, 20000, while (!mutex_trylock(&mu)) cond_resched(), mutex_unlock(&mu)) 
#define RUN(name) if (!all(u_##name)) o(#name ": lost %ld of %ld\n", total(0) - plain, total(0) / n);
/* one writes two words, the others read both: never one old and one new */
static long one, two;
#define PAIR(name, times, take, give, rtake, rgive) static void p_##name(struct k *k) { if (!k->me) { for (int i = 0; i < times; i++) { take; WRITE_ONCE(one, one + 1); WRITE_ONCE(two, two + 1); give; k->r[0]++; rest(i); } WRITE_ONCE(over, 1); return; } for (int i = 0; !READ_ONCE(over); i++) { long a, b; rtake; a = READ_ONCE(one); b = READ_ONCE(two); rgive; if (a != b) k->r[1]++; rest(i); } }
PAIR(rw, 30000, write_lock(&rw), write_unlock(&rw), read_lock(&rw), read_unlock(&rw)) PAIR(sem, 20000, down_write(&se), up_write(&se), down_read(&se), up_read(&se)) PAIR(per, 100, percpu_down_write(&pr), percpu_up_write(&pr), percpu_down_read(&pr), percpu_up_read(&pr))
static void p_seq(struct k *k) { if (!k->me) { for (int i = 0; i < 100000; i++) { write_seqlock(&sq); WRITE_ONCE(one, one + 1); WRITE_ONCE(two, two + 1); write_sequnlock(&sq); k->r[0]++; rest(i); } WRITE_ONCE(over, 1); return; } for (int i = 0; !READ_ONCE(over); i++) { long a, b; unsigned s; do { s = read_seqbegin(&sq); a = READ_ONCE(one); b = READ_ONCE(two); } while (read_seqretry(&sq, s)); if (a != b) k->r[1]++; rest(i); } }
#define TORN(name) one = two = 0; if (!all(p_##name)) o(#name ", one writes: %ld times, torn %ld\n", ks[0].r[0], total(1));
static void t_locks(void) { RUN(spin) RUN(irq) RUN(bh) RUN(raw) RUN(try_) RUN(write_) RUN(bit) RUN(seq) TORN(rw) TORN(seq) }
static void t_sleepers(void) { RUN(mutex) RUN(sem) RUN(down_) RUN(per) RUN(mtry) TORN(sem) TORN(per) }

/* one winner */
static atomic_t left[256]; static atomic_long_t al; static unsigned long word;
static void f_once(struct k *k) {
	for (int i = 0; i < 1024 * 64; i++) { if (!test_and_set_bit(i, bits)) k->r[0]++; rest(i); } for (int i = 0; i < 256; i++) if (atomic_dec_and_test(left + i)) k->r[1]++;
	for (int i = 0; i < 100000; i++) { unsigned long v; atomic_long_inc(&al); do v = READ_ONCE(word); while (cmpxchg(&word, v, v + 3) != v); rest(i); }
}
static void t_once(void) { memset(bits, 0, sizeof bits); word = 0; atomic_long_set(&al, 0); for (int i = 0; i < 256; i++) atomic_set(left + i, num_online_cpus()); if (all(f_once)) return; o("bits set by one alone: %ld\nthe last of all: %ld\nadditions lost: %ld, by compare and exchange %ld\n", total(0), total(1), 100000L * n - atomic_long_read(&al), 300000L * n - (long)word); memset(bits, 0, sizeof bits); }

/* what is read under RCU isn't given back before the reader is through */
struct thing { long a, b; struct rcu_head h; }; static struct thing __rcu *cur; static atomic_t freed; DEFINE_STATIC_SRCU(sr); static int sleepy;
static void wipe(struct thing *t) { WRITE_ONCE(t->a, 1); WRITE_ONCE(t->b, 1); atomic_inc(&freed); kfree(t); }
static void later(struct rcu_head *h) { wipe(container_of(h, struct thing, h)); }
static void f_rcu(struct k *k) {
	if (!k->me) { for (int i = 1; i <= 3000; i++) { struct thing *t = kmalloc(sizeof *t, GFP_KERNEL), *was; if (!t) { k->r[1]++; continue; } t->a = i; t->b = ~(long)i; was = rcu_replace_pointer(cur, t, true); k->r[0]++; if (was) { if (i % 100 == 0) { if (sleepy) synchronize_srcu(&sr); else if (i % 200) synchronize_rcu(); else synchronize_rcu_expedited(); wipe(was); } else if (sleepy) call_srcu(&sr, &was->h, later); else call_rcu(&was->h, later); } rest(i); } WRITE_ONCE(over, 1); return; }
	for (int i = 0; !READ_ONCE(over); i++) { int x = 0; if (sleepy) x = srcu_read_lock(&sr); else rcu_read_lock(); struct thing *t = sleepy ? srcu_dereference(cur, &sr) : rcu_dereference(cur); if (t) { long a = READ_ONCE(t->a); udelay(2); if (sleepy && !(i & 1023)) msleep(1); if (READ_ONCE(t->b) != ~a) k->r[2]++; } if (sleepy) srcu_read_unlock(&sr, x); else rcu_read_unlock(); rest(i); }
}
static void rcu(int s) { sleepy = s; atomic_set(&freed, 0); if (all(f_rcu)) return; struct thing *t = rcu_replace_pointer(cur, NULL, true); if (s) { synchronize_srcu(&sr); srcu_barrier(&sr); } else { synchronize_rcu(); rcu_barrier(); } if (t) wipe(t); o("made %ld, no room %ld, given back %d, read when gone %ld\n", ks[0].r[0], ks[0].r[1], atomic_read(&freed), total(2)); }
static void t_rcu(void) { rcu(0); } static void t_srcu(void) { rcu(1); }

/* references counted on each processor: the last one out is told once */
static struct percpu_ref ref; static atomic_t outs; static DECLARE_COMPLETION(out_); static refcount_t rc;
static void last(struct percpu_ref *r) { atomic_inc(&outs); complete(&out_); }
static void f_refs(struct k *k) { for (int i = 0; i < 100000; i++) { refcount_inc(&rc); if (refcount_dec_and_test(&rc)) k->r[1]++; rest(i); } if (!k->me) { msleep(20); percpu_ref_kill(&ref); return; } for (int i = 0; percpu_ref_tryget_live(&ref); i++) { if (atomic_read(&outs)) k->r[2]++; percpu_ref_put(&ref); rest(i); } }
static void t_references(void) { atomic_set(&outs, 0); reinit_completion(&out_); refcount_set(&rc, 1); int e = percpu_ref_init(&ref, last, 0, GFP_KERNEL); if (e) { o("no reference: %d\n", e); return; } if (all(f_refs)) return; long in = wait_for_completion_timeout(&out_, 20 * HZ); o("the last out: in time %d, told %d, held after it %ld; none live: %d; the plain count %u, at its end too early %ld\n", in > 0, atomic_read(&outs), total(2), !percpu_ref_tryget_live(&ref), refcount_read(&rc), total(1)); percpu_ref_exit(&ref); }

/* sums kept in pieces */
static struct percpu_counter pc; static DEFINE_PER_CPU(long, mine);
static void f_sums(struct k *k) { for (int i = 0; i < 100000; i++) { percpu_counter_add(&pc, i & 1 ? 5 : -3); this_cpu_inc(mine); if (!(i % 5000) && percpu_counter_sum(&pc) < -3L * n) k->r[0]++; rest(i); } }
static void t_sums(void) { int c; long s = 0; if (percpu_counter_init(&pc, 0, GFP_KERNEL)) return; for_each_possible_cpu(c) per_cpu(mine, c) = 0; if (!all(f_sums)) { for_each_possible_cpu(c) s += per_cpu(mine, c); o("the sum %lld off, each processor's own %ld off, below what can be %ld\n", percpu_counter_sum(&pc) - 100000LL * n, s - 100000L * n, total(0)); } percpu_counter_destroy(&pc); }

/* one processor has another do something */
static atomic_t ran[NR_CPUS], astray; static void hit(void *a) { atomic_inc(ran + smp_processor_id()); if (a && (long)a - 1 != smp_processor_id()) atomic_inc(&astray); }
static DEFINE_PER_CPU(struct irq_work, iw); static void iw_(struct irq_work *w) { hit(NULL); if (w != this_cpu_ptr(&iw)) atomic_inc(&astray); }
static void f_calls(struct k *k) { int c; for (int i = 0; i < 2000; i++) { for_each_online_cpu(c) if (smp_call_function_single(c, hit, (void *)(long)(c + 1), 1)) k->r[0]++; rest(i); } for (int i = 0; i < 500; i++) { on_each_cpu(hit, NULL, 1); rest(i); } for (int i = 0; i < 2000; i++) { struct irq_work *w = this_cpu_ptr(&iw); if (!irq_work_queue(w)) k->r[1]++; irq_work_sync(w); rest(i); } }
static void t_calls(void) { int c, bad = 0; atomic_set(&astray, 0); for_each_possible_cpu(c) { atomic_set(ran + c, 0); init_irq_work(per_cpu_ptr(&iw, c), iw_); } if (all(f_calls)) return; for_each_online_cpu(c) if (atomic_read(ran + c) != 2500 * n + 2000) { bad++; o("cpu %d ran %d\n", c, atomic_read(ran + c)); } o("processors that ran another number than was asked: %d; on another processor %d; refused %ld, still waiting %ld\n", bad, atomic_read(&astray), total(0), total(1)); }

/* all stand still while one looks */
static long beat[NR_CPUS]; static int look_(void *a) { long s = 0, t = 0; int c; for_each_online_cpu(c) s += READ_ONCE(beat[c]); udelay(20); for_each_online_cpu(c) t += READ_ONCE(beat[c]); return s != t; }
static void f_stop(struct k *k) { if (!k->me) { for (int i = 0; i < 200; i++) { k->r[1] += !!stop_machine(look_, NULL, NULL); k->r[0]++; } WRITE_ONCE(over, 1); return; } for (int i = 0; !READ_ONCE(over); i++) { WRITE_ONCE(beat[k->cpu], beat[k->cpu] + 1); rest(i); } }
static void t_stopped(void) { if (!all(f_stop)) o("stood still %ld times, moved all the same %ld\n", ks[0].r[0], ks[0].r[1]); }

/* a timer or a piece of work for a processor runs there, once */
struct job { struct timer_list t; struct work_struct w; struct hrtimer h; int cpu; struct completion done; }; static struct job *jobs;
static void did(struct job *j) { if (raw_smp_processor_id() != j->cpu) atomic_inc(&astray); atomic_inc(&freed); complete(&j->done); }
static void rung(struct timer_list *t) { did(container_of(t, struct job, t)); } static void worked(struct work_struct *w) { did(container_of(w, struct job, w)); } static enum hrtimer_restart hrung(struct hrtimer *h) { did(container_of(h, struct job, h)); return HRTIMER_NORESTART; }
static struct workqueue_struct *wq;
static void f_timers(struct k *k) { struct job *j = jobs + k->me; for (int i = 0; i < 50; i++) { j->cpu = ks[(k->me + 1) % n].cpu; reinit_completion(&j->done); timer_setup(&j->t, rung, TIMER_PINNED); j->t.expires = jiffies + 1; add_timer_on(&j->t, j->cpu); if (!wait_for_completion_timeout(&j->done, 20 * HZ)) k->r[0]++; timer_shutdown_sync(&j->t); j->cpu = k->cpu; reinit_completion(&j->done); hrtimer_setup(&j->h, hrung, CLOCK_MONOTONIC, HRTIMER_MODE_REL_PINNED); hrtimer_start(&j->h, us_to_ktime(300), HRTIMER_MODE_REL_PINNED); if (!wait_for_completion_timeout(&j->done, 20 * HZ)) k->r[0]++; hrtimer_cancel(&j->h); } }
static void f_queues(struct k *k) { struct job *j = jobs + k->me; for (int i = 0; i < 3000; i++) { j->cpu = ks[(k->me + i) % n].cpu; reinit_completion(&j->done); INIT_WORK(&j->w, worked); if (!queue_work_on(j->cpu, wq, &j->w)) k->r[1]++; if (!wait_for_completion_timeout(&j->done, 20 * HZ)) k->r[0]++; flush_work(&j->w); rest(i); } }
static void jobs_(void (*f)(struct k *), long each) { jobs = kcalloc(num_online_cpus(), sizeof *jobs, GFP_KERNEL); if (!jobs) return; for (int i = 0; i < num_online_cpus(); i++) init_completion(&jobs[i].done); atomic_set(&astray, 0); atomic_set(&freed, 0); if (!all(f)) o("for each processor %ld, run %ld off, elsewhere %d, too late %ld, refused %ld\n", each, atomic_read(&freed) - each * n, atomic_read(&astray), total(0), total(1)); kfree(jobs); }
static void t_timers(void) { jobs_(f_timers, 100); }
static void t_queues(void) { wq = alloc_workqueue("races", WQ_PERCPU, 0); if (!wq) { o("no queue\n"); return; } jobs_(f_queues, 3000); destroy_workqueue(wq); }

/* two that wake each other */
static struct completion ping[NR_CPUS]; static wait_queue_head_t bell; static int turn;
static void f_wakes(struct k *k) { for (int i = 0; i < 20000; i++) { complete(ping + (k->me + 1) % n); wait_for_completion(ping + k->me); k->r[0]++; } for (int i = 0; i < 5000; i++) { if (!wait_event_timeout(bell, READ_ONCE(turn) % n == k->me, 20 * HZ)) { k->r[1]++; return; } WRITE_ONCE(turn, turn + 1); wake_up_all(&bell); k->r[0]++; } }
static void t_wakes(void) { turn = 0; init_waitqueue_head(&bell); for (int i = 0; i < num_online_cpus(); i++) init_completion(ping + i); if (!all(f_wakes)) o("woken: %ld short, never %ld, the turns %ld off\n", 25000L * n - total(0), total(1), turn - 5000L * n); }

/* what a driver is told of processors that come and go */
static atomic_t ups, downs; static int state = -1; static int up_(unsigned int c) { atomic_inc(&ups); return 0; } static int down__(unsigned int c) { atomic_inc(&downs); return 0; }
static void t_ups(void) { o("come %d, gone %d, here %d\n", atomic_read(&ups), atomic_read(&downs), num_online_cpus()); }

#define TESTS(X) X(locks) X(sleepers) X(once) X(rcu) X(srcu) X(references) X(sums) X(calls) X(stopped) X(timers) X(queues) X(wakes) X(ups)
static const struct { const char *n; void (*f)(void); } tests[] = {
#define R(n) { #n, t_##n },
	TESTS(R) };
static ssize_t w_(struct file *f, const char __user *b, size_t len, loff_t *p) { char w[32] = ""; if (len > 31 || copy_from_user(w, b, len)) return -EINVAL; for (int i = 0; i < ARRAY_SIZE(tests); i++) if (!strcmp(strim(w), tests[i].n)) { saidn = 0; tests[i].f(); return len; } return -ENOENT; }
static ssize_t r_(struct file *f, char __user *b, size_t len, loff_t *p) { return simple_read_from_buffer(b, len, p, said, saidn); }
static const struct proc_ops ops = { .proc_read = r_, .proc_write = w_, .proc_lseek = default_llseek };
static int __init in_(void) { said = vzalloc(ROOM); if (!said) return -ENOMEM; state = cpuhp_setup_state(CPUHP_AP_ONLINE_DYN, "demo/races:online", up_, down__); if (state < 0 || !proc_create("races", 0600, NULL, &ops)) { if (state >= 0) cpuhp_remove_state(state); vfree(said); return state < 0 ? state : -ENOMEM; } return 0; }
static void __exit end_(void) { remove_proc_entry("races", NULL); cpuhp_remove_state(state); rcu_barrier(); vfree(said); }
module_init(in_); module_exit(end_); MODULE_LICENSE("Dual MIT/GPL"); MODULE_DESCRIPTION("the demo's races on purpose");
