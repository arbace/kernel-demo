/* An instruction tried: attempt(f, arg) calls f(arg) and comes back also when it faults; what the signal said is in `hit`. By hand from sigaction(2), sigaltstack(2) and the arm64 signal frame's description
   in <asm/sigcontext.h>. */
#include "parts.h"
static u64 keep[16] __attribute__((used));
static struct { int sig, code, num; u64 addr, pc, esr; } hit;
static u8 other_stack[32768] __attribute__((aligned(16)));
long attempt(void *f, u64 arg);
extern char attempt_back[];
asm(".text\n.type attempt, %function\nattempt: ldr x2, =keep\n stp x19, x20, [x2]\n stp x21, x22, [x2, #16]\n stp x23, x24, [x2, #32]\n stp x25, x26, [x2, #48]\n stp x27, x28, [x2, #64]\n stp x29, x30, [x2, #80]\n"
    " mov x3, sp\n str x3, [x2, #96]\n str x3, [x2, #112]\n mov x9, x0\n mov x0, x1\n blr x9\n ldr x2, =keep\n str x0, [x2, #104]\n mov x0, #0\n"
    "attempt_back: ldr x2, =keep\n ldp x19, x20, [x2]\n ldp x21, x22, [x2, #16]\n ldp x23, x24, [x2, #32]\n ldp x25, x26, [x2, #48]\n ldp x27, x28, [x2, #64]\n ldp x29, x30, [x2, #80]\n"
    " str xzr, [x2, #112]\n ldr x3, [x2, #96]\n mov sp, x3\n ret\n .ltorg\n");
#define GAVE keep[13]
static void struck(int sig, siginfo_t *i, void *v) {
  struct ucontext *c = v; u8 *r = c->uc_mcontext.__reserved;
  hit.sig = sig; hit.code = i->si_code; hit.addr = (u64)i->si_addr; hit.pc = c->uc_mcontext.pc; hit.num = i->si_errno; hit.esr = 0;
  for (;;) { u32 *m = (u32 *)r; if (!m[0] || m[1] < 8) break; if (m[0] == ESR_MAGIC) hit.esr = *(u64 *)(r + 8); r += m[1]; }
  if (!keep[14]) { at = 0; tell("A FAULT OUTSIDE A TRY: signal, code, address, at", 4, L(sig), L(i->si_code), hit.addr, hit.pc); C1(exit_group, 90); }
  c->uc_mcontext.pc = (u64)attempt_back; c->uc_mcontext.regs[0] = 1; c->uc_mcontext.pstate &= 0xf0000000;
}
static void catch_all(void) {
  stack_t st = { other_stack, 0, sizeof other_stack }; C2(sigaltstack, &st, 0);
  int k[] = { SIGILL, SIGTRAP, SIGBUS, SIGSEGV, SIGSYS, SIGFPE }; for (int i = 0; i < 6; i++) on(k[i], struck, SA_SIGINFO | SA_ONSTACK | SA_NODEFER, 0);
}
/* what came of it: a value (how = 1: said, 2: only that there is one) or the signal */
static void came(const char *w, long hurt, u64 given, int how) {
  s(w); s(": ");
  if (!hurt) { if (how == 1) hex(GAVE); else s("done"); }
  else {
    s("signal "); num(hit.sig); s(", code "); num(hit.code); s(hit.addr == hit.pc ? ", at the instruction" : hit.addr == given ? ", at the address" : !hit.addr ? ", at no address" : ", at another address");
    if (hit.esr) { u64 ec = hit.esr >> 26 & 63; s(", class "); hex(ec); if (ec == 0x24 || ec == 0x20) { s(hit.esr & 0x40 && ec == 0x24 ? ", a write, " : ", a read or a fetch, "); hex(hit.esr & 0x3c); } }
  }
  end();
}
#define TRY(w, f, a, how) ({ u64 a_ = (u64)(a); came(w, attempt((void *)(f), a_), a_, how); })
#define PAGES(n, prot, flags) ((u8 *)C6(mmap, 0, (n) * 4096, prot, flags, -1, 0))
