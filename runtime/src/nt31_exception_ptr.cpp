/* The functions behind std::exception_ptr of libc++ (__ExceptionPtr*).
   libc++ declares them without extern "C", so this file is C++. An
   exception_ptr holds an NT31ActiveException (NULL: empty). */

#include "nt31_eh_abi.h"

void __cdecl __ExceptionPtrDestroy(void *thisPtr) { release_exception_object(*(NT31ActiveException **)thisPtr); }

void __cdecl __ExceptionPtrCopy(void *thisPtr, const void *otherPtr) {
    NT31ActiveException *ex = *(NT31ActiveException *const *)otherPtr;
    if (ex)
        __sync_fetch_and_add(&ex->refCount, 1);
    *(void **)thisPtr = ex;
}

void __cdecl __ExceptionPtrAssign(void *thisPtr, const void *otherPtr) {
    NT31ActiveException *newEx = *(NT31ActiveException *const *)otherPtr;
    NT31ActiveException *oldEx = *(NT31ActiveException **)thisPtr;
    if (newEx)
        __sync_fetch_and_add(&newEx->refCount, 1);
    release_exception_object(oldEx);
    *(void **)thisPtr = newEx;
}

/* Called by make_exception_ptr: copies the object __except with the
   ThrowInfo of __ptr, as a throw does, but raises no exception. */
void __cdecl __ExceptionPtrCopyException(void *thisPtr, const void *exceptObject, const void *throwInfoPtr) {
    NT31ActiveException *ex = copy_exception_object((void *)exceptObject, (NT31ThrowInfo *)throwInfoPtr);
    /* The caller keeps and destroys its object: use the copy constructor. */
    nt31_copy_construct(ex->object, (void *)exceptObject, ex->throwInfo->pCatchableTypeArray->CatchableTypes[0]);
    *(void **)thisPtr = ex;
}

/* The exception of the innermost running catch handler. */
void __cdecl __ExceptionPtrCurrentException(void *thisPtr) {
    NT31ActiveException *ex = g_activeExceptions;
    *(void **)thisPtr = ex ? nt31_eh_lasting_exception(ex) : NULL;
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
