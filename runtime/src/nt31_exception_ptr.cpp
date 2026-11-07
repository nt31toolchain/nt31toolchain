/* The functions behind std::exception_ptr of libc++ (__ExceptionPtr*).
   libc++ declares them without extern "C", so this file is C++. Slot 0 of
   an exception_ptr holds an NT31ActiveException (NULL: empty). */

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

/* The exception of the innermost running catch handler. */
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
        __std_terminate();
    thrown = copy_exception_object(ex->object, ex->throwInfo);
    nt31_copy_construct(thrown->object, ex->object, ex->throwInfo->pCatchableTypeArray->CatchableTypes[0]);
    thrown->next = g_activeExceptions;
    g_activeExceptions = thrown;
    ++g_uncaughtCount;
    raise_cxx_exception(thrown->object, thrown->throwInfo);
}
