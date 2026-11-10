/*
 * Implementations for the port header nt31_python.h: what only CPython
 * needs on Windows NT 3.x (its application data directories). The
 * functions of later Windows versions and C runtimes are in the run-time
 * library and in winapi/ of the toolchain.
 */

#include "nt31_python.h"

/*
 * SHGetFolderPathW for ctypes: Windows NT 3.x has no application data
 * directories, and pip keeps its configuration and caches in them. The ones
 * of the user are below %HOMEDRIVE%%HOMEPATH% (set at logon from the user
 * account); the one for all users is below python.exe.
 */
static LONG WINAPI python_folder_path(HWND owner, int folder, HANDLE token,
                                         DWORD flags, LPWSTR path)
{
    const WCHAR *name;
    WCHAR *separator;
    DWORD drive, length;

    switch (folder & 0xFF) {
    case 5: name = L"Documents"; break;         /* CSIDL_PERSONAL */
    case 26: name = L"AppData"; break;          /* CSIDL_APPDATA */
    case 28: name = L"LocalAppData"; break;     /* CSIDL_LOCAL_APPDATA */
    case 35: name = L"CommonAppData"; break;    /* CSIDL_COMMON_APPDATA */
    default: return (LONG)0x80070057L;          /* E_INVALIDARG */
    }

    drive = GetEnvironmentVariableW(L"HOMEDRIVE", path, 8);
    length = drive > 0 && drive < 8
        ? GetEnvironmentVariableW(L"HOMEPATH", path + drive, MAX_PATH - 40)
        : 0;
    if ((folder & 0xFF) == 35 || length == 0 || length >= MAX_PATH - 40) {
        if (GetModuleFileNameW(NULL, path, MAX_PATH - 32) == 0)
            return (LONG)0x80004005L;           /* E_FAIL */
        separator = wcsrchr(path, L'\\');
        if (separator == NULL)
            return (LONG)0x80004005L;
        if ((folder & 0xFF) == 35) {
            *separator = 0;
        } else {
            wcscpy(separator, L"\\User");
            CreateDirectoryW(path, NULL);
        }
    }
    length = (DWORD)wcslen(path);
    if (length > 0 && path[length - 1] != L'\\')
        wcscat(path, L"\\");
    wcscat(path, name);
    CreateDirectoryW(path, NULL);
    return 0;
}

/*
 * GetProcAddress for ctypes: the functions of later Windows versions that
 * the Windows API layer has (its tables), and the directories above.
 */
FARPROC WINAPI nt31_python_GetProcAddress(HMODULE module, LPCSTR name)
{
    if ((ULONG_PTR)name > 0xFFFF && strcmp(name, "SHGetFolderPathW") == 0
        && module == GetModuleHandleA("shell32.dll"))
        return (FARPROC)python_folder_path;
    return nt31_winapi_GetProcAddress(module, name);
}
