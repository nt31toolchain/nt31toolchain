/*
 * Implementations for the port header nt31_python.h: what only CPython
 * needs on Windows NT 3.x (its application data directories). The
 * functions of later Windows versions and C runtimes are in the run-time
 * library and in winapi/ of the toolchain.
 *
 */

#include "nt31_python.h"

#undef GetProcAddress

/* --- processes --- */

#undef CreateProcessW

static int is_console(HANDLE handle)
{
    DWORD mode;

    return GetConsoleMode(handle, &mode) != 0;
}

/*
 * Later Windows versions give the standard handles of the parent to a new
 * process also when it inherits no handles; Windows NT 3.x gives it only
 * the handle values, which are then not valid there (console handles are
 * the exception). So for a parent with redirected streams: inheritable
 * copies of the three handles, and inheritance on. CPython makes its own
 * handles not inheritable, so no other handle goes to the new process.
 */
BOOL WINAPI nt31_python_CreateProcessW(LPCWSTR application, LPWSTR commandLine,
                                       LPSECURITY_ATTRIBUTES processSecurity,
                                       LPSECURITY_ATTRIBUTES threadSecurity,
                                       BOOL inheritHandles, DWORD flags,
                                       LPVOID environment, LPCWSTR directory,
                                       LPSTARTUPINFOW startup,
                                       LPPROCESS_INFORMATION information)
{
    static const DWORD standard[3] = {
        STD_INPUT_HANDLE, STD_OUTPUT_HANDLE, STD_ERROR_HANDLE
    };
    STARTUPINFOW plain = *startup;
    HANDLE copies[3] = { NULL, NULL, NULL };
    BOOL result;
    int i;

    plain.cb = sizeof(plain);

    if (!inheritHandles && !(plain.dwFlags & STARTF_USESTDHANDLES)
        && !(flags & (DETACHED_PROCESS | CREATE_NEW_CONSOLE))) {
        HANDLE handles[3];
        int redirected = 0;

        for (i = 0; i < 3; i++) {
            handles[i] = GetStdHandle(standard[i]);
            if (handles[i] != NULL && handles[i] != INVALID_HANDLE_VALUE
                && !is_console(handles[i]))
                redirected = 1;
        }
        if (redirected) {
            for (i = 0; i < 3; i++) {
                if (handles[i] == NULL || handles[i] == INVALID_HANDLE_VALUE
                    || is_console(handles[i]))
                    continue;
                if (DuplicateHandle(GetCurrentProcess(), handles[i],
                                    GetCurrentProcess(), &copies[i], 0, TRUE,
                                    DUPLICATE_SAME_ACCESS))
                    handles[i] = copies[i];
            }
            plain.hStdInput = handles[0];
            plain.hStdOutput = handles[1];
            plain.hStdError = handles[2];
            plain.dwFlags |= STARTF_USESTDHANDLES;
            inheritHandles = TRUE;
        }
    }
    result = nt31_CreateProcessW(application, commandLine, processSecurity,
                            threadSecurity, inheritHandles, flags, environment,
                            directory, &plain, information);
    for (i = 0; i < 3; i++)
        if (copies[i] != NULL)
            CloseHandle(copies[i]);
    return result;
}

/* --- functions of later Windows versions for ctypes callers --- */

/*
 * The application data directories of later Windows versions; Windows NT
 * 3.x has none, and the Windows API layer gives the home directory for
 * each of them. pip and other packages keep configuration and caches
 * there, so this port gives each one its own directory, for callers by
 * name (ctypes). The directories of the user are below the home directory,
 * %HOMEDRIVE%%HOMEPATH%, which the logon process sets from the user
 * account (the home directory of NetUserGetInfo, or the default of the
 * system). The directory for all users is below the directory of
 * python.exe: it holds the configuration of this installation.
 */
static LONG WINAPI shim_SHGetFolderPathW(HWND owner, int folder, HANDLE token,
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

static const struct {
    const char *name;
    FARPROC function;
} shims[] = {
    { "SHGetFolderPathW", (FARPROC)shim_SHGetFolderPathW },
};

FARPROC WINAPI nt31_GetProcAddress(HMODULE module, LPCSTR name)
{
    FARPROC function = GetProcAddress(module, name);
    size_t i;

    /* A name, not an ordinal, that the system does not have. */
    if (function != NULL || (ULONG_PTR)name <= 0xFFFF)
        return function;
    for (i = 0; i < sizeof(shims) / sizeof(shims[0]); i++)
        if (strcmp(name, shims[i].name) == 0)
            return shims[i].function;
    return NULL;
}
