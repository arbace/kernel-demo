/* What only later processors have, each asked for by what the kernel says the processor can (getauxval(3)): signed addresses, branch targets, tags, copies by one instruction, keys for pages, a stack of returns, long vectors. */
#include "abi.h"
asm(".arch armv9.4-a+sve+sve2+memtag+pauth+mops+gcs+sme\n");
static volatile int sig, code; static volatile u64 where;
static void caught(int n, info_t *i, ctx_t *c) { sig = n; code = i->code; where = i->addr; c->sp = c->x[9]; c->pc = c->x[30]; c->pstate &= ~(3UL << 10); }
#define SAYS(w) tell(w, L(sig), L(code))
long signed_wrong(void), tagged(void *p), copies(void *d, const void *a, u64 n), copies_other(void *d, const void *a, u64 n), sets_other(void *d, u64 n); void returns_wrong(void); long has_sve(u64 *a);
asm(".text\n.globl signed_wrong, copies, copies_other, sets_other, returns_wrong, has_sve\n"
    "signed_wrong: mov x9, sp\n mov x11, x30\n mov x10, #7\n paciza x10\n eor x10, x10, #(1 << 54)\n autiza x10\n mov x30, x11\n mov x0, #1\n ret\n"
    "copies: cpyfp [x0]!, [x1]!, x2!\n cpyfm [x0]!, [x1]!, x2!\n cpyfe [x0]!, [x1]!, x2!\n mov x0, x2\n ret\n"
    /* into the middle, with registers as the other of the two ways of doing it leaves them: the kernel puts them right and begins again */
    "copies_other: mov x3, #1\n lsl x3, x3, #63\n adds x3, x3, x3\n b 1f\n cpyfp [x0]!, [x1]!, x2!\n1: cpyfm [x0]!, [x1]!, x2!\n cpyfe [x0]!, [x1]!, x2!\n mov x0, x2\n ret\n"
    "sets_other: mov x4, #0x5a\n mov x3, #1\n lsl x3, x3, #63\n adds x3, x3, x3\n b 1f\n setp [x0]!, x1!, x4\n1: setm [x0]!, x1!, x4\n sete [x0]!, x1!, x4\n mov x0, x1\n ret\n"
    "returns_wrong: mov x0, #75\n mov x1, #1\n mov x2, #0\n mov x3, #0\n mov x4, #0\n mov x8, #167\n svc 0\n cbnz x0, 2f\n bl 1f\n nop\n1: adr x30, 2f\n ret\n2: mov x8, #94\n mov x0, #7\n svc 0\n"
    "has_sve: ptrue p0.b\n index z3.d, #0, #1\n cntb x0\n brk #0x222\n st1d z3.d, p0, [x9]\n ret\n");
static void on_returns(void) { returns_wrong(); }
static void vectors(void) { sys(ptrace, TRACEME, 0, 0, 0); has_sve(0); }
static void streams(void) { sys(ptrace, TRACEME, 0, 0, 0); asm volatile("smstart\n brk #0x223\n smstop" ::: "memory"); }
static u8 b[1 << 17] __attribute__((aligned(16)));
static void sets(const char *w, void (*f)(void), const int *k) {
  long p = child(f); end_of(w, state(p, 0)); s("  its sets, result/length, and written back:"); for (; *k; k++) { u64 n = sizeof b; long e = set_of(GETSET, p, *k, b, &n); s(" "); hex(*k); put(' '); num(e); put('/'); num(n); if (!e) { put(' '); num(set_of(SETSET, p, *k, b, &n)); } }
  end(); u64 n = sizeof b; if (!set_of(GETSET, p, 0x405, b, &n) && *(u32 *)b > 16) { u32 *h = (u32 *)b; ((u16 *)h)[4] = 16; h[0] = 16; n = 16; tell("  the vectors made shorter: set, length now", set_of(SETSET, p, 0x405, b, &n), (n = sizeof b, set_of(GETSET, p, 0x405, b, &n), L(((u16 *)b)[4]))); }
  sys(kill, p, KILL); state(p, 0);
}
void beyond(void) {
  static u8 alt[65536]; u64 a[3] = { (u64)alt, 0, sizeof alt }; sys(sigaltstack, a, 0); on(ILL, caught, SIGINFO | ONSTACK); on(SEGV, caught, SIGINFO | ONSTACK); on(BUS, caught, SIGINFO | ONSTACK); int any = 0; static u8 from[3000], to[3000]; for (int k = 0; k < 3000; k++) from[k] = k * 7;
  if (hwcap >> 30 & 1) { any = 1; sig = code = 0; long r = signed_wrong(); SAYS("an address with a wrong signature: signal, code"); tell("  keys anew, one off", sys(prctl, 54, 0, 0, 0, 0), sys(prctl, 60, 2, 0, 0, 0)); }
  if (hwcap2 >> 17 & 1) { any = 1; sig = code = 0; u32 *p = map(4096, 3); p[0] = 0xd503201f; p[1] = 0xd65f03c0; p[2] = 0xd503245f; p[3] = 0xd65f03c0; long r = sys(mprotect, p, 4096, 0x15); asm volatile("mov x9, sp\n blr %0" :: "r"(p) : "x9", "x30", "memory"); tell("a page for branch targets", r); SAYS("  a jump to none: signal, code"); sig = code = 0; asm volatile("mov x9, sp\n blr %0" :: "r"(p + 2) : "x9", "x30", "memory"); SAYS("  a jump to one"); }
  if (hwcap2 >> 18 & 1) {
    any = 1; long r = sys(prctl, 55, 1 | 1 << 1 | 0xfffe << 3, 0, 0, 0); u8 *p = map(4096, 0x23); u64 q = (u64)p | 3UL << 56; asm volatile(".arch_extension memtag\n stg %0, [%0]\n mov x9, sp" :: "r"(q) : "memory", "x9"); *(volatile u8 *)q = 5; tell("tags: on, a page with them, its own tag", r, L(L(p) > 0), L(*(volatile u8 *)q)); sig = code = 0;
    asm volatile("mov x9, sp\n adr x30, 1f\n strb wzr, [%0]\n1:" :: "r"((u64)p | 4UL << 56) : "x9", "x30", "memory"); SAYS("  another tag: signal, code"); tell("  told", sys(prctl, 56, 0, 0, 0, 0)); sys(prctl, 55, 0, 0, 0, 0);
  }
  if (hwcap2 >> 43 & 1) { any = 1; long r = copies(to, from, 3000); tell("a copy by three instructions: left, right", r, L(same(to, from, 3000))); memset(to, 0, 3000); r = copies_other(to, from, 3000); tell("  begun in the middle", r, L(same(to, from, 3000))); r = sets_other(to, 3000); long good = 0; for (int k = 0; k < 3000; k++) good += to[k] == 0x5a; tell("  and a filling", r, good); }
  if (hwcap2 >> 63) { any = 1; long k = sys(pkey_alloc, 0, 0); u8 *p = map(4096, 3); long r = sys(pkey_mprotect, p, 4096, 3, k); sig = code = 0; asm volatile("mov x9, sp\n adr x30, 1f\n mrs x10, s3_3_c10_c2_4\n lsl x11, %1, #2\n mov x12, #15\n lsl x12, x12, x11\n bic x10, x10, x12\n msr s3_3_c10_c2_4, x10\n isb\n strb wzr, [%0]\n1:" :: "r"(p), "r"(k) : "x9", "x10", "x11", "x12", "x30", "memory"); tell("a key: number, given to a page", k, r); SAYS("  forbidden by the key: signal, code"); }
  if (hwcap >> 32 & 1) { any = 1; end_of("a return to a place that wasn't called", state(child(on_returns), 0)); }
  if (hwcap >> 22 & 1) { any = 1; tell("SVE's length made 16, told", sys(prctl, 50, 16, 0, 0, 0), sys(prctl, 51, 0, 0, 0, 0)); static const int k[] = { 0x405, 0x406, 0x407, 0x408, 0x409, 0x40a, 0x40b, 0x40c, 0x40d, 0x40e, 0x40f, 0x410, 2, 0 }; sets("one with long vectors in use", vectors, k); if (hwcap2 >> 23 & 1) sets("one that streams", streams, k); }
  if (!any) { s("none of them here"); end(); }
}
