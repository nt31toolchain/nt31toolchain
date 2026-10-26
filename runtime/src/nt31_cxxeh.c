/* C++ exceptions of the Microsoft C++ ABI: _CxxThrowException, the frame
   handler __CxxFrameHandler3 for i386, and the parts that all processors
   share. nt31_eh_abi.h has the structures; nt31_cxxeh_asm.s has the entry
   point of the handler; nt31_cxxeh_mips.c has the handlers for the RISC
   processors.

   The state is one block for each thread (nt31_eh_thread_state). */

#include "nt31_eh_abi.h"
#include <string.h>
#include <stddef.h>
#include <stdarg.h>
#include <stdio.h>

#ifdef NT31_EH_DEBUG
static void nt31_eh_debug_log(const char *fmt, ...) {
    char buf[512];
    DWORD written;
    HANDLE f;
    va_list ap;
    va_start(ap, fmt);
    wvsprintfA(buf, fmt, ap);
    va_end(ap);
    lstrcatA(buf, "\r\n");
    f = CreateFileA("C:\\eh_debug.log", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, 0, NULL);
    if (f != INVALID_HANDLE_VALUE) {
        SetFilePointer(f, 0, NULL, FILE_END);
        WriteFile(f, buf, lstrlenA(buf), &written, NULL);
        CloseHandle(f);
    }
}
#endif

#define NT31_CXX_EXCEPTION_CODE 0xE06D7363u
#define NT31_CXX_EH_MAGIC 0x19930520u

#define NT31_EXCEPTION_UNWINDING 0x02u
#define NT31_EXCEPTION_EXIT_UNWIND 0x04u

/* ---- type matching ---- */

/* Two type descriptors are one type if their decorated names are equal:
   each DLL has its own copy of a descriptor. */
int nt31_type_names_match(const NT31TypeDescriptor *a, const NT31TypeDescriptor *b) {
    if (a == b)
        return 1;
    return strcmp(a->decorated_name, b->decorated_name) == 0;
}

/* Returns the entry of `types` that matches `wanted`, or NULL. The
   adjectives of the handler (const, volatile, reference) are not compared:
   the compiler lists only the types that a handler can take. */
NT31CatchableType *nt31_find_catchable_type(NT31CatchableTypeArray *types, NT31TypeDescriptor *wanted) {
    int32_t i;
    if (!wanted)
        return NULL;
#ifdef NT31_EH_DEBUG
    nt31_eh_debug_log("find_catchable_type: wanted=%p name=%s", (void *)wanted, wanted->decorated_name);
#endif
    for (i = 0; i < types->NumEntries; ++i) {
        NT31CatchableType *ct = types->CatchableTypes[i];
#ifdef NT31_EH_DEBUG
        nt31_eh_debug_log("  candidate[%ld]: ct=%p ct->pType=%p name=%s Size=%ld Flags=%ld", (long)i, (void *)ct,
                           (void *)ct->pType, ct->pType->decorated_name, (long)ct->Size, (long)ct->Flags);
#endif
        if (nt31_type_names_match(ct->pType, wanted))
            return ct;
    }
    return NULL;
}

/* ---- helpers shared by the i386 and the MIPS frame handlers ---- */

static void unlink_active_exception(NT31ActiveException *ex) {
    NT31ActiveException **link;
    for (link = &g_activeExceptions; *link; link = &(*link)->next) {
        if (*link == ex) {
            *link = ex->next;
            ex->next = NULL;
            return;
        }
    }
}

NT31ActiveException *nt31_eh_active_exception_of(const EXCEPTION_RECORD *rec) {
    NT31ActiveException *ex;
    if (rec->ExceptionCode != NT31_CXX_EXCEPTION_CODE || rec->NumberParameters < 3)
        return NULL;
    for (ex = g_activeExceptions; ex; ex = ex->next)
        if ((DWORD)(size_t)ex->object == rec->ExceptionInformation[1])
            return ex;
    return NULL;
}

/* The catch handler of `record` is finished. `rethrown` is the exception
   that leaves the handler, or NULL if the handler completed. An exception
   that the handler rethrows with "throw;" stays alive. */
void nt31_eh_end_catch(NT31CatchRecord *record, NT31ActiveException *rethrown) {
    NT31CatchRecord **link;
    for (link = &nt31_eh_thread_state()->catchRecords; *link; link = &(*link)->Next) {
        if (*link == record) {
            *link = record->Next;
            break;
        }
    }
    if (record->Exception && record->Exception != rethrown) {
        unlink_active_exception(record->Exception);
        release_exception_object(record->Exception);
    }
    HeapFree(GetProcessHeap(), 0, record);
}

NT31CatchRecord *nt31_eh_catch_record_of(uint32_t frame) {
    NT31CatchRecord *record;
    for (record = nt31_eh_thread_state()->catchRecords; record; record = record->Next)
        if (record->Frame == frame)
            return record;
    return NULL;
}

static void *adjusted_object(void *object, const NT31CatchableType *type) {
    char *p = (char *)object;
    if (!type)
        return p;
    if (type->OffsetToVBPtr >= 0) {
        p += type->OffsetToVBPtr;
        p += *(int32_t *)(*(char **)p + type->VBTableIndex);
    }
    return p + type->NonVirtualAdjustment;
}

void nt31_copy_construct(void *dest, void *src, const NT31CatchableType *type) {
    if (!type->CopyCtor)
        memcpy(dest, src, (size_t)type->Size);
    else if (type->Flags & 0x4) /* has virtual bases: most-derived flag */
        ((void (NT31_THISCALL *)(void *, void *, int))type->CopyCtor)(dest, src, 1);
    else
        ((void (NT31_THISCALL *)(void *, void *))type->CopyCtor)(dest, src);
}

void nt31_eh_build_catch_object(void *parentFrame, const NT31HandlerType *handler, const NT31CatchableType *type,
                               void *object) {
    void *dest;
    void *src;
    if (handler->CatchObjOffset == 0)
        return;
    dest = (char *)parentFrame + handler->CatchObjOffset;
    src = adjusted_object(object, type);
    if ((handler->Adjectives & 0x8) || !type)
        *(void **)dest = src;
    else
        nt31_copy_construct(dest, src, type);
}

/* Finds the innermost try block of `state` that has a matching handler. */
int nt31_eh_find_handler(NT31TryBlockMapEntry *tryBlocks, uint32_t tryBlockCount, int32_t state,
                         const EXCEPTION_RECORD *rec, NT31TryBlockMapEntry **tryBlockOut,
                         NT31HandlerType **handlerOut, NT31CatchableType **typeOut) {
    NT31ThrowInfo *throwInfo = (NT31ThrowInfo *)rec->ExceptionInformation[2];
    int32_t lastWidth = -1;
    for (;;) {
        NT31TryBlockMapEntry *best = NULL;
        int32_t bestWidth = 0;
        uint32_t i;
        int32_t j;
        for (i = 0; i < tryBlockCount; ++i) {
            NT31TryBlockMapEntry *tb = &tryBlocks[i];
            int32_t width = tb->TryHigh - tb->TryLow;
            if (state < tb->TryLow || state > tb->TryHigh || width <= lastWidth)
                continue;
            if (!best || width < bestWidth) {
                best = tb;
                bestWidth = width;
            }
        }
        if (!best)
            return 0;
        for (j = 0; j < best->NumCatches; ++j) {
            NT31HandlerType *h = &best->pHandlerArray[j];
            NT31CatchableType *type = NULL;
            if (h->pType) {
                if (!throwInfo)
                    continue;
                type = nt31_find_catchable_type(throwInfo->pCatchableTypeArray, h->pType);
                if (!type)
                    continue;
            }
            *tryBlockOut = best;
            *handlerOut = h;
            *typeOut = type;
            return 1;
        }
        lastWidth = bestWidth;
    }
}


/* Everything from here to the matching #endif is the i386 frame handler:
   it depends on the fs:[0] registration chain and the i386 frame layout.
   MIPS uses table-based unwinding; its handler is in nt31_cxxeh_mips.c. */
#if defined(_M_IX86)

/* The system gives the handler the address of SubRecord in the
   registration of the function. A funclet starts with "add $0xc, %ebp":
   it expects ebp at the end of {Next, Handler, TryLevel} and makes the
   frame pointer of the parent function from that. */
static NT31CXXExceptionRegistration *registration_from_frame(NT31EHRegistrationNode *frame) {
    return (NT31CXXExceptionRegistration *)((char *)frame - offsetof(NT31CXXExceptionRegistration, SubRecord));
}

static void *funclet_parent_ebp(NT31EHRegistrationNode *frame) { return (char *)frame + 0xc; }

/* Runs the cleanup funclets of the frame from its state down to
   `targetState`. */
static void unwind_locals(NT31FuncInfo *fi, NT31EHRegistrationNode *frame, int32_t *pState, int32_t targetState) {
    while (*pState != targetState && *pState >= 0) {
        NT31UnwindMapEntry *ue = &fi->pUnwindMap[*pState];
        int32_t nextState = ue->ToState;
#ifdef NT31_EH_DEBUG
        nt31_eh_debug_log("unwind_locals: state=%ld action=%p nextState=%ld", (long)*pState, (void *)ue->Action,
                           (long)nextState);
#endif
        if (ue->Action)
            call_funclet_raw((void *)ue->Action, funclet_parent_ebp(frame));
#ifdef NT31_EH_DEBUG
        nt31_eh_debug_log("unwind_locals: action call returned");
#endif
        *pState = nextState;
    }
}

/* The frame handler.
   Search pass, on a match:
   1. RtlUnwind to this frame. The handlers of the frames between the throw
      and this frame run their cleanups. On i386 RtlUnwind returns to its
      caller; the stack is not cut back, so this code and the catch handler
      run below the frames that were unwound.
   2. Run the cleanups of this frame down to the state of the try block and
      build the catch object.
   3. Call the catch funclet. The frame is in the state after the try block
      while it runs, so an exception that the handler throws is not caught
      by the same try block again.
   4. Continue in the function at the address that the funclet returned. */

int32_t __cdecl __nt31_cxx_frame_handler3_impl(NT31FuncInfo *fi, EXCEPTION_RECORD *rec, NT31EHRegistrationNode *frame,
                                                CONTEXT *ctx, void *dispatcherContext) {
    NT31CXXExceptionRegistration *reg = registration_from_frame(frame);
    int32_t *pState = &reg->TryLevel;
    uint32_t frameId = (uint32_t)(size_t)frame;
    NT31CatchRecord *active = nt31_eh_catch_record_of(frameId);
    NT31TryBlockMapEntry *tryBlock;
    NT31HandlerType *handler;
    NT31CatchableType *type;
    NT31CatchRecord *record;
    NT31ActiveException *thrown;
    void *savedEsp;
    void *continuation;
    (void)ctx;
    (void)dispatcherContext;

    if (rec->ExceptionFlags & (NT31_EXCEPTION_UNWINDING | NT31_EXCEPTION_EXIT_UNWIND)) {
        for (; active; active = nt31_eh_catch_record_of(frameId))
            nt31_eh_end_catch(active, nt31_eh_active_exception_of(rec));
        unwind_locals(fi, frame, pState, -1);
        return ExceptionContinueSearch;
    }

    if (rec->ExceptionCode != NT31_CXX_EXCEPTION_CODE || rec->NumberParameters < 3)
        return ExceptionContinueSearch;
    if (!nt31_eh_find_handler(fi->pTryBlockMap, fi->NumTryBlocks, *pState, rec, &tryBlock, &handler, &type))
        return ExceptionContinueSearch;

#ifdef NT31_EH_DEBUG
    nt31_eh_debug_log("match: frame=%p state=%ld try %ld..%ld handler=%p offset=%ld", (void *)frame, (long)*pState,
                       (long)tryBlock->TryLow, (long)tryBlock->TryHigh, (void *)handler->Handler,
                       (long)handler->CatchObjOffset);
#endif
    RtlUnwind(frame, NULL, rec, NULL);

    /* The SavedESP slot has the stack pointer for code at the current
       nesting level: of the function, or of the catch funclet that is
       running. If the exception leaves running catch handlers of this
       frame, the continuation is outside them and needs the stack pointer
       from before those handlers. */
    thrown = nt31_eh_active_exception_of(rec);
    savedEsp = reg->SavedESP;
    for (; active; active = nt31_eh_catch_record_of(frameId)) {
        if (tryBlock->TryLow > active->TryBlock->TryHigh && tryBlock->TryHigh <= active->TryBlock->CatchHigh)
            break; /* the new try block is inside this catch handler */
        savedEsp = active->SavedEsp;
        nt31_eh_end_catch(active, thrown);
    }
    unwind_locals(fi, frame, pState, tryBlock->TryLow);
    nt31_eh_build_catch_object(funclet_parent_ebp(frame), handler, type, (void *)rec->ExceptionInformation[1]);
    *pState = tryBlock->TryHigh + 1;

    record = (NT31CatchRecord *)HeapAlloc(GetProcessHeap(), 0, sizeof(NT31CatchRecord));
    record->Funclet = (void *)handler->Handler;
    record->ParentFrame = funclet_parent_ebp(frame);
    record->Frame = frameId;
    record->State = *pState;
    record->Exception = thrown;
    record->TryBlock = tryBlock;
    record->SavedEsp = savedEsp;
    record->Next = nt31_eh_thread_state()->catchRecords;
    nt31_eh_thread_state()->catchRecords = record;
    if (thrown)
        --g_uncaughtCount;

    /* A catch funclet with a try block of its own stores its stack pointer
       in the SavedESP slot; put the outer value back afterwards. */
#ifdef NT31_EH_DEBUG
    nt31_eh_debug_log("call catch funclet %p ebp=%p savedEsp=%p", (void *)handler->Handler,
                       funclet_parent_ebp(frame), savedEsp);
#endif
    continuation = call_funclet_raw((void *)handler->Handler, funclet_parent_ebp(frame));
#ifdef NT31_EH_DEBUG
    nt31_eh_debug_log("catch funclet returned %p", continuation);
#endif
    reg->SavedESP = savedEsp;
    nt31_eh_end_catch(record, NULL);
    nt31_resume_at(funclet_parent_ebp(frame), savedEsp, continuation);
    return ExceptionContinueSearch; /* not reached */
}

#endif /* _M_IX86 */

/* One state block for each thread, in a fiber-local storage slot (see
   nt31_threads.c); the slot callback frees the block when the thread ends. */
static VOID WINAPI free_thread_state(PVOID state) { HeapFree(GetProcessHeap(), 0, state); }

NT31EHThreadState *nt31_eh_thread_state(void) {
    static volatile LONG slotState; /* 0 = none, 1 = in allocation, 2 = ready */
    static DWORD slot;
    NT31EHThreadState *state;
    while (slotState != 2) {
        if (__sync_val_compare_and_swap(&slotState, 0, 1) == 0) {
            slot = FlsAlloc(free_thread_state);
            slotState = 2;
        } else {
            Sleep(0);
        }
    }
    state = (NT31EHThreadState *)FlsGetValue(slot);
    if (!state) {
        state = (NT31EHThreadState *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(NT31EHThreadState));
        FlsSetValue(slot, state);
    }
    return state;
}

/* Makes the copy of a thrown object that lives until the last handler and
   the last std::exception_ptr release it. The first catchable type is the
   type of the object itself. The copy is bytewise: the copy constructor
   of the type is not called. */
static NT31ActiveException *new_active_exception(void *object, NT31ThrowInfo *throwInfo, int ownsObject) {
    NT31ActiveException *ex = (NT31ActiveException *)HeapAlloc(GetProcessHeap(), 0, sizeof(NT31ActiveException));
    ex->next = NULL;
    ex->object = object;
    ex->throwInfo = throwInfo;
    ex->matchedType = NULL;
    ex->refCount = 1;
    ex->ownsObject = ownsObject;
    return ex;
}

NT31ActiveException *copy_exception_object(void *srcObject, NT31ThrowInfo *throwInfo) {
    NT31CatchableType *selfType = throwInfo->pCatchableTypeArray->CatchableTypes[0];
    void *copy = HeapAlloc(GetProcessHeap(), 0, (size_t)selfType->Size);
    memcpy(copy, srcObject, (size_t)selfType->Size);
    return new_active_exception(copy, throwInfo, 1);
}

NT31ActiveException *nt31_eh_lasting_exception(NT31ActiveException *ex) {
    NT31ActiveException *copy;
    if (ex->ownsObject) {
        __sync_fetch_and_add(&ex->refCount, 1);
        return ex;
    }
    copy = copy_exception_object(ex->object, ex->throwInfo);
    nt31_copy_construct(copy->object, ex->object, ex->throwInfo->pCatchableTypeArray->CatchableTypes[0]);
    return copy;
}

void release_exception_object(NT31ActiveException *ex) {
    if (ex && __sync_sub_and_fetch(&ex->refCount, 1) == 0) {
        if (ex->throwInfo && ex->throwInfo->CleanupFn)
            ((void (NT31_THISCALL *)(void *))ex->throwInfo->CleanupFn)(ex->object);
        if (ex->ownsObject)
            HeapFree(GetProcessHeap(), 0, ex->object);
        HeapFree(GetProcessHeap(), 0, ex);
    }
}

void __cdecl __std_terminate(void);

static LPTOP_LEVEL_EXCEPTION_FILTER g_previousFilter;

/* A C++ exception that no handler catches calls std::terminate. Without
   this filter the system shows its "unhandled exception" message first. */
static LONG WINAPI unhandled_exception_filter(EXCEPTION_POINTERS *info) {
    if (info->ExceptionRecord->ExceptionCode == NT31_CXX_EXCEPTION_CODE)
        __std_terminate();
    return g_previousFilter ? g_previousFilter(info) : EXCEPTION_CONTINUE_SEARCH;
}

/* Raises the system exception for a copied object. Does not return. */
__declspec(noreturn) void raise_cxx_exception(void *object, NT31ThrowInfo *throwInfo) {
    DWORD args[3];
    static int filterInstalled;
    if (!filterInstalled) {
        filterInstalled = 1;
        g_previousFilter = SetUnhandledExceptionFilter(unhandled_exception_filter);
    }
    args[0] = NT31_CXX_EH_MAGIC;
    args[1] = (DWORD)(size_t)object;
    args[2] = (DWORD)(size_t)throwInfo;
    RaiseException(NT31_CXX_EXCEPTION_CODE, 0, 3, args);
    for (;;)
        ;
}

__declspec(noreturn) void __stdcall _CxxThrowException(void *pExceptionObject, NT31ThrowInfo *pThrowInfo) {
    if (!pExceptionObject && !pThrowInfo) {
        /* "throw;": the exception that is handled now. */
        if (g_activeExceptions) {
            ++g_uncaughtCount;
            raise_cxx_exception(g_activeExceptions->object, g_activeExceptions->throwInfo);
        }
        /* "throw;" without an exception. */
        __std_terminate();
    }

    {
        /* The catch handlers run while the stack of the throw is still
           there: they get the thrown object itself. */
        NT31ActiveException *ex = new_active_exception(pExceptionObject, pThrowInfo, 0);
        ex->next = g_activeExceptions;
        g_activeExceptions = ex;
        ++g_uncaughtCount;
        raise_cxx_exception(ex->object, pThrowInfo);
    }
}

/* The functions that libc++ expects from the C++ runtime of Microsoft
   (exception_msvc.ipp). */

typedef void(__cdecl *nt31_terminate_handler)(void);
typedef void(__cdecl *nt31_unexpected_handler)(void);

static void __cdecl default_terminate_handler(void) { ExitProcess(3); }
static void __cdecl default_unexpected_handler(void) { __std_terminate(); }

static nt31_terminate_handler g_terminateHandler = default_terminate_handler;
static nt31_unexpected_handler g_unexpectedHandler = default_unexpected_handler;

/* clang calls this when a destructor throws during unwinding, or when an
   exception leaves a noexcept function. A handler of std::set_terminate
   that returns ends the process. */
void __cdecl __std_terminate(void) {
    g_terminateHandler();
    ExitProcess(3);
}

nt31_terminate_handler __cdecl set_terminate(nt31_terminate_handler f) {
    nt31_terminate_handler old = g_terminateHandler;
    g_terminateHandler = f ? f : default_terminate_handler;
    return old;
}
nt31_terminate_handler __cdecl _get_terminate(void) { return g_terminateHandler; }

nt31_unexpected_handler __cdecl set_unexpected(nt31_unexpected_handler f) {
    nt31_unexpected_handler old = g_unexpectedHandler;
    g_unexpectedHandler = f ? f : default_unexpected_handler;
    return old;
}
nt31_unexpected_handler __cdecl _get_unexpected(void) { return g_unexpectedHandler; }

int __cdecl __uncaught_exceptions(void) { return g_uncaughtCount; }

