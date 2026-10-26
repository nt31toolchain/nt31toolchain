/* std::exception_ptr's backing functions (__ExceptionPtr*). Compiled as
   C++, deliberately *not* wrapped in extern "C": libc++ itself declares
   these the same way (see llvm-project/libcxx/include/__exception/
   exception_ptr.h and src/support/runtime/exception_pointer_msvc.ipp --
   no extern "C" around them, unlike set_terminate/__uncaught_exceptions
   and friends in nt31_cxxeh.c, which libc++ does wrap in extern "C").
   That means they're C++-name-mangled on both sides; matching that
   mangling is the only reason this is its own .cpp file instead of
   living in nt31_cxxeh.c alongside everything else -- get this wrong
   (e.g. compile as plain C, or add extern "C") and these silently
   produce the wrong symbol name and fail to link, even though a human
   reading the undefined-symbol list would see the right-looking
   demangled name and assume they match.

   All ten reuse nt31_cxxeh.c's copy_exception_object/
   release_exception_object/raise_cxx_exception/g_activeExceptions
   (declared extern "C" in nt31_eh_abi.h) rather than a second, parallel
   exception-object ownership scheme. libc++'s _LIBCPP_ABI_MICROSOFT
   exception_ptr is two raw pointer-sized slots (__ptr1_/__ptr2_) that
   only these functions ever touch, so their meaning is entirely ours to
   define: slot 0 holds an NT31ActiveException* (NULL = empty), slot 1
   is unused/reserved. */

#include "nt31_eh_abi.h"

void __cdecl __ExceptionPtrCreate(void *thisPtr) {
    ((void **)thisPtr)[0] = NULL;
    ((void **)thisPtr)[1] = NULL;
}

void __cdecl __ExceptionPtrDestroy(void *thisPtr) { release_exception_object(*(NT31ActiveException **)thisPtr); }

void __cdecl __ExceptionPtrCopy(void *thisPtr, const void *otherPtr) {
    NT31ActiveException *ex = *(NT31ActiveException *const *)otherPtr;
    if (ex)
        __sync_fetch_and_add(&ex->refCount, 1);
    ((void **)thisPtr)[0] = ex;
    ((void **)thisPtr)[1] = NULL;
}

void __cdecl __ExceptionPtrAssign(void *thisPtr, const void *otherPtr) {
    NT31ActiveException *newEx = *(NT31ActiveException *const *)otherPtr;
    NT31ActiveException *oldEx = *(NT31ActiveException **)thisPtr;
    if (newEx)
        __sync_fetch_and_add(&newEx->refCount, 1);
    release_exception_object(oldEx);
    ((void **)thisPtr)[0] = newEx;
}

bool __cdecl __ExceptionPtrToBool(const void *thisPtr) { return *(void *const *)thisPtr != NULL; }

bool __cdecl __ExceptionPtrCompare(const void *a, const void *b) { return *(void *const *)a == *(void *const *)b; }

void __cdecl __ExceptionPtrSwap(void *a, void *b) {
    void *t0 = ((void **)a)[0];
    void *t1 = ((void **)a)[1];
    ((void **)a)[0] = ((void **)b)[0];
    ((void **)a)[1] = ((void **)b)[1];
    ((void **)b)[0] = t0;
    ((void **)b)[1] = t1;
}

/* make_exception_ptr's backing call: copies __except (the object) using
   __ptr's ThrowInfo, exactly like a fresh throw would, without actually
   raising anything. */
void __cdecl __ExceptionPtrCopyException(void *thisPtr, const void *exceptObject, const void *throwInfoPtr) {
    NT31ActiveException *ex = copy_exception_object((void *)exceptObject, (NT31ThrowInfo *)throwInfoPtr);
    /* The caller keeps and destroys its own object, so this must be a real
       copy and not the bytewise move that a throw uses. */
    nt31_copy_construct(ex->object, (void *)exceptObject, ex->throwInfo->pCatchableTypeArray->CatchableTypes[0]);
    ((void **)thisPtr)[0] = ex;
    ((void **)thisPtr)[1] = NULL;
}

/* The exception currently being handled -- i.e. the top of the active
   stack _CxxThrowException pushes onto and a completed catch pops off
   of (see __nt31_cxx_frame_handler3_impl's catch-funclet call site in
   nt31_cxxeh.c). */
void __cdecl __ExceptionPtrCurrentException(void *thisPtr) {
    NT31ActiveException *ex = g_activeExceptions;
    ((void **)thisPtr)[0] = ex ? nt31_eh_lasting_exception(ex) : NULL;
    ((void **)thisPtr)[1] = NULL;
}

/* As in the runtime of Microsoft, the handler gets a copy that the copy
   constructor makes; the object of the std::exception_ptr stays as it is. */
__declspec(noreturn) void __cdecl __ExceptionPtrRethrow(const void *thisPtr) {
    NT31ActiveException *ex = *(NT31ActiveException *const *)thisPtr;
    NT31ActiveException *thrown;
    if (!ex)
        __std_terminate(); /* rethrow_exception(nullptr) -- real semantics: terminate */
    thrown = copy_exception_object(ex->object, ex->throwInfo);
    nt31_copy_construct(thrown->object, ex->object, ex->throwInfo->pCatchableTypeArray->CatchableTypes[0]);
    thrown->next = g_activeExceptions;
    g_activeExceptions = thrown;
    ++g_uncaughtCount;
    raise_cxx_exception(thrown->object, thrown->throwInfo);
}
