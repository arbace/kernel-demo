/* What belongs to a thread and must stay its own: the TLS register, the 32 vector registers with FPCR and FPSR, the general ones, over calls, signals, fork, clone and switches. clone(2), execve(2), personality(2). */
#include "tries.h"
#include "fp.h"
#include <linux/personality.h>
#include <linux/utsname.h>
static vecs mine, seen, other;
static void upsets(int sig) { pattern(&other, 77); load_vecs(&other); set_tls(0x5151); }
static long wait_for(long p) { int st = 0; long k = C4(wait4, p, &st, 0, 0); return k != p ? k : st & 0x7f ? -1000 - (st & 0x7f) : st >> 8 & 255; }
#define CHILD(flags, body) ({ long p_ = C5(clone, (flags) | SIGCHLD, 0, 0, 0, 0); if (!p_) { body; C1(exit_group, 0); for (;;) ; } p_ < 0 ? p_ : wait_for(p_); })

struct pair { u64 seed; long wrong, rounds; vecs want, got; };
static void keeps(void *a) {
  struct pair *p = a; u64 my = tls(); pattern(&p->want, p->seed);
  for (int i = 0; i < 300; i++) { load_vecs(&p->want); C0(sched_yield); store_vecs(&p->got); p->wrong += differ(&p->want, &p->got) + (tls() != my); p->rounds++; }
}
static void works(void *a) {     /* no call between: the timer alone switches */
  struct pair *p = a; pattern(&p->want, p->seed); long till = now_ms() + 60;
  while (now_ms() < till) { load_vecs(&p->want); for (volatile int k = 0; k < 20000; k++) ; store_vecs(&p->got); p->wrong += differ(&p->want, &p->got); p->rounds++; }
}
static struct pair two[2]; static struct thread th[2]; static u64 tcb[2];
static long tls_thread(struct thread *t, job *f, void *arg, u64 at) {
  u64 *top = (u64 *)(t->stack + sizeof t->stack) - 2; top[0] = (u64)f; top[1] = (u64)arg; t->id = -1;
  return t->made = begin_thread(CLONE_VM | CLONE_FS | CLONE_FILES | CLONE_SIGHAND | CLONE_THREAD | CLONE_SYSVSEM | CLONE_SETTLS | CLONE_PARENT_SETTID | CLONE_CHILD_CLEARTID, top, &t->id, (void *)at, &t->id);
}
static u64 seen_tls; static void says_tls(void *a) { seen_tls = tls(); set_tls(3); }
/* x1 to x7 and x9 to x30, and the flags, over a call of number N: how many changed */
long over_a_call(long n);
asm(".text\n.type over_a_call, %function\nover_a_call: stp x29, x30, [sp, #-96]!\n stp x19, x20, [sp, #16]\n stp x21, x22, [sp, #32]\n stp x23, x24, [sp, #48]\n stp x25, x26, [sp, #64]\n stp x27, x28, [sp, #80]\n mov x8, x0\n"
    ".irp r, 1,2,3,4,5,6,7,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30\n mov x\\r, #(0x100 + \\r)\n.endr\n mov x0, #0xa0000000\n msr nzcv, x0\n mov x0, #0\n svc #0\n mrs x0, nzcv\n lsr x0, x0, #28\n cmp x0, #10\n cset x0, ne\n"
    ".irp r, 1,2,3,4,5,6,7,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30\n cmp x\\r, #(0x100 + \\r)\n cinc x0, x0, ne\n.endr\n ldp x19, x20, [sp, #16]\n ldp x21, x22, [sp, #32]\n ldp x23, x24, [sp, #48]\n ldp x25, x26, [sp, #64]\n ldp x27, x28, [sp, #80]\n ldp x29, x30, [sp], #96\n ret\n");

void states(void) {
  long a, b; tell("a thread's register at the start", 1, tls()); set_tls(0x1234567); a = C0(getppid); tell("over a call", 1, L(tls() == 0x1234567));
  tell("a child has it, its own is its own", 2, CHILD(0, long k = tls() == 0x1234567; set_tls(9); C0(sched_yield); C1(exit_group, k * 10 + (tls() == 9))), L(tls() == 0x1234567));
  a = tls_thread(&th[0], says_tls, 0, 0xabcdef0); tell("a thread made with one of its own", 4, L(a > 0), gone(&th[0]), L(seen_tls == 0xabcdef0), L(tls() == 0x1234567));
  a = start_thread(&th[0], says_tls, 0); tell("one made without: it has ours", 2, gone(&th[0]), L(seen_tls == 0x1234567));
  long p = C5(clone, CLONE_SETTLS | SIGCHLD, 0, 0, 0x777, 0); if (!p) { C1(exit_group, tls() == 0x777); for (;;) ; } tell("a process made with one", 1, wait_for(p));
  p = C5(clone, CLONE_VM | CLONE_VFORK | SIGCHLD, (u64)th[1].stack + 16000, 0, 0, 0); if (!p) { register long x8 asm("x8") = 94, x0 asm("x0") = 21; asm volatile("svc 0" :: "r"(x8), "r"(x0)); } tell("vfork's way, a stack of its own", 1, wait_for(p));
  tell("wrong flags: a thread without its signals, those without memory, two parents", 3, C5(clone, CLONE_THREAD, 0, 0, 0, 0), C5(clone, CLONE_SIGHAND | SIGCHLD, 0, 0, 0, 0), C5(clone, CLONE_FS | CLONE_NEWNS | SIGCHLD, 0, 0, 0, 0));
  struct clone_args ca; memset(&ca, 0, sizeof ca); ca.exit_signal = SIGCHLD; ca.flags = CLONE_SETTLS; ca.tls = 0x888; p = C2(clone3, &ca, sizeof ca); if (!p) { C1(exit_group, tls() == 0x888); for (;;) ; } tell("clone3 with one", 1, wait_for(p));
  ca.stack = (u64)th[1].stack; tell("clone3, a stack without a size, a size too small", 2, C2(clone3, &ca, sizeof ca), C2(clone3, &ca, 8));

  tell("general registers changed over getppid, getpid, a number that is none", 3, over_a_call(__NR_getppid), over_a_call(__NR_sched_yield), over_a_call(5000));
  tell("a child's over its first return", 1, CHILD(0, C1(exit_group, over_a_call(__NR_getpid))));

  pattern(&mine, 1); load_vecs(&mine); C0(getppid); store_vecs(&seen); tell("vectors over a call", 1, differ(&mine, &seen));
  load_vecs(&mine); nap(3); store_vecs(&seen); tell("over a sleep", 1, differ(&mine, &seen));
  load_vecs(&mine); p = C5(clone, SIGCHLD, 0, 0, 0, 0); store_vecs(&seen); if (!p) { long k = differ(&mine, &seen); pattern(&other, 2); load_vecs(&other); C0(sched_yield); store_vecs(&seen); C1(exit_group, k * 10 + differ(&other, &seen)); for (;;) ; } tell("over fork: ours, the child's", 2, differ(&mine, &seen), wait_for(p));
  load_vecs(&mine); C0(getppid); p = C5(clone, SIGCHLD, 0, 0, 0, 0); store_vecs(&seen); if (!p) { C1(exit_group, differ(&mine, &seen)); for (;;) ; } wait_for(p); store_vecs(&seen); tell("after the child's end", 1, differ(&mine, &seen));
  on(SIGUSR1, upsets, 0, 0); set_tls(0x99); load_vecs(&mine); me(SIGUSR1); store_vecs(&seen); tell("a handler upsets them: vectors come back, the thread's register doesn't", 2, differ(&mine, &seen), L(tls() == 0x5151));
  u64 cpu0 = 1, all; a = C3(sched_getaffinity, 0, 8, &all); b = C3(sched_setaffinity, 0, 8, &cpu0); tell("one processor", 2, L(a > 0), b);
  for (int i = 0; i < 2; i++) { two[i].seed = 3 + i; tls_thread(&th[i], keeps, &two[i], (u64)&tcb[i]); } a = gone(&th[0]) + gone(&th[1]); tell("two threads that give way 300 times: ended, wrong, rounds", 3, a, two[0].wrong + two[1].wrong, two[0].rounds + two[1].rounds);
  memset(two, 0, sizeof two); for (int i = 0; i < 2; i++) { two[i].seed = 5 + i; tls_thread(&th[i], works, &two[i], (u64)&tcb[i]); } a = gone(&th[0]) + gone(&th[1]); tell("two that work 60 ms without a call between: ended, wrong", 2, a, two[0].wrong + two[1].wrong);
  long c = C5(clone, SIGCHLD, 0, 0, 0, 0); two[0].wrong = 0; two[0].seed = c ? 8 : 9; keeps(&two[0]); if (!c) { C1(exit_group, two[0].wrong != 0); for (;;) ; } tell("two processes: ours, the child's", 2, two[0].wrong, wait_for(c));
  C3(sched_setaffinity, 0, 8, &all); memset(two, 0, sizeof two); for (int i = 0; i < 2; i++) { two[i].seed = 11 + i; tls_thread(&th[i], keeps, &two[i], (u64)&tcb[i]); } a = gone(&th[0]) + gone(&th[1]); tell("two threads on every processor there is", 2, a, two[0].wrong + two[1].wrong);

  tell("personality: now, by a 32-bit program's, as before", 3, C1(personality, 0xffffffff), CHILD(0, struct new_utsname u; long r = C1(personality, PER_LINUX32); C1(uname, &u); C1(exit_group, r < 0 ? 100 - r : u.machine[4] == '8' ? 1 : 2)), C1(personality, 0xffffffff));
}
