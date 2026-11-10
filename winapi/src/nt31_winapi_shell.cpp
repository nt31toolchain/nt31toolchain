/* Shell functions for ported programs that Windows NT 3.x does not have:
   the special folder paths (include/shlobj.h) and the path functions of
   shlwapi.dll (include/shlwapi.h). A C++ file: it calls an OLE interface,
   and the OLE headers of this port have the interfaces for C++ only. */
#include <shlobj.h>
#include "nt31_winapi_lookup.h"
#include <shlwapi.h>
#include <wchar.h>

/* A directory for the data of the user where the system has no shell
   folder for it: the home directory (HOMEDRIVE and HOMEPATH), or the
   Windows directory. */
static BOOL home_directory(LPWSTR path) {
    WCHAR drive[8], directory[MAX_PATH];
    DWORD driveLength = GetEnvironmentVariableW(L"HOMEDRIVE", drive, 8);
    DWORD length = GetEnvironmentVariableW(L"HOMEPATH", directory, MAX_PATH);
    if (driveLength > 0 && driveLength < 8 && length > 0 && length + driveLength < MAX_PATH) {
        wcscpy(path, drive);
        wcscat(path, directory);
        length = (DWORD)wcslen(path);
        if (length > 3 && path[length - 1] == L'\\')
            path[length - 1] = 0;
        if (GetFileAttributesW(path) != 0xFFFFFFFF)
            return TRUE;
    }
    length = GetWindowsDirectoryW(path, MAX_PATH);
    return length > 0 && length < MAX_PATH;
}

BOOL WINAPI nt31_SHGetSpecialFolderPathW(HWND owner, LPWSTR path, int folder, BOOL create) {
    LPITEMIDLIST list = NULL;
    LPMALLOC allocator = NULL;
    BOOL found = FALSE;
    DWORD length;

    path[0] = 0;
    /* The shell of the system, if it knows the folder. */
    if (SUCCEEDED(SHGetSpecialFolderLocation(owner, folder, &list)) && list != NULL) {
        found = SHGetPathFromIDListW(list, path) && path[0] != 0;
        if (SUCCEEDED(SHGetMalloc(&allocator)) && allocator != NULL) {
            allocator->Free(list);
            allocator->Release();
        }
    }
    if (!found) {
        switch (folder) {
        case CSIDL_WINDOWS:
        case CSIDL_FONTS:
            length = GetWindowsDirectoryW(path, MAX_PATH);
            found = length > 0 && length < MAX_PATH - 8;
            if (found && folder == CSIDL_FONTS)
                wcscat(path, L"\\Fonts");
            if (found && folder == CSIDL_FONTS && GetFileAttributesW(path) == 0xFFFFFFFF)
                /* Windows NT 3.x has its fonts in the system directory. */
                found = GetSystemDirectoryW(path, MAX_PATH) != 0;
            break;
        case CSIDL_SYSTEM:
            length = GetSystemDirectoryW(path, MAX_PATH);
            found = length > 0 && length < MAX_PATH;
            break;
        case CSIDL_APPDATA:
        case CSIDL_LOCAL_APPDATA:
        case CSIDL_COMMON_APPDATA:
        case CSIDL_PROFILE:
        case CSIDL_PERSONAL:
        case CSIDL_DESKTOPDIRECTORY:
        case CSIDL_DESKTOP:
        case CSIDL_MYPICTURES:
        case CSIDL_MYMUSIC:
        case CSIDL_MYVIDEO:
            found = home_directory(path);
            break;
        default:
            break;
        }
    }
    if (!found) {
        path[0] = 0;
        SetLastError(ERROR_PATH_NOT_FOUND);
        return FALSE;
    }
    if (create && GetFileAttributesW(path) == 0xFFFFFFFF)
        CreateDirectoryW(path, NULL);
    return TRUE;
}

BOOL WINAPI nt31_SHGetSpecialFolderPathA(HWND owner, LPSTR path, int folder, BOOL create) {
    WCHAR wide[MAX_PATH];
    path[0] = 0;
    if (!nt31_SHGetSpecialFolderPathW(owner, wide, folder, create))
        return FALSE;
    return WideCharToMultiByte(CP_ACP, 0, wide, -1, path, MAX_PATH, NULL, NULL) != 0;
}

/* SHGetFolderPath of Windows 2000: the folder of the calling user only
   (no token), the current path only (no default path). */
HRESULT WINAPI nt31_folder_path_w(HWND owner, int folder, HANDLE token, DWORD flags, LPWSTR path) {
    if (path == NULL || token != NULL || flags != 0)
        return E_INVALIDARG;
    return nt31_SHGetSpecialFolderPathW(owner, path, folder & ~CSIDL_FLAG_MASK, (folder & CSIDL_FLAG_CREATE) != 0)
               ? S_OK
               : E_FAIL;
}

HRESULT WINAPI nt31_folder_path_a(HWND owner, int folder, HANDLE token, DWORD flags, LPSTR path) {
    if (path == NULL || token != NULL || flags != 0)
        return E_INVALIDARG;
    return nt31_SHGetSpecialFolderPathA(owner, path, folder & ~CSIDL_FLAG_MASK, (folder & CSIDL_FLAG_CREATE) != 0)
               ? S_OK
               : E_FAIL;
}

static int is_separator(WCHAR c) { return c == L'\\' || c == L'/'; }

/* The length of the root of a path: "C:\", "\\server\share", "\". */
static size_t root_length(LPCWSTR path) {
    size_t n;
    if (path[0] != 0 && path[1] == L':')
        return is_separator(path[2]) ? 3 : 2;
    if (is_separator(path[0]) && is_separator(path[1])) {
        int parts = 0;
        for (n = 2; path[n] != 0; ++n)
            if (is_separator(path[n]) && ++parts == 2)
                break;
        return n;
    }
    return is_separator(path[0]) ? 1 : 0;
}

LPWSTR WINAPI nt31_PathFindFileNameW(LPCWSTR path) {
    LPCWSTR name = path;
    for (; *path != 0; ++path)
        if ((is_separator(*path) || *path == L':') && path[1] != 0 && !is_separator(path[1]))
            name = path + 1;
    return (LPWSTR)name;
}

LPWSTR WINAPI nt31_PathFindExtensionW(LPCWSTR path) {
    LPCWSTR dot = NULL;
    for (; *path != 0; ++path) {
        if (*path == L'.')
            dot = path;
        else if (is_separator(*path) || *path == L' ')
            dot = NULL;
    }
    return (LPWSTR)(dot != NULL ? dot : path);
}

BOOL WINAPI nt31_PathRemoveFileSpecW(LPWSTR path) {
    size_t root = root_length(path), end = wcslen(path), cut = end;
    while (cut > root && !is_separator(path[cut - 1]))
        --cut;
    /* The separator before the name goes too, but not the one of the root. */
    while (cut > root && is_separator(path[cut - 1]))
        --cut;
    if (cut == end)
        return FALSE;
    path[cut] = 0;
    return TRUE;
}

BOOL WINAPI nt31_PathIsUNCW(LPCWSTR path) { return is_separator(path[0]) && is_separator(path[1]); }

BOOL WINAPI nt31_PathIsUNCServerShareW(LPCWSTR path) {
    int parts = 0;
    if (!nt31_PathIsUNCW(path))
        return FALSE;
    for (path += 2; *path != 0; ++path)
        if (is_separator(*path))
            ++parts;
    return parts == 1;
}

BOOL WINAPI nt31_PathIsRelativeW(LPCWSTR path) { return root_length(path) == 0 || (path[1] == L':' && !is_separator(path[2])); }

BOOL WINAPI nt31_PathFileExistsW(LPCWSTR path) { return GetFileAttributesW(path) != 0xFFFFFFFF; }

int WINAPI nt31_PathGetDriveNumberW(LPCWSTR path) {
    WCHAR c = path[0];
    if (path[1] != L':')
        return -1;
    if (c >= L'a' && c <= L'z')
        return c - L'a';
    if (c >= L'A' && c <= L'Z')
        return c - L'A';
    return -1;
}

BOOL WINAPI nt31_PathStripToRootW(LPWSTR path) {
    size_t root = root_length(path);
    if (root == 0)
        return FALSE;
    path[root] = 0;
    return TRUE;
}

/* Removes "." and ".." elements. The result is not longer than the path. */
BOOL WINAPI nt31_PathCanonicalizeW(LPWSTR result, LPCWSTR path) {
    size_t root = root_length(path), out, in = root;
    memcpy(result, path, root * sizeof(WCHAR));
    out = root;
    while (path[in] != 0) {
        size_t start = in, length;
        while (path[in] != 0 && !is_separator(path[in]))
            ++in;
        length = in - start;
        if (length == 1 && path[start] == L'.') {
            /* Nothing. */
        } else if (length == 2 && path[start] == L'.' && path[start + 1] == L'.') {
            while (out > root && !is_separator(result[out - 1]))
                --out;
            if (out > root)
                --out;
        } else if (length > 0) {
            if (out > root || (root > 0 && !is_separator(result[root - 1]) && result[root - 1] != L':'))
                result[out++] = L'\\';
            memcpy(result + out, path + start, length * sizeof(WCHAR));
            out += length;
        }
        while (is_separator(path[in]))
            ++in;
    }
    if (out == 0)
        result[out++] = L'\\';
    result[out] = 0;
    return TRUE;
}

LPWSTR WINAPI nt31_PathCombineW(LPWSTR result, LPCWSTR directory, LPCWSTR file) {
    WCHAR joined[MAX_PATH * 2];
    size_t length;
    if (directory == NULL && file == NULL) {
        result[0] = 0;
        return NULL;
    }
    if (file == NULL || file[0] == 0) {
        wcsncpy(joined, directory, MAX_PATH);
        joined[MAX_PATH - 1] = 0;
    } else if (directory == NULL || directory[0] == 0 || root_length(file) > 1) {
        wcsncpy(joined, file, MAX_PATH);
        joined[MAX_PATH - 1] = 0;
    } else {
        length = wcslen(directory);
        if (length + wcslen(file) + 2 > MAX_PATH) {
            result[0] = 0;
            return NULL;
        }
        wcscpy(joined, directory);
        if (!is_separator(joined[length - 1]))
            joined[length++] = L'\\';
        while (is_separator(*file))
            ++file;
        wcscpy(joined + length, file);
    }
    nt31_PathCanonicalizeW(result, joined);
    return result;
}

BOOL WINAPI nt31_PathAppendW(LPWSTR path, LPCWSTR more) {
    WCHAR result[MAX_PATH];
    while (is_separator(*more))
        ++more;
    if (nt31_PathCombineW(result, path, more) == NULL)
        return FALSE;
    wcscpy(path, result);
    return TRUE;
}

int WINAPI nt31_PathCommonPrefixW(LPCWSTR first, LPCWSTR second, LPWSTR prefix) {
    int n = 0, common = 0;
    for (;; ++n) {
        WCHAR a = first[n], b = second[n];
        int endA = a == 0 || is_separator(a), endB = b == 0 || is_separator(b);
        if (endA && endB) {
            common = n;
            if (a == 0 || b == 0)
                break;
        } else if (endA || endB || towlower(a) != towlower(b)) {
            break;
        }
    }
    /* "C:" alone is not a prefix; "C:\" is. */
    if (common == 2 && first[1] == L':')
        common = is_separator(first[2]) && is_separator(second[2]) ? 3 : 0;
    if (prefix != NULL) {
        memcpy(prefix, first, common * sizeof(WCHAR));
        prefix[common] = 0;
    }
    return common;
}

void WINAPI nt31_PathUnquoteSpacesW(LPWSTR path) {
    size_t length = wcslen(path);
    if (length >= 2 && path[0] == L'"' && path[length - 1] == L'"') {
        memmove(path, path + 1, (length - 2) * sizeof(WCHAR));
        path[length - 2] = 0;
    }
}

void WINAPI nt31_PathQuoteSpacesW(LPWSTR path) {
    size_t length = wcslen(path);
    if (wcschr(path, L' ') != NULL && length + 2 < MAX_PATH) {
        memmove(path + 1, path, length * sizeof(WCHAR));
        path[0] = L'"';
        path[length + 1] = L'"';
        path[length + 2] = 0;
    }
}

LPWSTR WINAPI nt31_StrStrIW(LPCWSTR text, LPCWSTR part) {
    size_t length = wcslen(part), n;
    for (; *text != 0; ++text) {
        for (n = 0; n < length && towlower(text[n]) == towlower(part[n]); ++n) {
        }
        if (n == length)
            return (LPWSTR)text;
    }
    return NULL;
}

extern "C" HRESULT WINAPI nt31_CoCreateGuid(GUID *guid) {
    typedef HRESULT(WINAPI *function_type)(GUID *);
    function_type function = reinterpret_cast<function_type>(nt31_winapi_lookup("ole32.dll", "CoCreateGuid", 0));
    unsigned char *bytes = reinterpret_cast<unsigned char *>(guid);
    if (function != NULL && SUCCEEDED(function(guid)))
        return S_OK;
    nt31_RtlGenRandom(guid, sizeof(*guid));
    /* Version 4, variant 1. */
    guid->Data3 = static_cast<unsigned short>((guid->Data3 & 0x0FFF) | 0x4000);
    bytes[8] = static_cast<unsigned char>((bytes[8] & 0x3F) | 0x80);
    return S_OK;
}

/* Makes the directory and the missing directories above it. */
extern "C" int WINAPI nt31_SHCreateDirectoryExW(HWND, LPCWSTR path, const SECURITY_ATTRIBUTES *security) {
    WCHAR partial[MAX_PATH];
    size_t length = wcslen(path), i;
    if (length == 0 || length >= MAX_PATH)
        return ERROR_BAD_PATHNAME;
    if (CreateDirectoryW(path, const_cast<SECURITY_ATTRIBUTES *>(security)))
        return ERROR_SUCCESS;
    if (GetLastError() == ERROR_ALREADY_EXISTS)
        return ERROR_ALREADY_EXISTS;
    for (i = root_length(path); i <= length; ++i) {
        if (i < length && !is_separator(path[i]))
            continue;
        if (i == 0)
            continue;
        memcpy(partial, path, i * sizeof(WCHAR));
        partial[i] = 0;
        if (!CreateDirectoryW(partial, const_cast<SECURITY_ATTRIBUTES *>(security)) &&
            GetLastError() != ERROR_ALREADY_EXISTS)
            return static_cast<int>(GetLastError());
    }
    return ERROR_SUCCESS;
}

extern "C" int WINAPI nt31_SHCreateDirectory(HWND owner, LPCWSTR path) {
    return nt31_SHCreateDirectoryExW(owner, path, NULL);
}

extern "C" void WINAPI nt31_PathStripPathW(LPWSTR path) {
    LPWSTR name = nt31_PathFindFileNameW(path);
    if (name != path)
        memmove(path, name, (wcslen(name) + 1) * sizeof(WCHAR));
}

/* Deletes a registry key with its subkeys: RegDeleteKey of Windows NT
   does not delete a key that has subkeys. */
extern "C" LONG WINAPI nt31_SHDeleteKeyW(HKEY key, LPCWSTR subkey) {
    HKEY opened;
    WCHAR name[256];
    LONG result = RegOpenKeyExW(key, subkey, 0, KEY_READ | KEY_WRITE, &opened);
    if (result != ERROR_SUCCESS)
        return result;
    while (RegEnumKeyW(opened, 0, name, 256) == ERROR_SUCCESS) {
        result = nt31_SHDeleteKeyW(opened, name);
        if (result != ERROR_SUCCESS)
            break;
    }
    RegCloseKey(opened);
    if (result != ERROR_SUCCESS && result != ERROR_NO_MORE_ITEMS)
        return result;
    return RegDeleteKeyW(key, subkey);
}
