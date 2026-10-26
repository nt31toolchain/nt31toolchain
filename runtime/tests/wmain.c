/* A program with wmain (runtime/nt31_wmain.c): the program starts
   itself again with arguments that need the quote and backslash rules. */
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <windows.h>

static int fail(const char *what)
{
    printf("FAIL: %s\n", what);
    return 1;
}

int wmain(int argc, wchar_t **argv, wchar_t **envp)
{
    wchar_t program[MAX_PATH], command[MAX_PATH + 100];
    STARTUPINFOW startup;
    PROCESS_INFORMATION process;
    DWORD code = 0;

    if (argc > 1 && wcscmp(argv[1], L"child") == 0) {
        if (argc != 6)
            return 2;
        if (wcscmp(argv[2], L"a b") != 0 || wcscmp(argv[3], L"c\"d") != 0 ||
            wcscmp(argv[4], L"e\\\\f") != 0 || wcscmp(argv[5], L"g\\") != 0)
            return 3;
        if (argv[6] != NULL || envp == NULL || envp[0] == NULL || wcschr(envp[0], L'=') == NULL)
            return 4;
        return 42;
    }

    if (argc != 1)
        return fail("argument count of the first process");
    GetModuleFileNameW(NULL, program, MAX_PATH);
    wcscpy(command, L"\"");
    wcscat(command, program);
    wcscat(command, L"\" child \"a b\" c\\\"d e\\\\f \"g\\\\\"");
    memset(&startup, 0, sizeof(startup));
    startup.cb = sizeof(startup);
    if (!CreateProcessW(NULL, command, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &process))
        return fail("cannot start the second process");
    WaitForSingleObject(process.hProcess, INFINITE);
    GetExitCodeProcess(process.hProcess, &code);
    if (code != 42) {
        printf("FAIL: second process gave %lu\n", (unsigned long)code);
        return 1;
    }
    printf("wmain: PASS\n");
    return 42;
}
