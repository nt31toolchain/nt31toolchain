# libffi for Windows NT on Alpha: the calls in assembly (see ffi.c).
# Each function has its entry in the function table (.pdata: begin, end,
# handler, handler data, end of the prologue), for the unwinder of the
# system; the prologues have the form that it reads.

        .text

# void ffi_call_NT(void *function, const unsigned long long *slots,
#                  unsigned count, const double *fprs,
#                  unsigned long long *results)
# Copies the slots from the seventh on to the argument area, loads a0-a5 and
# f16-f21, calls the function, and stores v0 and f0 into results[0] and [1].
        .globl  ffi_call_NT
        .p2align 4
ffi_call_NT:
        lda     $sp,-32($sp)
        stq     $ra,0($sp)
        stq     $s0,8($sp)
        stq     $fp,16($sp)
        bis     $sp,$sp,$fp
.Lcall_prologue_end:
        bis     $a0,$a0,$pv
        bis     $a4,$a4,$s0
        # The argument area: count - 6 slots, even (16-byte alignment).
        subq    $a2,6,$t0
        cmovlt  $t0,$zero,$t0
        addq    $t0,1,$t1
        bic     $t1,1,$t1
        s8addq  $t1,$zero,$t1
        subq    $sp,$t1,$sp
        lda     $t2,48($a1)
        bis     $sp,$sp,$t3
.Lcopy:
        ble     $t0,.Lcopied
        ldq     $t4,0($t2)
        stq     $t4,0($t3)
        lda     $t2,8($t2)
        lda     $t3,8($t3)
        subq    $t0,1,$t0
        br      $zero,.Lcopy
.Lcopied:
        ldt     $f16,0($a3)
        ldt     $f17,8($a3)
        ldt     $f18,16($a3)
        ldt     $f19,24($a3)
        ldt     $f20,32($a3)
        ldt     $f21,40($a3)
        ldq     $a0,0($a1)
        ldq     $a2,16($a1)
        ldq     $a3,24($a1)
        ldq     $a4,32($a1)
        ldq     $a5,40($a1)
        ldq     $a1,8($a1)
        jsr     $ra,($pv),0
        stq     $v0,0($s0)
        stt     $f0,8($s0)
        bis     $fp,$fp,$sp
        ldq     $ra,0($sp)
        ldq     $s0,8($sp)
        ldq     $fp,16($sp)
        lda     $sp,32($sp)
        ret     $zero,($ra),1
.Lcall_end:

# The code of all closures. The trampoline gives the closure in t0. The
# frame: ra at 0, the result (v0, f0) at 16, f16-f21 at 32, a0-a5 at 80:
# directly below the slots of the caller, so that all slots follow each
# other.
        .globl  ffi_closure_NT
        .p2align 4
ffi_closure_NT:
        lda     $sp,-128($sp)
        stq     $ra,0($sp)
.Lclosure_prologue_end:
        stq     $a0,80($sp)
        stq     $a1,88($sp)
        stq     $a2,96($sp)
        stq     $a3,104($sp)
        stq     $a4,112($sp)
        stq     $a5,120($sp)
        stt     $f16,32($sp)
        stt     $f17,40($sp)
        stt     $f18,48($sp)
        stt     $f19,56($sp)
        stt     $f20,64($sp)
        stt     $f21,72($sp)
        bis     $t0,$t0,$a0
        lda     $a1,80($sp)
        lda     $a2,32($sp)
        lda     $a3,16($sp)
        bsr     $ra,ffi_closure_helper_NT
        ldq     $v0,16($sp)
        ldt     $f0,24($sp)
        ldq     $ra,0($sp)
        lda     $sp,128($sp)
        ret     $zero,($ra),1
.Lclosure_end:

        .section .pdata,"dr"
        .p2align 2
        .long   ffi_call_NT, .Lcall_end, 0, 0, .Lcall_prologue_end
        .long   ffi_closure_NT, .Lclosure_end, 0, 0, .Lclosure_prologue_end
