# libffi for Windows NT on PowerPC: the calls. See ffi.c in this directory.

	.text

# void ffi_call_NT(void *function, const unsigned *words, unsigned count,
#                  const double *fprs, unsigned *results)
#
# Calls the function (a descriptor) with the argument words in r3 to r10
# and the parameter area, and the 13 values of fprs in f1 to f13. results
# gets r3, r4 and f1. The frame has a parameter area of 128 words.
	.globl	..ffi_call_NT
	.p2align	2
..ffi_call_NT:
	mflr	0
	stw	0, 8(1)
	stwu	1, -560(1)
.L_call_body:
	stw	2, 552(1)
	stw	7, 548(1)
	mr	11, 3
	addi	12, 1, 24
	cmpwi	5, 0
	beq	.L_call_copied
	mtctr	5
.L_call_copy:
	lwz	0, 0(4)
	addi	4, 4, 4
	stw	0, 0(12)
	addi	12, 12, 4
	bdnz	.L_call_copy
.L_call_copied:
	lfd	1, 0(6)
	lfd	2, 8(6)
	lfd	3, 16(6)
	lfd	4, 24(6)
	lfd	5, 32(6)
	lfd	6, 40(6)
	lfd	7, 48(6)
	lfd	8, 56(6)
	lfd	9, 64(6)
	lfd	10, 72(6)
	lfd	11, 80(6)
	lfd	12, 88(6)
	lfd	13, 96(6)
	lwz	3, 24(1)
	lwz	4, 28(1)
	lwz	5, 32(1)
	lwz	6, 36(1)
	lwz	7, 40(1)
	lwz	8, 44(1)
	lwz	9, 48(1)
	lwz	10, 52(1)
	lwz	0, 0(11)
	lwz	2, 4(11)
	mtctr	0
	bctrl
	lwz	2, 552(1)
	lwz	7, 548(1)
	stw	3, 0(7)
	stw	4, 4(7)
	stfd	1, 8(7)
	addi	1, 1, 560
	lwz	0, 8(1)
	mtlr	0
	blr
.L_call_end:

# The code of a closure: r2 is the closure (the second word of its
# descriptor). The argument registers go to the parameter area of the
# caller, f1 to f13 into this frame, and ffi_closure_helper_NT gets them
# with the TOC pointer of this image (the third word of the descriptor).
	.globl	..ffi_closure_NT
	.globl	ffi_closure_NT_code
	.p2align	2
..ffi_closure_NT:
ffi_closure_NT_code:
	stw	3, 24(1)
	stw	4, 28(1)
	stw	5, 32(1)
	stw	6, 36(1)
	stw	7, 40(1)
	stw	8, 44(1)
	stw	9, 48(1)
	stw	10, 52(1)
	mflr	0
	stw	0, 8(1)
	stwu	1, -176(1)
.L_closure_body:
	stfd	1, 56(1)
	stfd	2, 64(1)
	stfd	3, 72(1)
	stfd	4, 80(1)
	stfd	5, 88(1)
	stfd	6, 96(1)
	stfd	7, 104(1)
	stfd	8, 112(1)
	stfd	9, 120(1)
	stfd	10, 128(1)
	stfd	11, 136(1)
	stfd	12, 144(1)
	stfd	13, 152(1)
	mr	3, 2
	lwz	2, 8(3)
	addi	4, 1, 200
	addi	5, 1, 56
	addi	6, 1, 160
	bl	..ffi_closure_helper_NT
	lfd	1, 168(1)
	lwz	3, 160(1)
	lwz	4, 164(1)
	addi	1, 1, 176
	lwz	0, 8(1)
	mtlr	0
	blr
.L_closure_end:

	.section	.pdata,"dr"
	.p2align	2
	.long	..ffi_call_NT
	.long	.L_call_end
	.long	0
	.long	0
	.long	.L_call_body
	.long	..ffi_closure_NT
	.long	.L_closure_end
	.long	0
	.long	0
	.long	.L_closure_body
