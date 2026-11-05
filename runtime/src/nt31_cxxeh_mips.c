/* C++ exception frame handlers for mipsel-windows-msvc (Windows NT 3.51)
   and powerpcle-windows-msvc.

   Windows NT on MIPS and PowerPC unwinds with the function table (.pdata).
   The handler __CxxFrameHandler reads the tables of Visual C++ 4.0 for
   these processors, which clang also emits (MipsAsmPrinter.cpp,
   PPCAsmPrinter.cpp in the llvm-project submodule):
     MIPS     NT31MipsFuncInfo for the function and for each catch funclet
              (a "unit"), each with its own states. A funclet gets the
              establisher frame of its unit in v0 and keeps it in the last
              word of its frame; NestingLevel - 1 steps over these words
              lead to the function. A cleanup runs only while the
              unwind-help byte of its state is 0.
     PowerPC  NT31RiscFuncInfo for the function only. clang names
              __nt31_CxxFuncletHandler for its funclets; Visual C++ names
              __CxxFrameHandler for its catch funclets, with the table of
              the function. A funclet gets the establisher frame of its
              function in r2.
   Both: __nt31_CallFunclet (nt31_cxxeh_mips_asm.s, nt31_cxxeh_ppc_asm.s).

   Protocol:
   1. Search pass. The handler finds the state of its frame from the control
      PC, then the innermost try block of that state with a matching catch.
      It records the match and calls RtlUnwind with its own frame as target
      and __nt31_CatchTrampoline as target address.
   2. Unwind pass. RtlUnwind calls the handlers of all frames below the
      target, which run their cleanup funclets. The target frame then runs
      its cleanups down to the try block, builds the catch object, and
      RtlUnwind continues at the trampoline with the stack of the target
      frame.
      Then the handler calls the catch funclet, on top of the stack: the
      frames between the throw and the target frame, with the thrown
      object, are still there.
   3. RtlUnwind continues at the trampoline (nt31_cxxeh_mips_asm.s,
      nt31_cxxeh_ppc_asm.s) with the
      stack of the target frame; it jumps to the address that the funclet
      returned. On MIPS a catch funclet of Visual C++ can return an address
      in an outer unit (a return statement in a catch handler in a catch
      handler); the trampoline then unwinds to the frame of that unit
      first (__nt31_CatchContinuation).

   While a catch funclet runs, its frame is in the state of the catch
   handler, although the control PC of the frame is still in the try block.
   An NT31CatchRecord holds that state. An exception from the funclet
   passes the frames of the unwind that the funclet interrupts: the
   dispatcher marks the frames up to the catching frame as a nested call,
   and these frames, whose cleanups have run, take no part in the search.
   The unwind of such an exception collides with the interrupted one and
   continues from the catching frame.

   All state is per thread (NT31EHThreadState). */

#if !defined(_M_IX86)

#include "nt31_code_pointer.h"
#include "nt31_eh_abi.h"
#include <string.h>

#define NT31_CXX_EXCEPTION_CODE 0xE06D7363u

#define NT31_EXCEPTION_UNWINDING 0x02u
#define NT31_EXCEPTION_EXIT_UNWIND 0x04u
#define NT31_EXCEPTION_NESTED_CALL 0x10u
#define NT31_EXCEPTION_TARGET_UNWIND 0x20u

typedef struct NT31RuntimeFunction {
    uint32_t BeginAddress;
    uint32_t EndAddress;
    void *ExceptionHandler;
    void *HandlerData;
    uint32_t PrologEndAddress;
} NT31RuntimeFunction;

typedef struct NT31DispatcherContext {
    uint32_t ControlPc;
    NT31RuntimeFunction *FunctionEntry;
    uint32_t EstablisherFrame;
    CONTEXT *ContextRecord;
} NT31DispatcherContext;

/* The IP-to-state map of the Microsoft compilers for RISC processors: the
   state of an address is that of the last entry at or before it, -1 before
   the first one. */
typedef struct NT31RiscIpState {
    uint32_t Ip;
    int32_t State;
} NT31RiscIpState;

typedef struct NT31RiscFuncInfo {
    uint32_t MagicNumber; /* 0x19930520 (Visual C++ 4.0) */
    int32_t MaxState;
    NT31UnwindMapEntry *pUnwindMap;
    uint32_t NumTryBlocks;
    NT31TryBlockMapEntry *pTryBlockMap;
    uint32_t NumIpStates;
    NT31RiscIpState *pIpStates;
    uint32_t Reserved;
} NT31RiscFuncInfo;

typedef struct NT31MipsFuncInfo {
    uint32_t MagicNumber; /* 0x19930520 (Visual C++ 4.0) */
    int32_t MaxState;
    NT31UnwindMapEntry *pUnwindMap;
    uint32_t NumTryBlocks;
    NT31TryBlockMapEntry *pTryBlockMap;
    uint32_t NumIpStates;
    NT31RiscIpState *pIpStates;
    int32_t UnwindHelp; /* offset of the flags from the frame of the function */
    int32_t BaseState;  /* not used here */
    int32_t NestingLevel; /* 1 function, 2 catch funclet, 3 catch funclet in one */
} NT31MipsFuncInfo;

#define g_catchRecords (nt31_eh_thread_state()->catchRecords)
#define g_catchContinuation (nt31_eh_thread_state()->catchContinuation)
#define g_pendingCatch (nt31_eh_thread_state()->pendingCatch)
#define g_catchOuterFrame (nt31_eh_thread_state()->catchOuterFrame)

#if defined(_M_PPC)
typedef NT31RiscFuncInfo NT31FuncTable;
#define TABLE_NUM_STATES(fi) ((fi)->MaxState)
#define TABLE_MAGIC_OK(fi) ((fi)->MagicNumber >= 0x19930520u && (fi)->MagicNumber <= 0x19930522u)
#define CXX_FRAME_HANDLER __CxxFrameHandler
/* The code address of the trampoline (it has no function descriptor). */
extern const char __nt31_CatchTrampolineCode[];
#define NT31_CATCH_TRAMPOLINE ((void *)__nt31_CatchTrampolineCode)
void *__nt31_CallFunclet(const void *code, void *establisherFrame);
#define CALL_FUNCLET(code, frame) __nt31_CallFunclet((const void *)(code), (frame))
/* The frame that a funclet gets: that of the function. */
#define FUNCLET_FRAME(unitFrame, functionFrame) (functionFrame)
#else
typedef NT31MipsFuncInfo NT31FuncTable;
#define TABLE_NUM_STATES(fi) ((fi)->MaxState)
#define TABLE_MAGIC_OK(fi) ((fi)->MagicNumber == 0x19930520u)
#define CXX_FRAME_HANDLER __CxxFrameHandler
void __nt31_CatchTrampoline(void);
#define NT31_CATCH_TRAMPOLINE ((void *)__nt31_CatchTrampoline)
void *__nt31_CallFunclet(const void *code, void *establisherFrame);
#define CALL_FUNCLET(code, frame) __nt31_CallFunclet((const void *)(code), (frame))
/* The frame that a funclet gets: that of its unit. */
#define FUNCLET_FRAME(unitFrame, functionFrame) (unitFrame)

static void *function_frame(void *frame, int32_t nestingLevel) {
    while (nestingLevel-- > 1)
        frame = ((void **)frame)[-1];
    return frame;
}

/* The frame of the unit that has the code at `continuation`, if that is an
   outer unit of the unit of `frame`; otherwise 0. */
static uint32_t outer_continuation_frame(void *continuation, void *frame, const NT31FuncTable *fi) {
    typedef NT31RuntimeFunction *(*LookupFunctionEntry)(ULONG);
    static LookupFunctionEntry lookup;
    NT31RuntimeFunction *entry;
    const NT31FuncTable *outer;
    int32_t level;
    if (!lookup)
        lookup = (LookupFunctionEntry)GetProcAddress(GetModuleHandleA("ntdll.dll"), "RtlLookupFunctionEntry");
    if (!lookup || !(entry = lookup((ULONG)(size_t)continuation)) || !entry->ExceptionHandler)
        return 0;
    outer = (const NT31FuncTable *)entry->HandlerData;
    if (!outer || !TABLE_MAGIC_OK(outer) || outer->NestingLevel >= fi->NestingLevel)
        return 0;
    for (level = fi->NestingLevel; level > outer->NestingLevel; --level)
        frame = ((void **)frame)[-1];
    return (uint32_t)(size_t)frame;
}

void *__nt31_CatchContinuation(void) {
    void *frame = (void *)(size_t)g_catchOuterFrame;
    if (frame) {
        g_catchOuterFrame = 0;
        RtlUnwind(frame, g_catchContinuation, NULL, NULL);
    }
    return g_catchContinuation;
}
#endif

#ifdef NT31_EH_DEBUG
#include <stdarg.h>
static void debug_log(const char *fmt, ...) {
    char buf[256];
    DWORD written;
    va_list ap;
    va_start(ap, fmt);
    wvsprintfA(buf, fmt, ap);
    va_end(ap);
    lstrcatA(buf, "\r\n");
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), buf, lstrlenA(buf), &written, NULL);
}
#define EH_LOG(args) debug_log args
#else
#define EH_LOG(args) ((void)0)
#endif

static int32_t state_from_pc(const NT31FuncTable *fi, uint32_t pc) {
    int32_t state = -1;
    uint32_t i;
    for (i = 0; i < fi->NumIpStates && fi->pIpStates[i].Ip <= pc; ++i)
        state = fi->pIpStates[i].State;
    return state;
}

#if defined(_M_PPC)
/* The state of a catch handler: that of the first address of its funclet. */
static int32_t funclet_state(const NT31FuncTable *fi, uint32_t address, int32_t otherwise) {
    int32_t state = state_from_pc(fi, address);
    return state >= 0 ? state : otherwise;
}
#endif

static void run_cleanups(const NT31FuncTable *fi, void *frame, void *parentFrame, int32_t state,
                         int32_t targetState) {
    while (state != targetState && state >= 0 && state < TABLE_NUM_STATES(fi)) {
        const NT31UnwindMapEntry *entry = &fi->pUnwindMap[state];
        EH_LOG(("  cleanup state %ld -> %ld action %lx", (long)state, (long)entry->ToState, (long)entry->Action));
#if defined(_M_PPC)
        if (entry->Action)
            CALL_FUNCLET(entry->Action, parentFrame);
#else
        if (entry->Action) {
            char *done = (char *)parentFrame + fi->UnwindHelp + state;
            if (!*done) {
                *done = 1;
                CALL_FUNCLET(entry->Action, frame);
            }
        }
#endif
        state = entry->ToState;
    }
}

/* `frame` is the establisher of the function or funclet that the handler
   was called for; `parentFrame` is the establisher of the function that
   owns the locals. `baseState` is the state in which the frame stops its
   own cleanups. */
static EXCEPTION_DISPOSITION handle_frame(EXCEPTION_RECORD *rec, uint32_t frame, void *parentFrame,
                                          const NT31FuncTable *fi, int32_t state, int32_t baseState) {
    NT31CatchRecord *active = nt31_eh_catch_record_of(frame);
    if (active)
        state = active->State;
    EH_LOG(("frame %lx parent %lx state %ld base %ld flags %lx", (long)frame, (long)parentFrame, (long)state,
            (long)baseState, (long)rec->ExceptionFlags));

    if (rec->ExceptionFlags & (NT31_EXCEPTION_UNWINDING | NT31_EXCEPTION_EXIT_UNWIND)) {
        int isTarget = (rec->ExceptionFlags & NT31_EXCEPTION_TARGET_UNWIND) && g_pendingCatch.Frame == frame &&
                       g_pendingCatch.Record == rec;
        /* A destructor in the cleanups can throw and catch an exception of
           its own, which gives g_pendingCatch other values. */
        __typeof__(g_pendingCatch) pending = g_pendingCatch;
        NT31ActiveException *thrown = nt31_eh_active_exception_of(rec);
        if (active)
            nt31_eh_end_catch(active, thrown);
        /* The target of another unwind continues in this frame. */
        if (isTarget || !(rec->ExceptionFlags & NT31_EXCEPTION_TARGET_UNWIND))
            run_cleanups(fi, (void *)(size_t)frame, parentFrame, state,
                         isTarget ? pending.TryBlock->TryLow : baseState);
        g_pendingCatch = pending;
        if (isTarget) {
            NT31HandlerType *handler = pending.Handler;
            NT31CatchRecord *record =
                (NT31CatchRecord *)HeapAlloc(GetProcessHeap(), 0, sizeof(NT31CatchRecord));
#if defined(_M_PPC)
            nt31_eh_build_catch_object(parentFrame, handler, pending.Type, (void *)rec->ExceptionInformation[1]);
#else
            nt31_eh_build_catch_object(function_frame((void *)(size_t)frame, handler->NestingLevel), handler,
                                       pending.Type, (void *)rec->ExceptionInformation[1]);
#endif
            void *continuation;
            record->Funclet = (void *)handler->Handler;
            record->ParentFrame = parentFrame;
            record->Frame = frame;
#if defined(_M_PPC)
            record->State =
                funclet_state(fi, (uint32_t)(size_t)handler->Handler, pending.TryBlock->TryHigh + 1);
#else
            /* The catch funclet has states of its own; here the frame is
               just outside the try block. */
            record->State = fi->pUnwindMap[pending.TryBlock->TryLow].ToState;
#endif
            record->Exception = thrown;
            record->Next = g_catchRecords;
            g_catchRecords = record;
            if (thrown)
                --g_uncaughtCount;
            g_pendingCatch.Frame = 0;
            continuation = CALL_FUNCLET(record->Funclet, FUNCLET_FRAME((void *)(size_t)frame, parentFrame));
            nt31_eh_end_catch(record, NULL);
            g_catchContinuation = continuation;
#if !defined(_M_PPC)
            g_catchOuterFrame = outer_continuation_frame(continuation, (void *)(size_t)frame, fi);
#endif
        }
        return ExceptionContinueSearch;
    }

    if (rec->ExceptionCode != NT31_CXX_EXCEPTION_CODE || rec->NumberParameters < 3)
        return ExceptionContinueSearch;
    /* A frame of an interrupted unwind (see the head of this file). */
    if ((rec->ExceptionFlags & NT31_EXCEPTION_NESTED_CALL) && !active)
        return ExceptionContinueSearch;

    {
        if (!nt31_eh_find_handler(fi->pTryBlockMap, fi->NumTryBlocks, state, rec, &g_pendingCatch.TryBlock,
                                  &g_pendingCatch.Handler, &g_pendingCatch.Type))
            return ExceptionContinueSearch;
        /* A try block around the catch handler belongs to the frame of the
           function: there the unwind ends the handler, and the
           continuation runs on the stack of the function. */
        if (g_pendingCatch.TryBlock->TryLow <= baseState)
            return ExceptionContinueSearch;
        EH_LOG(("  match: try %ld..%ld funclet %lx", (long)g_pendingCatch.TryBlock->TryLow,
                (long)g_pendingCatch.TryBlock->TryHigh, (long)g_pendingCatch.Handler->Handler));
        g_pendingCatch.Frame = frame;
        g_pendingCatch.Record = rec;
        RtlUnwind((void *)(size_t)frame, NT31_CATCH_TRAMPOLINE, rec, &g_catchContinuation);
        __std_terminate();
    }
    return ExceptionContinueSearch;
}

EXCEPTION_DISPOSITION CXX_FRAME_HANDLER(EXCEPTION_RECORD *rec, void *establisherFrame, CONTEXT *context,
                                        NT31DispatcherContext *dispatcher) {
    const NT31FuncTable *fi = (const NT31FuncTable *)dispatcher->FunctionEntry->HandlerData;
    (void)context;
    if (!fi || !TABLE_MAGIC_OK(fi))
        return ExceptionContinueSearch;
    EH_LOG(("frame handler pc %lx", (long)dispatcher->ControlPc));
#if defined(_M_PPC)
    {
        /* A catch funclet of Visual C++ names this handler too, with the
           table of its function. Its prologue stores the establisher frame
           of the function, which it gets in r2, at 8(establisher). */
        uint32_t begin = dispatcher->FunctionEntry->BeginAddress, i;
        int32_t j;
        for (i = 0; i < fi->NumTryBlocks; ++i)
            for (j = 0; j < fi->pTryBlockMap[i].NumCatches; ++j)
                if ((uint32_t)(size_t)fi->pTryBlockMap[i].pHandlerArray[j].Handler == begin) {
                    int32_t baseState = funclet_state(fi, begin, fi->pTryBlockMap[i].TryHigh + 1);
                    return handle_frame(rec, (uint32_t)(size_t)establisherFrame,
                                        *(void **)((char *)establisherFrame + 8), fi,
                                        state_from_pc(fi, dispatcher->ControlPc), baseState);
                }
    }
    return handle_frame(rec, (uint32_t)(size_t)establisherFrame, establisherFrame, fi,
                        state_from_pc(fi, dispatcher->ControlPc), -1);
#else
    return handle_frame(rec, (uint32_t)(size_t)establisherFrame, function_frame(establisherFrame, fi->NestingLevel),
                        fi, state_from_pc(fi, dispatcher->ControlPc), -1);
#endif
}

/* With LTO the bitcode names __CxxFrameHandler3, the personality of the
   Microsoft ABI; the code names the handler above. Weak: a library that
   has the name wins (Visual C++ 4.x for these processors has none). */
__attribute__((weak)) EXCEPTION_DISPOSITION __CxxFrameHandler3(EXCEPTION_RECORD *rec, void *establisherFrame, CONTEXT *context,
                                         NT31DispatcherContext *dispatcher) {
    return CXX_FRAME_HANDLER(rec, establisherFrame, context, dispatcher);
}

#if defined(_M_PPC)
EXCEPTION_DISPOSITION __nt31_CxxFuncletHandler(EXCEPTION_RECORD *rec, void *establisherFrame, CONTEXT *context,
                                               NT31DispatcherContext *dispatcher) {
    const NT31FuncTable *fi = (const NT31FuncTable *)dispatcher->FunctionEntry->HandlerData;
    int32_t baseState;
    void *parentFrame;
    (void)context;
    if (!fi || !TABLE_MAGIC_OK(fi))
        return ExceptionContinueSearch;
    EH_LOG(("__nt31_CxxFuncletHandler pc %lx", (long)dispatcher->ControlPc));
    baseState = funclet_state(fi, dispatcher->FunctionEntry->BeginAddress, -1);
    /* Only a catch handler has states of its own. */
    if (baseState < 0)
        return ExceptionContinueSearch;
    /* The funclet prologue stores the parent establisher in the last word
       of its frame. */
    parentFrame = ((void **)establisherFrame)[-1];
    return handle_frame(rec, (uint32_t)(size_t)establisherFrame, parentFrame, fi, state_from_pc(fi, dispatcher->ControlPc),
                        baseState);
}
#endif

#endif /* !_M_IX86 */
