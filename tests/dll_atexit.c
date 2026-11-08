/* A DLL calls its atexit functions and the destructors of its static
   objects when it detaches (dll_atexit_dll.cpp), in the reverse order, as
   with the C runtime DLLs of later versions. crtdll.dll has one list for
   all modules: there they ran at the end of the process, after FreeLibrary,
   in code that was no longer in memory. */
#include <windows.h>
#include <stdio.h>

typedef void(__cdecl *target_fn)(int *);

static LONG WINAPI report(EXCEPTION_POINTERS *e)
{
    printf("exception %08lx at %p\n", e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress);
    fflush(stdout);
    ExitProcess(3);
    return EXCEPTION_EXECUTE_HANDLER;
}

int main(void)
{
    static int counter;
    HMODULE module;
    target_fn target;

    SetUnhandledExceptionFilter(report);
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    module = LoadLibraryA("ATEXIT.DLL");
    target = module ? (target_fn)GetProcAddress(module, "dllatexit_target") : NULL;
    if (!target) {
        printf("load failed, error %lu\n", GetLastError());
        return 1;
    }
    target(&counter);
    FreeLibrary(module);
    printf("after FreeLibrary: %d\n", counter);
    return counter == 12 ? 42 : 1;
}
