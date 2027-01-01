// Our own writing: a harness's start where there is no Linux below it: a64m, Arbace's arm64 machine, at EL1 as the kernel's own code runs (bin/arm64-objects). With Arbace's
// test/asm/a64m/lib/virt.s and mmu.s, and its a64/rt.c compiled with -DRT_SYS. An exception but a warning's ends the run by its line.
	.text
	.globl	_start, sys
_start:	bl	v_init
	bl	mmu_on
	adrp	x9, room_end
	add	x9, x9, :lo12:room_end
	mov	sp, x9
	adrp	x9, a_task
	add	x9, x9, :lo12:a_task
	msr	sp_el0, x9
	msr	tpidr_el1, xzr
	adrp	x9, fault
	add	x9, x9, :lo12:fault
	adrp	x10, hook
	str	x9, [x10, :lo12:hook]
	mov	x29, #0
	mov	x30, #0
	bl	start_c
// sys(64, 1, TEXT, BYTES) writes, sys(94, STATUS) ends
sys:	cmp	x0, #64
	b.ne	3f
	mov	x4, #0x09000000
	mov	x5, x3
1:	cbz	x5, 2f
	ldrb	w6, [x2], #1
	str	w6, [x4]
	sub	x5, x5, #1
	b	1b
2:	mov	x0, x3
	ret
3:	mov	x19, x1
	adrp	x0, ended
	add	x0, x0, :lo12:ended
	bl	say
	mov	x0, x19
	bl	hex
	bl	nl
	mov	x0, #0x0008
	movk	x0, #0x8400, lsl #16
	hvc	#0
	b	.
// (the brk of a WARN or a BUG: said, and on behind it, as the kernel's own handler goes on after the first)
fault:	mrs	x0, esr_el1
	mov	w1, #0x800
	movk	w1, #0xf200, lsl #16
	cmp	w0, w1
	b.ne	1f
	stp	x29, x30, [sp, #-16]!
	adrp	x0, warned
	add	x0, x0, :lo12:warned
	bl	say
	ldp	x29, x30, [sp], #16
	ret
1:	adrp	x0, faulted
	add	x0, x0, :lo12:faulted
	bl	say
	mov	x0, x30
	adrp	x20, seen
	add	x20, x20, :lo12:seen
	ldr	x0, [x20, #32]
	bl	hex
	bl	note
	mov	x0, #94
	mov	x1, #255
	b	sys
	.section .rodata
ended:	.asciz	"exit"
faulted: .asciz	"fault"
warned:	.asciz	"(a warning or a bug)\n"
	.bss
	.balign	4096
	.globl	a_task
a_task:	.space	65536
	.space	65536
room_end:
