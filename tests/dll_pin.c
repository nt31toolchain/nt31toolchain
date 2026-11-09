/* A DLL that starts a thread of the run-time library (here the thread of a
   waitable timer) stays loaded after FreeLibrary (dll_pin_dll.c): the
   thread runs code of the DLL, and Windows NT 3.x has no
   FreeLibraryAndExitThread. */
#include <windows.h>
#include <stdio.h>

typedef BOOL(__cdecl *start_fn)(void);

static LONG WINAPI report(EXCEPTION_POINTERS *e)
{
    printf("exception %08lx at %p\n", e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress);
    fflush(stdout);
    ExitProcess(3);
    return EXCEPTION_EXECUTE_HANDLER;
}

int main(void)
{
    HMODULE module;
    start_fn start;

    SetUnhandledExceptionFilter(report);
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    module = LoadLibraryA("PIN.DLL");
    start = module ? (start_fn)GetProcAddress(module, "pin_start_timer") : NULL;
    if (!start || !start()) {
        printf("start failed, error %lu\n", GetLastError());
        return 1;
    }
    FreeLibrary(module);
    Sleep(300);
    if (GetModuleHandleA("PIN.DLL") == NULL) {
        printf("the DLL was unloaded while its timer thread runs\n");
        return 1;
    }
    printf("the DLL stays loaded\n");
    return 42;
}
