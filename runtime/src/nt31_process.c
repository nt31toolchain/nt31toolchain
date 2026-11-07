/* CreateProcess for Windows NT 3.1: it does not find a program whose name
   is in quotes at the start of the command line, and it does not know
   CREATE_UNICODE_ENVIRONMENT (it reads such an environment block as ANSI
   text, and the program gets no variables). In an object file of its own,
   so that a program that starts processes does not get the other functions
   of the run-time library. */

#include "nt31_runtime.h"

#include <windows.h>

#include <string.h>
#include <wchar.h>

#undef CreateProcessW
#undef CreateProcessA

#ifndef CREATE_UNICODE_ENVIRONMENT
#define CREATE_UNICODE_ENVIRONMENT 0x00000400
#endif

static BOOL is_later_than_nt31(void)
{
    DWORD version = LOWORD(GetVersion());

    return LOBYTE(version) != 3 || HIBYTE(version) >= 50;
}

/* The full name of the program in quotes at the start of `commandLine` in
   `path`, for a system that does not find it; else `application`. */
static LPCWSTR quoted_programW(LPCWSTR application, LPCWSTR commandLine, WCHAR path[MAX_PATH])
{
    WCHAR name[MAX_PATH];
    const WCHAR *end;
    DWORD length;

    if (application != NULL || commandLine == NULL || commandLine[0] != L'"' || is_later_than_nt31())
        return application;
    end = wcschr(commandLine + 1, L'"');
    if (end == NULL || end - commandLine - 1 >= MAX_PATH)
        return application;
    length = (DWORD)(end - commandLine - 1);
    memcpy(name, commandLine + 1, length * sizeof(WCHAR));
    name[length] = L'\0';
    length = SearchPathW(NULL, name, L".exe", MAX_PATH, path, NULL);
    return length > 0 && length < MAX_PATH ? path : application;
}

static LPCSTR quoted_programA(LPCSTR application, LPCSTR commandLine, CHAR path[MAX_PATH])
{
    CHAR name[MAX_PATH];
    const CHAR *end;
    DWORD length;

    if (application != NULL || commandLine == NULL || commandLine[0] != '"' || is_later_than_nt31())
        return application;
    end = strchr(commandLine + 1, '"');
    if (end == NULL || end - commandLine - 1 >= MAX_PATH)
        return application;
    length = (DWORD)(end - commandLine - 1);
    memcpy(name, commandLine + 1, length);
    name[length] = '\0';
    length = SearchPathA(NULL, name, ".exe", MAX_PATH, path, NULL);
    return length > 0 && length < MAX_PATH ? path : application;
}

/* An environment block in the ANSI code page from a Unicode one, in memory
   of the process heap; NULL if the memory is not available. */
static LPSTR ansi_environment(LPCWSTR environment)
{
    LPCWSTR end = environment;
    int length, size;
    LPSTR block;

    while (end[0] != 0 || end[1] != 0)
        ++end;
    length = (int)(end - environment) + 2;
    size = WideCharToMultiByte(CP_ACP, 0, environment, length, NULL, 0, NULL, NULL);
    block = (LPSTR)HeapAlloc(GetProcessHeap(), 0, size);
    if (block == NULL || WideCharToMultiByte(CP_ACP, 0, environment, length, block, size, NULL, NULL) == 0) {
        if (block != NULL)
            HeapFree(GetProcessHeap(), 0, block);
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return NULL;
    }
    return block;
}

BOOL WINAPI __nt31_CreateProcessW(LPCWSTR application, LPWSTR commandLine, LPSECURITY_ATTRIBUTES processSecurity,
                                  LPSECURITY_ATTRIBUTES threadSecurity, BOOL inheritHandles, DWORD flags,
                                  LPVOID environment, LPCWSTR directory, LPSTARTUPINFOW startup,
                                  LPPROCESS_INFORMATION information)
{
    WCHAR path[MAX_PATH];
    LPSTR ansi = NULL;
    BOOL created;

    if ((flags & CREATE_UNICODE_ENVIRONMENT) && environment != NULL && !is_later_than_nt31()) {
        ansi = ansi_environment((LPCWSTR)environment);
        if (ansi == NULL)
            return FALSE;
        environment = ansi;
        flags &= ~CREATE_UNICODE_ENVIRONMENT;
    }
    created = CreateProcessW(quoted_programW(application, commandLine, path), commandLine, processSecurity,
                             threadSecurity, inheritHandles, flags, environment, directory, startup, information);
    if (ansi != NULL)
        HeapFree(GetProcessHeap(), 0, ansi);
    return created;
}

BOOL WINAPI __nt31_CreateProcessA(LPCSTR application, LPSTR commandLine, LPSECURITY_ATTRIBUTES processSecurity,
                                  LPSECURITY_ATTRIBUTES threadSecurity, BOOL inheritHandles, DWORD flags,
                                  LPVOID environment, LPCSTR directory, LPSTARTUPINFOA startup,
                                  LPPROCESS_INFORMATION information)
{
    CHAR path[MAX_PATH];

    return CreateProcessA(quoted_programA(application, commandLine, path), commandLine, processSecurity,
                          threadSecurity, inheritHandles, flags, environment, directory, startup, information);
}
