/* DLL of the atexit test (dll_atexit.c): a function from atexit and the
   destructor of a static object. Each one writes a digit into the counter
   of the program. */
#include <windows.h>
#include <stdlib.h>

static int *target;

static void record(int digit)
{
    if (target)
        *target = *target * 10 + digit;
}

struct Recorder {
    ~Recorder() { record(2); }
} recorder;

static void __cdecl at_exit(void) { record(1); }

extern "C" __declspec(dllexport) void __cdecl dllatexit_target(int *counter) { target = counter; }

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID reserved)
{
    (void)module;
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH)
        atexit(at_exit);
    return TRUE;
}
