/* GetProcAddress that also gives the functions of the tables in api/ and
   the functions with own code that programs look up by name, for callers
   that look a function of a later system up by its name: the System
   plug-in of NSIS, ctypes, ClassiCube. In a file of its own: the lists of
   all tables come with it. */
#include <winsock2.h>
#include <aclapi.h>
#include <string.h>

/* The Windows Sockets functions of the run-time library call the system
   library. */
#pragma comment(lib, "wsock32")

#include "nt31_winapi_lookup.h"

#undef GetProcAddress

/* Functions with own code of the layer and of the run-time library, for a
   system that does not have them. Also the functions of Windows Sockets 2
   that the run-time library makes on version 1.1: a program that finds no
   ws2_32.dll loads wsock32.dll and looks them up there. */
static const struct nt31_winapi_export own_functions[] = {
    {"advapi32.dll", "SystemFunction036", (FARPROC)nt31_RtlGenRandom},
    {"advapi32.dll", "GetSecurityInfo", (FARPROC)GetSecurityInfo},
    {"advapi32.dll", "SetSecurityInfo", (FARPROC)SetSecurityInfo},
    {"advapi32.dll", "SetEntriesInAclA", (FARPROC)SetEntriesInAclA},
    {"advapi32.dll", "SetEntriesInAclW", (FARPROC)SetEntriesInAclW},
    {"wsock32.dll", "getaddrinfo", (FARPROC)getaddrinfo},
    {"wsock32.dll", "freeaddrinfo", (FARPROC)freeaddrinfo},
    {"wsock32.dll", "getnameinfo", (FARPROC)getnameinfo},
    {"wsock32.dll", "inet_ntop", (FARPROC)inet_ntop},
    {"wsock32.dll", "inet_pton", (FARPROC)inet_pton},
    {"wsock32.dll", "WSAEventSelect", (FARPROC)WSAEventSelect},
    {"wsock32.dll", "WSAEnumNetworkEvents", (FARPROC)WSAEnumNetworkEvents},
    {"wsock32.dll", "WSACreateEvent", (FARPROC)WSACreateEvent},
    {"wsock32.dll", "WSACloseEvent", (FARPROC)WSACloseEvent},
    {"wsock32.dll", "WSAWaitForMultipleEvents", (FARPROC)WSAWaitForMultipleEvents},
    {"wsock32.dll", "WSAIoctl", (FARPROC)WSAIoctl},
    {NULL, NULL, NULL}};

static FARPROC find(const struct nt31_winapi_export *entry, const char *file, LPCSTR name)
{
    for (; entry->dll != NULL; entry++)
        if (strcmp(entry->name, name) == 0 && lstrcmpiA(entry->dll, file) == 0)
            return entry->function;
    return NULL;
}

FARPROC WINAPI nt31_winapi_GetProcAddress(HMODULE module, LPCSTR name)
{
    char path[MAX_PATH];
    const char *file;
    const struct nt31_winapi_export *const *table;
    FARPROC function;
    DWORD length;

    if (HIWORD(name) == 0)
        return GetProcAddress(module, name);
    length = GetModuleFileNameA(module, path, sizeof path);
    if (length == 0 || length >= sizeof path)
        return GetProcAddress(module, name);
    file = strrchr(path, '\\');
    file = file != NULL ? file + 1 : path;
    for (table = nt31_winapi_export_tables; *table != NULL; table++)
        if ((function = find(*table, file, name)) != NULL)
            return function;
    if ((function = GetProcAddress(module, name)) != NULL)
        return function;
    return find(own_functions, file, name);
}
