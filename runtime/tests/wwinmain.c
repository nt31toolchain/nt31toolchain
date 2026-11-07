/* A program with wWinMain (runtime/nt31_wwinmain.c): the program
   starts itself again and examines the command line that it gets. */
#include <string.h>
#include <windows.h>

static void say(const char *text)
{
    DWORD written;
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), text, (DWORD)strlen(text), &written, NULL);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, LPWSTR command_line, int show)
{
    WCHAR program[MAX_PATH], command[MAX_PATH + 100];
    STARTUPINFOW startup;
    PROCESS_INFORMATION process;
    DWORD code = 99;

    (void)previous;
    (void)show;
    if (command_line[0] == L'c')
        return lstrcmpW(command_line, L"child \"a b\"  c") == 0 && instance == GetModuleHandleW(NULL) ? 7 : 3;

    GetModuleFileNameW(NULL, program, MAX_PATH);
    lstrcpyW(command, L"\"");
    lstrcatW(command, program);
    lstrcatW(command, L"\"   child \"a b\"  c");
    memset(&startup, 0, sizeof(startup));
    startup.cb = sizeof(startup);
    if (!CreateProcessW(NULL, command, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &process)) {
        say("FAIL: CreateProcess\n");
        return 1;
    }
    WaitForSingleObject(process.hProcess, INFINITE);
    GetExitCodeProcess(process.hProcess, &code);
    if (code != 7) {
        say("FAIL: child result\n");
        return 1;
    }
    say("wWinMain: PASS\n");
    return 42;
}
