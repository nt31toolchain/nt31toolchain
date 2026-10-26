# Stack probe for powerpcle-windows-msvc, as the compiler calls it in the
# prologue of a function with a frame of 4096 bytes or more:
#
#   li/lis r12, -size ; bl .._RtlCheckStack.12 ; stwux r1, r1, r12
#
# It touches each page between the stack limit of the thread (TEB+8, r13 is
# the TEB) and the new stack pointer, from the top down, so that the system
# commits them one after the other through the guard page. It changes r0,
# r11, ctr and cr0 only; r12 stays as it is.

	.text
	.globl	.._RtlCheckStack.12
	.p2align	2
.._RtlCheckStack.12:
	add	11, 1, 12
	lwz	0, 8(13)
	subf.	11, 11, 0
	blelr
	addi	0, 11, 4095
	srwi	0, 0, 12
	mtctr	0
	lwz	11, 8(13)
1:	lwzu	0, -4096(11)
	bdnz	1b
	blr
.L_RtlCheckStack_end:

	.section	.pdata,"dr"
	.p2align	2
	.long	.._RtlCheckStack.12
	.long	.L_RtlCheckStack_end
	.long	0
	.long	0
	.long	.._RtlCheckStack.12
