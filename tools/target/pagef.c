/* Adds a paging file to the running system (no restart; the registry
   is not changed, thus the file is not in use after a restart). For a
   test system with little memory.
   Usage: pagef <path, for example X:\pagefile.sys> <minimum MB> <maximum MB>
   Link with an import library that has NtCreatePagingFile of ntdll.dll. */
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>

typedef struct { USHORT Length, MaximumLength; PWSTR Buffer; } USTR;
LONG NTAPI NtCreatePagingFile(USTR *name, LARGE_INTEGER *min, LARGE_INTEGER *max, ULONG priority);

int main(int argc, char **argv) {
    HANDLE token; TOKEN_PRIVILEGES tp; WCHAR path[300]; USTR name; LARGE_INTEGER min, max; LONG status; int n;
    if (argc < 4) return 2;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &token)) { printf("OpenProcessToken %lu\n", GetLastError()); return 1; }
    tp.PrivilegeCount = 1; tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
    if (!LookupPrivilegeValueA(NULL, "SeCreatePagefilePrivilege", &tp.Privileges[0].Luid)) { printf("LookupPrivilegeValue %lu\n", GetLastError()); return 1; }
    AdjustTokenPrivileges(token, FALSE, &tp, 0, NULL, NULL);
    printf("AdjustTokenPrivileges %lu\n", GetLastError());
    n = wsprintfW(path, L"\\DosDevices\\%S", argv[1]);
    name.Buffer = path; name.Length = (USHORT)(n * 2); name.MaximumLength = name.Length + 2;
    min.QuadPart = (LONGLONG)atoi(argv[2]) << 20; max.QuadPart = (LONGLONG)atoi(argv[3]) << 20;
    status = NtCreatePagingFile(&name, &min, &max, 0);
    printf("NtCreatePagingFile 0x%08lx\n", status);
    return status != 0;
}
