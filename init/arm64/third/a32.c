/* A 32-bit ARM program for the same kernels: its calls, its faults, the instructions a kernel does in the machine's place (cp15 barriers, swp, the counter), the helpers at 0xffff0000, its signals, VFP and ptrace. No headers and no libc: numbers and
   layouts from the ARM manual pages of section 2, ptrace(2) and the ARM Architecture Reference Manual's A32 encodings. Alone it touches nothing but itself and its own children. With "swp" or "barriers" it does that test alone. */
typedef unsigned int u32; typedef unsigned long long u64; typedef unsigned char u8;
static long call(long n, long a, long b, long c, long d, long e, long f) {
  register long r7 asm("r7") = n, r0 asm("r0") = a, r1 asm("r1") = b, r2 asm("r2") = c, r3 asm("r3") = d, r4 asm("r4") = e, r5 asm("r5") = f;
  asm volatile("svc 0" : "+r"(r0) : "r"(r7), "r"(r1), "r"(r2), "r"(r3), "r"(r4), "r"(r5) : "memory", "cc"); return r0;
}
#define C(n, ...) C_(n, __VA_ARGS__, 0, 0, 0, 0, 0, 0)
#define C_(n, a, b, c, d, e, f, ...) call(n, (long)(a), (long)(b), (long)(c), (long)(d), (long)(e), (long)(f))
enum { EXIT = 1, FORK = 2, READ = 3, WRITE = 4, GETPID = 20, PTRACE = 26, GETPPID = 64, WAIT4 = 114, CLONE = 120, UNAME = 122, MPROTECT = 125, PERSONALITY = 136, NANOSLEEP = 162, PRCTL = 172, SIGRETURN = 173, SIGACTION = 174, SIGPROCMASK = 175, SIGALTSTACK = 186, MMAP2 = 192, EXIT_GROUP = 248, CLOCK_GETTIME = 263, TGKILL = 268, CLOCK64 = 403, GETTID = 224 };
void *memset(void *p, int v, u32 n) { volatile u8 *b = p; while (n--) *b++ = v; return p; }
void *memcpy(void *p, const void *q, u32 n) { volatile u8 *b = p; const u8 *c = q; while (n--) *b++ = *c++; return p; }
static char line[512]; static int at;
static void put(char c) { if (at < 500) line[at++] = c; }
static void s(const char *p) { while (*p) put(*p++); }
static void end(void) { line[at++] = '\n'; C(WRITE, 1, line, at); at = 0; }
static void hex(u32 v) { int i = 28; s("0x"); while (i > 0 && !(v >> i)) i -= 4; for (; i >= 0; i -= 4) put("0123456789abcdef"[v >> i & 15]); }
static void num(long v) { static const u32 ten[] = { 1000000000, 100000000, 10000000, 1000000, 100000, 10000, 1000, 100, 10, 1 }; u32 u = v; int on = 0; if (v < 0) put('-'), u = -u; for (int i = 0; i < 10; i++) { int d = 0; while (u >= ten[i]) u -= ten[i], d++; if (d || on || i == 9) put('0' + d), on = 1; } }
static void tell(const char *w, int n, ...) { __builtin_va_list a; __builtin_va_start(a, n); s("  "); s(w); put(':'); while (n--) put(' '), num(__builtin_va_arg(a, long)); __builtin_va_end(a); end(); }

u32 keep[16] __attribute__((used)); static u8 other_stack[16384] __attribute__((aligned(8)));
static struct { int sig, code; u32 addr, pc, cpsr, err; } hit;
long attempt(void *f, u32 arg); extern char back[]; void restorer(void), restorer_plain(void);
asm(".text\n.arch armv7-a\n.fpu neon\n.arm\n.type attempt, %function\nattempt: ldr r2, =keep\n stmia r2, {r4-r11, sp, lr}\n mov r3, #1\n str r3, [r2, #56]\n mov r3, r0\n mov r0, r1\n blx r3\n ldr r2, =keep\n str r0, [r2, #52]\n mov r0, #0\n.type back, %function\nback: ldr r2, =keep\n mov r3, #0\n str r3, [r2, #56]\n ldmia r2, {r4-r11, sp, lr}\n bx lr\n.ltorg\n"
    ".type restorer, %function\nrestorer: mov r7, #173\n svc #0\n.type restorer_plain, %function\nrestorer_plain: mov r7, #119\n svc #0\n.globl _start\n.type _start, %function\n_start: mov r0, sp\n bic sp, sp, #7\n bl start\n");
static void struck(int sig, u32 *i, u32 *c) {
  hit.sig = sig; hit.code = i[2]; hit.addr = i[3]; hit.err = c[6]; hit.pc = c[23]; hit.cpsr = c[24]; if (!keep[14]) { at = 0; tell("A FAULT OUTSIDE A TRY", 4, (long)sig, (long)i[2], (long)i[3], (long)c[23]); C(EXIT_GROUP, 90); }
  c[23] = (u32)back; c[8] = 1; c[24] &= 0xf0000010;
}
static long on(int sig, void *h, u32 flags) { u32 a[5] = { (u32)h, flags | 0x04000000, (u32)(flags & 4 ? restorer : restorer_plain), 0, 0 }; /* a handler without SA_SIGINFO (4) has another frame, and sigreturn (119) takes it down */ return C(SIGACTION, sig, a, 0, 8); }
static void catch_all(void) { u32 st[3] = { (u32)other_stack, 0, sizeof other_stack }; C(SIGALTSTACK, st, 0); int k[] = { 4, 5, 7, 11, 31, 8 }; for (int i = 0; i < 6; i++) on(k[i], struck, 4 | 0x08000000 | 0x40000000); }
static void try(const char *w, void *f, u32 arg, int how) {
  long h = attempt(f, arg); s("  "); s(w); s(": "); if (!h) { if (how) hex(keep[13]); else s("done"); } else { s("signal "); num(hit.sig); s(", code "); num(hit.code); s(hit.addr == ((u32)f & ~1) ? ", at the instruction" : hit.addr == arg ? ", at the address" : !hit.addr ? ", at no address" : ", at another address"); if (hit.cpsr & 32) s(", in Thumb"); } end();
}
#define A(n, b) asm(".arm\n.type " #n ", %function\n.balign 4\n" #n ": " b "\n bx lr\n"); extern char n[];
#define T(n, b) asm(".thumb\n.thumb_func\n.type " #n ", %function\n.balign 4\n" #n ": " b "\n bx lr\n.arm\n"); extern char n[];
A(i_udf, "udf #0") A(i_gdb, ".inst 0xe7f001f0") A(i_gdb_ne, "cmp r0, r0\n .inst 0x17f001f0") A(i_bkpt, "bkpt #0") A(i_bkpt9, "bkpt #9") A(i_none, ".inst 0xffffffff") A(i_hvc, ".inst 0xe1400070") A(i_smc, ".inst 0xe1600070") A(i_cps, ".inst 0xf10c0080") A(i_msr, "msr cpsr_c, #0x13\n mrs r0, cpsr\n and r0, r0, #31") A(i_mrs, "mrs r0, cpsr\n and r0, r0, #0x1f")
A(i_midr, "mrc p15, 0, r0, c0, c0, 0") A(i_ctr, "mrc p15, 0, r0, c0, c0, 1") A(i_sctlr, "mrc p15, 0, r0, c1, c0, 0") A(i_tls, "mrc p15, 0, r0, c13, c0, 3") A(i_tlsw, "mcr p15, 0, r0, c13, c0, 3") A(i_tls2, "mcr p15, 0, r0, c13, c0, 2\n mov r0, #0\n mrc p15, 0, r0, c13, c0, 2") A(i_p14, "mrc p14, 0, r0, c0, c1, 0") A(i_p14b, "mrc p14, 0, r0, c0, c0, 0") A(i_p10, "vmrs r0, fpexc")
A(i_cnt, "mrrc p15, 1, r0, r1, c14") A(i_pct, "mrrc p15, 0, r0, r1, c14") A(i_frq, "mrc p15, 0, r0, c14, c0, 0") A(i_ctl, "mrc p15, 0, r0, c14, c3, 1") A(i_isb, "mcr p15, 0, r0, c7, c5, 4") A(i_dsb, "mcr p15, 0, r0, c7, c10, 4") A(i_dmb, "mcr p15, 0, r0, c7, c10, 5") A(i_dccvau, "mcr p15, 0, r0, c7, c11, 1") A(i_ttbr, "mrrc p15, 0, r0, r1, c2")
A(i_swp, "mov r1, #77\n .inst 0xe1002091\n mov r0, r2") A(i_swpb, "mov r1, #78\n .inst 0xe1402091\n mov r0, r2") A(i_swpne, "mov r1, #79\n mov r2, #5\n cmp r1, r1\n .inst 0x11002091\n mov r0, r2") A(i_setend, "setend be\n ldr r0, [r0]\n setend le")
A(i_ldr, "ldr r0, [r0]") A(i_str, "str r0, [r0]") A(i_ldrd, "ldrd r0, r1, [r0]") A(i_ldm, "ldmia r0, {r0, r1}") A(i_ldrex, "ldrex r0, [r0]\n clrex") A(i_strex, "mov r1, r0\n strex r0, r1, [r0]") A(i_ldrexd, "ldrexd r0, r1, [r0]\n clrex") A(i_bx, "mov r1, lr\n bx r0") A(i_wfe, "sev\n wfe\n wfe") A(i_wfi, "wfi") A(i_sdiv, "mov r0, #42\n mov r1, #6\n .inst 0xe710f110") A(i_vld1, "vld1.32 {d0}, [r0]\n vmov r0, s0")
A(i_vldr, "vldr d0, [r0]\n vmov r0, s0") A(i_vfpv, "vmrs r0, mvfr0") A(i_fpscr, "vmrs r0, fpscr") A(i_brk, "mov r1, r7\n mov r7, #0xf0000\n add r7, r7, #1\n svc #0\n mov r7, r1") A(i_oabi, "mov r1, r7\n mov r7, #20\n svc #0x900014\n mov r7, r1") A(i_ret42, "mov r0, #42")
T(t_udf, "udf #0") T(t_gdb, ".inst.n 0xde01") T(t_gdb2, ".inst.w 0xf7f0a000") T(t_bkpt, "bkpt #0") T(t_it, "cmp r0, r0\n .inst.n 0xbf08\n .inst.n 0xde03") T(t_ret, "movs r0, #43") T(t_dmb, "mcr p15, 0, r0, c7, c10, 5") T(t_cnt, "mrrc p15, 1, r0, r1, c14") T(t_itcnt, "cmp r0, r0\n it ne\n mrrcne p15, 1, r0, r1, c14\n movs r0, #44") T(t_swp_like, "ldr r0, [r0, #1]")
/* the counter read under each condition, with flags for which it holds */
#define K(cc, f) A(k_##cc, "msr cpsr_f, #" #f "\n mrrc" #cc " p15, 1, r0, r1, c14\n mov r0, #0")
K(eq, 0x40000000) K(ne, 0) K(cs, 0x20000000) K(cc, 0) K(mi, 0x80000000) K(pl, 0) K(vs, 0x10000000) K(vc, 0) K(hi, 0x20000000) K(ls, 0x40000000) K(ge, 0x90000000) K(lt, 0x80000000) K(gt, 0x90000000) K(le, 0x40000000) K(al, 0)
/* and a barrier under each: what the kernel does in the machine's place it must do by the condition too */
#define B(cc, f) A(b_##cc, "msr cpsr_f, #" #f "\n mcr" #cc " p15, 0, r0, c7, c10, 5\n mov r0, #1") A(q_##cc, "mov r3, r0\n mov r1, #7\n mov r2, #0\n msr cpsr_f, #" #f "\n .inst (0x01002091 | " #cc "_n << 28) + 0x20000\n mov r0, r2")
asm(".set eq_n, 0\n.set ne_n, 1\n.set cs_n, 2\n.set cc_n, 3\n.set mi_n, 4\n.set pl_n, 5\n.set vs_n, 6\n.set vc_n, 7\n.set hi_n, 8\n.set ls_n, 9\n.set ge_n, 10\n.set lt_n, 11\n.set gt_n, 12\n.set le_n, 13\n.set al_n, 14\n");
/* swpXX r2, r1, [r3] = cond 0001 0000 0011 0010 0000 1001 0001: base 0x01002091 has n = 0, plus 3 << 16 */
#undef B
#define B(cc, f) A(b_##cc, "msr cpsr_f, #" #f "\n mcr" #cc " p15, 0, r0, c7, c10, 5\n mov r0, #1") A(q_##cc, "mov r3, r0\n mov r1, #7\n mov r2, #0\n msr cpsr_f, #" #f "\n .inst 0x01032091 | (" #cc "_n << 28)\n mov r0, r2")
B(eq, 0x40000000) B(ne, 0) B(cs, 0x20000000) B(cc, 0) B(mi, 0x80000000) B(pl, 0) B(vs, 0x10000000) B(vc, 0) B(hi, 0x20000000) B(ls, 0x40000000) B(ge, 0x90000000) B(lt, 0x80000000) B(gt, 0x90000000) B(le, 0x40000000) B(al, 0)
#define ALL(X) X(eq) X(ne) X(cs) X(cc) X(mi) X(pl) X(vs) X(vc) X(hi) X(ls) X(ge) X(lt) X(gt) X(le) X(al)
#define NAME(cc) #cc,
#define KP(cc) k_##cc,
#define BP(cc) b_##cc,
#define QP(cc) q_##cc,
static const char *cond[] = { ALL(NAME) }; static void *const kp[] = { ALL(KP) }, *const bp[] = { ALL(BP) }, *const qp[] = { ALL(QP) };

static u32 words[8] __attribute__((aligned(32))) = { 0x11223344, 0x55667788, 3, 4, 5, 6, 7, 8 };
static volatile int caught, st; static void any(int sig) { caught = sig; }
static long ended(long p) { if (p < 0) return p; C(WAIT4, p, &st, 0, 0); return st & 0x7f ? -(st & 0x7f) : st >> 8 & 255; }

/* swp's way: sig = 0 when the kernel does it */
static void swaps(void) {
  words[0] = 5; try("swp", i_swp, (u32)words, 1); tell("there", 1, words[0]); words[0] = 0x605; try("swpb", i_swpb, (u32)words, 1); tell("there", 1, words[0]); try("swp whose condition fails", i_swpne, (u32)words, 1); tell("there", 1, words[0]);
  try("swp at 16", i_swp, 16, 0); try("swp at an odd address", i_swp, (u32)words + 1, 0); s("  swp under each condition that holds:"); for (int i = 0; i < 15; i++) { words[0] = 9; long h = attempt(qp[i], (u32)words); put(' '); s(cond[i]); put(' '); if (h) s("signal "), num(hit.sig); else num(keep[13]), put('/'), num(words[0]); } end();
}
static void barriers(void) {
  try("isb by cp15", i_isb, 0, 0); try("dsb", i_dsb, 0, 0); try("dmb", i_dmb, 0, 0); try("dmb in Thumb", (void *)t_dmb, 0, 0); s("  dmb under each condition that holds:"); for (int i = 0; i < 15; i++) { long h = attempt(bp[i], 0); put(' '); s(cond[i]); if (h) s(" signal "), num(hit.sig); } end();
}
static u32 regs[18]; static long get(long p) { return C(PTRACE, 12, p, 0, regs); }
static long state(long p) { C(WAIT4, p, &st, 0x40000000, 0); return st; }
static void state_of(const char *w, long k) { s("  "); s(w); s(": "); if ((k & 255) == 0x7f) s("stopped by "), num(k >> 8 & 255); else if (k & 127) s("ended by signal "), num(k & 127); else s("ended itself, "), num(k >> 8 & 255); end(); }
long pa(long), pb(long); asm(".arm\n.type pa, %function\npa: add r0, r0, #1\n bx lr\n.type pb, %function\npb: add r0, r0, #2\n bx lr\n"); static u32 cell = 5;
static void followed(void) {
  C(PTRACE, 0, 0, 0, 0); C(0xf0005, 0x1234); asm volatile("vmov.i32 d8, #7" ::: "d8"); register u32 r4 asm("r4"), r0 asm("r0") = C(GETPID, 0), r1 asm("r1") = 19, r7 asm("r7") = 37; r4 = 1; asm volatile("svc 0" : "+r"(r0), "+r"(r4) : "r"(r1), "r"(r7) : "memory"); u32 was = r4, d; asm volatile("vmov %0, s16" : "=r"(d));
  long a = C(GETPPID, 0); pa(0); *(volatile u32 *)&cell = 6; pb(0); C(EXIT_GROUP, was == 9 && d == 8 && a == 4321 && cell == 6 ? 42 : 1);
}
static void follow(void) {
  long p = C(FORK, 0), k, v = 0, t = 0; if (!p) followed(); state_of("a child stands", state(p)); k = get(p); tell("GETREGS: result, r4, r7, mode", 4, k, regs[4], regs[7], regs[16] & 31);
  regs[4] = 9; k = C(PTRACE, 13, p, 0, regs); regs[16] |= 3; tell("SETREGS; with a mode that isn't its own", 2, k, C(PTRACE, 13, p, 0, regs)); static u32 vfp[65]; k = C(PTRACE, 27, p, 0, vfp); tell("GETVFPREGS: result, d8's half", 2, k, vfp[16]); vfp[16] = 8; tell("SETVFPREGS", 1, C(PTRACE, 28, p, 0, vfp)); k = C(PTRACE, 22, p, 0, &t); tell("the thread's word", 2, k, t);
  k = C(PTRACE, 3, p, 16, &v); tell("PEEKUSR r4, text's place, past the end, odd", 6, k, v, C(PTRACE, 3, p, 0x10000, &t), C(PTRACE, 3, p, 0x10008, &t), C(PTRACE, 3, p, 200, &t), C(PTRACE, 3, p, 2, &t)); tell("POKEUSR r4, odd, past the end", 3, C(PTRACE, 6, p, 16, 9), C(PTRACE, 6, p, 3, 9), C(PTRACE, 6, p, 200, 9)); k = C(PTRACE, 1, p, &cell, &v); tell("PEEKTEXT", 2, k, v);
  k = C(PTRACE, 29, p, 0, &v); tell("GETHBPREGS 0: result, breakpoints, watchpoints, longest", 4, k, v & 255, v >> 8 & 255, v >> 16 & 255); u32 a = (u32)pa, c = 1 | 2 << 1 | 15 << 5; long k1 = C(PTRACE, 30, p, 1, &a), k2 = C(PTRACE, 30, p, 2, &c); u32 ra = 0, rc = 0; C(PTRACE, 29, p, 1, &ra); C(PTRACE, 29, p, 2, &rc); tell("a breakpoint: address, control, read again", 4, k1, k2, (long)(ra == (u32)pa), rc);
  a = (u32)&cell; c = 1 | 2 << 1 | 2 << 3 | 15 << 5; k1 = C(PTRACE, 30, p, -1, &a); k2 = C(PTRACE, 30, p, -2, &c); rc = 0; C(PTRACE, 29, p, -2, &rc); tell("a watchpoint", 3, k1, k2, rc); tell("numbers that are none", 2, C(PTRACE, 30, p, 99, &a), C(PTRACE, 29, p, -99, &ra));
  for (int n = 0; n < 4; n++) { C(PTRACE, 24, p, 0, 0); k = state(p); get(p); if ((k & 255) != 0x7f) break; if (regs[7] == GETPPID && n == 0) { v = GETPID; tell("into getppid: r7, r12, its number changed", 3, regs[7], regs[12], C(PTRACE, 23, p, GETPID, 0)); } if (n == 1) { tell("out: r12, r0 right", 2, regs[12], (long)((long)regs[0] == p)); regs[0] = 4321; C(PTRACE, 13, p, 0, regs); break; } }
  u32 i[32]; C(PTRACE, 7, p, 0, 0); state_of("on to the breakpoint", state(p)); C(PTRACE, 0x4202, p, 0, i); get(p); tell("why: signal, slot, code, at the place", 4, i[0], i[1], i[2], (long)(regs[15] == (u32)pa)); c = 0; C(PTRACE, 30, p, 2, &c);
  C(PTRACE, 7, p, 0, 0); state_of("on to the watchpoint", state(p)); C(PTRACE, 0x4202, p, 0, i); tell("why: signal, slot, code, at the cell", 4, i[0], i[1], i[2], (long)(i[3] == (u32)&cell)); C(PTRACE, 30, p, -2, &c); k = C(PTRACE, 9, p, 0, 0); tell("a step", 1, k); if (!k) state_of("stepped", state(p)); C(PTRACE, 7, p, 0, 0); state_of("on to its end", state(p));
}
__attribute__((used)) void start(u32 *sp) {
  char w = sp[0] > 1 ? ((char *)sp[2])[0] : 0; catch_all(); if (w == 's') { swaps(); C(EXIT_GROUP, 42); } if (w == 'b') { barriers(); C(EXIT_GROUP, 42); }
  static char un[6 * 65]; C(UNAME, un); s("  a 32-bit program on "); s(un + 4 * 65); end(); tell("getpid, getppid, a number that is none, ARM's own that is none", 4, (long)(C(GETPID, 0) > 1), (long)(C(GETPPID, 0) > 0), C(5000, 0), C(0xf07ff, 0)); 
  try("udf #0", i_udf, 1, 0); try("an unallocated word", i_none, 1, 0); try("a debugger's breakpoint", i_gdb, 1, 0); try("the same, its condition failing", i_gdb_ne, 1, 0); try("bkpt #0", i_bkpt, 1, 0); try("bkpt #9", i_bkpt9, 1, 0); try("hvc", i_hvc, 1, 0); try("smc", i_smc, 1, 0); try("cpsid i", i_cps, 1, 0); try("msr cpsr_c", i_msr, 1, 1); try("mrs cpsr", i_mrs, 1, 1);
  try("udf in Thumb", (void *)t_udf, 1, 0); try("a debugger's breakpoint in Thumb", (void *)t_gdb, 1, 0); try("its 32-bit kind", (void *)t_gdb2, 1, 0); try("bkpt in Thumb", (void *)t_bkpt, 1, 0); try("udf in an IT block", (void *)t_it, 1, 0); try("a return from Thumb", (void *)t_ret, 1, 1);
  try("MIDR", i_midr, 1, 1); try("CTR", i_ctr, 1, 1); try("SCTLR", i_sctlr, 1, 1); try("TTBR0", i_ttbr, 1, 1); try("the thread's word written", i_tlsw, 1, 0); try("the user's word written and read", i_tls2, 0x77, 1); try("cp14", i_p14, 1, 0); try("DBGDIDR", i_p14b, 1, 1); try("FPEXC", i_p10, 1, 0); try("MVFR0", i_vfpv, 1, 0); try("FPSCR", i_fpscr, 1, 1); try("clean to the point of unification", i_dccvau, (u32)words, 0);
  tell("set_tls", 1, C(0xf0005, 0x5678)); try("the thread's word", i_tls, 1, 1); tell("cacheflush: good, its end first, flags, a bad place", 4, C(0xf0002, words, words + 8, 0), C(0xf0002, words + 8, words, 0), C(0xf0002, words, words + 8, 1), C(0xf0002, 0xf0000000, 0xf0001000, 0)); try("the breakpoint call", i_brk, 1, 0); try("getpid with an old number in the instruction", i_oabi, 1, 0); long far = attempt(call, 0xf0800); tell("0xf0800: a signal, which, code", 3, far, (long)hit.sig, (long)hit.code);
  barriers(); swaps(); try("setend", i_setend, (u32)words, 0); words[0] = 0x11223344;
  try("the counter", i_cnt, 1, 0); try("the physical one", i_pct, 1, 0); try("its rate", i_frq, 1, 1); try("the timer's control", i_ctl, 1, 0); long tsc = C(PRCTL, 26, 2, 0, 0, 0); tell("the counter taken", 1, tsc);
  if (!tsc) { s("  read under each condition that holds:"); for (int i = 0; i < 15; i++) { long h = attempt(kp[i], 0); put(' '); s(cond[i]); if (h) s(" signal "), num(hit.sig); else s(" done"); } end(); try("in Thumb", (void *)t_cnt, 1, 0); try("in an IT block, failing", (void *)t_itcnt, 1, 1); try("its rate", i_frq, 1, 0); tell("given back", 1, C(PRCTL, 26, 1, 0, 0, 0)); try("the counter", i_cnt, 1, 0); }

  try("read at 16", i_ldr, 16, 0); try("write at 16", i_str, 16, 0); try("jump to 16", i_bx, 16, 0); try("jump to 18", i_bx, 18, 0); try("read past everything", i_ldr, 0xfffffff0, 0); try("write to the helpers' page", i_str, 0xffff0fe0, 0); try("read it", i_ldr, 0xffff0ffc, 1); try("write to the program's text", i_str, (u32)i_ret42, 0); try("jump to the stack", i_bx, (u32)&far, 0);
  try("a word at an odd address", i_ldr, (u32)words + 1, 1); try("ldrd at 2", i_ldrd, (u32)words + 2, 0); try("ldm at 1", i_ldm, (u32)words + 1, 0); try("ldrex at 1", i_ldrex, (u32)words + 1, 0); try("strex at 2", i_strex, (u32)words + 2, 0); try("ldrexd at 4", i_ldrexd, (u32)words + 4, 0); try("vldr at 2", i_vldr, (u32)words + 2, 0); try("vld1 at 1", i_vld1, (u32)words + 1, 1); try("wfe", i_wfe, 1, 0); try("wfi", i_wfi, 1, 0); try("sdiv", i_sdiv, 1, 1);
  if (!attempt(i_ldr, 0xffff0ffc)) { words[0] = 5; int ok = ((int (*)(int, int, u32 *))0xffff0fc0)(5, 6, words), no = ((int (*)(int, int, u32 *))0xffff0fc0)(5, 7, words); ((void (*)(void))0xffff0fa0)(); long long o = 1, n = 2; static long long both __attribute__((aligned(8))) = 1; int k = ((int (*)(long long *, long long *, long long *))0xffff0f60)(&o, &n, &both); tell("the helpers: version, compare and set, once more, the word, the thread's, 64 bits", 7, *(int *)0xffff0ffc, (long)ok, (long)!!no, words[0], ((long (*)(void))0xffff0fe0)(), (long)k, (long)both); }

  on(10, any, 0); C(TGKILL, C(GETPID, 0), C(GETTID, 0), 10); tell("a plain signal to itself", 1, (long)caught); caught = 0; on(12, any, 4); C(TGKILL, C(GETPID, 0), C(GETTID, 0), 12); tell("one with its words", 1, (long)caught); long a[2], b[2]; long long c6[2]; long r = C(CLOCK_GETTIME, 1, a), r2 = C(CLOCK64, 1, c6), r3 = C(CLOCK_GETTIME, 1, b); tell("a clock with 32 and 64 bits", 4, r, r2, r3, (long)(a[0] <= (long)c6[0] && (long)c6[0] <= b[0])); tell("to 16, to a kernel's half", 2, C(CLOCK_GETTIME, 1, 16), C(CLOCK_GETTIME, 1, 0xffff1000));
  long p = C(FORK, 0); if (!p) { long t; asm volatile("mrc p15, 0, %0, c13, c0, 3" : "=r"(t)); C(EXIT_GROUP, t == 0x5678 ? 7 : 1); } tell("a child has the thread's word", 1, ended(p)); p = C(CLONE, 0x80000 | 17, 0, 0, 0x99, 0); if (!p) { long t; asm volatile("mrc p15, 0, %0, c13, c0, 3" : "=r"(t)); C(EXIT_GROUP, t == 0x99 ? 7 : 1); } tell("one with its own", 1, ended(p));
  p = C(FORK, 0); if (!p) { on(11, 0, 0); *(volatile int *)16 = 1; } tell("a child that falls", 1, ended(p)); r = 0; for (int i = 0; i < 3; i++) { u32 d; asm volatile("vmov.i32 q15, #5" ::: "q15"); C(158, 0); asm volatile("vmov %0, s0\n vmov.32 %0, d31[1]" : "=r"(d)); r += d == 5; } tell("vectors over a call, three times", 1, r);
  long m = C(MMAP2, 0, 4096, 3, 0x22, -1, 0), far2 = C(MMAP2, 0xffff0000, 4096, 3, 0x32, -1, 0); tell("a mapping; one where the helpers are", 2, (long)(m != 0 && (u32)m < 0xfffff000), far2); follow(); C(EXIT_GROUP, 42); for (;;) ;
}
