/* The DLL of the test dll_pin: starts a periodic waitable timer, whose
   thread runs in this DLL. */
#include <windows.h>

__declspec(dllexport) BOOL __cdecl pin_start_timer(void)
{
    HANDLE timer = CreateWaitableTimerA(NULL, FALSE, NULL);
    LARGE_INTEGER due;

    due.QuadPart = -500000;
    return timer != NULL && SetWaitableTimer(timer, &due, 50, NULL, NULL, FALSE);
}
