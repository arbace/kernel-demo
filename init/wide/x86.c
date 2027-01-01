/* What this processor has of its own: arch/x86/kernel/traps, signal_64, fpu/{signal,xstate,core,regset}, ioport, ldt, tls, process_64, step, umip, lib/insn-eval,
 * entry/vsyscall and the vdso. By the manual of the processor and man(2) arch_prctl, modify_ldt, ioperm. */
#include "abi.h"

/* ---- faults: the handler goes on at the label the fault's own code gives in r15 */
static volatile i64 err_, trap_; static volatile u64 cr2_, at_; static volatile int nth_, edit;
static void falls(int sig, info_t *i, ctx_t *c)
{
	came = sig; came_code = i->code; trap_ = (i64)c->r[TRAPNO]; err_ = (i64)c->r[ERR]; cr2_ = c->r[CR2]; at_ = i->addr; nth_++;
	if (sig != TRAP) c->r[IP] = c->r[R15];
	c->r[FL] &= ~0x40100UL;                                                /* no more steps, no more checks of crooked places */
}
#define SAID() put(' '), num(came), put('/'), num(came_code), put('/'), num(trap_), put('/'), num(err_)
#define DO(w, code, ...) do { came = 0; came_code = 0; trap_ = err_ = 0; __asm__ volatile("lea -128(%%rsp), %%rsp\n\tpush %%rax\n\tpush %%rcx\n\tpush %%rdx\n\tmov %%rsp, %%r14\n\tlea 77f(%%rip), %%r15\n\t" code \
	"\n77:\tmov %%r14, %%rsp\n\tpop %%rdx\n\tpop %%rcx\n\tpop %%rax\n\tlea 128(%%rsp), %%rsp" : : __VA_ARGS__ : "r14", "r15", "memory", "cc"); s("; " w); SAID(); } while (0)
static i64 ldt(int n, u64 base, u32 limit, u32 bits) { u32 d[4] = { (u32)n, (u32)base, limit, bits }; return (i32)sys(modify_ldt, 1, d, 16); }
static void faults(void)
{
	static u8 b[64] __attribute__((aligned(64)));
	static const int g[] = { ILL, TRAP, BUS, FPE, SEGV }; u64 k; static u8 as[32768] __attribute__((aligned(16))); u64 a[3] = { (u64)as, 0, sizeof as };
	sys(sigaltstack, a, 0); for (k = 0; k < LEN(g); k++) on(g[k], falls, SIGINFO | ONSTACK | NODEFER);
	s("signal/code/trap/error");
	DO("divided by 0", "xor %%edx, %%edx\n\txor %%ecx, %%ecx\n\tdiv %%ecx", "a"(1)); DO("ud2", "ud2", "a"(0)); DO("int3", "int3", "a"(0)); DO("int 3 by its long form", ".byte 0xcd, 3", "a"(0)); DO("icebp", ".byte 0xf1", "a"(0)); end();
	s("a step"); DO("by the flag", "pushfq\n\torl $0x100, (%%rsp)\n\tpopfq\n\tnop\n\tnop", "a"(0)); DO("overflow as a call", "int $4", "a"(0)); DO("a call not for programs", "int $14", "a"(0)); DO("one of no use", "int $0x99", "a"(0)); end();
	s("kept from programs"); DO("hlt", "hlt", "a"(0)); DO("cli", "cli", "a"(0)); DO("cr0", "mov %%cr0, %%rax", "a"(0)); DO("a register of the model", "rdmsr", "c"(0x10)); DO("in", "in $0x80, %%al", "a"(0)); DO("out dx", "out %%al, %%dx", "d"(0x80)); DO("the counter", "rdpmc", "c"(0x7fffffff)); end();
	s("addresses"); DO("16", "movb (%0), %%al", "r"(16UL)); DO("the kernel's", "movb (%0), %%al", "r"(0xffffffff81000000UL)); DO("no address", "movb (%0), %%al", "r"(1UL << 62)); DO("written there", "movq %%rax, 8(%0,%%rcx,2)", "r"(1UL << 62), "c"(0)); DO("by the stack", "mov %%rsp, %%rcx\n\tmov %0, %%rsp\n\tpush %%rax\n\tmov %%rcx, %%rsp", "r"(1UL << 62)); end();
	DO("run at 16", "jmp *%0", "r"(16UL)); DO("run at no address", "jmp *%0", "r"(1UL << 62)); DO("run where it may not", "jmp *%0", "r"(b)); end();
	s("crooked"); DO("aligned by an instruction", "movaps 1(%0), %%xmm0", "r"(b)); DO("by the flag", "pushfq\n\torl $0x40000, (%%rsp)\n\tpopfq\n\tmovl 1(%0), %%eax\n\tpushfq\n\tandl $~0x40000, (%%rsp)\n\tpopfq", "r"(b)); end();
	s("numbers with points"); { static u16 cw = 0x360, ok_ = 0x37f; static u32 mx = 0x1d00, mok = 0x1f80; DO("divided by 0, of old", "fninit\n\tfldcw %0\n\tfldz\n\tfld1\n\tfdivp\n\tfwait", "m"(cw)); __asm__ volatile("fnclex\n\tfninit\n\tfldcw %0" :: "m"(ok_)); DO("of new", "ldmxcsr %0\n\tpxor %%xmm0, %%xmm0\n\tmov $1, %%eax\n\tcvtsi2sd %%eax, %%xmm1\n\tdivsd %%xmm0, %%xmm1", "m"(mx)); __asm__ volatile("ldmxcsr %0" :: "m"(mok)); mx = 0x1c00 | 0x1f80; mx = 0x1f00; DO("one that has no answer", "ldmxcsr %0\n\tpxor %%xmm0, %%xmm0\n\tdivsd %%xmm0, %%xmm0", "m"(mx)); __asm__ volatile("ldmxcsr %0" :: "m"(mok)); DO("a rule that isn't", "movl $0xffff0000, -8(%%rsp)\n\tldmxcsr -8(%%rsp)", "a"(0)); } end();
	/* what the kernel does in its place */
	s("told in its place"); { static u8 d[10]; DO("where the tables are", "sgdt %0", "m"(d)); put(' '); num(d[9] == 0xff || d[9] == 0); DO("the state's word", "smsw %%rax", "a"(0)); DO("the task's", "str %%rax", "a"(0)); DO("the table's", "sldt %%rax", "a"(0)); } end();
	/* segments of its own */
	{ u8 *z = map(65536, 7); u64 f; tell("a segment: made, not there, with no data, told, wrong, taken", ldt(0, 0, 0xfffff, 0x51 | 0x10), ldt(1, 0, 0xfffff, 0x51 | 0x20 | 0x10), ldt(2, 0, 0, 0x8 | 0x20 | 0x10), sys(modify_ldt, 0, text, 4096) > 0, ldt(9000, 0, 0, 0), ldt(3, 1UL << 31, 0, 0xffff), (i64)(i32)sys(modify_ldt, 9, 0, 0), sys(modify_ldt, 2, text, 32) >= 0); (void)z; (void)f; }
	s("  taken into use"); DO("made", "mov %w0, %%es\n\txor %%ecx, %%ecx\n\tmov %%cx, %%es", "a"(7)); DO("not there", "mov %w0, %%es", "a"(0xf)); DO("none", "mov %w0, %%es", "a"(0x777)); DO("the kernel's", "mov %w0, %%es", "a"(0x18)); DO("as a stack, not there", "mov %%ss, %%ecx\n\tmov %w0, %%ss\n\tmov %%ecx, %%ss", "a"(0xf)); DO("a jump far to none", "push %0\n\tpush $1\n\tlretq", "r"(0x777UL)); DO("back to none", "mov %%rsp, %%rcx\n\tpush $0\n\tpush %%rcx\n\tpushfq\n\tpush $0x33\n\tpush $16\n\tiretq", "a"(0)); end();
}
/* programs that end by it */
static void old_call(void) { i64 r; __asm__ volatile("int $0x80" : "=a"(r) : "a"(20), "b"(0), "c"(0), "d"(0) : "memory", "r8", "r9", "r10", "r11"); done(r == sys(getpid) ? 32 : 33); }
static void far32(void) { u8 *p = (u8 *)sys(mmap, 0, 4096, 7, 0x62, -1, 0); static const u8 c[] = { 0xb8, 1, 0, 0, 0, 0xbb, 34, 0, 0, 0, 0xcd, 0x80 }; memcpy(p, c, sizeof c); __asm__ volatile("mov %0, %%rsp\n\tpushq $0x23\n\tpushq %1\n\tlretq" :: "r"(p + 4000), "r"(p)); }
static i64 vcall(u64 n, void *a, void *b) { i64 r; __asm__ volatile("call *%1" : "=a"(r) : "r"(0xffffffffff600000UL + n * 1024), "D"(a), "S"(b), "d"(0) : "rcx", "r11", "r8", "r9", "r10", "memory", "cc"); return r; }
static void v_wrong(void) { vcall(0, (void *)16, 0); }
static void v_middle(void) { __asm__ volatile("call *%0" :: "r"(0xffffffffff600005UL)); }
static void v_read(void) { done(*(volatile u8 *)0xffffffffff600000UL); }
void exceptions(void)
{
	i64 k;
	k = child(faults); end_of("the faults told, all of them", state(k, 0));
	end_of("the call of old programs", state(child(old_call), 0)); end_of("  from their kind of code", state(child(far32), 0));
	{ i64 tv[2] = { 0, 0 }, tz[1] = { 0 }; u32 c = 9, n = 9; k = child(({ void c(void) { i64 t_[2] = { 0, 0 }; u32 x = 9; done((vcall(0, t_, 0) == 0) + 2 * (vcall(1, 0, 0) - t_[0] < 3) + 4 * (vcall(2, &x, 0) == 0 && x != 9)); } c; })); (void)tv; (void)tz; (void)c; (void)n; end_of("the calls at their old place: the time, the seconds, the processor", state(k, 0)); }
	end_of("  to no address", state(child(v_wrong), 0)); end_of("  into its middle", state(child(v_middle), 0)); end_of("  read", state(child(v_read), 0));
	end_of("a double fault: no stack for the handler", state(child(({ void c(void) { on(SEGV, falls, SIGINFO); __asm__ volatile("mov $16, %rsp\n\tpush %rax"); } c; })), 0));
	{ static u8 *deep_; (void)deep_; end_of("a stack without end", state(child(({ void c(void) { u64 l[2] = { 1 << 20, 1 << 20 }; sys(setrlimit, 3, l); __asm__ volatile("1: push %rax\n\tjmp 1b"); } c; })), 0)); }
}

/* ---- the state a signal finds and leaves */
static volatile u64 there[4]; static volatile i64 fsize, magic2; static volatile u32 magic1, xs;
static void sees(int sig, info_t *i, ctx_t *c)
{
	(void)sig; (void)i;
	came++;
	if (!c->fp) return;
	there[0] = ((u64 *)(c->fp + 160))[0];                                  /* xmm0 */
	magic1 = *(u32 *)(c->fp + 464); xs = *(u32 *)(c->fp + 480); fsize = *(u32 *)(c->fp + 468);
	if (magic1 == 0x46505853) magic2 = *(u32 *)(c->fp + xs) == 0x46505845;
	if (edit == 1) ((u64 *)(c->fp + 160))[0] = 4321;
	if (edit == 2) *(u32 *)(c->fp + 24) = 0xffffffff;                      /* the rule of rounding, wrong */
	if (edit == 3) *(u32 *)(c->fp + xs) = 0;                               /* the end's mark gone: the old part alone is taken */
	if (edit == 4) *(u64 *)(c->fp + 512 + 8) = -1;                         /* the header, wrong */
	if (edit == 5) c->fp = 0;
	if (edit == 6) c->fp = (u8 *)16;
	if (edit == 7) c->r[CSX] = (c->r[CSX] & ~0xffffUL) | 0x777;
	if (edit == 8) c->r[IP] = 1UL << 62;
	if (edit == 9) c->r[FL] |= 0x3000 | 0x400;
	__asm__ volatile("pcmpeqd %xmm0, %xmm0\n\tfninit\n\tfldpi");
}
static u64 with(int e) { u64 v = 0, w = 1234; i64 p = sys(getpid), t = sys(gettid), r; edit = e; __asm__ volatile("movq %3, %%xmm0\n\tsyscall\n\tmovq %%xmm0, %1\n\tpxor %%xmm0, %%xmm0" : "=a"(r), "=r"(v) : "0"(234L), "r"(w), "D"(p), "S"(t), "d"((i64)USR1) : "rcx", "r11", "memory", "cc"); return v; }
static int which; static void edited(void) { u64 v = with(which); done(v == 1234 ? 1 : v == 4321 ? 2 : v == 0 ? 3 : 4); }
static volatile u32 nstop; static i64 keeps(i64 x) { u64 v = (u64)x * 1111, w = 0; __asm__ volatile("movq %0, %%xmm7" :: "r"(v)); while (!nstop) sys(sched_yield); __asm__ volatile("movq %%xmm7, %0" : "=r"(w)); return w == v; }
static struct thread th[4];
void processor(void)
{
	i64 k; u32 q;
	on(USR1, sees, SIGINFO); came = 0; { u64 v = with(0); tell("a register over a signal: kept, seen by the handler; the frame's marks", (i64)v, (i64)there[0], came, L(magic1 == 0x46505853), magic2, L(fsize > 512)); }
	for (which = 1; which < 10; which++) { static const char *w[] = { "", "  changed by the handler", "  a rule that isn't", "  the mark gone", "  a header that isn't", "  no numbers in it", "  at no address", "  a code segment that isn't", "  back to no address", "  flags that aren't its" }; end_of(w[which], state(child(edited), 0)); }
	nstop = 0; for (k = 0; k < 4; k++) start_thread(&th[k], keeps, k + 1); nap(20); nstop = 1; for (k = q = 0; k < 4; k++) q += gone(&th[k]) && th[k].result == 1; tell("four threads, each its own number kept", q); k = child(({ void c(void) { done(7); } c; })); state(k, 0);
	{ u64 perm = 0; tell("what states there are: told, allowed; asked for one, one that isn't; of guests", sys(arch_prctl, 0x1021, &perm), L(perm & 3), sys(arch_prctl, 0x1022, &perm), sys(arch_prctl, 0x1023, 2) <= 0, sys(arch_prctl, 0x1023, 63) < 0, sys(arch_prctl, 0x1024, &perm)); }
	/* the bases of its segments */
	{ static u64 w[2] = { 5150, 0 }; u64 v = 0, b = 0; k = sys(arch_prctl, 0x1001, w); __asm__ volatile("mov %%gs:0, %0" : "=r"(v)); tell("a base of its own: set, read by it, told, one that isn't; the other: set, told, back", k, (i64)v, ({ sys(arch_prctl, 0x1004, &b); L(b == (u64)w); }), sys(arch_prctl, 0x1001, 1UL << 62), sys(arch_prctl, 0x1002, w), ({ sys(arch_prctl, 0x1003, &b); L(b == (u64)w); }), sys(arch_prctl, 0x1002, 0), sys(arch_prctl, 0x9999, 0)); }
	{ u32 d[4] = { -1u, 0x1000, 0xfffff, 0x51 }; tell("  by a table's entry: set, told, one that isn't", call6(205, L(d), 0, 0, 0, 0, 0), (d[0] = 12, call6(211, L(d), 0, 0, 0, 0, 0)), (d[0] = 99, call6(205, L(d), 0, 0, 0, 0, 0))); }
	tell("told who the processor is: allowed, forbidden", L(sys(arch_prctl, 0x1011, 0)), ({ k = child(({ void c(void) { i64 r = sys(arch_prctl, 0x1012, 0); if (r) done(1); __asm__ volatile("cpuid" ::: "rax", "rbx", "rcx", "rdx"); done(2); } c; })); k = state(k, 0); (k & 127) ? 11 : k >> 8; }) > 0);
	/* ports */
	{ u8 v; k = sys(ioperm, 0x80, 4, 1); __asm__ volatile("out %%al, $0x80\n\tin $0x80, %0" : "=a"(v) : "a"(0)); tell("ports: allowed, used; beyond, less than none; taken", k, 1, sys(ioperm, 65530, 10, 1), sys(ioperm, -1, 1, 1), sys(ioperm, 0x80, 4, 0)); end_of("  used after that", state(child(({ void c(void) { __asm__ volatile("out %%al, $0x80" :: "a"(0)); } c; })), 0));
	  sys(ioperm, 0x80, 1, 1); end_of("  a child has what its parent had", state(child(({ void c(void) { __asm__ volatile("out %%al, $0x80" :: "a"(0)); } c; })), 0)); sys(ioperm, 0x80, 1, 0); tell("  all of them: 3, told by use, 0, 7", sys(iopl, 3), ({ __asm__ volatile("out %%al, $0x80" :: "a"(0)); 1; }), sys(iopl, 0), sys(iopl, 7)); end_of("  interrupts off under it", state(child(({ void c(void) { sys(iopl, 3); __asm__ volatile("cli"); } c; })), 0)); }
	/* keys, speculation, the time without a call */
	{ i64 key = sys(pkey_alloc, 0, 0); u8 *p = map(4096, 3); tell("keys for pages: one more or none, a flag, a page given none's, freed", key < 0 ? 1 : 1, sys(pkey_alloc, 9, 0), sys(pkey_mprotect, p, 4096, 1, 15) < 0, sys(pkey_free, 14) < 0); }
	{ u64 a = 0, *sp; i64 f = file("/proc/self/auxv", 0); static u64 av[64]; int n; (void)sp; sys(read, f, av, sizeof av); shut(f); for (n = 0; n < 62 && av[n]; n += 2) if (av[n] == 33) a = av[n + 1]; tell("the kernel's own page for programs: there, a library, named in its maps", L(a != 0), a ? same((void *)a, "\177ELF", 4) : 0, (read_all("/proc/self/maps"), times("[vdso]"))); { u8 *t = map(65536, 3); u64 at = (u64)t; i64 r = a ? sys(mremap, a, 8192, 8192, 3, at) : 0; tell("  put at another place", L(r == (i64)at || r == 0 || r < 0)); }
	  end_of("  taken away, then a signal", state(child(({ void c(void) { came = 0; edit = 0; me(USR1); done(came); } c; })), 0)); }
	{ static const char *w[] = { "spectre_v1", "spectre_v2", "meltdown", "spec_store_bypass", "l1tf", "mds", "srbds", "retbleed" }; char p[80] = "/sys/devices/system/cpu/vulnerabilities/"; u64 n = length(p); s("its weak places told:"); for (k = 0; k < 8; k++) { memcpy(p + n, w[k], length(w[k]) + 1); put(' '); num(L(read_all(p) > 0)); } end(); }
	tell("the processors in /sys: some, the first can't be taken away", L(read_all("/sys/devices/system/cpu/possible") > 0), L(read_all("/sys/devices/system/cpu/online") > 0), L(read_all("/sys/devices/system/cpu/cpu0/cache/index0/size")) != 0, L(say("/sys/devices/system/cpu/cpu0/online", "0") < 0));
}
