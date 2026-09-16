#include <windows.h>

void WinMainCRTStartup(void)
{
    MessageBoxA(0, "Hello", "NT 3.1", MB_OK);
    ExitProcess(0);
}
