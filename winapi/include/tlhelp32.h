#ifndef NT31_WINAPI_TLHELP32_H
#define NT31_WINAPI_TLHELP32_H
/* Header of later SDK versions: the process and module lists of the system
   ("tool help"). Windows NT 3.x has no such functions: a snapshot cannot
   be made, and the callers handle that as a failure of the system call. */
#include <windows.h>

#define TH32CS_SNAPHEAPLIST 0x00000001
#define TH32CS_SNAPPROCESS 0x00000002
#define TH32CS_SNAPTHREAD 0x00000004
#define TH32CS_SNAPMODULE 0x00000008
#define TH32CS_SNAPALL 0x0000000F
#define MAX_MODULE_NAME32 255

typedef struct tagPROCESSENTRY32W {
    DWORD dwSize;
    DWORD cntUsage;
    DWORD th32ProcessID;
    ULONG_PTR th32DefaultHeapID;
    DWORD th32ModuleID;
    DWORD cntThreads;
    DWORD th32ParentProcessID;
    LONG pcPriClassBase;
    DWORD dwFlags;
    WCHAR szExeFile[MAX_PATH];
} PROCESSENTRY32W, *PPROCESSENTRY32W, *LPPROCESSENTRY32W;

typedef struct tagPROCESSENTRY32 {
    DWORD dwSize;
    DWORD cntUsage;
    DWORD th32ProcessID;
    ULONG_PTR th32DefaultHeapID;
    DWORD th32ModuleID;
    DWORD cntThreads;
    DWORD th32ParentProcessID;
    LONG pcPriClassBase;
    DWORD dwFlags;
    CHAR szExeFile[MAX_PATH];
} PROCESSENTRY32, *PPROCESSENTRY32, *LPPROCESSENTRY32;

typedef struct tagTHREADENTRY32 {
    DWORD dwSize;
    DWORD cntUsage;
    DWORD th32ThreadID;
    DWORD th32OwnerProcessID;
    LONG tpBasePri;
    LONG tpDeltaPri;
    DWORD dwFlags;
} THREADENTRY32, *PTHREADENTRY32, *LPTHREADENTRY32;

typedef struct tagMODULEENTRY32W {
    DWORD dwSize;
    DWORD th32ModuleID;
    DWORD th32ProcessID;
    DWORD GlblcntUsage;
    DWORD ProccntUsage;
    BYTE *modBaseAddr;
    DWORD modBaseSize;
    HMODULE hModule;
    WCHAR szModule[MAX_MODULE_NAME32 + 1];
    WCHAR szExePath[MAX_PATH];
} MODULEENTRY32W, *PMODULEENTRY32W, *LPMODULEENTRY32W;

typedef struct tagMODULEENTRY32 {
    DWORD dwSize;
    DWORD th32ModuleID;
    DWORD th32ProcessID;
    DWORD GlblcntUsage;
    DWORD ProccntUsage;
    BYTE *modBaseAddr;
    DWORD modBaseSize;
    HMODULE hModule;
    char szModule[MAX_MODULE_NAME32 + 1];
    char szExePath[MAX_PATH];
} MODULEENTRY32, *PMODULEENTRY32, *LPMODULEENTRY32;

#define CreateToolhelp32Snapshot(flags, process) (SetLastError(ERROR_CALL_NOT_IMPLEMENTED), INVALID_HANDLE_VALUE)
#define Process32First(snapshot, entry) ((void)(entry), FALSE)
#define Process32Next(snapshot, entry) ((void)(entry), FALSE)
#define Process32FirstW(snapshot, entry) ((void)(entry), FALSE)
#define Process32NextW(snapshot, entry) ((void)(entry), FALSE)
#define Thread32First(snapshot, entry) ((void)(entry), FALSE)
#define Thread32Next(snapshot, entry) ((void)(entry), FALSE)
#define Module32First(snapshot, entry) ((void)(entry), FALSE)
#define Module32Next(snapshot, entry) ((void)(entry), FALSE)
#define Module32FirstW(snapshot, entry) ((void)(entry), FALSE)
#define Module32NextW(snapshot, entry) ((void)(entry), FALSE)
#endif
