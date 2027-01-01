/* fault.c: a module whose first function meets a plain fault, to see what the kernel says and that it goes on. MIT OR GPL-2.0-only, Copyright (c) the Arbace authors (LICENSE.md).
   WHICH: 1 reads near address 0; 2 writes to its own code; 3 jumps to 0; 4 an undefined instruction; 5 gives the scheduler a null task, so that the fault comes with interrupts off */
#define WAKE
#include "../module.h"
#define NAME "fault" S(WHICH)
__attribute__((used, section(".data"))) volatile struct { u64 magic, go, room[20]; } ask = { MAGIC };
__attribute__((noinline)) static void deep(void) {
#if WHICH == 1
  asm volatile("ldr x9, [%0, #24]" :: "r"(0L) : "x9", "memory");
#elif WHICH == 2
  asm volatile("adr x9, .\n str xzr, [x9]" ::: "x9", "memory");
#elif WHICH == 3
  void (*volatile f)(void) = 0; f(); asm volatile("");
#elif WHICH == 4
  asm volatile("udf #7");
#else
  wake_up_process(0); asm volatile("");
#endif
}
__attribute__((section(".init.text"), used)) int init_module(void) { if (!ask.go) return -1; _printk("\0016" NAME ": begins\n"); deep(); _printk("\0016" NAME ": went on\n"); return 0; }
MODULE(NAME, 6)
