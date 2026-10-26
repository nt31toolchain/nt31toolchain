# __CxxFrameHandler3's real ABI entry point, hand-written: a plain C
# function can't be this directly.
#
# clang's x86 Windows-EH lowering (llvm/lib/Target/X86/X86WinEHState.cpp)
# never installs __CxxFrameHandler3 itself as a function's fs:[0] handler.
# It generates a tiny per-function trampoline (__ehhandler$<name>) that
# loads that function's FuncInfo table address into EAX and then *tail
# jumps* (not calls) into a global symbol literally named
# ___CxxFrameHandler3 -- confirmed directly by compiling a try/catch
# function and reading its disassembly: the trampoline ends with
#     mov eax, offset FuncInfo
#     jmp ___CxxFrameHandler3
# Because it's a jmp, not a call, nothing new is pushed: when control
# reaches here, the stack is exactly what the original exception
# dispatcher set up for a standard SEH handler call --
#     [esp+0]  = return address (back into the OS/RtlUnwind dispatch loop)
#     [esp+4]  = EXCEPTION_RECORD*
#     [esp+8]  = EstablisherFrame (NT31EHRegistrationNode*)
#     [esp+12] = CONTEXT*
#     [esp+16] = DISPATCHER_CONTEXT*
# -- plus EAX holding the FuncInfo pointer, which isn't a stack argument
# at all. This shim's only job is to turn that into a normal 5-argument
# cdecl call into __nt31_cxx_frame_handler3_impl(FuncInfo, ExceptionRecord,
# EstablisherFrame, ContextRecord, DispatcherContext), then return the
# EXCEPTION_DISPOSITION it computes (in EAX, standard cdecl return)
# straight back to the original caller.

#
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
    mov  24(%esp), %ebp           # parentEbp -- now ebp is what the funclet expects
    call *%ecx
    pop  %edi
    pop  %esi
    pop  %ebx
    pop  %ebp
    ret

# void nt31_resume_at(void *targetEbp, void *targetEsp, void *targetIp) -- never
# returns. Confirmed against Wine's own ntdll source (dlls/ntdll/signal_i386.c,
# __regs_RtlUnwind): RtlUnwind runs cleanup for every frame between the throw
# point and TargetFrame (by invoking their own handlers with
# EXCEPTION_UNWINDING set) but its own `targetIp` parameter is **never
# referenced** in that function body -- it ends by resuming whatever CONTEXT
# RtlCaptureContext captured at RtlUnwind's own call site, i.e. plain return
# to the caller. Completing the transfer into the catch's continuation point
# is the caller's job, not RtlUnwind's -- this is that jump. targetEsp must
# be the function's real post-prologue ESP (NT31CXXExceptionRegistration's
# SavedESP field -- the compiler stashes exactly this value there for this
# purpose, sidestepping any need to know that function's own locals size).
    .globl _nt31_resume_at
_nt31_resume_at:
    mov  4(%esp), %ecx            # targetEbp
    mov  8(%esp), %edx             # targetEsp
    mov  12(%esp), %eax            # targetIp
    mov  %edx, %esp                 # abandon our own stack/return address entirely -- never returns
    mov  %ecx, %ebp
    jmp  *%eax
