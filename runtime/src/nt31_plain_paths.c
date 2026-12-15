/* Paths with the prefix \\?\ on Windows NT 3.1, which takes them for network
   paths (ERROR_BAD_NETPATH). Before the C++ initializers, each module
   redirects the path functions of its import table to the functions below,
   which take the prefix off. */
#include "nt31_runtime.h"

#include <windows.h>

extern IMAGE_DOS_HEADER __ImageBase;

#define PREFIX_LENGTH 4

/* The path without the prefix: \\?\X:\... gives X:\..., \\?\UNC\server\...
   gives \\server\... (in the buffer of MAX_PATH characters). Other paths
   stay. The narrow functions of the C runtime get such a path too
   (nt31_wide.c). */
LPCWSTR __nt31_plain_path(LPCWSTR path, WCHAR *buffer) {
    if (path == NULL || path[0] != L'\\' || path[1] != L'\\' || path[2] != L'?' || path[3] != L'\\')
        return path;
    if ((path[4] == L'U' || path[4] == L'u') && (path[5] == L'N' || path[5] == L'n') &&
        (path[6] == L'C' || path[6] == L'c') && path[7] == L'\\') {
        if (lstrlenW(path + 6) >= MAX_PATH)
            return path;
        lstrcpyW(buffer, path + 6);
        buffer[0] = L'\\';
        return buffer;
    }
    return path + PREFIX_LENGTH;
}

static LPCSTR plain_a(LPCSTR path, CHAR *buffer) {
    if (path == NULL || path[0] != '\\' || path[1] != '\\' || path[2] != '?' || path[3] != '\\')
        return path;
    if ((path[4] == 'U' || path[4] == 'u') && (path[5] == 'N' || path[5] == 'n') &&
        (path[6] == 'C' || path[6] == 'c') && path[7] == '\\') {
        if (lstrlenA(path + 6) >= MAX_PATH)
            return path;
        lstrcpyA(buffer, path + 6);
        buffer[0] = '\\';
        return buffer;
    }
    return path + PREFIX_LENGTH;
}

static HANDLE(WINAPI *system_CreateFileW)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
static HANDLE(WINAPI *system_CreateFileA)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
static DWORD(WINAPI *system_GetFileAttributesW)(LPCWSTR);
static DWORD(WINAPI *system_GetFileAttributesA)(LPCSTR);
static BOOL(WINAPI *system_SetFileAttributesW)(LPCWSTR, DWORD);
static BOOL(WINAPI *system_SetFileAttributesA)(LPCSTR, DWORD);
static HANDLE(WINAPI *system_FindFirstFileW)(LPCWSTR, LPWIN32_FIND_DATAW);
static HANDLE(WINAPI *system_FindFirstFileA)(LPCSTR, LPWIN32_FIND_DATAA);
static BOOL(WINAPI *system_CreateDirectoryW)(LPCWSTR, LPSECURITY_ATTRIBUTES);
static BOOL(WINAPI *system_CreateDirectoryA)(LPCSTR, LPSECURITY_ATTRIBUTES);
static BOOL(WINAPI *system_RemoveDirectoryW)(LPCWSTR);
static BOOL(WINAPI *system_RemoveDirectoryA)(LPCSTR);
static BOOL(WINAPI *system_DeleteFileW)(LPCWSTR);
static BOOL(WINAPI *system_DeleteFileA)(LPCSTR);
static BOOL(WINAPI *system_MoveFileExW)(LPCWSTR, LPCWSTR, DWORD);
static BOOL(WINAPI *system_MoveFileExA)(LPCSTR, LPCSTR, DWORD);
static BOOL(WINAPI *system_MoveFileW)(LPCWSTR, LPCWSTR);
static BOOL(WINAPI *system_MoveFileA)(LPCSTR, LPCSTR);
static BOOL(WINAPI *system_CopyFileW)(LPCWSTR, LPCWSTR, BOOL);
static BOOL(WINAPI *system_CopyFileA)(LPCSTR, LPCSTR, BOOL);
static DWORD(WINAPI *system_GetFullPathNameW)(LPCWSTR, DWORD, LPWSTR, LPWSTR *);
static DWORD(WINAPI *system_GetFullPathNameA)(LPCSTR, DWORD, LPSTR, LPSTR *);
static BOOL(WINAPI *system_SetCurrentDirectoryW)(LPCWSTR);
static BOOL(WINAPI *system_SetCurrentDirectoryA)(LPCSTR);

static HANDLE WINAPI nt31_plain_CreateFileW(LPCWSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security,
                                     DWORD disposition, DWORD flags, HANDLE model) {
    WCHAR buffer[MAX_PATH];
    return system_CreateFileW(__nt31_plain_path(name, buffer), access, share, security, disposition, flags, model);
}

static HANDLE WINAPI nt31_plain_CreateFileA(LPCSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security,
                                     DWORD disposition, DWORD flags, HANDLE model) {
    CHAR buffer[MAX_PATH];
    return system_CreateFileA(plain_a(name, buffer), access, share, security, disposition, flags, model);
}

static DWORD WINAPI nt31_plain_GetFileAttributesW(LPCWSTR name) {
    WCHAR buffer[MAX_PATH];
    return system_GetFileAttributesW(__nt31_plain_path(name, buffer));
}

static DWORD WINAPI nt31_plain_GetFileAttributesA(LPCSTR name) {
    CHAR buffer[MAX_PATH];
    return system_GetFileAttributesA(plain_a(name, buffer));
}

static BOOL WINAPI nt31_plain_SetFileAttributesW(LPCWSTR name, DWORD attributes) {
    WCHAR buffer[MAX_PATH];
    return system_SetFileAttributesW(__nt31_plain_path(name, buffer), attributes);
}

static BOOL WINAPI nt31_plain_SetFileAttributesA(LPCSTR name, DWORD attributes) {
    CHAR buffer[MAX_PATH];
    return system_SetFileAttributesA(plain_a(name, buffer), attributes);
}

static HANDLE WINAPI nt31_plain_FindFirstFileW(LPCWSTR name, LPWIN32_FIND_DATAW data) {
    WCHAR buffer[MAX_PATH];
    return system_FindFirstFileW(__nt31_plain_path(name, buffer), data);
}

static HANDLE WINAPI nt31_plain_FindFirstFileA(LPCSTR name, LPWIN32_FIND_DATAA data) {
    CHAR buffer[MAX_PATH];
    return system_FindFirstFileA(plain_a(name, buffer), data);
}

static BOOL WINAPI nt31_plain_CreateDirectoryW(LPCWSTR name, LPSECURITY_ATTRIBUTES security) {
    WCHAR buffer[MAX_PATH];
    return system_CreateDirectoryW(__nt31_plain_path(name, buffer), security);
}

static BOOL WINAPI nt31_plain_CreateDirectoryA(LPCSTR name, LPSECURITY_ATTRIBUTES security) {
    CHAR buffer[MAX_PATH];
    return system_CreateDirectoryA(plain_a(name, buffer), security);
}

static BOOL WINAPI nt31_plain_RemoveDirectoryW(LPCWSTR name) {
    WCHAR buffer[MAX_PATH];
    return system_RemoveDirectoryW(__nt31_plain_path(name, buffer));
}

static BOOL WINAPI nt31_plain_RemoveDirectoryA(LPCSTR name) {
    CHAR buffer[MAX_PATH];
    return system_RemoveDirectoryA(plain_a(name, buffer));
}

static BOOL WINAPI nt31_plain_DeleteFileW(LPCWSTR name) {
    WCHAR buffer[MAX_PATH];
    return system_DeleteFileW(__nt31_plain_path(name, buffer));
}

static BOOL WINAPI nt31_plain_DeleteFileA(LPCSTR name) {
    CHAR buffer[MAX_PATH];
    return system_DeleteFileA(plain_a(name, buffer));
}

static BOOL WINAPI nt31_plain_MoveFileExW(LPCWSTR from, LPCWSTR to, DWORD flags) {
    WCHAR buffer[MAX_PATH], other[MAX_PATH];
    return system_MoveFileExW(__nt31_plain_path(from, buffer), __nt31_plain_path(to, other), flags);
}

static BOOL WINAPI nt31_plain_MoveFileExA(LPCSTR from, LPCSTR to, DWORD flags) {
    CHAR buffer[MAX_PATH], other[MAX_PATH];
    return system_MoveFileExA(plain_a(from, buffer), plain_a(to, other), flags);
}

static BOOL WINAPI nt31_plain_MoveFileW(LPCWSTR from, LPCWSTR to) {
    WCHAR buffer[MAX_PATH], other[MAX_PATH];
    return system_MoveFileW(__nt31_plain_path(from, buffer), __nt31_plain_path(to, other));
}

static BOOL WINAPI nt31_plain_MoveFileA(LPCSTR from, LPCSTR to) {
    CHAR buffer[MAX_PATH], other[MAX_PATH];
    return system_MoveFileA(plain_a(from, buffer), plain_a(to, other));
}

static BOOL WINAPI nt31_plain_CopyFileW(LPCWSTR from, LPCWSTR to, BOOL failIfExists) {
    WCHAR buffer[MAX_PATH], other[MAX_PATH];
    return system_CopyFileW(__nt31_plain_path(from, buffer), __nt31_plain_path(to, other), failIfExists);
}

static BOOL WINAPI nt31_plain_CopyFileA(LPCSTR from, LPCSTR to, BOOL failIfExists) {
    CHAR buffer[MAX_PATH], other[MAX_PATH];
    return system_CopyFileA(plain_a(from, buffer), plain_a(to, other), failIfExists);
}

static DWORD WINAPI nt31_plain_GetFullPathNameW(LPCWSTR name, DWORD size, LPWSTR result, LPWSTR *file) {
    WCHAR buffer[MAX_PATH];
    return system_GetFullPathNameW(__nt31_plain_path(name, buffer), size, result, file);
}

static DWORD WINAPI nt31_plain_GetFullPathNameA(LPCSTR name, DWORD size, LPSTR result, LPSTR *file) {
    CHAR buffer[MAX_PATH];
    return system_GetFullPathNameA(plain_a(name, buffer), size, result, file);
}

static BOOL WINAPI nt31_plain_SetCurrentDirectoryW(LPCWSTR name) {
    WCHAR buffer[MAX_PATH];
    return system_SetCurrentDirectoryW(__nt31_plain_path(name, buffer));
}

static BOOL WINAPI nt31_plain_SetCurrentDirectoryA(LPCSTR name) {
    CHAR buffer[MAX_PATH];
    return system_SetCurrentDirectoryA(plain_a(name, buffer));
}

struct redirect {
    const char *name;
    FARPROC *system;
    FARPROC wrapper;
};

#define REDIRECT(name) {#name, (FARPROC *)&system_##name, (FARPROC)nt31_plain_##name}
static const struct redirect redirects[] = {
    REDIRECT(CreateFileW),       REDIRECT(CreateFileA),       REDIRECT(GetFileAttributesW),
    REDIRECT(GetFileAttributesA), REDIRECT(SetFileAttributesW), REDIRECT(SetFileAttributesA),
    REDIRECT(FindFirstFileW),    REDIRECT(FindFirstFileA),    REDIRECT(CreateDirectoryW),
    REDIRECT(CreateDirectoryA),  REDIRECT(RemoveDirectoryW),  REDIRECT(RemoveDirectoryA),
    REDIRECT(DeleteFileW),       REDIRECT(DeleteFileA),       REDIRECT(MoveFileExW),
    REDIRECT(MoveFileExA),       REDIRECT(MoveFileW),         REDIRECT(MoveFileA),
    REDIRECT(CopyFileW),         REDIRECT(CopyFileA),         REDIRECT(GetFullPathNameW),
    REDIRECT(GetFullPathNameA),  REDIRECT(SetCurrentDirectoryW), REDIRECT(SetCurrentDirectoryA)};
#define REDIRECTS (sizeof(redirects) / sizeof(redirects[0]))

static void load_system_functions(void) {
    HMODULE kernel32 = GetModuleHandleA("kernel32.dll");
    unsigned i;
    for (i = 0; i < REDIRECTS; ++i)
        *redirects[i].system = GetProcAddress(kernel32, redirects[i].name);
}

static BOOL system_takes_prefix(void) {
    WCHAR path[MAX_PATH + PREFIX_LENGTH] = L"\\\\?\\";
    if (GetWindowsDirectoryW(path + PREFIX_LENGTH, MAX_PATH) == 0)
        return TRUE;
    return GetFileAttributesW(path) != 0xFFFFFFFF;
}

/* The entries of the import table of this module that hold a function of
   the list get its wrapper. */
static void redirect_imports(void) {
    struct import_descriptor {
        DWORD lookup, time, forwarder, name, first_thunk;
    } *import;
    BYTE *module = (BYTE *)&__ImageBase;
    PIMAGE_NT_HEADERS headers = (PIMAGE_NT_HEADERS)(module + __ImageBase.e_lfanew);
    PIMAGE_DATA_DIRECTORY directory = &headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    FARPROC *entry;
    DWORD protection;
    unsigned i;

    if (directory->VirtualAddress == 0)
        return;
    for (import = (struct import_descriptor *)(module + directory->VirtualAddress); import->name != 0; ++import) {
        for (entry = (FARPROC *)(module + import->first_thunk); *entry != NULL; ++entry) {
            for (i = 0; i < REDIRECTS; ++i) {
                if (*entry == *redirects[i].system && VirtualProtect(entry, sizeof(*entry), PAGE_READWRITE, &protection)) {
                    *entry = redirects[i].wrapper;
                    VirtualProtect(entry, sizeof(*entry), protection, &protection);
                }
            }
        }
    }
}

static void plain_paths(void) {
    if (system_takes_prefix())
        return;
    load_system_functions();
    redirect_imports();
}

/* For tests: the redirection also on a system that takes the prefix. */
void __nt31_plain_paths_always(void) {
    load_system_functions();
    redirect_imports();
}

#pragma section(".CRT$XCU", read)
__declspec(allocate(".CRT$XCU")) void(__cdecl *__nt31_plain_paths)(void) = plain_paths;
