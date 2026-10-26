/* Structured exception handling (__try/__except/__finally) for
   i686-pc-windows-msvc: _except_handler3, the handler that clang names in
   the exception registration of a function with a __try block (the Visual
   C++ 4.0 and later interface). The SDK C runtime has only the older
   _except_handler2. Part of nt31_crt.lib.

   The registration, as the code of the function builds it:
     frame[-2]  saved stack pointer
     frame[-1]  EXCEPTION_POINTERS of the exception in the search pass
     frame      Next, Handler, ScopeTable, TryLevel
   Filters, __finally funclets and __except blocks get the address after
   the registration in ebp.

   This file has no C runtime dependencies. */

#if defined(_M_IX86)

#include <windows.h>

#define NT31_EXCEPTION_UNWIND 0x06u /* EXCEPTION_UNWINDING | EXCEPTION_EXIT_UNWIND */
#define NT31_TRYLEVEL_NONE (-1)

typedef struct NT31ScopeEntry {
    int EnclosingLevel;
    void *Filter;  /* NULL: __finally */
    void *Handler; /* __except block, or __finally funclet */
} NT31ScopeEntry;

typedef struct NT31SehRegistration {
    struct NT31SehRegistration *Next;
    void *Handler;
    NT31ScopeEntry *ScopeTable;
    int TryLevel;
} NT31SehRegistration;

/* nt31_crt_i386_asm.s */
long __cdecl __nt31_seh_call(void *function, void *ebp);
void __cdecl __nt31_seh_jump(void *target, void *ebp);
void __cdecl __nt31_seh_global_unwind(void *frame);

static void local_unwind(NT31SehRegistration *frame, int stopLevel) {
    while (frame->TryLevel != NT31_TRYLEVEL_NONE && frame->TryLevel != stopLevel) {
        NT31ScopeEntry *entry = &frame->ScopeTable[frame->TryLevel];
        frame->TryLevel = entry->EnclosingLevel;
        if (!entry->Filter)
            __nt31_seh_call(entry->Handler, frame + 1);
    }
}

EXCEPTION_DISPOSITION __cdecl _except_handler3(EXCEPTION_RECORD *record, NT31SehRegistration *frame,
                                               CONTEXT *context, void *dispatcher) {
    EXCEPTION_POINTERS pointers;
    int level;
    (void)dispatcher;

    if (record->ExceptionFlags & NT31_EXCEPTION_UNWIND) {
        local_unwind(frame, NT31_TRYLEVEL_NONE);
        return ExceptionContinueSearch;
    }

    pointers.ExceptionRecord = record;
    pointers.ContextRecord = context;
    ((void **)frame)[-1] = &pointers;

    for (level = frame->TryLevel; level != NT31_TRYLEVEL_NONE; level = frame->ScopeTable[level].EnclosingLevel) {
        NT31ScopeEntry *entry = &frame->ScopeTable[level];
        long disposition;
        if (!entry->Filter)
            continue;
        disposition = __nt31_seh_call(entry->Filter, frame + 1);
        if (disposition < 0)
            return ExceptionContinueExecution;
        if (disposition == 0)
            continue;
        __nt31_seh_global_unwind(frame);
        local_unwind(frame, level);
        frame->TryLevel = entry->EnclosingLevel;
        __nt31_seh_jump(entry->Handler, frame + 1);
    }
    return ExceptionContinueSearch;
}

#endif /* _M_IX86 */
