/* Faults of a program's own making, and pages that come, are shared and are copied: mmap(2), mprotect(2), madvise(2), memfd_create(2), sigaction(2)'s codes. */
#include "tries.h"
#include <asm/mman.h>
#include <linux/mman.h>
#include <linux/resource.h>
asm(".text\n.type rd1b, %function\nrd1b: ldrb w0, [x0]\n ret\n.type rd8, %function\nrd8: ldr x0, [x0]\n ret\n.type wr1b, %function\nwr1b: mov w1, #7\n strb w1, [x0]\n ret\n.type go_to, %function\ngo_to: br x0\n"
    ".type ldxr8, %function\nldxr8: ldxr x0, [x0]\n clrex\n ret\n.type stxr8, %function\nstxr8: mov x1, #1\n mov x3, x0\n stxr w2, x1, [x3]\n mov x0, #0\n ret\n.type ldar8, %function\nldar8: ldar x0, [x0]\n ret\n.type stlr8, %function\nstlr8: stlr xzr, [x0]\n ret\n"
    ".type ldaxp8, %function\nldaxp8: ldaxp x0, x1, [x0]\n clrex\n ret\n.type ldp8, %function\nldp8: ldp x0, x1, [x0]\n ret\n.type prf, %function\nprf: prfm pldl1keep, [x0]\n ret\n.type badsp, %function\nbadsp: mov x3, sp\n sub x4, x3, #8\n mov sp, x4\n ldr x0, [sp]\n mov sp, x3\n ret\n"
    ".type ldtr8, %function\nldtr8: ldtr x0, [x0]\n ret\n.type ret42, %function\nret42: mov w0, #42\n ret\n.type ret42_end, %function\nret42_end:\n");
extern char rd1b[], rd8[], wr1b[], go_to[], ldxr8[], stxr8[], ldar8[], stlr8[], ldaxp8[], ldp8[], prf[], badsp[], ldtr8[], ret42[], ret42_end[];
static const char text_like[64] = "read only";
static u64 words[8] __attribute__((aligned(64))) = { 0x1122334455667788, 2, 3, 4 };
static long shared_child(void (*f)(u8 *), u8 *p) { long c = C5(clone, SIGCHLD, 0, 0, 0, 0); int st = 0; if (!c) { f(p); C1(exit_group, p[0] + p[4096]); for (;;) ; } C4(wait4, c, &st, 0, 0); return st; }
static void writes_both(u8 *p) { p[0] = 50; p[4096] = 60; }
static void reads_both(u8 *p) { }

void memory(void) {
  catch_all();
  u8 *p = PAGES(8, 3, 0x22); p[0] = 1; long k;
  C3(mprotect, p + 4096, 4096, 0); C3(mprotect, p + 8192, 4096, 1); C2(munmap, p + 3 * 4096, 4096);
  TRY("read at 0", rd1b, 0, 0); TRY("write at 16", wr1b, 16, 0); TRY("jump to 0", go_to, 0, 0); TRY("prefetch at 16", prf, 16, 0);
  TRY("read a kernel's address", rd1b, 0xffff800080000000, 0); TRY("write it", wr1b, 0xffff800080000000, 0); TRY("jump there", go_to, 0xffff800080000000, 0); TRY("read the last byte of all", rd1b, ~0UL, 0);
  TRY("read past the program's half", rd1b, 1UL << 52, 0); TRY("write there", wr1b, 1UL << 52, 0); TRY("jump there", go_to, 1UL << 52, 0);
  TRY("read with a tag in the top byte", rd1b, (u64)p | 5UL << 56, 1); TRY("write with a tag, a page that is not there", wr1b, (u64)(p + 3 * 4096) | 5UL << 56, 0); TRY("jump with a tag", go_to, (u64)ret42 | 5UL << 56, 1);
  TRY("read a page without rights", rd1b, p + 4096, 0); TRY("write it", wr1b, p + 4096, 0); TRY("jump there", go_to, p + 4096, 0); TRY("read across into it", rd8, p + 4092, 0);
  TRY("read a page to be read only", rd1b, p + 8192, 1); TRY("write it", wr1b, p + 8192, 0); TRY("write it again", wr1b, p + 8192 + 5, 0); TRY("jump there", go_to, p + 8192, 0);
  TRY("read a page given back", rd1b, p + 3 * 4096, 0); TRY("write the program's constants", wr1b, text_like, 0); TRY("write the program's text", wr1b, ret42, 0); TRY("jump into data", go_to, words, 0); TRY("jump to the stack", go_to, &k, 0);
  C3(mprotect, p + 8192, 4096, 3); TRY("a right given, write", wr1b, p + 8192, 0); C3(mprotect, p + 8192, 4096, 1); TRY("taken again, write", wr1b, p + 8192, 0); TRY("read", rd1b, p + 8192, 1);

  u8 *x = PAGES(1, 3, 0x22); u32 *from = (u32 *)ret42, *to = (u32 *)x; while (from < (u32 *)ret42_end) *to++ = *from++;
  tell("code written, then made to run", 1, C3(mprotect, x, 4096, 5)); asm volatile("dc cvau, %0\n dsb ish\n ic ivau, %0\n dsb ish\n isb" :: "r"(x)); TRY("run", go_to, x, 1); TRY("write", wr1b, x, 0);
  tell("to run only", 1, C3(mprotect, x, 4096, 4)); TRY("run", go_to, x, 1); TRY("read", rd1b, x, 0); TRY("write", wr1b, x, 0);
  k = C3(mprotect, x, 4096, 5 | PROT_BTI); tell("with branch targets guarded", 1, k); TRY("jump where no target is", go_to, x, 1);
  tell("with tags of memory", 1, C3(mprotect, x, 4096, 3 | PROT_MTE)); tell("a right that is none", 1, C3(mprotect, x, 4096, 0x100)); tell("at an odd address", 1, C3(mprotect, x + 1, 4096, 1)); tell("where nothing is", 1, C3(mprotect, 0x10000, 4096, 1));

  TRY("a word at an odd address", rd8, (u64)words + 1, 1); TRY("a pair at an odd address", ldp8, (u64)words + 3, 0); TRY("ldtr", ldtr8, words, 1);
  TRY("ldxr at 13", ldxr8, (u64)words + 13, 0); TRY("stxr at 13", stxr8, (u64)words + 13, 0); TRY("ldar at 13", ldar8, (u64)words + 13, 0); TRY("stlr at 13", stlr8, (u64)words + 13, 0); TRY("ldaxp at 8", ldaxp8, (u64)words + 8, 0); TRY("ldxr at 8", ldxr8, (u64)words + 8, 1);
  TRY("jump to an address and 2", go_to, (u64)ret42 + 2, 0); TRY("jump to 1", go_to, 1, 0); TRY("a load by a stack pointer off by 8", badsp, 0, 0);

  long fd = C2(memfd_create, "a", 0); C2(ftruncate, fd, 5000); u8 *m = (u8 *)C6(mmap, 0, 4 * 4096, 3, 1, fd, 0), *q = (u8 *)C6(mmap, 0, 4 * 4096, 3, 2, fd, 0);
  TRY("a file's page, write", wr1b, m, 0); TRY("the last page's rest", rd1b, m + 8191, 1); TRY("past the file's end, read", rd1b, m + 8192, 0); TRY("past the file's end, write", wr1b, m + 8192, 0); TRY("past the file's end, a private mapping", wr1b, q + 8192, 0);
  tell("private: sees", 1, L(q[0])); q[0] = 9; tell("private written: here, there", 2, L(q[0]), L(m[0])); C2(ftruncate, fd, 3 * 4096); TRY("the file made longer, write", wr1b, m + 8192, 0); C2(ftruncate, fd, 0); TRY("made empty, read", rd1b, m, 0); TRY("made empty, the private copy", rd1b, q, 0);
  u8 *r = (u8 *)C6(mmap, 0, 4096, 1, 1, fd, 0); C2(ftruncate, fd, 4096); TRY("a shared page to be read only, read", rd1b, r, 1); TRY("write", wr1b, r, 0); C3(mprotect, r, 4096, 3); TRY("a right given, write", wr1b, r, 0); tell("in the file", 1, L(m[0]));

  u8 *c = PAGES(2, 3, 0x22); c[0] = 5; c[4096] = 6;
  tell("a child writes both pages: its sum, ours stay", 3, shared_child(writes_both, c) >> 8, L(c[0]), L(c[4096]));
  tell("a child reads only, then we write", 1, shared_child(reads_both, c) >> 8); c[0] = 7; c[4096] = 8; tell("ours", 2, L(c[0]), L(c[4096]));
  c = PAGES(2, 3, 0x21); tell("the same in common pages", 1, shared_child(writes_both, c) >> 8); tell("ours", 2, L(c[0]), L(c[4096]));

  c = PAGES(1, 3, 0x22); c[7] = 3; k = C3(madvise, c, 4096, MADV_DONTNEED); tell("thrown away: result, now", 2, k, L(c[7])); c[7] = 4; k = C3(madvise, c, 4096, MADV_FREE); c[7] = 5; tell("given up, then written", 2, k, L(c[7]));
  k = C3(madvise, c, 4096, MADV_POPULATE_WRITE); tell("asked for before it is used", 2, k, L(c[7])); tell("asked for where nothing is", 1, C3(madvise, 0x10000, 4096, MADV_POPULATE_READ)); C3(mprotect, c, 4096, 1); tell("asked for to write, read only", 1, C3(madvise, c, 4096, MADV_POPULATE_WRITE));
  u8 *b = PAGES(3 * 512, 3, 0x22), *h = (u8 *)(((u64)b + 0x1fffff) & ~0x1fffffUL); k = C3(madvise, h, 0x200000, MADV_HUGEPAGE); u64 sum = 0; for (u64 i = 0; i < 0x200000; i += 4096) { sum += h[i]; h[i] = 1; } for (u64 i = 0; i < 0x200000; i += 4096) sum += h[i]; tell("two megabytes, touched: zero before, one after", 1, sum);
  C3(mprotect, h + 0x100000, 4096, 1); TRY("one page in them to be read only, write", wr1b, h + 0x100000, 0); TRY("its neighbour, write", wr1b, h + 0x101000, 0); C3(madvise, h, 0x200000, MADV_DONTNEED); TRY("thrown away, read", rd1b, h + 0x5000, 1);
  tell("a mapping where nothing may be: at 0, past the half, odd", 3, C6(mmap, 0, 4096, 3, 0x32, -1, 0) == 0, C6(mmap, 1UL << 60, 4096, 3, 0x32, -1, 0), C6(mmap, 4097, 4096, 3, 0x32, -1, 0));
  u8 *g = (u8 *)C6(mmap, 0, 900 * 4096, 0, 0x22, -1, 0); g = (u8 *)C6(mmap, g + 896 * 4096, 4 * 4096, 3, 0x22 | 0x10 | MAP_GROWSDOWN, -1, 0);
  C2(munmap, g - 896 * 4096, 896 * 4096); TRY("a mapping that grows down, a page below", wr1b, g - 100, 0); TRY("two more below", wr1b, g - 3 * 4096 + 8, 0);
}

/* the stack's end */
static __attribute__((noinline)) long deep(long n) { volatile u8 room[4000]; room[0] = n; room[3999] = 1; return n ? deep(n - 1) + room[0] : room[3999]; }
static void deep_for_ever(u64 a) { deep(1L << 40); }
static void deep_a_little(u64 a) { GAVE = deep(a); }
static void falls_deep(void) { on(SIGSEGV, 0, 0, 0); deep(1L << 40); }
static void falls_deep_caught(void) { stack_t off = { 0, SS_DISABLE, 0 }; catch_all(); C2(sigaltstack, &off, 0); deep(1L << 40); }
static long ends(void (*f)(void)) { long c = C5(clone, SIGCHLD, 0, 0, 0, 0); int st = 0; if (!c) { f(); C1(exit_group, 0); for (;;) ; } C4(wait4, c, &st, 0, 0); return st & 0x7f ? -(st & 0x7f) : st >> 8; }
void stacks(void) {
  struct rlimit l = { 256 * 1024, 256 * 1024 }, none = { 0, 0 }; C4(prlimit64, 0, RLIMIT_CORE, &none, 0); tell("a stack of 256 KB", 1, C4(prlimit64, 0, RLIMIT_STACK, &l, 0)); catch_all();
  long h = attempt(deep_a_little, 40); tell("40 calls of 4 KB", 2, h, L(h == 0));
  h = attempt(deep_for_ever, 0); tell("calls without an end: signal, code, a write, near the stack's pointer", 5, h, L(hit.sig), L(hit.code), L(hit.esr >> 6 & 1), L(hit.addr - (keep[12] - 300 * 1024) < 300 * 1024));
  h = attempt(deep_for_ever, 0); tell("once more", 3, h, L(hit.sig), L(hit.code)); h = attempt(deep_a_little, 40); tell("and 40 calls again", 1, h);
  tell("without a handler: the child's signal", 1, -ends(falls_deep)); tell("a handler, but no stack for it", 1, -ends(falls_deep_caught));
}
