/* look.S: what stands in the registers a call may change, right behind it (our own writing). smash_see_NAME(u64 out[9]) puts a word of its own into each, the first even, calls smash_NAME and stores
 * rcx rdx rsi rdi r8 r9 r10 r11 as they come back, then rax. Without the kernel's headers it stands in a small program too: the registers alone can be looked at anywhere. */
#ifdef __KERNEL__
#include <linux/linkage.h>
#else
#define SYM_FUNC_START(n) .globl n; .type n, @function; n:
#define SYM_FUNC_END(n) .size n, . - n
#define RET ret
#endif

#define WORD(k) 0x5ec2e70000000000 + (k) * 2

.macro SEE name
SYM_FUNC_START(smash_see_\name)
	pushq	%rbx
	movq	%rdi, %rbx
	movabsq	$WORD(1), %rcx
	movabsq	$WORD(2), %rdx
	movabsq	$WORD(3), %rsi
	movabsq	$WORD(4), %rdi
	movabsq	$WORD(5), %r8
	movabsq	$WORD(6), %r9
	movabsq	$WORD(7), %r10
	movabsq	$WORD(8), %r11
	movabsq	$WORD(9), %rax
	call	smash_\name
	movq	%rcx, (%rbx)
	movq	%rdx, 8(%rbx)
	movq	%rsi, 16(%rbx)
	movq	%rdi, 24(%rbx)
	movq	%r8, 32(%rbx)
	movq	%r9, 40(%rbx)
	movq	%r10, 48(%rbx)
	movq	%r11, 56(%rbx)
	movq	%rax, 64(%rbx)
	popq	%rbx
	RET
SYM_FUNC_END(smash_see_\name)
.endm

	.text
	SEE	plain
	SEE	tail
	SEE	said

	.section .note.GNU-stack, "", @progbits
