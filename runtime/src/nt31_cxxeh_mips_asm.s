# C++ exception support for mipsel-windows-msvc. See nt31_cxxeh_mips.c.

	.text
	.set	noreorder
	.set	noat

# void *__nt31_CallFunclet(void *code, void *establisherFrame)
#
# Calls a catch or cleanup funclet as _CallSettingFrame of the C runtime of
# Visual C++ for MIPS does: the establisher frame of its unit in v0. A catch
# funclet returns the address where its unit continues in v0.
	.globl	__nt31_CallFunclet
	.p2align	2
__nt31_CallFunclet:
	addiu	$sp, $sp, -24
	sw	$ra, 20($sp)
__nt31_CallFuncletBody:
	move	$t9, $a0
	jalr	$t9
	move	$v0, $a1
	lw	$ra, 20($sp)
	jr	$ra
	addiu	$sp, $sp, 24
__nt31_CallFuncletEnd:

# RtlUnwind continues here with the stack and the registers of the frame that
# caught the exception, after the catch funclet has run. ra is an address in
# that frame, so the function table entry of the trampoline leads the
# unwinder there. __nt31_CatchContinuation returns the address that the
# funclet returned, after it has unwound to an outer frame if necessary.
	.globl	__nt31_CatchTrampoline
	.p2align	2
__nt31_CatchTrampoline:
	addiu	$sp, $sp, -24
	sw	$ra, 20($sp)
__nt31_CatchTrampolineBody:
	jal	__nt31_CatchContinuation
	nop
	lw	$ra, 20($sp)
	move	$t9, $v0
	jr	$t9
	addiu	$sp, $sp, 24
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
