/* Structured exception handling (__try/__except/__finally) for
   mipsel-windows-msvc and powerpcle-windows-msvc.

   clang names __nt31_C_specific_handler in the function table entry of a
   function with a __try block. The handler data is the table that
   MipsAsmPrinter.cpp and PPCAsmPrinter.cpp (llvm-project submodule) emit;
   its layout is private to this toolchain.

   Search pass: the handler calls the filter functions of the __try blocks
   around the control PC, innermost first. If a filter accepts the
   exception, the handler calls RtlUnwind with the __except block as target.
   Unwind pass: the handler calls the __finally funclets of the __try blocks
   that the unwind leaves.

   This file has no C runtime dependencies. */

#if !defined(_M_IX86)

#include <windows.h>

#include "nt31_code_pointer.h"

#define NT31_SEH_MAGIC 0x5333544eu
#define NT31_SEH_UNWIND_MAGIC 0x4e543353u
#define NT31_STATUS_UNWIND 0xC0000027u
#define NT31_EXCEPTION_UNWIND 0x06u /* EXCEPTION_UNWINDING | EXCEPTION_EXIT_UNWIND */

typedef struct NT31RuntimeFunction {
    ULONG BeginAddress;
    ULONG EndAddress;
    void *ExceptionHandler;
    void *HandlerData;
    ULONG PrologEndAddress;
} NT31RuntimeFunction;

typedef struct NT31DispatcherContext {
    ULONG ControlPc;
    NT31RuntimeFunction *FunctionEntry;
    ULONG EstablisherFrame;
    CONTEXT *ContextRecord;
} NT31DispatcherContext;

#define NT31_SEH_FINALLY 0u
#define NT31_SEH_CATCH_ALL 1u

typedef struct NT31SehState {
    LONG ToState;
    ULONG Filter;  /* NT31_SEH_FINALLY, NT31_SEH_CATCH_ALL or a filter function */
    ULONG Handler; /* __except block, or __finally funclet */
} NT31SehState;

typedef struct NT31SehIpRange {
    ULONG Begin, End; /* End is exclusive */
    LONG State;
} NT31SehIpRange;

typedef struct NT31SehTable {
    ULONG Magic;
    ULONG FramePointerOffset;
    ULONG NumStates;
    ULONG NumIpRanges;
    /* NT31SehState States[NumStates]; NT31SehIpRange IpRanges[NumIpRanges]; */
} NT31SehTable;


void WINAPI RtlUnwind(PVOID targetFrame, PVOID targetIp, PEXCEPTION_RECORD record, PVOID returnValue);

static LONG state_from_pc(const NT31SehTable *table, const NT31SehState *states, ULONG pc) {
    const NT31SehIpRange *ranges = (const NT31SehIpRange *)(states + table->NumStates);
    ULONG i;
    for (i = 0; i < table->NumIpRanges; ++i)
        if (pc >= ranges[i].Begin && pc < ranges[i].End)
            return ranges[i].State;
    return -1;
}

EXCEPTION_DISPOSITION __nt31_C_specific_handler(EXCEPTION_RECORD *record, void *establisherFrame, CONTEXT *context,
                                                NT31DispatcherContext *dispatcher) {
    const NT31SehTable *table = (const NT31SehTable *)dispatcher->FunctionEntry->HandlerData;
    const NT31SehState *states = (const NT31SehState *)(table + 1);
    LONG state;

    if (!table || table->Magic != NT31_SEH_MAGIC)
        return ExceptionContinueSearch;
    state = state_from_pc(table, states, dispatcher->ControlPc);

    if (record->ExceptionFlags & NT31_EXCEPTION_UNWIND) {
        /* The unwind record of the search pass below names its target. */
        int isTarget = record->ExceptionCode == NT31_STATUS_UNWIND && record->NumberParameters == 3 &&
                       record->ExceptionInformation[0] == NT31_SEH_UNWIND_MAGIC &&
                       record->ExceptionInformation[1] == (ULONG)establisherFrame;
        for (; state >= 0 && (ULONG)state < table->NumStates; state = states[state].ToState) {
            if (states[state].Filter == NT31_SEH_FINALLY)
                NT31_CALL_CODE(states[state].Handler, establisherFrame, 0);
            else if (isTarget && states[state].Handler == record->ExceptionInformation[2])
                break;
        }
        return ExceptionContinueSearch;
    }

    for (; state >= 0 && (ULONG)state < table->NumStates; state = states[state].ToState) {
        LONG disposition = EXCEPTION_EXECUTE_HANDLER;
        EXCEPTION_RECORD unwind;
        if (states[state].Filter == NT31_SEH_FINALLY)
            continue;
        if (states[state].Filter != NT31_SEH_CATCH_ALL) {
            EXCEPTION_POINTERS pointers;
            pointers.ExceptionRecord = record;
            pointers.ContextRecord = context;
            disposition = (LONG)(ULONG)NT31_CALL_CODE(states[state].Filter, &pointers,
                                                         (char *)establisherFrame - table->FramePointerOffset);
        }
        if (disposition < 0)
            return ExceptionContinueExecution;
        if (disposition == 0)
            continue;
        unwind.ExceptionCode = NT31_STATUS_UNWIND;
        unwind.ExceptionFlags = 0;
        unwind.ExceptionRecord = record;
        unwind.ExceptionAddress = record->ExceptionAddress;
        unwind.NumberParameters = 3;
        unwind.ExceptionInformation[0] = NT31_SEH_UNWIND_MAGIC;
        unwind.ExceptionInformation[1] = (ULONG)establisherFrame;
        unwind.ExceptionInformation[2] = states[state].Handler;
        /* The __except block gets the exception code in v0 (MIPS) or r3. */
        RtlUnwind(establisherFrame, (PVOID)states[state].Handler, &unwind, (PVOID)record->ExceptionCode);
    }
    return ExceptionContinueSearch;
}

#endif /* !_M_IX86 */
