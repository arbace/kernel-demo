/* The generated harness's machine part: the imports' entries (one a slot of 16 bytes, at a fixed address in both sides' executables), and
   the call into the unit on a stack of its own. */
#define N 32768
/* the vector registers hold what the runner left there, addresses of its own among it; a unit that saves them (fxsave) finds zeros on both sides */
	.macro novec
	.irp i, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
	pxor %xmm\i, %xmm\i
	.endr
	.endm
	.section khstub, "ax", @progbits
	.balign 16
kh_stubs:
	.set i, 0
	.rept N
	.balign 16
	pushq $i
	jmp stub
	.set i, i + 1
	.endr
	.balign 16
/* the frame on_stub reads: six argument registers, rax, r10, r11, the import's number, the return address, the stack's arguments */
stub:	push %r11
	push %r10
	push %rax
	push %r9
	push %r8
	push %rcx
	push %rdx
	push %rsi
	push %rdi
	mov %rsp, %rdi
	push %rbx
	mov %rsp, %rbx
	sub $32, %rsp
	and $-16, %rsp
	mov %rsp, %rsi
	cld
	call on_stub
	novec
	mov (%rsp), %rax
	mov 8(%rsp), %rdx
	mov %rbx, %rsp
	pop %rbx
	pop %rdi
	pop %rsi
	add $8, %rsp
	pop %rcx
	pop %r8
	pop %r9
	add $8, %rsp
	pop %r10
	pop %r11
	add $8, %rsp
	ret

	.text
/* u64 kh_call(fn, reg[6], st, nst, stack, hi) */
	.globl kh_call
kh_call:
	push %rbx
	push %rbp
	push %r12
	push %r13
	push %r14
	push %r15
	push %r9
	mov %rsp, %rbx
	mov %rdi, %rax
	mov %rsi, %r10
	mov %r8, %rsp
	mov %ecx, %ecx
	lea 0(,%rcx,8), %r11
	sub %r11, %rsp
1:	test %ecx, %ecx
	jz 2f
	dec %ecx
	mov (%rdx,%rcx,8), %r11
	mov %r11, (%rsp,%rcx,8)
	jmp 1b
2:	mov %rax, %r11
	mov (%r10), %rdi
	mov 8(%r10), %rsi
	mov 16(%r10), %rdx
	mov 24(%r10), %rcx
	mov 32(%r10), %r8
	mov 40(%r10), %r9
	novec
	xor %eax, %eax
	xor %ebp, %ebp
	xor %r10d, %r10d
	xor %r12d, %r12d
	xor %r13d, %r13d
	xor %r14d, %r14d
	xor %r15d, %r15d
	call *%r11
	.globl kh_after
kh_after:
	cld
	mov %rbx, %rsp
	pop %r9
	mov %rdx, (%r9)
	pop %r15
	pop %r14
	pop %r13
	pop %r12
	pop %rbp
	pop %rbx
	ret
/* what a kernel with the guards against speculation calls through and returns by: plain here (the kernel patches them at its start) */
	.balign 16
	.globl u___x86_return_thunk
u___x86_return_thunk:
	ret
	int3
	.irp r, rax, rbx, rcx, rdx, rsi, rdi, rbp, r8, r9, r10, r11, r12, r13, r14, r15
	.globl u___x86_indirect_thunk_\r
u___x86_indirect_thunk_\r:
	jmp *%\r
	int3
	.endr
	.section .note.GNU-stack, "", @progbits
