# Assembly part of nt31_crt.lib (i686-pc-windows-msvc); see nt31_crt_i386.c.

    .text
# int _setjmp3(jmp_buf buf, int count, ...): the setjmp of Visual C++ 4.0
# and later, which clang calls. The SDK has only _setjmp; the caller removes
# the extra arguments.
    .globl __setjmp3
__setjmp3:
    jmp  __setjmp

# Helpers of _except_handler3; see nt31_seh_i386.c.

# long __nt31_seh_call(void *function, void *ebp): calls a filter or a
# __finally funclet with the given ebp. The callee can change ebx, esi, edi.
    .globl ___nt31_seh_call
___nt31_seh_call:
    pushl %ebp
    pushl %ebx
    pushl %esi
    pushl %edi
    movl 20(%esp), %eax
    movl 24(%esp), %ebp
    call *%eax
    popl %edi
    popl %esi
    popl %ebx
    popl %ebp
    ret

# void __nt31_seh_jump(void *target, void *ebp): continues in an __except
# block, which loads its own stack pointer. Does not return.
    .globl ___nt31_seh_jump
___nt31_seh_jump:
    movl 4(%esp), %eax
    movl 8(%esp), %ebp
    jmp  *%eax

# void __nt31_unwind(void *frame, EXCEPTION_RECORD *record): unwinds all
# frames below the registration `frame`. RtlUnwind of Windows NT 3.1 does
# not keep ebx, esi and edi.
    .globl ___nt31_unwind
___nt31_unwind:
    pushl %ebp
    movl %esp, %ebp
    pushl %ebx
    pushl %esi
    pushl %edi
    pushl $0
    pushl 12(%ebp)
    pushl $1f
    pushl 8(%ebp)
    call _RtlUnwind@16
1:
    popl %edi
    popl %esi
    popl %ebx
    popl %ebp
    ret
