/* module.h: what a module for the arm64 kernel needs, against no header of the kernel: what its loader looks for, by sizes and places that tiny-make.sh takes from a module of the kernel it is for.
   MIT OR GPL-2.0-only, Copyright (c) the Arbace authors (LICENSE.md). MODULE("name", length of the name) once in a file; its first function is init_module. WAKE: it calls wake_up_process too */
extern int _printk(const char *, ...); extern int wake_up_process(void *);
typedef unsigned long u64;
#define MAGIC 0x9e5a5c0de5a5c0de     /* loads.h finds it in the file and writes the word behind it. Without that a module of ours does nothing: its first function ends at once */
#define STR(x) #x
#define S(x) STR(x)
#ifdef WAKE
#define WOKEN " .org 2b + 64\n 3: .quad " S(CRC_WAKE) "\n .asciz \"wake_up_process\"\n .org 3b + 64\n"
#else
#define WOKEN " .org 2b + 64\n"
#endif
#define MODULE(NAME, LENGTH) asm(".section .modinfo,\"a\"\n .asciz \"license=Dual MIT/GPL\"\n .asciz \"depends=\"\n .asciz \"name=" NAME "\"\n .asciz \"vermagic=" VERMAGIC "\"\n" \
  ".section .gnu.linkonce.this_module,\"aw\"\n .p2align 6\n .globl __this_module\n__this_module: .skip 24\n .ascii \"" NAME "\"\n .skip " S(INIT_AT) " - 24 - " S(LENGTH) "\n .quad init_module\n .skip " S(SIZE) " - " S(INIT_AT) " - 8\n" \
  ".section __versions,\"a\"\n .p2align 3\n 1: .quad " S(CRC_LAYOUT) "\n .asciz \"module_layout\"\n .org 1b + 64\n 2: .quad " S(CRC_PRINTK) "\n .asciz \"_printk\"\n" WOKEN \
  ".section .plt,\"ax\"\n .byte 0\n .section .init.plt,\"a\"\n .byte 0\n .section .text.ftrace_trampoline,\"ax\"\n .byte 0\n .section .init.text.ftrace_trampoline,\"a\"\n .byte 0\n .text\n");
