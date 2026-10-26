/* Hello world with a window of the system: a message box. */
#include <windows.h>

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command_line, int show)
{
    MessageBoxA(NULL, "Hello from the NT 3.1 SDK toolchain", "Hello", MB_OK | MB_ICONINFORMATION);
    return 0;
}
