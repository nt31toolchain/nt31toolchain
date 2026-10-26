/* Programs with wWinMain: the C runtime of 1993 has no start-up code for
   it. The linker asks for wWinMainCRTStartup; that function here goes to
   the start-up code for WinMain, and the WinMain of this file calls
   wWinMain with the wide command line behind the program name. That
   WinMain has another name; see nt31_wmain.c. */
#include "nt31_runtime.h"
#include <windows.h>

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, LPWSTR command_line, int show);
void WinMainCRTStartup(void);

NT31_CRT_WEAK void wWinMainCRTStartup(void)
{
    WinMainCRTStartup();
}

#ifdef _M_IX86
#pragma comment(linker, "/alternatename:_WinMain@16=_nt31_WinMain_for_wWinMain@16")
#else
#pragma comment(linker, "/alternatename:WinMain=nt31_WinMain_for_wWinMain")
#endif
#ifdef _M_PPC
/* The code symbol; the line above is for the function descriptor. */
#pragma comment(linker, "/alternatename:..WinMain=..nt31_WinMain_for_wWinMain")
#endif

int WINAPI nt31_WinMain_for_wWinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command_line, int show)
{
    LPWSTR p = GetCommandLineW();
    int quoted = 0;

    (void)command_line;
    while (*p != 0 && (quoted || (*p != L' ' && *p != L'\t'))) {
        if (*p == L'"')
            quoted = !quoted;
        ++p;
    }
    while (*p == L' ' || *p == L'\t')
        ++p;
    return wWinMain(instance, previous, p, show);
}
