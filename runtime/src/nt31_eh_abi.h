#ifndef NT31_EH_ABI_H
#define NT31_EH_ABI_H
/* The structures of the Microsoft C++ ABI for exceptions and run-time type
   information, as clang emits them for 32-bit targets, and the internal
   interface between the files of the C++ support (nt31_cxxeh*.c,
   nt31_rtti.c, nt31_exception_ptr.cpp).

   Sources of the layouts in llvm-project: clang/lib/CodeGen/
   MicrosoftCXXABI.cpp (type information, throw information),
   llvm/lib/CodeGen/AsmPrinter/WinException.cpp (function information),
   llvm/lib/Target/X86/X86WinEHState.cpp (the registration of i386).

   Each pointer is an absolute 32-bit address; the image-relative form is
   for 64-bit targets only. On i386 the state of a function is the TryLevel
   field of its registration; the function information has no table from
   addresses to states. */

#include <windows.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* --- RTTI: reachable from a polymorphic object's vftable[-1] slot --- */

typedef struct NT31ClassHierarchyDescriptor NT31ClassHierarchyDescriptor;

typedef struct NT31TypeDescriptor {
    void **vfptr; /* the virtual function table of std::type_info: this
                     structure is a std::type_info of libc++ */
    char *undecorated_name; /* a cache of the runtime of Microsoft; not used */
    char decorated_name[1]; /* mangled name, flexible array */
} NT31TypeDescriptor;

typedef struct NT31BaseClassDescriptor {
    NT31TypeDescriptor *pTypeDescriptor;
    int32_t numContainedBases;
    int32_t mdisp; /* member displacement */
    int32_t pdisp; /* vbtable displacement, -1 if not via a virtual base */
    int32_t vdisp; /* displacement inside the vbtable */
    int32_t attributes;
    NT31ClassHierarchyDescriptor *pClassDescriptor;
} NT31BaseClassDescriptor;

struct NT31ClassHierarchyDescriptor {
    int32_t signature;
    int32_t attributes; /* bit0 = multiple inheritance, bit1 = virtual inheritance */
    int32_t numBaseClasses;
    NT31BaseClassDescriptor **pBaseClassArray;
};

typedef struct NT31CompleteObjectLocator {
    int32_t signature;
    int32_t offset; /* vftable offset within the complete object */
    int32_t cdOffset; /* constructor-displacement offset */
    NT31TypeDescriptor *pTypeDescriptor;
    NT31ClassHierarchyDescriptor *pClassDescriptor;
} NT31CompleteObjectLocator;

/* --- Throw-side: reachable from _CxxThrowException's ThrowInfo arg --- */

typedef struct NT31CatchableType {
    int32_t Flags; /* bit0 simple type, bit1 by-ref only, bit2 has virtual
                       base, bit3 by-value copyable */
    NT31TypeDescriptor *pType;
    int32_t NonVirtualAdjustment;
    int32_t OffsetToVBPtr;
    int32_t VBTableIndex;
    int32_t Size;
    void (*CopyCtor)(void);
} NT31CatchableType;

typedef struct NT31CatchableTypeArray {
    int32_t NumEntries;
    NT31CatchableType *CatchableTypes[1]; /* flexible array, NumEntries elements */
} NT31CatchableTypeArray;

typedef struct NT31ThrowInfo {
    int32_t Flags; /* bit0 const, bit1 volatile */
    void (*CleanupFn)(void); /* destructor for the thrown object, or null */
    void *ForwardCompat; /* always null in practice */
    NT31CatchableTypeArray *pCatchableTypeArray;
} NT31ThrowInfo;

/* --- Per-function EH tables (x86 variant: no UnwindHelp, no IP map) --- */

typedef struct NT31UnwindMapEntry {
    int32_t ToState;
    void (*Action)(void); /* cleanup funclet entry, or null */
} NT31UnwindMapEntry;

typedef struct NT31HandlerType {
    int32_t Adjectives; /* bit0 const, bit1 volatile, bit2 unaligned, bit3 reference */
    NT31TypeDescriptor *pType; /* null for catch(...) */
    int32_t CatchObjOffset; /* EBP-relative offset to construct the catch object at; 0 = none */
#if defined(_MIPS_)
    int32_t NestingLevel; /* of the unit with the try block (nt31_cxxeh_mips.c) */
#endif
    void (*Handler)(void); /* catch body funclet entry */
} NT31HandlerType;

typedef struct NT31TryBlockMapEntry {
    int32_t TryLow, TryHigh, CatchHigh; /* inclusive state range this try covers */
    int32_t NumCatches;
    NT31HandlerType *pHandlerArray;
} NT31TryBlockMapEntry;

typedef struct NT31FuncInfo {
    uint32_t MagicNumber; /* 0x19930522 */
    int32_t MaxState; /* == CxxUnwindMap entry count */
    NT31UnwindMapEntry *pUnwindMap;
    uint32_t NumTryBlocks;
    NT31TryBlockMapEntry *pTryBlockMap;
    uint32_t IPMapEntries; /* always 0 on x86 */
    void *pIPToStateMap; /* always null on x86 */
    int32_t *pESTypeList; /* always null -- no dynamic exception specs emitted */
    int32_t EHFlags; /* bit0 sync-only (always set), bit2 noexcept */
} NT31FuncInfo;

/* --- i386: the registration of a function in the chain at fs:[0] ---
   The chain entry is SubRecord: its address is the frame that the system
   gives to the handler. */
typedef struct NT31EHRegistrationNode {
    struct NT31EHRegistrationNode *Next;
    void *Handler; /* the compiler-generated __ehhandler$<name> trampoline */
} NT31EHRegistrationNode;

typedef struct NT31CXXExceptionRegistration {
    void *SavedESP;
    NT31EHRegistrationNode SubRecord; /* &SubRecord is the fs:[0]/EstablisherFrame pointer */
    int32_t TryLevel; /* current state; -1 == "not in any try block" */
} NT31CXXExceptionRegistration;

/* The frame handler of i386 in C. ___CxxFrameHandler3 (nt31_cxxeh_asm.s)
   gets the function information in eax and calls this function. */
int32_t __cdecl __nt31_cxx_frame_handler3_impl(NT31FuncInfo *funcInfo, EXCEPTION_RECORD *exceptionRecord,
                                                NT31EHRegistrationNode *establisherFrame, CONTEXT *contextRecord,
                                                void *dispatcherContext);

/* Calls a catch or cleanup funclet with the frame pointer that it expects
   (nt31_cxxeh_asm.s). The result is the value of eax: for a catch funclet
   the address where the function continues. */
void *call_funclet_raw(void *funclet, void *parentEbp);

/* Sets ebp and esp and jumps to targetIp (nt31_cxxeh_asm.s); does not
   return. RtlUnwind of i386 returns to its caller, so the handler itself
   continues in the function. targetEsp is the SavedESP of the
   registration: the stack pointer of the function body. */
void nt31_resume_at(void *targetEbp, void *targetEsp, void *targetIp);

/* kernel32.lib of the SDK has RtlUnwind; the SDK headers do not declare
   it for these processors. */
VOID WINAPI RtlUnwind(PVOID TargetFrame, PVOID TargetIp, EXCEPTION_RECORD *ExceptionRecord, PVOID ReturnValue);

/* Implemented in nt31_cxxeh.c; shared with nt31_rtti.c. */
int nt31_type_names_match(const NT31TypeDescriptor *a, const NT31TypeDescriptor *b);

/* Implemented in nt31_cxxeh.c; shared with nt31_cxxeh_mips.c. Returns the
   entry of `types` that matches `wanted`, or NULL. */
NT31CatchableType *nt31_find_catchable_type(NT31CatchableTypeArray *types, NT31TypeDescriptor *wanted);

/* Calls the handler of std::set_terminate and ends the process
   (nt31_cxxeh.c). */
void __cdecl __std_terminate(void);

/* Implemented in nt31_rtti_throw.cpp: throw std::bad_cast / std::bad_typeid. */
__declspec(noreturn) void __nt31_throw_bad_cast(void);
__declspec(noreturn) void __nt31_throw_bad_typeid(void);

/* A thrown object, with a reference count. A handler that runs and each
   std::exception_ptr hold a reference. On i386 the object of a throw is
   the thrown object itself, on the stack of the throw; elsewhere and for
   std::exception_ptr it is a copy that the runtime owns (ownsObject). */

typedef struct NT31ActiveException {
    struct NT31ActiveException *next;
    void *object;
    NT31ThrowInfo *throwInfo;
    NT31CatchableType *matchedType;
    int refCount;
    int ownsObject;
} NT31ActiveException;

/* Exception state of one thread. The MIPS fields belong to
   nt31_cxxeh_mips.c. */
typedef struct NT31EHThreadState {
    NT31ActiveException *activeExceptions;
    int uncaughtCount;
    struct NT31CatchRecord *catchRecords;
    void *catchContinuation; /* MIPS: where the catch trampoline continues */
    uint32_t catchOuterFrame; /* MIPS: frame of an outer unit with the continuation, or 0 */
    struct {
        uint32_t Frame;
        EXCEPTION_RECORD *Record;
        NT31TryBlockMapEntry *TryBlock;
        NT31HandlerType *Handler;
        NT31CatchableType *Type;
    } pendingCatch;
} NT31EHThreadState;

NT31EHThreadState *nt31_eh_thread_state(void);

/* Member functions (copy constructor, destructor) take `this` in ecx on
   i386. */
#if defined(_M_IX86)
#define NT31_THISCALL __thiscall
#else
#define NT31_THISCALL
#endif

/* A catch handler that is running. While it runs, its frame is in the
   state of the handler, and `Exception` is the exception that it handles.
   */
typedef struct NT31CatchRecord {
    void *Funclet;
    void *ParentFrame;
    struct NT31CatchRecord *Next;
    uint32_t Frame; /* establisher of the frame the catch funclet belongs to */
    int32_t State;
    NT31ActiveException *Exception;
    NT31TryBlockMapEntry *TryBlock; /* i386: the try block of the handler */
    void *SavedEsp;                 /* i386: stack pointer of the frame outside the handler */
} NT31CatchRecord;

/* Implemented in nt31_cxxeh.c, shared by both frame handlers. */
NT31ActiveException *nt31_eh_active_exception_of(const EXCEPTION_RECORD *rec);
NT31CatchRecord *nt31_eh_catch_record_of(uint32_t frame);
/* The catch handler of `record` is finished. `rethrown` is the exception
   that leaves the handler, or NULL if the handler completed. */
void nt31_eh_end_catch(NT31CatchRecord *record, NT31ActiveException *rethrown);
/* Finds the innermost try block of `state` that has a matching handler. */
int nt31_eh_find_handler(NT31TryBlockMapEntry *tryBlocks, uint32_t tryBlockCount, int32_t state,
                         const EXCEPTION_RECORD *rec, NT31TryBlockMapEntry **tryBlockOut,
                         NT31HandlerType **handlerOut, NT31CatchableType **typeOut);
void nt31_eh_build_catch_object(void *parentFrame, const NT31HandlerType *handler, const NT31CatchableType *type,
                                void *object);
#define g_activeExceptions (nt31_eh_thread_state()->activeExceptions)
#define g_uncaughtCount (nt31_eh_thread_state()->uncaughtCount)

NT31ActiveException *copy_exception_object(void *srcObject, NT31ThrowInfo *throwInfo);
/* A copy of `ex` with the copy constructor of its type, for a
   std::exception_ptr that lives longer than the handler. */
NT31ActiveException *nt31_eh_lasting_exception(NT31ActiveException *ex);
/* Copies `src` to `dest` with the copy constructor of `type`, or bytewise
   if the type has none. */
void nt31_copy_construct(void *dest, void *src, const NT31CatchableType *type);
void release_exception_object(NT31ActiveException *ex);
__declspec(noreturn) void raise_cxx_exception(void *object, NT31ThrowInfo *throwInfo);

#ifdef __cplusplus
}
#endif

#endif
