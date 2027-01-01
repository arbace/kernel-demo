/* What threads on several processors do to one another: fences, restarts, packets, processes, signals, timers, and a processor taken away and given back. Ours. */
#include "smp.h"
static int m_[2], over; static long sum_; static u32 l_;

/* each writes its own word and reads the other's. The one side has no fence of its own, membarrier(2) gives it one: both can't have missed the other */
static u32 x_, y_; static long rx, ry;
static void fences_(struct w *w) { if (w->me > 1) return; for (int i = 0; i < 20000; i++) { ADD(&go_, 1); while (GET(&go_) < W + 2 * i + 2) ; if (w->me) { __atomic_store_n(&x_, i + 1, __ATOMIC_RELAXED); asm volatile("" ::: "memory"); rx = __atomic_load_n(&y_, __ATOMIC_RELAXED); } else { __atomic_store_n(&y_, i + 1, __ATOMIC_RELAXED); if (sys(membarrier, 8, 0, 0)) w->r[1]++; ry = __atomic_load_n(&x_, __ATOMIC_RELAXED); }
    ADD(&over, 1); while (GET(&over) < 2 * i + 2) ; if (!w->me) { if (rx != i + 1 && ry != i + 1) w->r[2]++; w->r[0]++; PUT(&l_, i + 1); } else while (GET(&l_) != (u32)i + 1) ; } }
void fences(void) { there(); if (cpus < 2) { tell("one processor, no fence to ask", 0); return; } x_ = y_ = over = l_ = 0; tell("the kinds there are, registered", sys(membarrier, 0, 0, 0), sys(membarrier, 16, 0, 0)); all(fences_); tell("rounds, refused, both missed the other", who[0].r[0], who[0].r[1], who[0].r[2]); for (int k = 1; k < 5; k++) if (k != 3) tell("another kind", k, sys(membarrier, k, 0, 0)); }

/* rseq(2): one addition without a lock prefix to the word of the processor one is on; the kernel starts it again when the thread was moved or interrupted in the middle */
struct rs { u32 start, id; u64 cs; u32 flags, node, mm, pad; } __attribute__((aligned(32))); static u64 per[64][8];
static int bump(struct rs *q) {
  u32 c = GET(&q->start); u64 *v = per[c & 63]; int done;
  asm volatile(".pushsection .data.cs, \"aw\"\n .balign 32\n3: .long 0, 0\n .quad 1f, 2f - 1f, 4f\n .popsection\n leaq 3b(%%rip), %%rax\n movq %%rax, %[cs]\n1: cmpl %[c], %[id]\n jne 5f\n incq %[v]\n2: movl $1, %[d]\n jmp 6f\n .byte 0x0f, 0xb9, 0x3d\n .long 0x53053053\n4:\n5: movl $0, %[d]\n6:\n"
    : [d] "=&r"(done), [v] "+m"(*v), [cs] "=m"(q->cs) : [c] "r"(c), [id] "m"(q->id) : "rax", "memory", "cc");
  return done;
}
static void restarted_(struct w *w) { static struct rs q[MOST]; struct rs *me = q + w->me; memset(me, 0, sizeof *me); me->id = -1; w->r[1] = sys(rseq, me, 32, 0, 0x53053053); if (w->r[1]) return; pin(-1); for (int i = 0; i < 300000; i++) { while (!bump(me)) ; w->r[0]++; if (i % 1000 == 0) pin((i / 1000 + w->me) % cpus); } w->r[2] = sys(rseq, me, 32, 1, 0x53053053); }
void restarted(void) { there(); memset(per, 0, sizeof per); all(restarted_); long n = 0; for (int i = 0; i < 64; i++) n += per[i][0]; each("additions", 0); tell("lost, refused, not given back", total(0) - n, total(1), total(2)); }

/* datagrams over lo: every one counted, by whichever processor */
static long udp(int k) { static char *q; read_all("/proc/net/snmp"); long v = -1; for (q = text; *q; q++) if (same(q, "\nUdp: ", 6) && q[6] >= '0' && q[6] <= '9') { q += 6; for (int i = 0; i < k; i++) { while (*q != ' ') q++; q++; } v = 0; while (*q >= '0' && *q <= '9') v = v * 10 + *q++ - '0'; break; } return v; }
static void packets_(struct w *w) { long f = bound(INET, DGRAM, 0, a4(127, 0, 0, 1, 4000 + w->me)); addr_t to = a4(127, 0, 0, 1, 4000 + w->me); u32 b[16]; for (u32 i = 0; i < 5000; i++) { b[0] = i; if (sys(sendto, f, b, 64, 0, &to, 16) != 64) w->r[1]++; b[0] = ~0u; if (sys(recvfrom, f, b, 64, 0, 0, 0) != 64 || b[0] != i) w->r[2]++; w->r[0]++; } sys(close, f); }
static void streams(struct w *w) { for (int i = 0; i < 100; i++) { long c = 0, v = 0; tcp_pair(INET, a4(127, 0, 0, 1, 5000 + w->me), &c, &v, 0); w->r[0] += sys(write, c, big, 8192) == 8192; w->r[1] += pull(v, (u8 *)w->stack + 4096, 8192) == 8192 && same((u8 *)w->stack + 4096, big, 8192); sys(close, c); sys(close, v); } }
void packets(void) { there(); long n = unshared(); if (n < 0) { tell("no net of its own", n); return; } long in0 = udp(0), out0 = udp(3); all(packets_); each("datagrams", 0); tell("not sent, not received", total(1), total(2)); tell("counted in, out", udp(0) - in0, udp(3) - out0); all(streams); each("connections", 0); tell("with the right bytes", total(1)); }

/* children, each waited for by the thread that made it (__WNOTHREAD) */
static void born_(struct w *w) { for (int i = 0; i < 400; i++) { long p = sys(clone, CHLD, 0, 0, 0, 0); if (!p) { sys(exit_group, i & 63); for (;;) ; } int st = 0; if (p < 0 || sys(wait4, p, &st, 0x20000000, 0) != p || st != (i & 63) << 8) w->r[1]++; w->r[0]++; } }
void born(void) { there(); all(born_); each("children", 0); tell("wrong ends", total(1)); tell("none left", sys(wait4, -1, 0, 1, 0)); }

/* a signal there and one back, waited for */
static void signals_(struct w *w) { mask(0, 1UL << (USR1 - 1)); ADD(&over, 1); while (GET(&over) < W) sys(sched_yield); if ((w->me | 1) >= W) return; u64 m = 1UL << (USR1 - 1); ts_t t = ms(20000); struct w *o = who + (w->me ^ 1); for (int i = 0; i < 20000; i++) { if (!(w->me & 1)) sys(tgkill, sys(getpid), GET(&o->pid), USR1); if (sys(rt_sigtimedwait, &m, 0, &t, 8) != USR1) { w->r[1]++; return; } if (w->me & 1) sys(tgkill, sys(getpid), GET(&o->pid), USR1); w->r[0]++; } }
void signals(void) { there(); over = 0; all(signals_); each("signals", 0); tell("none came", total(1)); }

/* a timer made on one processor, waited for on another */
static long tf[MOST];
static void timers_(struct w *w) { for (int i = 0; i < 60; i++) { meet(m_); struct { ts_t each, first; } t = { ms(0), ms(1 + i % 3) }; tf[w->me] = sys(timerfd_create, 1, 0, 0); if (sys(timerfd_settime, tf[w->me], 0, &t, 0)) w->r[1]++; meet(m_); u64 n = 0; if (sys(read, tf[(w->me + 1) % W], &n, 8) != 8 || n != 1) w->r[2]++; w->r[0]++; meet(m_); sys(close, tf[w->me]); } }
void timers(void) { there(); m_[0] = m_[1] = 0; all(timers_); each("timers", 0); tell("not set, not rung once", total(1), total(2)); }

/* each goes round the processors by itself, and is where it asked to be */
static void roaming_(struct w *w) { for (int i = 0; i < 5000; i++) { int c = (i + w->me) % cpus; if (pin(c)) w->r[1]++; if (here() != c) w->r[2]++; w->r[0]++; } }
void roaming(void) { there(); all(roaming_); each("moves", 0); tell("refused, elsewhere", total(1), total(2)); }

/* the module's: the kernel's own locks, RCU, counters, calls (init/smp/inner) */
static void ask(const char *t) { long r = say("/proc/races", t); s("inside "); s(t); s(": "); num(r < 0 ? r : 0); end(); if (r < 0) return; read_all("/proc/races"); for (char *p = text; *p;) { s("  "); while (*p && *p != '\n') put(*p++); if (*p) p++; end(); } }
static const char *const tests[] = { "locks", "sleepers", "once", "rcu", "srcu", "references", "sums", "calls", "stopped", "timers", "queues", "wakes", "ups", 0 };
void inside_(void) { long f = file("/races.ko", 0), r = sys(finit_module, f, "", 0); tell("the module", r); sys(close, f); if (r) return; for (int i = 0; tests[i]; i++) ask(tests[i]); }
void inside_again(void) { for (int i = 0; tests[i]; i++) ask(tests[i]); tell("the module gone", sys(delete_module, "races", 04000)); }

/* a processor goes away and comes back while threads go on that may run anywhere, one that was bound to it, and a timer it was to ring */
static void busy(struct w *w) { while (!GET(&over)) { lock(&l_); sum_++; unlock(&l_); w->r[0]++; int fd[2]; if (sys(pipe2, fd, 0)) { w->r[1]++; continue; } sys(write, fd[1], "x", 1); char c = 0; if (sys(read, fd[0], &c, 1) != 1 || c != 'x') w->r[1]++; sys(close, fd[0]); sys(close, fd[1]); } }
static int off_, on_[2]; 
static void bound_(void) { pin(off_); u64 n = 0; struct { ts_t each, first; } t = { ms(0), ms(400) }; long f = sys(timerfd_create, 1, 0, 0); sys(timerfd_settime, f, 0, &t, 0); sys(write, on_[1], "r", 1); long r = sys(read, f, &n, 8); sys(exit_group, r == 8 && n == 1 ? here() == off_ ? 1 : 2 : 3); }
static char *path(int c, char *b) { memcpy(b, "/sys/devices/system/cpu/cpu0/online", 36); b[27] += c; return b; }
void gone_(void) {
  there(); char b[40]; over = l_ = sum_ = 0; tell("the first may go", file(path(0, b), 0) >= 0); if (cpus < 2) { tell("one processor alone", 0); return; } begin(busy, 0);
  for (int round = 0; round < 5; round++) for (int c = 1; c < cpus && c < 10; c++) {
    off_ = c; sys(pipe2, on_, 0); long p = child(bound_); char x; sys(read, on_[0], &x, 1); long r = say(path(c, b), "0"); int st = 0; read_all("/sys/devices/system/cpu/online"); s("cpu "); num(c); s(": away "); num(r); s(", there are "); for (char *q = text; *q && *q != '\n'; q++) put(*q); end();
    sys(wait4, p, &st, 0, 0); tell("  what was bound to it: 2 is rung, elsewhere", st >> 8 & 255); u64 m = 1UL << c; tell("  to be put there", sys(sched_setaffinity, 0, 8, &m)); r = say(path(c, b), "1"); pin(-1); tell("  back, and on it", r, pin(c), here()); pin(-1); sys(close, on_[0]); sys(close, on_[1]);
  }
  /* all but the first, one after the other, then back in the same order */
  for (int c = 1; c < cpus && c < 10; c++) tell("away", c, say(path(c, b), "0")); shown("/sys/devices/system/cpu/online"); for (int c = 1; c < cpus && c < 10; c++) tell("back", c, say(path(c, b), "1")); shown("/sys/devices/system/cpu/online");
  PUT(&over, 1); joined(); tell("the busy ones: lost, wrong", total(0) - sum_, total(1)); tell("none idle", total(0) > 1000);
}
