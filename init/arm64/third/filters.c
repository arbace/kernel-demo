/* System calls refused, answered and changed by a filter of the process's own: seccomp(2), bpf's classic instructions. */
#include "tries.h"
#include <linux/filter.h>
#include <linux/seccomp.h>
#include <linux/audit.h>
#define ST(c, k) { c, 0, 0, k }
static int st; static long end_of_child(long p) { C4(wait4, p, &st, 0, 0); return st & 0x7f ? -(st & 0x7f) : st >> 8; }
/* ANSWER for the call NR, everything else goes through */
static long filter(u32 nr, u32 answer, u32 flags) {
  struct sock_filter f[] = { ST(BPF_LD | BPF_W | BPF_ABS, 4), { BPF_JMP | BPF_JEQ | BPF_K, 1, 0, AUDIT_ARCH_AARCH64 }, ST(BPF_RET | BPF_K, SECCOMP_RET_KILL_PROCESS), ST(BPF_LD | BPF_W | BPF_ABS, 0), { BPF_JMP | BPF_JEQ | BPF_K, 0, 1, nr }, ST(BPF_RET | BPF_K, answer), ST(BPF_RET | BPF_K, SECCOMP_RET_ALLOW) };
  struct sock_fprog p = { sizeof f / sizeof *f, f }; return C3(seccomp, SECCOMP_SET_MODE_FILTER, flags, &p);
}
static siginfo_t got; static u64 got_x0; static void sys(int sig, siginfo_t *i, void *v) { got = *i; got_x0 = ((struct ucontext *)v)->uc_mcontext.regs[0]; ((struct ucontext *)v)->uc_mcontext.regs[0] = 4242; }
static long one(int k) {
  C5(prctl, PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0);
  switch (k) {
    case 0: return filter(__NR_getppid, SECCOMP_RET_ERRNO | 99, 0) ? 1 : C0(getppid) == -99 && C0(getpid) > 0 ? 42 : 2;
    case 1: on(SIGSYS, sys, SA_SIGINFO, 0); filter(__NR_getppid, SECCOMP_RET_TRAP | 7, 0); { long r = C6(getppid, 11, 0, 0, 0, 0, 0); return r == 4242 && got.si_signo == SIGSYS && got.si_code == 1 && got.si_syscall == __NR_getppid && got.si_arch == AUDIT_ARCH_AARCH64 && got.si_errno == 7 ? got_x0 == 11 ? 42 : 43 : 2; }
    case 2: filter(__NR_getppid, SECCOMP_RET_KILL_PROCESS, 0); C0(getppid); return 3;
    case 3: filter(__NR_getppid, SECCOMP_RET_TRACE | 5, 0); return C0(getppid) == -38 ? 42 : 4;
    case 4: filter(__NR_getppid, SECCOMP_RET_LOG, 0); return C0(getppid) > 0 ? 42 : 5;
    case 5: filter(__NR_getppid, SECCOMP_RET_ERRNO | 5, 0); filter(__NR_getppid, SECCOMP_RET_ERRNO | 6, 0); filter(__NR_getpid, SECCOMP_RET_ERRNO | 7, 0); return C0(getppid) == -6 && C0(getpid) == -7 ? 42 : 6;
    case 6: filter(-1, SECCOMP_RET_ERRNO | 8, 0); return call6(-1, 0, 0, 0, 0, 0, 0) == -8 && call6(5000, 0, 0, 0, 0, 0, 0) == -38 ? 42 : 7;
    case 7: C2(seccomp, 9, 0); return -C3(seccomp, SECCOMP_SET_MODE_FILTER, 1 << 20, 0);
    case 8: C3(seccomp, SECCOMP_SET_MODE_STRICT, 0, 0); { register long x8 asm("x8") = __NR_exit, x0 asm("x0") = 42; asm volatile("svc 0" :: "r"(x8), "r"(x0)); } return 8;
    default: C3(seccomp, SECCOMP_SET_MODE_STRICT, 0, 0); C0(getppid); return 9;
  }
}
void filters(void) {
  static const char *w[] = { "an error of the filter's", "a signal, its four words, its changed answer", "the end", "to a tracer that isn't", "a note in the log", "the last of two filters first", "the call -1, and one that is none", "flags that are none", "strict: exit", "strict: another call" };
  struct { unsigned long a, b; } none = { 0, 0 }; C4(prlimit64, 0, 4, &none, 0);
  for (int k = 0; k < 10; k++) { long p = C5(clone, SIGCHLD, 0, 0, 0, 0); if (!p) { C1(exit_group, one(k)); for (;;) ; } tell(w[k], 1, end_of_child(p)); }
}
