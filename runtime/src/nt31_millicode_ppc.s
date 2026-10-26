# Register save and restore routines of the Microsoft compilers for
# PowerPC ("millicode"): code of Visual C++ 4.0 calls them in prologues and
# epilogues. A routine starts at the entry of its first register and runs to
# the end. General registers are at -(32-n)*4 from r1, floating-point
# registers at -(32-n)*8 from r12. The 13 words before the entry of r14 and
# the values in the function table entries (handler data 1 for a save, 2 for
# a restore routine; prologue end at the start - 1 or - 2) are those of
# libc.lib of Visual C++ 4.0: the unwinder of the system recognizes the
# routines from them.

	.text
	.p2align	2
	.globl	..__savegpr_All
	.globl	__savegpr_End
..__savegpr_All:
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	.globl	..__savegpr_14
..__savegpr_14:
	stw	14, -72(1)
	.globl	..__savegpr_15
..__savegpr_15:
	stw	15, -68(1)
	.globl	..__savegpr_16
..__savegpr_16:
	stw	16, -64(1)
	.globl	..__savegpr_17
..__savegpr_17:
	stw	17, -60(1)
	.globl	..__savegpr_18
..__savegpr_18:
	stw	18, -56(1)
	.globl	..__savegpr_19
..__savegpr_19:
	stw	19, -52(1)
	.globl	..__savegpr_20
..__savegpr_20:
	stw	20, -48(1)
	.globl	..__savegpr_21
..__savegpr_21:
	stw	21, -44(1)
	.globl	..__savegpr_22
..__savegpr_22:
	stw	22, -40(1)
	.globl	..__savegpr_23
..__savegpr_23:
	stw	23, -36(1)
	.globl	..__savegpr_24
..__savegpr_24:
	stw	24, -32(1)
	.globl	..__savegpr_25
..__savegpr_25:
	stw	25, -28(1)
	.globl	..__savegpr_26
..__savegpr_26:
	stw	26, -24(1)
	.globl	..__savegpr_27
..__savegpr_27:
	stw	27, -20(1)
	.globl	..__savegpr_28
..__savegpr_28:
	stw	28, -16(1)
	.globl	..__savegpr_29
..__savegpr_29:
	stw	29, -12(1)
	.globl	..__savegpr_30
..__savegpr_30:
	stw	30, -8(1)
	.globl	..__savegpr_31
..__savegpr_31:
	stw	31, -4(1)
	blr
__savegpr_End:

	.section	.pdata,"dr"
	.p2align	2
	.long	..__savegpr_All
	.long	__savegpr_End
	.long	0
	.long	1
	.long	..__savegpr_All - 1

	.text
	.p2align	2
	.globl	..__restgpr_All
	.globl	__restgpr_End
..__restgpr_All:
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	.globl	..__restgpr_14
..__restgpr_14:
	lwz	14, -72(1)
	.globl	..__restgpr_15
..__restgpr_15:
	lwz	15, -68(1)
	.globl	..__restgpr_16
..__restgpr_16:
	lwz	16, -64(1)
	.globl	..__restgpr_17
..__restgpr_17:
	lwz	17, -60(1)
	.globl	..__restgpr_18
..__restgpr_18:
	lwz	18, -56(1)
	.globl	..__restgpr_19
..__restgpr_19:
	lwz	19, -52(1)
	.globl	..__restgpr_20
..__restgpr_20:
	lwz	20, -48(1)
	.globl	..__restgpr_21
..__restgpr_21:
	lwz	21, -44(1)
	.globl	..__restgpr_22
..__restgpr_22:
	lwz	22, -40(1)
	.globl	..__restgpr_23
..__restgpr_23:
	lwz	23, -36(1)
	.globl	..__restgpr_24
..__restgpr_24:
	lwz	24, -32(1)
	.globl	..__restgpr_25
..__restgpr_25:
	lwz	25, -28(1)
	.globl	..__restgpr_26
..__restgpr_26:
	lwz	26, -24(1)
	.globl	..__restgpr_27
..__restgpr_27:
	lwz	27, -20(1)
	.globl	..__restgpr_28
..__restgpr_28:
	lwz	28, -16(1)
	.globl	..__restgpr_29
..__restgpr_29:
	lwz	29, -12(1)
	.globl	..__restgpr_30
..__restgpr_30:
	lwz	30, -8(1)
	.globl	..__restgpr_31
..__restgpr_31:
	lwz	31, -4(1)
	blr
__restgpr_End:

	.section	.pdata,"dr"
	.p2align	2
	.long	..__restgpr_All
	.long	__restgpr_End
	.long	0
	.long	2
	.long	..__restgpr_All - 2

	.text
	.p2align	2
	.globl	..__savefpr_All
	.globl	__savefpr_End
..__savefpr_All:
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	.globl	..__savefpr_14
..__savefpr_14:
	stfd	14, -144(12)
	.globl	..__savefpr_15
..__savefpr_15:
	stfd	15, -136(12)
	.globl	..__savefpr_16
..__savefpr_16:
	stfd	16, -128(12)
	.globl	..__savefpr_17
..__savefpr_17:
	stfd	17, -120(12)
	.globl	..__savefpr_18
..__savefpr_18:
	stfd	18, -112(12)
	.globl	..__savefpr_19
..__savefpr_19:
	stfd	19, -104(12)
	.globl	..__savefpr_20
..__savefpr_20:
	stfd	20, -96(12)
	.globl	..__savefpr_21
..__savefpr_21:
	stfd	21, -88(12)
	.globl	..__savefpr_22
..__savefpr_22:
	stfd	22, -80(12)
	.globl	..__savefpr_23
..__savefpr_23:
	stfd	23, -72(12)
	.globl	..__savefpr_24
..__savefpr_24:
	stfd	24, -64(12)
	.globl	..__savefpr_25
..__savefpr_25:
	stfd	25, -56(12)
	.globl	..__savefpr_26
..__savefpr_26:
	stfd	26, -48(12)
	.globl	..__savefpr_27
..__savefpr_27:
	stfd	27, -40(12)
	.globl	..__savefpr_28
..__savefpr_28:
	stfd	28, -32(12)
	.globl	..__savefpr_29
..__savefpr_29:
	stfd	29, -24(12)
	.globl	..__savefpr_30
..__savefpr_30:
	stfd	30, -16(12)
	.globl	..__savefpr_31
..__savefpr_31:
	stfd	31, -8(12)
	blr
__savefpr_End:

	.section	.pdata,"dr"
	.p2align	2
	.long	..__savefpr_All
	.long	__savefpr_End
	.long	0
	.long	1
	.long	..__savefpr_All - 1

	.text
	.p2align	2
	.globl	..__restfpr_All
	.globl	__restfpr_End
..__restfpr_All:
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	.globl	..__restfpr_14
..__restfpr_14:
	lfd	14, -144(12)
	.globl	..__restfpr_15
..__restfpr_15:
	lfd	15, -136(12)
	.globl	..__restfpr_16
..__restfpr_16:
	lfd	16, -128(12)
	.globl	..__restfpr_17
..__restfpr_17:
	lfd	17, -120(12)
	.globl	..__restfpr_18
..__restfpr_18:
	lfd	18, -112(12)
	.globl	..__restfpr_19
..__restfpr_19:
	lfd	19, -104(12)
	.globl	..__restfpr_20
..__restfpr_20:
	lfd	20, -96(12)
	.globl	..__restfpr_21
..__restfpr_21:
	lfd	21, -88(12)
	.globl	..__restfpr_22
..__restfpr_22:
	lfd	22, -80(12)
	.globl	..__restfpr_23
..__restfpr_23:
	lfd	23, -72(12)
	.globl	..__restfpr_24
..__restfpr_24:
	lfd	24, -64(12)
	.globl	..__restfpr_25
..__restfpr_25:
	lfd	25, -56(12)
	.globl	..__restfpr_26
..__restfpr_26:
	lfd	26, -48(12)
	.globl	..__restfpr_27
..__restfpr_27:
	lfd	27, -40(12)
	.globl	..__restfpr_28
..__restfpr_28:
	lfd	28, -32(12)
	.globl	..__restfpr_29
..__restfpr_29:
	lfd	29, -24(12)
	.globl	..__restfpr_30
..__restfpr_30:
	lfd	30, -16(12)
	.globl	..__restfpr_31
..__restfpr_31:
	lfd	31, -8(12)
	blr
__restfpr_End:

	.section	.pdata,"dr"
	.p2align	2
	.long	..__restfpr_All
	.long	__restfpr_End
	.long	0
	.long	2
	.long	..__restfpr_All - 2
