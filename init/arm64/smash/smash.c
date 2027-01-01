/* smash.c: a module that looks at what the kernel's OWN functions do for their protection, FOR A GUEST ALONE. MIT OR GPL-2.0-only, Copyright (c) the Arbace authors (LICENSE.md).
   The kernel's kallsyms_on_each_symbol(f, data) has an array of 512 bytes in its frame and hands it to a function of the caller's, here to f below: so f stands right above a frame of the kernel's.
   ask.how, written into this file by init.c before it is loaded:
   1 what stands in x1 to x17 behind some functions of the kernel's; 2 whether the return addresses on the stack are signed; 3 the array filled to its end; 4 the return address of that frame changed; 5 written over the array's end, through the guard */
#include "../module.h"
typedef unsigned char u8;
#define WORD(k) (0x5ec2e70000000000 + (k) * 2 + 2)
__attribute__((used, section(".data"))) volatile struct { u64 magic, how, n, each, at[13]; } ask = { MAGIC };
#define SAY(...) _printk("\0016smash: " __VA_ARGS__)
static u64 home; __attribute__((used)) u64 smash_home(void) { SAY("it returned elsewhere, to a place of ours\n"); return home; }
u64 smash_see(u64 f, u64 *out, u64 a, u64 b); void smash_elsewhere(void);
asm(".text\n .globl smash_see, smash_elsewhere\n"
  "smash_see: stp x29, x30, [sp, #-32]!\n mov x29, sp\n stp x19, x20, [sp, #16]\n mov x19, x1\n mov x20, x0\n mov x0, x2\n mov x1, x3\n"
  ".irp k, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17\n movz x\\k, #0x5ec2, lsl #48\n movk x\\k, #0xe700, lsl #32\n movk x\\k, #\\k * 2 + 2\n .endr\n blr x20\n"
  ".irp k, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17\n str x\\k, [x19, #\\k * 8]\n .endr\n ldp x19, x20, [sp, #16]\n ldp x29, x30, [sp], #32\n ret\n"
  "smash_elsewhere: stp x0, x1, [sp, #-16]!\n bl smash_home\n mov x30, x0\n ldp x0, x1, [sp], #16\n ret\n");
static u64 guard(void) { u64 t; asm("mrs %0, sp_el0" : "=r"(t)); return *(u64 *)(t + GUARD_AT); }
static u64 plain(u64 a) { return a | 0xffffUL << 48; }                                  /* an address of the kernel's without a signature */
__attribute__((noinline)) static int f(void *data, const char *name, u64 addr) {
  u64 *up = __builtin_frame_address(0), how = ask.how; u8 *p = (u8 *)name;            /* up[0]: the record of the kernel's frame, up[1]: where f returns to */
  if (how == 2) {
    u64 in = plain(up[1]), kept = 0, bare = 0; u64 *r = (u64 *)up[0];
    for (int i = 0; i < 40 && r && r[1]; i++, in = plain(r[1]), r = (u64 *)r[0]) {
      int own = in >= (u64)ask.each >> 28 << 28 && in < ((u64)ask.each >> 28 << 28) + (1UL << 28);   /* the kernel's image, not this module */
      if (own) { SAY("frame: %ps keeps its return address %s\n", (void *)in, r[1] != plain(r[1]) ? "signed" : "bare"); if (r[1] != plain(r[1])) kept++; else bare++; }
    }
    SAY("the kernel's own frames here: %s signed, %s bare\n", kept ? "some" : "none", bare ? "some" : "none");
  }
  if (how == 3) { for (int i = 0; i < 512; i++) ((volatile u8 *)p)[i] = 0x41; SAY("512 bytes into 512\n"); }
  if (how == 4) { u64 *r = (u64 *)up[0]; home = plain(r[1]); SAY("the return address of %ps changed\n", (void *)plain(up[1])); r[1] = (u64)smash_elsewhere; }
  if (how == 5) {
    u64 g = guard(), to = 0; for (u64 i = 512; i < 768 && !to; i += 8) if (*(u64 *)(p + i) == g) to = i + 8;
    SAY("%s behind the array; written over its end\n", to ? "a guard stands" : "no guard"); if (!to) to = 576;
    for (u64 i = 0; i < to; i++) ((volatile u8 *)p)[i] = 0x41;
  }
  return 1;
}
static u64 w[18];
static const char *told(int k) { return !w[k] ? "0" : w[k] == WORD(k) ? "kept" : "left"; }
static char list[100]; static const char *left(void) {                               /* the registers that hold neither 0 nor our word: a value of the function's own, or of one that it called */
  int n = 0; for (int k = 1; k < 16; k++) if (w[k] && w[k] != WORD(k)) { list[n++] = ' '; list[n++] = 'x'; if (k > 9) list[n++] = '1'; list[n++] = '0' + k % 10; }
  list[n] = 0; return n ? list : " nothing";
}
__attribute__((section(".init.text"), used)) int init_module(void) {
  if (!ask.how || !ask.each) return -1;
  if (ask.how == 1) for (u64 i = 0; i < ask.n; i++) {
    u64 a = ask.at[i]; int e = a == ask.each; smash_see(a, w, e ? (u64)f : WORD(0), e ? 0 : WORD(1));
    SAY("behind %ps, of x1 to x15 left:%s\n", (void *)a, left());
    SAY("detail: behind %ps: x1 %s, x2 %s, x3 %s, x4 %s, x5 %s, x6 %s, x7 %s, x8 %s\n", (void *)a, told(1), told(2), told(3), told(4), told(5), told(6), told(7), told(8));
    SAY("detail: behind %ps: x9 %s, x10 %s, x11 %s, x12 %s, x13 %s, x14 %s, x15 %s\n", (void *)a, told(9), told(10), told(11), told(12), told(13), told(14), told(15));
    SAY("detail: behind %ps: x16 %s, x17 %s\n", (void *)a, told(16), told(17));
  } else SAY("back from it: %d\n", ((int (*)(void *, void *))ask.each)((void *)f, 0));
  return -125;
}
#ifdef SECOND                                                                         /* the task that loads it dies in its first function, and then no other of its name can be loaded */
MODULE("smash2", 6)
#else
MODULE("smash", 5)
#endif
