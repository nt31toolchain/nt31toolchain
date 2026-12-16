/* NSIS plug-in: a second name for a file in its directory.

   Link::Make "<directory>" "<file>" "<name>"
     Makes <directory>\<name> for <directory>\<file>: a symbolic link
     (Windows Vista and later, with the right for it or in the Developer
     Mode of Windows 10), else a hard link (NTFS), else a copy. A file with
     that name is replaced. Result on the stack: "symbolic", "hard" or
     "copy", or "error <code>". */
#include <windows.h>
#include <nsis/pluginapi.h>

#ifdef UNICODE
#define create_symbolic_link CreateSymbolicLinkW
#define create_hard_link CreateHardLinkW
#else
#define create_symbolic_link CreateSymbolicLinkA
#define create_hard_link CreateHardLinkA
#endif

static const TCHAR *make(const TCHAR *directory, const TCHAR *file, const TCHAR *name)
{
    static TCHAR result[32];
    TCHAR target[MAX_PATH], link[MAX_PATH];

    if (lstrlen(directory) + lstrlen(file) + 2 > MAX_PATH || lstrlen(directory) + lstrlen(name) + 2 > MAX_PATH)
        return _T("error 206");
    wsprintf(target, _T("%s\\%s"), directory, file);
    wsprintf(link, _T("%s\\%s"), directory, name);
    DeleteFile(link);
    /* A relative target: the link stays valid when the directory moves.
       Windows 10 before version 1703 does not know the flag. Wine reports
       success and makes no link: the name must exist afterwards. */
    if ((create_symbolic_link(link, file, SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE) ||
         (GetLastError() == ERROR_INVALID_PARAMETER && create_symbolic_link(link, file, 0))) &&
        GetFileAttributes(link) != INVALID_FILE_ATTRIBUTES)
        return _T("symbolic");
    if (create_hard_link(link, target, NULL))
        return _T("hard");
    if (CopyFile(target, link, FALSE))
        return _T("copy");
    wsprintf(result, _T("error %lu"), GetLastError());
    return result;
}

void __declspec(dllexport) Make(HWND parent, int string_size, TCHAR *variables, stack_t **stacktop,
                                extra_parameters *extra)
{
    static TCHAR directory[MAX_PATH], file[MAX_PATH], name[MAX_PATH];

    EXDLL_INIT();
    if (popstringn(directory, MAX_PATH) != 0 || popstringn(file, MAX_PATH) != 0 ||
        popstringn(name, MAX_PATH) != 0) {
        pushstring(_T("error: three arguments"));
        return;
    }
    pushstring(make(directory, file, name));
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    return TRUE;
}
