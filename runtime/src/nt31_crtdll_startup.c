/* Start-up code of programs and DLLs with the C runtime DLL of the system
   (crtdll.dll), for the targets whose Microsoft libraries have none:
   PowerPC (Visual C++ 4.0 has start-up code only for msvcrt40.dll). It does
   what the start-up objects of crtdll.lib in the Windows NT 3.1 SDK do:
   mainCRTStartup, WinMainCRTStartup, _DllMainCRTStartup with _CRT_INIT, a
   default DllMain, the C++ initializer table and the TLS directory.

   The file is compiled once for each part (NT31_STARTUP_PART): an object
   file of a program must not name WinMain or DllMain, and one of a DLL not
   main. */

#include <windows.h>

typedef void(__cdecl *nt31_pvfv)(void);

/* Data of crtdll.dll: the import slots hold the addresses of the
   variables (CONSTANT imports, see sdk-import/convert_lib.py). */
extern int *_fmode_dll;
extern int *_commode_dll;
extern char **_acmdln_dll;

void __cdecl __GetMainArgs(int *argc, char ***argv, char ***envp, int expandWildcards);
void __cdecl _initterm(nt31_pvfv *begin, nt31_pvfv *end);
int __cdecl _XcptFilter(unsigned long code, EXCEPTION_POINTERS *pointers);
__declspec(noreturn) void __cdecl exit(int status);
__declspec(noreturn) void __cdecl _exit(int status);

int __cdecl main(int argc, char **argv, char **envp);
int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR commandLine, int show);
BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved);

extern int _fmode;
extern int _commode;
extern int __nt31_expand_wildcards;
extern nt31_pvfv __xc_a[], __xc_z[];
void __nt31_startup_initialize(void);

#define NT31_STARTUP_DATA 1
#define NT31_STARTUP_EXE 2
#define NT31_STARTUP_WINEXE 3
#define NT31_STARTUP_DLL 4
#define NT31_STARTUP_ONEXIT 5
#define NT31_STARTUP_DLLMAIN 6

extern int __nt31_onexit_in_dll;
void __nt31_run_onexit(void);

#if NT31_STARTUP_PART == NT31_STARTUP_DATA
/* binmode.obj and commode.obj of the SDK replace them. */
__attribute__((weak)) int _fmode;
__attribute__((weak)) int _commode;
int __nt31_expand_wildcards;

/* setargv.obj replaces it to expand wildcards in the arguments. */
__attribute__((weak)) void __cdecl _setargv(void) {}

void __cdecl __setargv(void) { __nt31_expand_wildcards = 1; }

#pragma section(".CRT$XCA", read)
#pragma section(".CRT$XCZ", read)
__declspec(allocate(".CRT$XCA")) nt31_pvfv __xc_a[] = {0};
__declspec(allocate(".CRT$XCZ")) nt31_pvfv __xc_z[] = {0};

/* Static thread-local storage: the loader reads _tls_used. */
#pragma section(".tls", read, write)
#pragma section(".tls$ZZZ", read, write)
#pragma section(".CRT$XLA", read)
#pragma section(".CRT$XLZ", read)
#pragma section(".rdata$T", read)
__declspec(allocate(".tls")) char _tls_start = 0;
__declspec(allocate(".tls$ZZZ")) char _tls_end = 0;
__declspec(allocate(".CRT$XLA")) PIMAGE_TLS_CALLBACK __xl_a = 0;
__declspec(allocate(".CRT$XLZ")) PIMAGE_TLS_CALLBACK __xl_z = 0;
unsigned long _tls_index;
__declspec(allocate(".rdata$T")) const IMAGE_TLS_DIRECTORY _tls_used = {
    (DWORD)&_tls_start, (DWORD)&_tls_end, (PDWORD)&_tls_index, &__xl_a + 1, 0, 0};

void __nt31_startup_initialize(void)
{
    *_fmode_dll = _fmode;
    *_commode_dll = _commode;
    _setargv();
}

#elif NT31_STARTUP_PART == NT31_STARTUP_EXE

void __cdecl mainCRTStartup(void)
{
    int argc, status;
    char **argv, **envp;

    __try {
        __nt31_startup_initialize();
        __GetMainArgs(&argc, &argv, &envp, __nt31_expand_wildcards);
        _initterm(__xc_a, __xc_z);
        status = main(argc, argv, envp);
        exit(status);
    } __except (_XcptFilter(GetExceptionCode(), GetExceptionInformation())) {
        _exit(GetExceptionCode());
    }
}

#elif NT31_STARTUP_PART == NT31_STARTUP_WINEXE

/* The command line after the program name, as WinMain gets it. */
static char *arguments(char *line)
{
    if (*line == '"') {
        ++line;
        while (*line != 0 && *line != '"')
            ++line;
        if (*line == '"')
            ++line;
    } else {
        while (*line > ' ')
            ++line;
    }
    while (*line != 0 && *line <= ' ')
        ++line;
    return line;
}

void __cdecl WinMainCRTStartup(void)
{
    int argc, status;
    char **argv, **envp;
    STARTUPINFOA startup;

    __try {
        __nt31_startup_initialize();
        __GetMainArgs(&argc, &argv, &envp, __nt31_expand_wildcards);
        _initterm(__xc_a, __xc_z);
        startup.dwFlags = 0;
        GetStartupInfoA(&startup);
        status = WinMain(GetModuleHandleA(NULL), NULL, arguments(*_acmdln_dll),
                         (startup.dwFlags & STARTF_USESHOWWINDOW) ? startup.wShowWindow : SW_SHOWDEFAULT);
        exit(status);
    } __except (_XcptFilter(GetExceptionCode(), GetExceptionInformation())) {
        _exit(GetExceptionCode());
    }
}

#elif NT31_STARTUP_PART == NT31_STARTUP_DLL

/* The C++ initializers of a DLL run once, at the first attach; the
   functions from atexit at the last detach. */
BOOL WINAPI _CRT_INIT(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    static LONG attached;

    (void)instance;
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH && attached++ == 0) {
        __nt31_onexit_in_dll = 1;
        _initterm(__xc_a, __xc_z);
    } else if (reason == DLL_PROCESS_DETACH && attached > 0 && --attached == 0) {
        __nt31_run_onexit();
    }
    return TRUE;
}

BOOL WINAPI _DllMainCRTStartup(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    BOOL result = TRUE;

    if (reason == DLL_PROCESS_ATTACH || reason == DLL_THREAD_ATTACH)
        result = _CRT_INIT(instance, reason, reserved);
    if (result)
        result = DllMain(instance, reason, reserved);
    if (reason == DLL_PROCESS_DETACH || reason == DLL_THREAD_DETACH ||
        (reason == DLL_PROCESS_ATTACH && !result))
        _CRT_INIT(instance, reason == DLL_PROCESS_ATTACH ? DLL_PROCESS_DETACH : reason, reserved);
    return result;
}

#elif NT31_STARTUP_PART == NT31_STARTUP_ONEXIT

typedef int(__cdecl *nt31_onexit_t)(void);

int __nt31_onexit_in_dll;
static nt31_onexit_t *onexit_functions;
static long onexit_count, onexit_capacity;
static LONG onexit_lock;

static void lock_onexit(void)
{
    while (InterlockedExchange(&onexit_lock, 1))
        Sleep(0);
}

static void unlock_onexit(void)
{
    InterlockedExchange(&onexit_lock, 0);
}

/* A program gives the function to crtdll.dll, a DLL keeps it in its own
   list (_CRT_INIT). */
nt31_onexit_t __cdecl _onexit(nt31_onexit_t function)
{
    static nt31_onexit_t(__cdecl * system_onexit)(nt31_onexit_t);
    nt31_onexit_t *functions;

    if (!__nt31_onexit_in_dll) {
        if (!system_onexit)
            system_onexit = (nt31_onexit_t(__cdecl *)(nt31_onexit_t))GetProcAddress(
                GetModuleHandleA("crtdll.dll"), "_onexit");
        return system_onexit ? system_onexit(function) : NULL;
    }
    lock_onexit();
    if (onexit_count == onexit_capacity) {
        long capacity = onexit_capacity ? 2 * onexit_capacity : 32;
        functions = onexit_functions
                        ? HeapReAlloc(GetProcessHeap(), 0, onexit_functions, capacity * sizeof(*functions))
                        : HeapAlloc(GetProcessHeap(), 0, capacity * sizeof(*functions));
        if (!functions) {
            unlock_onexit();
            return NULL;
        }
        onexit_functions = functions;
        onexit_capacity = capacity;
    }
    onexit_functions[onexit_count++] = function;
    unlock_onexit();
    return function;
}

int __cdecl atexit(void(__cdecl *function)(void))
{
    return _onexit((nt31_onexit_t)function) ? 0 : -1;
}

/* In the reverse order of registration; a function can register another. */
void __nt31_run_onexit(void)
{
    lock_onexit();
    while (onexit_count > 0) {
        nt31_onexit_t function = onexit_functions[--onexit_count];
        unlock_onexit();
        function();
        lock_onexit();
    }
    if (onexit_functions)
        HeapFree(GetProcessHeap(), 0, onexit_functions);
    onexit_functions = NULL;
    onexit_capacity = 0;
    unlock_onexit();
}

#elif NT31_STARTUP_PART == NT31_STARTUP_DLLMAIN

/* The DllMain of a DLL without one: an object file of its own, as in
   crtdll.lib, which the linker takes only then. */
BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    (void)instance;
    (void)reason;
    (void)reserved;
    return TRUE;
}

#else
#error NT31_STARTUP_PART is not set
#endif
