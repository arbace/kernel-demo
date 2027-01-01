/* prctl(2)'s settings of a process that arm64 answers for itself: tagged addresses, pointer authentication, speculation, vector lengths, and those that it must refuse. A line: the results in the order of the calls. */
#include "tries.h"
#include <asm/mman.h>
#define P(...) P_(__VA_ARGS__, 0, 0, 0, 0)
#define P_(o, a, b, c, d, ...) C5(prctl, o, a, b, c, d)
static long in_child(long (*f)(void)) { long p = C5(clone, SIGCHLD, 0, 0, 0, 0); int st = 0; if (!p) { C1(exit_group, f()); for (;;) ; } C4(wait4, p, &st, 0, 0); return st & 0x7f ? -(st & 0x7f) : st >> 8; }
static long tag_now(void) { return P(PR_GET_TAGGED_ADDR_CTRL); }
/* paciasp's kind among the hints: x17 signed by x16, then taken back; where there is no such thing both do nothing */
static u64 sign(u64 p, u64 by) { register u64 x17 asm("x17") = p, x16 asm("x16") = by; asm volatile("hint #8" : "+r"(x17) : "r"(x16)); return x17; }
static u64 unsign(u64 p, u64 by) { register u64 x17 asm("x17") = p, x16 asm("x16") = by; asm volatile("hint #12" : "+r"(x17) : "r"(x16)); return x17; }
static u64 a_signed; static long reads_ours(void) { return unsign(a_signed, 5) == (u64)&a_signed; }
static u64 wrong_auth(u64 a) { u64 v = unsign(a_signed ^ (1UL << 54), 5); GAVE = v == (u64)&a_signed; return 0; }
static long keys_now(void) { return P(PR_PAC_GET_ENABLED_KEYS) & 0xff; }
static long mdwe(void) {
  u8 *p = PAGES(1, 3, 0x22), *q = PAGES(1, 5, 0x22); long g0 = P(PR_GET_MDWE), a = P(PR_SET_MDWE, PR_MDWE_REFUSE_EXEC_GAIN), g = P(PR_GET_MDWE), x = C3(mprotect, p, 4096, 5), r = C6(mmap, 0, 4096, 7, 0x22, -1, 0), y = C3(mprotect, q, 4096, 5 | PROT_BTI), off = P(PR_SET_MDWE, 0);
  tell("memory never both written and run: before, set, now, made to run, both at once, already running, taken back", 7, g0, a, g, x, r, y, off); return 0;
}
static long ssb(void) {
  long g = P(PR_GET_SPECULATION_CTRL, PR_SPEC_STORE_BYPASS), d = P(PR_SET_SPECULATION_CTRL, 0, PR_SPEC_DISABLE), g1 = P(PR_GET_SPECULATION_CTRL, 0), e = P(PR_SET_SPECULATION_CTRL, 0, PR_SPEC_ENABLE), g2 = P(PR_GET_SPECULATION_CTRL, 0), n = P(PR_SET_SPECULATION_CTRL, 0, PR_SPEC_DISABLE_NOEXEC), f = P(PR_SET_SPECULATION_CTRL, 0, PR_SPEC_FORCE_DISABLE), g3 = P(PR_GET_SPECULATION_CTRL, 0), e2 = P(PR_SET_SPECULATION_CTRL, 0, PR_SPEC_ENABLE);
  tell("store bypass: now, off, now, on, now, off until exec, off for good, now, on", 9, g, d, g1, e, g2, n, f, g3, e2); return 0;
}
static long feels(void) { u64 w = 0; return C1(uname, (u64)PAGES(1, 3, 0x22) | 1UL << 56) == 0; }

void settings(void) {
  catch_all();
  tell("tagged addresses: now, given, now, a bit that is none, a third argument, now", 6, tag_now(), P(PR_SET_TAGGED_ADDR_CTRL, 1), tag_now(), P(PR_SET_TAGGED_ADDR_CTRL, 1UL << 40), P(PR_SET_TAGGED_ADDR_CTRL, 1, 1), tag_now());
  tell("get with an argument", 1, P(PR_GET_TAGGED_ADDR_CTRL, 1)); tell("a child has it: says so, and uses it", 2, in_child(tag_now), in_child(feels));
  tell("tag checks: at once, later, both, with every tag, stores only", 5, P(PR_SET_TAGGED_ADDR_CTRL, 1 | PR_MTE_TCF_SYNC), P(PR_SET_TAGGED_ADDR_CTRL, 1 | PR_MTE_TCF_ASYNC), P(PR_SET_TAGGED_ADDR_CTRL, 1 | PR_MTE_TCF_MASK), P(PR_SET_TAGGED_ADDR_CTRL, 1 | PR_MTE_TAG_MASK), P(PR_SET_TAGGED_ADDR_CTRL, 1 | PR_MTE_STORE_ONLY));
  tell("taken, now", 2, P(PR_SET_TAGGED_ADDR_CTRL, 0), tag_now());

  long pac = !!(aux(AT_HWCAP) & HWCAP_PACA); tell("pointer authentication: the machine has it", 2, pac, L(!!(aux(AT_HWCAP) & HWCAP_PACG)));
  tell("keys in use, all but one, now, none, now, all", 6, P(PR_PAC_GET_ENABLED_KEYS), P(PR_PAC_SET_ENABLED_KEYS, 0xf, 0xd), P(PR_PAC_GET_ENABLED_KEYS), P(PR_PAC_SET_ENABLED_KEYS, 0xf, 0), keys_now(), P(PR_PAC_SET_ENABLED_KEYS, 0xf, 0xf));
  tell("wrong: a value beyond its mask, the generic key, a fourth argument", 3, P(PR_PAC_SET_ENABLED_KEYS, 1, 2), P(PR_PAC_SET_ENABLED_KEYS, 16, 16), P(PR_PAC_SET_ENABLED_KEYS, 1, 1, 1));
  a_signed = sign((u64)&a_signed, 5); tell("a pointer signed and taken back, by ourselves, by a child", 3, L(unsign(a_signed, 5) == (u64)&a_signed), in_child(reads_ours), L(sign((u64)&a_signed, 5) == a_signed));
  P(PR_PAC_SET_ENABLED_KEYS, 0xf, 0xe); tell("its key out of use: signing does nothing", 1, L(sign((u64)&a_signed, 5) == (u64)&a_signed)); P(PR_PAC_SET_ENABLED_KEYS, 0xf, 0xf); tell("in use again, the same key", 1, L(unsign(a_signed, 5) == (u64)&a_signed));
  TRY("a signature changed by a bit", wrong_auth, 0, 1);
  tell("new keys: one, the generic one, all, none that is", 4, P(PR_PAC_RESET_KEYS, PR_PAC_APIBKEY), P(PR_PAC_RESET_KEYS, PR_PAC_APGAKEY), P(PR_PAC_RESET_KEYS, 0), P(PR_PAC_RESET_KEYS, 0x20)); a_signed = sign((u64)&a_signed, 5); tell("signed and taken back by them", 1, L(unsign(a_signed, 5) == (u64)&a_signed));

  in_child(ssb); tell("branches: now, off, on", 3, P(PR_GET_SPECULATION_CTRL, 1), P(PR_SET_SPECULATION_CTRL, 1, PR_SPEC_DISABLE), P(PR_SET_SPECULATION_CTRL, 1, PR_SPEC_ENABLE)); tell("the first cache's flush, a kind that is none, an argument too many", 3, P(PR_GET_SPECULATION_CTRL, 2), P(PR_GET_SPECULATION_CTRL, 99), P(PR_GET_SPECULATION_CTRL, 0, 1));
  tell("SVE's length: now, 16, 17, until exec", 4, P(PR_SVE_GET_VL), P(PR_SVE_SET_VL, 16), P(PR_SVE_SET_VL, 17), P(PR_SVE_SET_VL, 32 | PR_SVE_SET_VL_ONEXEC)); tell("SME's: now, 16", 2, P(PR_SME_GET_VL), P(PR_SME_SET_VL, 16));
  u64 w = 0; tell("shadow stack: state, on, lock", 3, P(PR_GET_SHADOW_STACK_STATUS, &w), P(PR_SET_SHADOW_STACK_STATUS, 1), P(PR_LOCK_SHADOW_STACK_STATUS, 1));
  int v = 0; tell("other machines': unaligned get, set, endian, floating point's emulation, vectors of riscv", 5, P(PR_GET_UNALIGN, &v), P(PR_SET_UNALIGN, 1), P(PR_GET_ENDIAN, &v), P(PR_GET_FPEMU, &v), P(PR_RISCV_V_GET_CONTROL)); tell("a number that is none", 1, P(9999));
  in_child(mdwe); tell("new rights: now, given up, now, taken back", 4, P(PR_GET_NO_NEW_PRIVS), P(PR_SET_NO_NEW_PRIVS, 1), P(PR_GET_NO_NEW_PRIVS), P(PR_SET_NO_NEW_PRIVS, 0)); tell("dumpable: now, off, now, 7", 4, P(PR_GET_DUMPABLE), P(PR_SET_DUMPABLE, 0), P(PR_GET_DUMPABLE), P(PR_SET_DUMPABLE, 7));
}
