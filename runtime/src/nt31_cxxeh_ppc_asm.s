# C++ exception support for powerpcle-windows-msvc. See nt31_cxxeh_mips.c.

	.text

# void *__nt31_CallFunclet(void *code, void *establisherFrame)
#
# Calls a catch or cleanup funclet as _CallSettingFrame of the Microsoft C
# runtime does: the establisher frame of the parent function in r2, the code
# address in ctr. The funclet loads its own TOC pointer; this function
# restores the TOC pointer of the caller. A catch funclet returns the
# address where the parent continues in r3.
	.globl	..__nt31_CallFunclet
	.p2align	2
..__nt31_CallFunclet:
	mflr	0
	stw	0, -4(1)
	stw	2, -8(1)
	stwu	1, -64(1)
.L_CallFunclet_body:
	mtctr	3
	mr	2, 4
	bctrl
	lwz	2, 56(1)
	lwz	0, 60(1)
	addi	1, 1, 64
	mtlr	0
	blr
.L_CallFunclet_end:

# RtlUnwind continues here with the stack and the registers of the frame that
# caught the exception, after the catch funclet has run. r3 is the address of
# the continuation address that the funclet returned.
	.globl	__nt31_CatchTrampolineCode
	.p2align	2
__nt31_CatchTrampolineCode:
	lwz	0, 0(3)
	mtctr	0
	bctr
__nt31_CatchTrampolineEnd:

	.section	.pdata,"dr"
	.p2align	2
	.long	..__nt31_CallFunclet
	.long	.L_CallFunclet_end
	.long	0
	.long	0
	.long	.L_CallFunclet_body
	.long	__nt31_CatchTrampolineCode
	.long	__nt31_CatchTrampolineEnd
	.long	0
	.long	0
	.long	__nt31_CatchTrampolineCode
