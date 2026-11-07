# ___CxxFrameHandler3: the __ehhandler$<name> stubs of clang jump here with
# FuncInfo in eax and the arguments of an SEH handler on the stack. It calls
# __nt31_cxx_frame_handler3_impl with FuncInfo as the first argument.
# ___CxxFrameHandler is the name in the code of Visual C++ 4.0 (FuncInfo
# version 1, 0x19930520); the handler reads only the fields of that version.

    .text
    .globl ___CxxFrameHandler
    .globl ___CxxFrameHandler3
___CxxFrameHandler:
___CxxFrameHandler3:
    push %ebp
    mov  %esp, %ebp
    push 20(%ebp)              # DispatcherContext -> arg4
    push 16(%ebp)               # ContextRecord     -> arg3
    push 12(%ebp)               # EstablisherFrame   -> arg2
    push 8(%ebp)                # ExceptionRecord    -> arg1
    push %eax                   # FuncInfo           -> arg0
    call ___nt31_cxx_frame_handler3_impl
    mov  %ebp, %esp
    pop  %ebp
    ret

# void *call_funclet_raw(void *funclet, void *parentEbp): calls a catch or
# cleanup funclet. A funclet has no arguments and addresses the variables
# of its function through ebp. The result is eax as the funclet left it.
    .globl _call_funclet_raw
_call_funclet_raw:
    push %ebp
    push %ebx                     # a funclet does not keep ebx/esi/edi for its caller
    push %esi
    push %edi
    mov  20(%esp), %ecx           # funclet
    mov  24(%esp), %ebp           # parentEbp
    call *%ecx
    pop  %edi
    pop  %esi
    pop  %ebx
    pop  %ebp
    ret

# void nt31_resume_at(void *targetEbp, void *targetEsp, void *targetIp):
# continues at the continuation of a catch handler. RtlUnwind returns to
# its caller and does not use its target address. targetEsp is SavedESP of
# the registration.
    .globl _nt31_resume_at
_nt31_resume_at:
    mov  4(%esp), %ecx            # targetEbp
    mov  8(%esp), %edx             # targetEsp
    mov  12(%esp), %eax            # targetIp
    mov  %edx, %esp
    mov  %ecx, %ebp
    jmp  *%eax
