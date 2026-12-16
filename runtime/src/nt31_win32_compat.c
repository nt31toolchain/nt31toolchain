/* File API of later Windows versions on Windows NT 3.x; see the
   declarations in the winbase.h and nt31_runtime.h of this directory.

   By-handle queries use the native NT calls of ntdll.dll. The SDK has no
   import library for ntdll.dll, so the functions are looked up at run time. */

#include "nt31_runtime.h"

#include <windows.h>

#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

typedef LONG NTSTATUS;

typedef struct {
    NTSTATUS Status;
    ULONG Information;
} NT31IoStatusBlock;

typedef struct {
    USHORT Length;
    USHORT MaximumLength;
    WCHAR *Buffer;
} NT31UnicodeString;

enum {
    NT31FileBasicInformation = 4,
    NT31FileStandardInformation = 5,
    NT31FileRenameInformation = 10,
    NT31FileLinkInformation = 11,
    NT31FileDispositionInformation = 13,
    NT31ObjectNameInformation = 1
};

typedef NTSTATUS(WINAPI *NtFileInformationFn)(HANDLE, NT31IoStatusBlock *, void *, ULONG, int);
typedef NTSTATUS(WINAPI *NtQueryObjectFn)(HANDLE, int, void *, ULONG, ULONG *);
typedef ULONG(WINAPI *RtlNtStatusToDosErrorFn)(NTSTATUS);

static FARPROC ntdll_function(const char *name) {
    static HMODULE ntdll;
    if (!ntdll)
        ntdll = GetModuleHandleA("ntdll.dll");
    return ntdll ? GetProcAddress(ntdll, name) : NULL;
}

static BOOL fail(DWORD error) {
    SetLastError(error);
    return FALSE;
}

static BOOL check_status(NTSTATUS status) {
    RtlNtStatusToDosErrorFn convert;
    if (status >= 0)
        return TRUE;
    convert = (RtlNtStatusToDosErrorFn)ntdll_function("RtlNtStatusToDosError");
    return fail(convert ? convert(status) : ERROR_INVALID_FUNCTION);
}

static BOOL file_information(const char *function, HANDLE file, int infoClass, void *info, ULONG size) {
    NtFileInformationFn call = (NtFileInformationFn)ntdll_function(function);
    NT31IoStatusBlock io;
    if (!call)
        return fail(ERROR_CALL_NOT_IMPLEMENTED);
    return check_status(call(file, &io, info, size, infoClass));
}

BOOL WINAPI GetFileInformationByHandleEx(HANDLE file, FILE_INFO_BY_HANDLE_CLASS infoClass, LPVOID info, DWORD size) {
    switch (infoClass) {
    case FileBasicInfo:
        if (size < sizeof(FILE_BASIC_INFO))
            return fail(ERROR_BAD_LENGTH);
        return file_information("NtQueryInformationFile", file, NT31FileBasicInformation, info,
                                sizeof(FILE_BASIC_INFO));
    case FileStandardInfo:
        if (size < sizeof(FILE_STANDARD_INFO))
            return fail(ERROR_BAD_LENGTH);
        return file_information("NtQueryInformationFile", file, NT31FileStandardInformation, info,
                                sizeof(FILE_STANDARD_INFO));
    case FileAttributeTagInfo: {
        /* No reparse points on this system: the tag is always 0. */
        FILE_BASIC_INFO basic;
        FILE_ATTRIBUTE_TAG_INFO *tag = (FILE_ATTRIBUTE_TAG_INFO *)info;
        if (size < sizeof(FILE_ATTRIBUTE_TAG_INFO))
            return fail(ERROR_BAD_LENGTH);
        if (!file_information("NtQueryInformationFile", file, NT31FileBasicInformation, &basic, sizeof(basic)))
            return FALSE;
        tag->FileAttributes = basic.FileAttributes;
        tag->ReparseTag = 0;
        return TRUE;
    }
    default:
        return fail(ERROR_INVALID_PARAMETER);
    }
}

/* The native rename and link (infoClass) take a native path: \DosDevices\
   (the DOS device directory of every version) before the full path, or
   before UNC\ for a network path. A name relative to RootDirectory stays as
   it is. FILE_LINK_INFORMATION has the layout of FILE_RENAME_INFO. */
static BOOL set_file_name(HANDLE file, const FILE_RENAME_INFO *info, int infoClass) {
    const WCHAR *name = info->FileName;
    DWORD length = info->FileNameLength / sizeof(WCHAR);
    WCHAR given[MAX_PATH * 2], full[MAX_PATH * 2];
    const WCHAR *prefix = L"\\DosDevices\\";
    FILE_RENAME_INFO *native;
    DWORD fullLength, nativeLength, size;
    BOOL result;

    if (info->RootDirectory || (length >= 4 && wcsncmp(name, L"\\??\\", 4) == 0))
        return file_information("NtSetInformationFile", file, infoClass, (void *)info,
                                (ULONG)(offsetof(FILE_RENAME_INFO, FileName) + info->FileNameLength));
    if (length >= 4 && wcsncmp(name, L"\\\\?\\", 4) == 0) {
        name += 4;
        length -= 4;
    }
    if (length >= MAX_PATH * 2)
        return fail(ERROR_FILENAME_EXCED_RANGE);
    memcpy(given, name, length * sizeof(WCHAR));
    given[length] = 0;
    if (wcsncmp(given, L"UNC\\", 4) == 0) {
        fullLength = length;
        memcpy(full, given, (length + 1) * sizeof(WCHAR));
    } else {
        fullLength = GetFullPathNameW(given, MAX_PATH * 2, full, NULL);
        if (fullLength == 0 || fullLength >= MAX_PATH * 2)
            return fail(fullLength ? ERROR_FILENAME_EXCED_RANGE : GetLastError());
        if (full[0] == L'\\' && full[1] == L'\\') {
            prefix = L"\\DosDevices\\UNC";
            memmove(full, full + 1, fullLength * sizeof(WCHAR));
            --fullLength;
        }
    }
    nativeLength = (DWORD)wcslen(prefix) + fullLength;
    size = (DWORD)offsetof(FILE_RENAME_INFO, FileName) + nativeLength * sizeof(WCHAR);
    native = (FILE_RENAME_INFO *)HeapAlloc(GetProcessHeap(), 0, size + sizeof(WCHAR));
    if (!native)
        return fail(ERROR_NOT_ENOUGH_MEMORY);
    native->ReplaceIfExists = info->ReplaceIfExists;
    native->RootDirectory = NULL;
    native->FileNameLength = nativeLength * sizeof(WCHAR);
    wcscpy(native->FileName, prefix);
    memcpy(native->FileName + wcslen(prefix), full, fullLength * sizeof(WCHAR));
    result = file_information("NtSetInformationFile", file, infoClass, native, size);
    HeapFree(GetProcessHeap(), 0, native);
    return result;
}

BOOL WINAPI SetFileInformationByHandle(HANDLE file, FILE_INFO_BY_HANDLE_CLASS infoClass, LPVOID info, DWORD size) {
    switch (infoClass) {
    case FileRenameInfo:
        if (size < offsetof(FILE_RENAME_INFO, FileName) ||
            size < offsetof(FILE_RENAME_INFO, FileName) + ((FILE_RENAME_INFO *)info)->FileNameLength)
            return fail(ERROR_BAD_LENGTH);
        return set_file_name(file, (FILE_RENAME_INFO *)info, NT31FileRenameInformation);
    case FileBasicInfo:
        if (size < sizeof(FILE_BASIC_INFO))
            return fail(ERROR_BAD_LENGTH);
        return file_information("NtSetInformationFile", file, NT31FileBasicInformation, info,
                                sizeof(FILE_BASIC_INFO));
    case FileDispositionInfo:
        if (size < sizeof(FILE_DISPOSITION_INFO))
            return fail(ERROR_BAD_LENGTH);
        return file_information("NtSetInformationFile", file, NT31FileDispositionInformation, info,
                                sizeof(FILE_DISPOSITION_INFO));
    default:
        return fail(ERROR_INVALID_PARAMETER);
    }
}

/* The object manager gives the native name of the file, for example
   \Device\Harddisk0\Partition1\dir\file (the result for VOLUME_NAME_NT).
   The drive letter is the DOS device whose target is the start of that name. */
DWORD WINAPI GetFinalPathNameByHandleW(HANDLE file, LPWSTR path, DWORD size, DWORD flags) {
    struct {
        NT31UnicodeString Name;
        WCHAR Buffer[1024];
    } object;
    typedef DWORD(WINAPI * FinalPathFn)(HANDLE, LPWSTR, DWORD, DWORD);
    static FinalPathFn systemFunction;
    static int systemFunctionChecked;
    NtQueryObjectFn queryObject = (NtQueryObjectFn)ntdll_function("NtQueryObject");
    ULONG returned = 0;
    DWORD nameLength;
    DWORD drives;
    WCHAR drive[3];

    /* A later Windows version has the real function; use it. */
    if (!systemFunctionChecked) {
        HMODULE kernel32 = GetModuleHandleA("kernel32.dll");
        systemFunction = kernel32 ? (FinalPathFn)GetProcAddress(kernel32, "GetFinalPathNameByHandleW") : NULL;
        systemFunctionChecked = 1;
    }
    if (systemFunction)
        return systemFunction(file, path, size, flags);

    if (!queryObject) {
        SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
        return 0;
    }
    if (!check_status(queryObject(file, NT31ObjectNameInformation, &object, sizeof(object), &returned)))
        return 0;
    nameLength = object.Name.Length / sizeof(WCHAR);
    if (flags & VOLUME_NAME_NT) {
        if (nameLength + 1 > size)
            return nameLength + 1;
        memcpy(path, object.Name.Buffer, nameLength * sizeof(WCHAR));
        path[nameLength] = 0;
        return nameLength;
    }

    drives = GetLogicalDrives();
    drive[1] = L':';
    drive[2] = 0;
    for (drive[0] = L'A'; drive[0] <= L'Z'; ++drive[0]) {
        WCHAR target[512];
        DWORD targetLength;
        DWORD needed;
        if (!(drives & (1u << (drive[0] - L'A'))))
            continue;
        if (!QueryDosDeviceW(drive, target, sizeof(target) / sizeof(target[0])))
            continue;
        targetLength = (DWORD)lstrlenW(target);
        if (targetLength == 0 || targetLength > nameLength)
            continue;
        if (memcmp(target, object.Name.Buffer, targetLength * sizeof(WCHAR)) != 0)
            continue;
        if (nameLength > targetLength && object.Name.Buffer[targetLength] != L'\\')
            continue;
        /* "X:" + rest of the name, or "X:\" for the root directory. */
        needed = 2 + (nameLength - targetLength) + (nameLength == targetLength ? 1 : 0);
        if (needed + 1 > size)
            return needed + 1;
        path[0] = drive[0];
        path[1] = L':';
        memcpy(path + 2, object.Name.Buffer + targetLength, (nameLength - targetLength) * sizeof(WCHAR));
        if (nameLength == targetLength)
            path[2] = L'\\';
        path[needed] = 0;
        return needed;
    }
    SetLastError(ERROR_PATH_NOT_FOUND);
    return 0;
}

BOOL WINAPI SetFilePointerEx(HANDLE file, LARGE_INTEGER distance, PLARGE_INTEGER newPosition, DWORD method) {
    LONG high = distance.HighPart;
    DWORD low;
    SetLastError(NO_ERROR);
    low = SetFilePointer(file, (LONG)distance.LowPart, &high, method);
    if (low == 0xFFFFFFFF && GetLastError() != NO_ERROR)
        return FALSE;
    if (newPosition) {
        newPosition->LowPart = low;
        newPosition->HighPart = high;
    }
    return TRUE;
}

static void set_product(PULARGE_INTEGER result, DWORD clusters, DWORD bytesPerCluster) {
    unsigned long long value = (unsigned long long)clusters * bytesPerCluster;
    if (result) {
        result->LowPart = (DWORD)value;
        result->HighPart = (DWORD)(value >> 32);
    }
}

BOOL WINAPI GetDiskFreeSpaceExW(LPCWSTR directory, PULARGE_INTEGER freeToCaller, PULARGE_INTEGER total,
                                PULARGE_INTEGER totalFree) {
    WCHAR root[MAX_PATH];
    WCHAR *filePart;
    DWORD sectorsPerCluster, bytesPerSector, freeClusters, clusters;
    LPCWSTR rootArgument = NULL;
    /* GetDiskFreeSpaceW accepts only a root directory. */
    if (directory && GetFullPathNameW(directory, MAX_PATH, root, &filePart) >= 3 && root[1] == L':') {
        root[3] = 0;
        rootArgument = root;
    }
    if (!GetDiskFreeSpaceW(rootArgument, &sectorsPerCluster, &bytesPerSector, &freeClusters, &clusters))
        return FALSE;
    set_product(freeToCaller, freeClusters, sectorsPerCluster * bytesPerSector);
    set_product(total, clusters, sectorsPerCluster * bytesPerSector);
    set_product(totalFree, freeClusters, sectorsPerCluster * bytesPerSector);
    return TRUE;
}

BOOL WINAPI GetDiskFreeSpaceExA(LPCSTR directory, PULARGE_INTEGER freeToCaller, PULARGE_INTEGER total,
                                PULARGE_INTEGER totalFree) {
    WCHAR wide[MAX_PATH];
    if (directory && !MultiByteToWideChar(CP_ACP, 0, directory, -1, wide, MAX_PATH))
        return FALSE;
    return GetDiskFreeSpaceExW(directory ? wide : NULL, freeToCaller, total, totalFree);
}

static FARPROC kernel32_function_or_null(const char *name);

/* Windows Vista and later have symbolic links; earlier versions have none. */
BOOLEAN WINAPI CreateSymbolicLinkW(LPCWSTR link, LPCWSTR target, DWORD flags) {
    typedef BOOLEAN(WINAPI * function_type)(LPCWSTR, LPCWSTR, DWORD);
    function_type system = (function_type)kernel32_function_or_null("CreateSymbolicLinkW");
    return system ? system(link, target, flags) : (BOOLEAN)fail(ERROR_CALL_NOT_IMPLEMENTED);
}

BOOLEAN WINAPI CreateSymbolicLinkA(LPCSTR link, LPCSTR target, DWORD flags) {
    typedef BOOLEAN(WINAPI * function_type)(LPCSTR, LPCSTR, DWORD);
    function_type system = (function_type)kernel32_function_or_null("CreateSymbolicLinkA");
    return system ? system(link, target, flags) : (BOOLEAN)fail(ERROR_CALL_NOT_IMPLEMENTED);
}

/* Windows NT 3.x and 4.0 make a hard link (NTFS only) with the native call
   that CreateHardLinkW of Windows 2000 uses. */
BOOL WINAPI CreateHardLinkW(LPCWSTR link, LPCWSTR target, LPSECURITY_ATTRIBUTES security) {
    typedef BOOL(WINAPI * function_type)(LPCWSTR, LPCWSTR, LPSECURITY_ATTRIBUTES);
    function_type system = (function_type)kernel32_function_or_null("CreateHardLinkW");
    FILE_RENAME_INFO *info;
    DWORD length, size;
    HANDLE file;
    BOOL result;

    if (system)
        return system(link, target, security);
    length = (DWORD)wcslen(link);
    size = (DWORD)offsetof(FILE_RENAME_INFO, FileName) + (length + 1) * sizeof(WCHAR);
    info = (FILE_RENAME_INFO *)HeapAlloc(GetProcessHeap(), 0, size);
    if (!info)
        return fail(ERROR_NOT_ENOUGH_MEMORY);
    info->ReplaceIfExists = FALSE;
    info->RootDirectory = NULL;
    info->FileNameLength = length * sizeof(WCHAR);
    memcpy(info->FileName, link, (length + 1) * sizeof(WCHAR));
    file = CreateFileW(target, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                       OPEN_EXISTING, 0, NULL);
    result = file != INVALID_HANDLE_VALUE && set_file_name(file, info, NT31FileLinkInformation);
    if (file != INVALID_HANDLE_VALUE) {
        DWORD error = GetLastError();
        CloseHandle(file);
        SetLastError(error);
    }
    HeapFree(GetProcessHeap(), 0, info);
    return result;
}

BOOL WINAPI CreateHardLinkA(LPCSTR link, LPCSTR target, LPSECURITY_ATTRIBUTES security) {
    WCHAR wideLink[MAX_PATH], wideTarget[MAX_PATH];
    if (!MultiByteToWideChar(CP_ACP, 0, link, -1, wideLink, MAX_PATH) ||
        !MultiByteToWideChar(CP_ACP, 0, target, -1, wideTarget, MAX_PATH))
        return FALSE;
    return CreateHardLinkW(wideLink, wideTarget, security);
}

/* Windows NT 3.1 has no AreFileApisANSI: there the result is TRUE, also
   after SetFileApisToOEM. */
NT31_CRT_WEAK BOOL WINAPI AreFileApisANSI(VOID) {
    typedef BOOL(WINAPI * function_type)(VOID);
    function_type system = (function_type)kernel32_function_or_null("AreFileApisANSI");
    return system ? system() : TRUE;
}

/* Windows NT 3.1 has SetFileApisToOEM, but not this function: there the
   file functions stay as they are. */
NT31_CRT_WEAK VOID WINAPI SetFileApisToANSI(VOID) {
    typedef VOID(WINAPI * function_type)(VOID);
    function_type system = (function_type)kernel32_function_or_null("SetFileApisToANSI");
    if (system)
        system();
}

static int to_ansi(const wchar_t *wide, char *narrow, int size) {
    wchar_t buffer[MAX_PATH];
    return WideCharToMultiByte(CP_ACP, 0, __nt31_plain_path(wide, buffer), -1, narrow, size, NULL, NULL) > 0;
}

/* The fopen of the C runtime; nt31_runtime.h gives the name fopen to the
   function below. */
#if defined(_M_IX86)
FILE *__cdecl nt31_crt_fopen(const char *name, const char *mode) __asm__("_fopen");
#else
FILE *__cdecl nt31_crt_fopen(const char *name, const char *mode) __asm__("fopen");
#endif

FILE *__cdecl fopen(const char *name, const char *mode) {
    char other[16];
    size_t i, length = 0;
    int flags;
    HANDLE file;
    int fd;
    FILE *stream;

    if (strchr(mode, 'x') == NULL)
        return nt31_crt_fopen(name, mode);
    for (i = 0; mode[i] != 0 && length < sizeof(other) - 1; ++i)
        if (mode[i] != 'x')
            other[length++] = mode[i];
    other[length] = 0;
    flags = (strchr(other, '+') ? _O_RDWR : _O_WRONLY) | (strchr(other, 'b') ? _O_BINARY : _O_TEXT);
    file = CreateFileA(name, GENERIC_WRITE | (strchr(other, '+') ? GENERIC_READ : 0), FILE_SHARE_READ | FILE_SHARE_WRITE,
                       NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        DWORD error = GetLastError();
        errno = error == ERROR_FILE_EXISTS || error == ERROR_ALREADY_EXISTS ? EEXIST
              : error == ERROR_ACCESS_DENIED ? EACCES : ENOENT;
        return NULL;
    }
    fd = _open_osfhandle((long)file, flags);
    if (fd < 0) {
        CloseHandle(file);
        return NULL;
    }
    stream = _fdopen(fd, other);
    if (stream == NULL)
        _close(fd);
    return stream;
}

/* After the stack overflow exception the stack has no guard page, and the
   next overflow is an access violation. The new guard is the page below
   the page in use; two pages above the stack limit stay free. */
NT31_CRT_WEAK int _resetstkoflw(void) {
    MEMORY_BASIC_INFORMATION region;
    SYSTEM_INFO system;
    volatile char here = 0;
    BYTE *guard, *lowest;
    DWORD old;

    if (VirtualQuery((void *)&here, &region, sizeof(region)) == 0)
        return 0;
    GetSystemInfo(&system);
    guard = (BYTE *)((ULONG_PTR)&here & ~(ULONG_PTR)(system.dwPageSize - 1)) - system.dwPageSize;
    lowest = (BYTE *)region.AllocationBase + 2 * system.dwPageSize;
    if (guard < lowest)
        return 0;
    if (VirtualAlloc(guard, system.dwPageSize, MEM_COMMIT, PAGE_READWRITE) == NULL)
        return 0;
    return VirtualProtect(guard, system.dwPageSize, PAGE_READWRITE | PAGE_GUARD, &old) != 0;
}

NT31_CRT_WEAK FILE *_wfopen(const wchar_t *name, const wchar_t *mode) {
    char narrowName[MAX_PATH];
    char narrowMode[16];
    if (!to_ansi(name, narrowName, sizeof(narrowName)) || !to_ansi(mode, narrowMode, sizeof(narrowMode)))
        return NULL;
    return fopen(narrowName, narrowMode);
}

NT31_CRT_WEAK FILE *_wfsopen(const wchar_t *name, const wchar_t *mode, int share) {
    char narrowName[MAX_PATH];
    char narrowMode[16];
    if (!to_ansi(name, narrowName, sizeof(narrowName)) || !to_ansi(mode, narrowMode, sizeof(narrowMode)))
        return NULL;
    return _fsopen(narrowName, narrowMode, share);
}

NT31_CRT_WEAK int _wopen(const wchar_t *name, int flags, ...) {
    char narrowName[MAX_PATH];
    int mode = 0;
    if (flags & _O_CREAT) {
        va_list ap;
        va_start(ap, flags);
        mode = va_arg(ap, int);
        va_end(ap);
    }
    if (!to_ansi(name, narrowName, sizeof(narrowName)))
        return -1;
    return _open(narrowName, flags, mode);
}

/* Functions of Windows NT 3.5 and later. Where the system has the
   function, it is used (found at run time). */

static FARPROC kernel32_function_or_null(const char *name) {
    HMODULE kernel32 = GetModuleHandleA("kernel32.dll");
    return kernel32 ? GetProcAddress(kernel32, name) : NULL;
}

NT31_CRT_WEAK BOOL WINAPI GetVersionExW(LPOSVERSIONINFOW info)
{
    DWORD version = GetVersion();
    DWORD size = info->dwOSVersionInfoSize;

    if (size < sizeof(OSVERSIONINFOW)) {
        SetLastError(ERROR_INSUFFICIENT_BUFFER);
        return FALSE;
    }
    memset(info, 0, size);
    info->dwOSVersionInfoSize = size;
    info->dwMajorVersion = LOBYTE(LOWORD(version));
    info->dwMinorVersion = HIBYTE(LOWORD(version));
    info->dwBuildNumber = HIWORD(version) & 0x7FFF;
    info->dwPlatformId = VER_PLATFORM_WIN32_NT;
    if (size >= sizeof(OSVERSIONINFOEXW))
        ((LPOSVERSIONINFOEXW)info)->wProductType = VER_NT_WORKSTATION;
    return TRUE;
}

NT31_CRT_WEAK BOOL WINAPI GetHandleInformation(HANDLE handle, LPDWORD flags)
{
    typedef BOOL(WINAPI *function_type)(HANDLE, LPDWORD);
    function_type function =
        (function_type)kernel32_function_or_null("GetHandleInformation");

    if (function != NULL)
        return function(handle, flags);
    *flags = 0;
    return TRUE;
}

/* Windows NT 3.1 cannot change the inheritance of a handle. The handle
   gets a copy with the new inheritance at the same value: the system gives
   the value of a closed handle to the next new handle. If an other thread
   takes the value in between, the handle has an other value and the
   function fails. */
static BOOL set_handle_inheritance(HANDLE handle, BOOL inherit)
{
    HANDLE process = GetCurrentProcess(), copy, again;

    if (!DuplicateHandle(process, handle, process, &copy, 0, FALSE, DUPLICATE_SAME_ACCESS))
        return FALSE;
    CloseHandle(handle);
    /* Without DUPLICATE_CLOSE_SOURCE: that closes the copy first, and the
       new handle gets the value of the copy. */
    if (!DuplicateHandle(process, copy, process, &again, 0, inherit, DUPLICATE_SAME_ACCESS))
        return FALSE;
    CloseHandle(copy);
    if (again != handle) {
        CloseHandle(again);
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    return TRUE;
}

NT31_CRT_WEAK BOOL WINAPI SetHandleInformation(HANDLE handle, DWORD mask, DWORD flags)
{
    typedef BOOL(WINAPI *function_type)(HANDLE, DWORD, DWORD);
    function_type function =
        (function_type)kernel32_function_or_null("SetHandleInformation");

    if (function != NULL)
        return function(handle, mask, flags);
    if (mask & ~HANDLE_FLAG_INHERIT) {
        SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
        return FALSE;
    }
    if (!(mask & HANDLE_FLAG_INHERIT))
        return TRUE;
    return set_handle_inheritance(handle, (flags & HANDLE_FLAG_INHERIT) != 0);
}

BOOL WINAPI GetFileAttributesExW(LPCWSTR path, GET_FILEEX_INFO_LEVELS level,
                                 LPVOID data)
{
    WIN32_FILE_ATTRIBUTE_DATA *result = data;
    WIN32_FIND_DATAW found;
    HANDLE search;
    DWORD attributes;

    if (wcspbrk(path, L"*?") == NULL) {
        search = FindFirstFileW(path, &found);
        if (search != INVALID_HANDLE_VALUE) {
            FindClose(search);
            result->dwFileAttributes = found.dwFileAttributes;
            result->ftCreationTime = found.ftCreationTime;
            result->ftLastAccessTime = found.ftLastAccessTime;
            result->ftLastWriteTime = found.ftLastWriteTime;
            result->nFileSizeHigh = found.nFileSizeHigh;
            result->nFileSizeLow = found.nFileSizeLow;
            return TRUE;
        }
    }
    /* A root directory has no directory entry. */
    attributes = GetFileAttributesW(path);
    if (attributes == 0xFFFFFFFF)
        return FALSE;
    memset(result, 0, sizeof(*result));
    result->dwFileAttributes = attributes;
    return TRUE;
}

static DWORD path_name(const char *function, LPCWSTR path, LPWSTR buffer,
                       DWORD size)
{
    typedef DWORD(WINAPI *function_type)(LPCWSTR, LPWSTR, DWORD);
    function_type system = (function_type)kernel32_function_or_null(function);
    DWORD length;

    if (system != NULL)
        return system(path, buffer, size);
    length = (DWORD)wcslen(path);
    if (length + 1 > size)
        return length + 1;
    wcscpy(buffer, path);
    return length;
}

DWORD WINAPI GetLongPathNameW(LPCWSTR path, LPWSTR buffer, DWORD size)
{
    return path_name("GetLongPathNameW", path, buffer, size);
}

NT31_CRT_WEAK DWORD WINAPI GetShortPathNameW(LPCWSTR path, LPWSTR buffer, DWORD size)
{
    return path_name("GetShortPathNameW", path, buffer, size);
}

NT31_CRT_WEAK BOOL WINAPI GetVersionExA(LPOSVERSIONINFOA info) {
    OSVERSIONINFOW wide;
    wide.dwOSVersionInfoSize = sizeof(wide);
    if (info->dwOSVersionInfoSize < sizeof(OSVERSIONINFOA) || !GetVersionExW(&wide))
        return FALSE;
    info->dwMajorVersion = wide.dwMajorVersion;
    info->dwMinorVersion = wide.dwMinorVersion;
    info->dwBuildNumber = wide.dwBuildNumber;
    info->dwPlatformId = wide.dwPlatformId;
    info->szCSDVersion[0] = 0;
    /* The fields of the larger form: no service pack, suite or product type. */
    if (info->dwOSVersionInfoSize >= sizeof(OSVERSIONINFOEXA))
        memset((char *)info + sizeof(OSVERSIONINFOA), 0, sizeof(OSVERSIONINFOEXA) - sizeof(OSVERSIONINFOA));
    return TRUE;
}

/* Windows 7 counts the processors of all groups; Windows NT 3.x has one
   group. */
NT31_CRT_WEAK DWORD WINAPI GetActiveProcessorCount(WORD group) {
    typedef DWORD(WINAPI * function_type)(WORD);
    function_type system = (function_type)kernel32_function_or_null("GetActiveProcessorCount");
    SYSTEM_INFO info;

    if (system)
        return system(group);
    GetSystemInfo(&info);
    return info.dwNumberOfProcessors;
}

/* Windows Vista takes a locale name; Windows NT 3.x has the identifier
   (LCID) of the name in the table of nt31_locale_names.c. */
NT31_CRT_WEAK int WINAPI GetLocaleInfoEx(LPCWSTR name, LCTYPE type, LPWSTR data, int size) {
    typedef int(WINAPI * function_type)(LPCWSTR, LCTYPE, LPWSTR, int);
    function_type system = (function_type)kernel32_function_or_null("GetLocaleInfoEx");
    LCID lcid;

    if (system)
        return system(name, type, data, size);
    lcid = name == LOCALE_NAME_USER_DEFAULT ? GetUserDefaultLCID() : __nt31_lcid_of_locale_name(name);
    if (lcid == 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return 0;
    }
    return GetLocaleInfoW(lcid, type, data, size);
}
