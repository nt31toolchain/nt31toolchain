# Structured exception handling for powerpcle-windows-msvc. See
# nt31_code_pointer.h.

	.text

# void *__nt31_CallCode(const void *code, void *argument0, void *argument1)
#
# Calls a code address of this image (a filter or a funclet from the
# exception tables) with two arguments; the TOC pointer stays that of the
# caller.
	.globl	..__nt31_CallCode
	.p2align	2
..__nt31_CallCode:
	mflr	0
	stw	0, 8(1)
	stwu	1, -64(1)
.L_CallCode_body:
	mtctr	3
	mr	3, 4
	mr	4, 5
	bctrl
	addi	1, 1, 64
	lwz	0, 8(1)
	mtlr	0
	blr
.L_CallCode_end:

	.section	.pdata,"dr"
	.p2align	2
	.long	..__nt31_CallCode
	.long	.L_CallCode_end
	.long	0
	.long	0
	.long	.L_CallCode_body
