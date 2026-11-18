# C++ exception support for alpha-windows-msvc. See nt31_cxxeh_mips.c.

	.text
	.set	noat

# void *__nt31_CallFunclet(void *code, void *framePointer)
#
# Calls a catch or cleanup funclet as _CallSettingFrame of the C runtime of
# Visual C++ for Alpha does: the frame pointer of the function in $1 (the
# static link). A catch funclet returns the address where the function
# continues in v0.
	.globl	__nt31_CallFunclet
	.p2align	4
__nt31_CallFunclet:
	lda	$30,-16($30)
	stq	$26,0($30)
__nt31_CallFuncletBody:
	bis	$17,$17,$1
	jsr	$26,($16),0
	ldq	$26,0($30)
	lda	$30,16($30)
	ret	$31,($26),1
__nt31_CallFuncletEnd:

# RtlUnwind continues here with the stack and the registers of the frame that
# caught the exception, after the catch funclet has run. ra is an address in
# that frame, so the function table entry of the trampoline leads the
# unwinder there. __nt31_CatchContinuation returns the address that the
# funclet returned.
	.globl	__nt31_CatchTrampoline
	.p2align	4
__nt31_CatchTrampoline:
	lda	$30,-16($30)
	stq	$26,0($30)
__nt31_CatchTrampolineBody:
	bsr	$26,__nt31_CatchContinuation
	ldq	$26,0($30)
	lda	$30,16($30)
	jmp	$31,($0),0
__nt31_CatchTrampolineEnd:

	.section	.pdata,"dr"
	.p2align	2
	.long	__nt31_CallFunclet
	.long	__nt31_CallFuncletEnd
	.long	0
	.long	0
	.long	__nt31_CallFuncletBody
	.long	__nt31_CatchTrampoline
	.long	__nt31_CatchTrampolineEnd
	.long	0
	.long	0
	.long	__nt31_CatchTrampolineBody
