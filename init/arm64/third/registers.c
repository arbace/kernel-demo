/* A stopped child's register sets, each read whole, in part, too long, and written: ptrace(2)'s PTRACE_GETREGSET and SETREGSET with the note types of <linux/elf.h>. The child checks what it was given. */
#include "follow.h"
static const struct { const char *w; int nt, whole; } sets[] = { { "general", NT_PRSTATUS, 272 }, { "vectors", NT_PRFPREG, 528 }, { "thread", NT_ARM_TLS, 16 }, { "breakpoints", NT_ARM_HW_BREAK, 264 }, { "watchpoints", NT_ARM_HW_WATCH, 264 }, { "call number", NT_ARM_SYSTEM_CALL, 4 },
  { "SVE", NT_ARM_SVE, 8192 }, { "authentication's masks", NT_ARM_PAC_MASK, 16 }, { "address keys", NT_ARM_PACA_KEYS, 64 }, { "generic key", NT_ARM_PACG_KEYS, 16 }, { "tagged addresses", NT_ARM_TAGGED_ADDR_CTRL, 8 }, { "keys in use", NT_ARM_PAC_ENABLED_KEYS, 8 },
  { "streaming SVE", NT_ARM_SSVE, 8192 }, { "ZA", NT_ARM_ZA, 8192 }, { "ZT", NT_ARM_ZT, 64 }, { "FPMR", NT_ARM_FPMR, 8 }, { "POE", NT_ARM_POE, 8 }, { "GCS", NT_ARM_GCS, 24 }, { "a 32-bit program's VFP", NT_ARM_VFP, 260 }, { "a type that is none", 0x999, 64 } };
static u8 buf[8192 + 16] __attribute__((aligned(16)));
static vecs a, b, c; static volatile u64 word;
static void stands_there(void) {
  set_tls(0x12345678); pattern(&a, 21); load_vecs(&a);
  register u64 x0 asm("x0") = C0(getpid), x8 asm("x8") = __NR_kill, x1 asm("x1") = SIGSTOP, x20 asm("x20") = 0x2020, x21 asm("x21") = 0x2121;
  asm volatile("msr nzcv, %4\n svc 0" : "+r"(x0), "+r"(x20), "+r"(x21) : "r"(x8), "r"(0x60000000UL), "r"(x1) : "memory", "cc");   /* the parent changes x20, the vectors, the thread's register */
  u64 seen = x20; store_vecs(&b); pattern(&c, 22); c.fpcr = 0; C1(exit_group, (seen == 0x3030) + 2 * (differ(&b, &c) == 0) + 4 * (tls() == 0x87654321));
}
static void ends_at(void) { asm volatile("mov x0, #55\n mov x8, #94\n svc 0" ::: "x0", "x8"); }
static void simply(void) { me(SIGSTOP); }
static void signs(void) { me(SIGSTOP); C1(exit_group, C5(prctl, PR_GET_TAGGED_ADDR_CTRL, 0, 0, 0, 0) + 16 * (C5(prctl, PR_PAC_GET_ENABLED_KEYS, 0, 0, 0, 0) & 15)); }

void registers(void) {
  long p = child(stands_there), k, n; end_of("a child stands", state(p));
  for (u64 i = 0; i < sizeof sets / sizeof *sets; i++) {
    memset(buf, 0xee, sizeof buf); k = get_set(p, sets[i].nt, buf, sets[i].whole); n = got_n; s(sets[i].w); s(": whole "); num(k); put('/'); num(k ? 0 : n); u64 first = *(u64 *)buf; long whole = k;
    k = get_set(p, sets[i].nt, buf, 8192); s(", too long "); num(k); put('/'); num(k ? 0 : got_n); k = get_set(p, sets[i].nt, buf, 8); s(", 8 bytes "); num(k); put('/'); num(k ? 0 : got_n);
    k = get_set(p, sets[i].nt, buf, 3); s(", 3 bytes "); num(k); k = get_set(p, sets[i].nt, buf, 0); s(", none "); num(k); k = get_set(p, sets[i].nt, (void *)16, sets[i].whole); s(", to 16 "); num(k);
    if (!whole && sets[i].nt != NT_ARM_PACA_KEYS && sets[i].nt != NT_ARM_PACG_KEYS && sets[i].nt != NT_ARM_SVE && sets[i].nt != NT_ARM_SSVE) s(", begins "), hex(sets[i].nt == NT_ARM_SYSTEM_CALL ? (u32)first : first); end();
  }
  tell("the list's own address is bad", 1, C4(ptrace, PTRACE_GETREGSET, p, 1, 16));
  k = get(p); tell("general: x20, x21, x8, flags", 5, k, regs.regs[20], regs.regs[21], regs.regs[8], regs.pstate >> 28);
  struct user_pt_regs was = regs;
  regs.pstate = was.pstate | 5; tell("as if at EL1", 1, put_regs(p)); regs.pstate = was.pstate | 0x3c0; k = put_regs(p); get(p); tell("interrupts masked: result, now", 2, k, regs.pstate & 0x3c0); regs = was; regs.pstate |= 0x10; tell("as if a 32-bit program", 1, put_regs(p));
  regs = was; regs.pstate = was.pstate | 1UL << 21; k = put_regs(p); get(p); tell("a step in its state: result, now", 2, k, regs.pstate >> 21 & 1); regs = was; regs.pstate = 0x60000000; regs.regs[20] = 0x3030; k = put_regs(p); get(p); tell("x20 written, now", 2, k, regs.regs[20]);
  tell("a part written: 16 bytes, 12 bytes, none", 3, put_set(p, NT_PRSTATUS, &regs, 16), put_set(p, NT_PRSTATUS, &regs, 12), put_set(p, NT_PRSTATUS, &regs, 0)); tell("from 16", 1, put_set(p, NT_PRSTATUS, (void *)16, 272));
  struct user_fpsimd_state { u64 v[64]; u32 fpsr, fpcr, r[2]; } f; k = get_set(p, NT_PRFPREG, &f, sizeof f); pattern(&a, 21); for (n = 0; n < 64 && f.v[n] == a.v[n]; n++) ; tell("vectors: result, right ones of 64, FPSR, FPCR", 4, k, n, L(f.fpsr), L(f.fpcr));
  pattern(&c, 22); for (n = 0; n < 64; n++) f.v[n] = c.v[n]; f.fpsr = c.fpsr; f.fpcr = 0; k = put_set(p, NT_PRFPREG, &f, sizeof f); tell("written whole; a part, the first two", 2, k, put_set(p, NT_PRFPREG, &f, 32));
  u64 t[2] = { 0x87654321, 0 }; tell("the thread's register written: 8 bytes, 16", 2, put_set(p, NT_ARM_TLS, t, 8), put_set(p, NT_ARM_TLS, t, 16)); get_set(p, NT_ARM_TLS, t, 8); tell("now", 1, t[0]);
  tell("PEEKUSER, GETREGS as others have it, block step", 3, C4(ptrace, PTRACE_PEEKUSR, p, 0, &word), C4(ptrace, 12, p, 0, buf), C4(ptrace, 33 - 0, p, 0, 0));
  end_of("it goes on; what it saw, 7 is all three", go(PTRACE_CONT, p, 0));

  p = child(simply); state(p); get(p); regs.pc = (u64)ends_at; tell("sent elsewhere", 1, put_regs(p)); end_of("there", go(PTRACE_CONT, p, 0));
  p = child(simply); state(p); get(p); regs.pc = 0xffff800080000000; tell("sent to a kernel's address", 1, put_regs(p)); end_of("there", go(PTRACE_CONT, p, 0)); finish(p);
  p = child(simply); state(p); get(p); regs.sp |= 8; regs.pc = 3; tell("sent to 3", 1, put_regs(p)); end_of("there", go(PTRACE_CONT, p, 0)); finish(p);

  p = child(signs); state(p); u64 v = 1; tell("tagged addresses given from outside, a wrong bit", 2, put_set(p, NT_ARM_TAGGED_ADDR_CTRL, &v, 8), (v = 1UL << 50, put_set(p, NT_ARM_TAGGED_ADDR_CTRL, &v, 8)));
  v = 5; k = put_set(p, NT_ARM_PAC_ENABLED_KEYS, &v, 8); v = 0; get_set(p, NT_ARM_PAC_ENABLED_KEYS, &v, 8); tell("keys in use set from outside, now", 2, k, v); v = 1UL << 9; tell("a key that is none", 1, put_set(p, NT_ARM_PAC_ENABLED_KEYS, &v, 8));
  for (n = 0; n < 8; n++) ((u64 *)buf)[n] = 0x1111111111111111UL * (n + 1); k = put_set(p, NT_ARM_PACA_KEYS, buf, 64); tell("address keys written: result", 1, k); if (!k) { memset(buf, 0, 64); k = get_set(p, NT_ARM_PACA_KEYS, buf, 64); u64 *w = (u64 *)buf; for (n = 0; n < 8 && w[n] == 0x1111111111111111UL * (n + 1); n++) ; tell("read again: right ones", 2, k, n); }
  ((u64 *)buf)[0] = 77; ((u64 *)buf)[1] = 78; k = put_set(p, NT_ARM_PACG_KEYS, buf, 16); ((u64 *)buf)[0] = 0; n = get_set(p, NT_ARM_PACG_KEYS, buf, 16); tell("the generic key written, read again", 3, k, n, n ? 0 : ((u64 *)buf)[0]);
  tell("masks written, SVE written, POE, GCS, FPMR, ZA, ZT written", 7, put_set(p, NT_ARM_PAC_MASK, buf, 16), put_set(p, NT_ARM_SVE, buf, 16), put_set(p, NT_ARM_POE, buf, 8), put_set(p, NT_ARM_GCS, buf, 24), put_set(p, NT_ARM_FPMR, buf, 8), put_set(p, NT_ARM_ZA, buf, 16), put_set(p, NT_ARM_ZT, buf, 64));
  end_of("the child's own look at the last three", go(PTRACE_CONT, p, 0));
}
