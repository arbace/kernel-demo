/* What a program finds at its start: run by others through execve(2), it says how its registers and settings are and ends. With "count" it reads the counter and ends by 5. It touches nothing. */
#include "parts.h"
#include "fp.h"
long *start_sp; const char *again_at, *a32_at; u64 first[32] __attribute__((used));
__attribute__((used)) void start(void) {
  u64 *r = first, any = 0; vecs v; store_vecs(&v); if (start_sp[0] > 1 && ((char *)start_sp[2])[0] == 'c') { u64 c; asm volatile("mrs %0, cntvct_el0" : "=r"(c)); C1(exit_group, 5); }
  for (int i = 0; i < 31; i++) any |= r[i]; tell("  a program begins: its registers are all 0, the stack a multiple of 16, the thread's register", 3, L(!any), L(((u64)start_sp & 15) == 0), tls());
  any = 0; for (int i = 0; i < 64; i++) any |= v.v[i]; tell("  its vectors are all 0, FPCR, FPSR", 3, L(!any), v.fpcr, v.fpsr);
  u64 m = 0; struct act a, b; mask(0, 0, &m); C4(rt_sigaction, SIGUSR1, 0, &a, 8); C4(rt_sigaction, SIGUSR2, 0, &b, 8); stack_t st; C2(sigaltstack, 0, &st);
  tell("  signals blocked, a handler, one ignored, a stack for them", 4, m, L(a.handler), L(b.handler), L(st.ss_flags)); tell("  tagged addresses, keys, the counter's right, no new rights", 4, C5(prctl, PR_GET_TAGGED_ADDR_CTRL, 0, 0, 0, 0), C5(prctl, PR_PAC_GET_ENABLED_KEYS, 0, 0, 0, 0), ({ int t = 0; C5(prctl, PR_GET_TSC, &t, 0, 0, 0); L(t); }), C5(prctl, PR_GET_NO_NEW_PRIVS, 0, 0, 0, 0));
  s("  HWCAP "); hex(aux(AT_HWCAP)); s(", HWCAP2 "); hex(aux(AT_HWCAP2)); tell(", a page, a signal's least stack, ticks, security", 4, aux(AT_PAGESZ), aux(AT_MINSIGSTKSZ), aux(AT_CLKTCK), aux(AT_SECURE)); C1(exit_group, 6); for (;;) ;
}
asm(".globl _start\n_start: stp x0, x1, [sp, #-16]\n ldr x0, =first\n add x0, x0, #16\n stp x2, x3, [x0], #16\n stp x4, x5, [x0], #16\n stp x6, x7, [x0], #16\n stp x8, x9, [x0], #16\n stp x10, x11, [x0], #16\n stp x12, x13, [x0], #16\n stp x14, x15, [x0], #16\n stp x16, x17, [x0], #16\n stp x18, x19, [x0], #16\n"
    " stp x20, x21, [x0], #16\n stp x22, x23, [x0], #16\n stp x24, x25, [x0], #16\n stp x26, x27, [x0], #16\n stp x28, x29, [x0], #16\n str x30, [x0]\n ldr x0, =first\n ldp x2, x3, [sp, #-16]\n stp x2, x3, [x0]\n mov x29, #0\n mov x30, #0\n mov x0, sp\n ldr x1, =start_sp\n str x0, [x1]\n bl start\n .ltorg\n");
