/* Functions of later Windows versions for ported programs; see
   include/nt31_winapi_win.h. The functions with a fixed fallback result are
   generated from api/base.txt (gen_shims.py); the ones here have a
   fallback with own code. */
#include <windows.h>
#include <string.h>
#include "nt31_winapi_lookup.h"

static FARPROC kernel32_function(const char *name) { return nt31_winapi_lookup("kernel32.dll", name, 0); }

/* The function of the system, or NULL. The look-up result is kept. */
#define SYSTEM_FUNCTION(result, arguments, name)                \
    typedef result(WINAPI *function_type) arguments;            \
    static function_type function;                              \
    static unsigned generation;                                 \
    if (generation != nt31_winapi_lookup_generation) {          \
        function = (function_type)kernel32_function(name);      \
        generation = nt31_winapi_lookup_generation;             \
    }

BOOL WINAPI nt31_SystemTimeToTzSpecificLocalTime(LPTIME_ZONE_INFORMATION zone, LPSYSTEMTIME universal,
                                                 LPSYSTEMTIME local) {
    SYSTEM_FUNCTION(BOOL, (LPTIME_ZONE_INFORMATION, LPSYSTEMTIME, LPSYSTEMTIME), "SystemTimeToTzSpecificLocalTime")
    FILETIME universalTime, localTime;
    if (function)
        return function(zone, universal, local);
    /* The current offset of the system, for each date. */
    return SystemTimeToFileTime(universal, &universalTime) &&
           FileTimeToLocalFileTime(&universalTime, &localTime) && FileTimeToSystemTime(&localTime, local);
}

BOOL WINAPI nt31_GlobalMemoryStatusEx(LPMEMORYSTATUSEX status) {
    MEMORYSTATUS old;
    old.dwLength = sizeof(old);
    GlobalMemoryStatus(&old);
    status->dwMemoryLoad = old.dwMemoryLoad;
    status->ullTotalPhys = old.dwTotalPhys;
    status->ullAvailPhys = old.dwAvailPhys;
    status->ullTotalPageFile = old.dwTotalPageFile;
    status->ullAvailPageFile = old.dwAvailPageFile;
    status->ullTotalVirtual = old.dwTotalVirtual;
    status->ullAvailVirtual = old.dwAvailVirtual;
    status->ullAvailExtendedVirtual = 0;
    return TRUE;
}

BOOL WINAPI nt31_GetFileAttributesExA(LPCSTR path, GET_FILEEX_INFO_LEVELS level, LPVOID data) {
    WIN32_FILE_ATTRIBUTE_DATA *result = data;
    WIN32_FIND_DATAA found;
    HANDLE search;
    DWORD attributes;

    if (strpbrk(path, "*?") == NULL) {
        search = FindFirstFileA(path, &found);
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
    attributes = GetFileAttributesA(path);
    if (attributes == 0xFFFFFFFF)
        return FALSE;
    memset(result, 0, sizeof(*result));
    result->dwFileAttributes = attributes;
    return TRUE;
}

/* VerSetConditionMask and VerifyVersionInfo of Windows 2000. The major
   version, the minor version and the service pack compare as one number;
   product type and suite are not known on Windows NT 3.x. */
ULONGLONG WINAPI nt31_VerSetConditionMask(ULONGLONG mask, DWORD fields, BYTE condition) {
    int bit;

    for (bit = 0; bit < 8; ++bit)
        if (fields & (1u << bit))
            mask = (mask & ~((ULONGLONG)7 << (bit * 3))) | ((ULONGLONG)(condition & 7) << (bit * 3));
    return mask;
}

static int field_condition(DWORDLONG conditions, DWORD field) {
    int bit = 0;

    while (!(field & (1u << bit)))
        ++bit;
    return (int)((conditions >> (bit * 3)) & 7);
}

static BOOL meets_condition(DWORD have, DWORD want, int condition) {
    switch (condition) {
    case VER_EQUAL: return have == want;
    case VER_GREATER: return have > want;
    case VER_GREATER_EQUAL: return have >= want;
    case VER_LESS: return have < want;
    case VER_LESS_EQUAL: return have <= want;
    default: return FALSE;
    }
}

/* The number in "Service Pack <number>". */
static DWORD service_pack_number(const WCHAR *text) {
    DWORD number = 0;

    while (*text != 0 && (*text < L'0' || *text > L'9'))
        ++text;
    while (*text >= L'0' && *text <= L'9')
        number = number * 10 + (DWORD)(*text++ - L'0');
    return number;
}

BOOL WINAPI nt31_VerifyVersionInfoW(LPOSVERSIONINFOEXW wanted, DWORD fields, DWORDLONG conditions) {
    static const DWORD order[4] = {VER_MAJORVERSION, VER_MINORVERSION, VER_SERVICEPACKMAJOR, VER_SERVICEPACKMINOR};
    OSVERSIONINFOW system;
    DWORD have[4], want[4];
    int i, first = 0, last = 0;
    BOOL result = TRUE;

    system.dwOSVersionInfoSize = sizeof(system);
    if (!GetVersionExW(&system))
        return FALSE;
    if (fields & (VER_SUITENAME | VER_PRODUCT_TYPE))
        result = FALSE;
    if ((fields & VER_PLATFORMID) &&
        !meets_condition(system.dwPlatformId, wanted->dwPlatformId, field_condition(conditions, VER_PLATFORMID)))
        result = FALSE;
    if ((fields & VER_BUILDNUMBER) &&
        !meets_condition(system.dwBuildNumber, wanted->dwBuildNumber, field_condition(conditions, VER_BUILDNUMBER)))
        result = FALSE;

    have[0] = system.dwMajorVersion, want[0] = wanted->dwMajorVersion;
    have[1] = system.dwMinorVersion, want[1] = wanted->dwMinorVersion;
    have[2] = service_pack_number(system.szCSDVersion), want[2] = wanted->wServicePackMajor;
    have[3] = 0, want[3] = wanted->wServicePackMinor;
    for (i = 0; i < 4 && result; ++i) {
        if (!(fields & order[i]))
            continue;
        if (first == 0)
            first = field_condition(conditions, order[i]);
        last = field_condition(conditions, order[i]);
        if (have[i] != want[i]) {
            /* This field decides, in the direction of the first condition. */
            result = first != VER_EQUAL && meets_condition(have[i], want[i], first);
            last = 0;
            break;
        }
    }
    /* All fields are equal: the condition of the last one must permit it. */
    if (result && last != 0 && !meets_condition(0, 0, last))
        result = FALSE;
    if (!result)
        SetLastError(ERROR_OLD_WIN_VERSION);
    return result;
}

DWORD WINAPI nt31_GetDynamicTimeZoneInformation(PDYNAMIC_TIME_ZONE_INFORMATION information) {
    TIME_ZONE_INFORMATION zone;
    DWORD result = GetTimeZoneInformation(&zone);
    memset(information, 0, sizeof(*information));
    if (result == 0xFFFFFFFF)
        return result;
    information->Bias = zone.Bias;
    memcpy(information->StandardName, zone.StandardName, sizeof(zone.StandardName));
    information->StandardDate = zone.StandardDate;
    information->StandardBias = zone.StandardBias;
    memcpy(information->DaylightName, zone.DaylightName, sizeof(zone.DaylightName));
    information->DaylightDate = zone.DaylightDate;
    information->DaylightBias = zone.DaylightBias;
    /* Windows NT 3.51 gives the name of the registry key of the zone as the
       standard name ("W. Europe Standard Time"). If there is such a key,
       it is the key name that later systems return. */
    {
        static const WCHAR zones[] = L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Time Zones\\";
        WCHAR path[sizeof(zones) / sizeof(WCHAR) + 32];
        HKEY key;
        memcpy(path, zones, sizeof(zones));
        memcpy(path + sizeof(zones) / sizeof(WCHAR) - 1, zone.StandardName, sizeof(zone.StandardName));
        path[sizeof(path) / sizeof(WCHAR) - 1] = 0;
        if (zone.StandardName[0] && RegOpenKeyExW(HKEY_LOCAL_MACHINE, path, 0, KEY_READ, &key) == ERROR_SUCCESS) {
            RegCloseKey(key);
            memcpy(information->TimeZoneKeyName, zone.StandardName, sizeof(zone.StandardName));
        }
    }
    return result;
}

/* Memory of another process cannot be allocated on Windows NT 3.x. */
LPVOID WINAPI nt31_VirtualAllocEx(HANDLE process, LPVOID address, SIZE_T size, DWORD type, DWORD protection) {
    if (process == GetCurrentProcess())
        return VirtualAlloc(address, size, type, protection);
    SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
    return NULL;
}

BOOL WINAPI nt31_VirtualFreeEx(HANDLE process, LPVOID address, SIZE_T size, DWORD type) {
    if (process == GetCurrentProcess())
        return VirtualFree(address, size, type);
    SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
    return FALSE;
}

BOOL WINAPI nt31_GetFileSizeEx(HANDLE file, PLARGE_INTEGER size) {
    DWORD high = 0, low = GetFileSize(file, &high);
    if (low == 0xFFFFFFFF && GetLastError() != NO_ERROR)
        return FALSE;
    size->LowPart = low;
    size->HighPart = (LONG)high;
    return TRUE;
}

/* The identifier of a process from its handle, with the native query of
   the system (ntdll.dll). */
DWORD WINAPI GetProcessId(HANDLE process) {
    typedef LONG(WINAPI *query_type)(HANDLE, int, PVOID, ULONG, PULONG);
    struct {
        PVOID reserved1;
        PVOID peb;
        PVOID reserved2[2];
        ULONG_PTR id;
        PVOID reserved3;
    } information;
    query_type query;
    if (process == GetCurrentProcess())
        return GetCurrentProcessId();
    query = (query_type)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtQueryInformationProcess");
    if (query != NULL && query(process, 0, &information, sizeof(information), NULL) >= 0)
        return (DWORD)information.id;
    SetLastError(ERROR_INVALID_HANDLE);
    return 0;
}

/* The root of the volume of a path. Windows NT 3.x has no mounted folders:
   the root is the drive or the share of the full path. */
BOOL WINAPI nt31_GetVolumePathNameW(LPCWSTR path, LPWSTR volume, DWORD size) {
    WCHAR full[MAX_PATH];
    LPWSTR name;
    DWORD length = GetFullPathNameW(path, MAX_PATH, full, &name), n, parts = 0;
    if (length == 0 || length >= MAX_PATH)
        return FALSE;
    if (full[1] == L':') {
        n = 2;
    } else if (full[0] == L'\\' && full[1] == L'\\') {
        for (n = 2; full[n] != 0; ++n)
            if (full[n] == L'\\' && ++parts == 2)
                break;
    } else {
        SetLastError(ERROR_INVALID_NAME);
        return FALSE;
    }
    if (n + 2 > size) {
        SetLastError(ERROR_FILENAME_EXCED_RANGE);
        return FALSE;
    }
    memcpy(volume, full, n * sizeof(WCHAR));
    volume[n] = L'\\';
    volume[n + 1] = 0;
    return TRUE;
}

struct _TEB *WINAPI nt31_NtCurrentTeb(void) {
#ifdef _M_IX86
    struct _TEB *block;
    __asm {
        mov eax, fs:[18h]
        mov block, eax
    }
    return block;
#else
    /* The stack is one reserved address range; its end is the stack base. */
    static __declspec(thread) NT_TIB block;
    MEMORY_BASIC_INFORMATION information;
    char *address = (char *)&information;
    if (block.StackBase == NULL && VirtualQuery(address, &information, sizeof(information))) {
        void *stack = information.AllocationBase;
        block.StackLimit = information.BaseAddress;
        address = (char *)information.BaseAddress + information.RegionSize;
        while (VirtualQuery(address, &information, sizeof(information)) && information.AllocationBase == stack)
            address = (char *)information.BaseAddress + information.RegionSize;
        block.StackBase = address;
        block.Self = &block;
    }
    return (struct _TEB *)&block;
#endif
}

static LONG slist_lock;

static void slist_enter(void) {
    while (InterlockedExchange(&slist_lock, 1) != 0)
        Sleep(0);
}

static void slist_leave(void) { InterlockedExchange(&slist_lock, 0); }

void WINAPI InitializeSListHead(PSLIST_HEADER head) { head->Alignment = 0; }

PSLIST_ENTRY WINAPI InterlockedPushEntrySList(PSLIST_HEADER head, PSLIST_ENTRY entry) {
    PSLIST_ENTRY previous;
    slist_enter();
    previous = head->Next.Next;
    entry->Next = previous;
    head->Next.Next = entry;
    ++head->Depth;
    slist_leave();
    return previous;
}

PSLIST_ENTRY WINAPI InterlockedPopEntrySList(PSLIST_HEADER head) {
    PSLIST_ENTRY entry;
    slist_enter();
    entry = head->Next.Next;
    if (entry != NULL) {
        head->Next.Next = entry->Next;
        --head->Depth;
    }
    slist_leave();
    return entry;
}

PSLIST_ENTRY WINAPI InterlockedFlushSList(PSLIST_HEADER head) {
    PSLIST_ENTRY entry;
    slist_enter();
    entry = head->Next.Next;
    head->Next.Next = NULL;
    head->Depth = 0;
    slist_leave();
    return entry;
}

USHORT WINAPI QueryDepthSList(PSLIST_HEADER head) { return head->Depth; }

#ifdef _M_IX86
static void execute_sse_instruction(void) {
    /* xorps %xmm0, %xmm0 */
    __asm__ volatile(".byte 0x0f, 0x57, 0xc0");
}

/* Windows NT 3.x and 4.0 do not keep the SSE registers of a thread: the
   processor then refuses each SSE instruction. On x86, clang catches in a
   __try block only the exceptions of calls: the instruction is in a
   function that is called through a pointer that the compiler cannot
   follow. */
BOOL WINAPI nt31_SystemKeepsSSE(void) {
    static void (*volatile probe)(void) = execute_sse_instruction;
    static int state;
    if (state == 0) {
        state = 1;
        __try {
            probe();
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            state = -1;
        }
    }
    return state > 0;
}
#endif

#ifndef _M_IX86
/* An intrinsic of the Microsoft compiler; sources (SQLite) call it for a
   memory barrier without a declaration. The compiler has it for x86 only. */
void _ReadWriteBarrier(void) { __sync_synchronize(); }
#endif

/* GetShortPathName where the system does not have it (Windows NT 3.1): the
   path itself. */
DWORD WINAPI nt31_short_path_a(LPCSTR path, LPSTR result, DWORD size) {
    DWORD length = (DWORD)lstrlenA(path);
    if (length >= size)
        return length + 1;
    lstrcpyA(result, path);
    return length;
}

DWORD WINAPI nt31_short_path_w(LPCWSTR path, LPWSTR result, DWORD size) {
    DWORD length = (DWORD)lstrlenW(path);
    if (length >= size)
        return length + 1;
    lstrcpyW(result, path);
    return length;
}

LPSTR WINAPI nt31_copy_string_a(LPSTR target, LPCSTR source, int size) {
    int i;
    for (i = 0; i < size - 1 && source[i]; ++i)
        target[i] = source[i];
    if (size > 0)
        target[i] = 0;
    return target;
}

LPWSTR WINAPI nt31_copy_string_w(LPWSTR target, LPCWSTR source, int size) {
    int i;
    for (i = 0; i < size - 1 && source[i]; ++i)
        target[i] = source[i];
    if (size > 0)
        target[i] = 0;
    return target;
}

/* --- registry --- */

LONG WINAPI nt31_RegGetValueW(HKEY key, LPCWSTR subkey, LPCWSTR value, DWORD flags, LPDWORD type, PVOID data,
                              LPDWORD size) {
    static const DWORD permitted[] = {RRF_RT_REG_NONE, RRF_RT_REG_SZ, RRF_RT_REG_EXPAND_SZ, RRF_RT_REG_BINARY,
                                      RRF_RT_REG_DWORD, 0, 0, RRF_RT_REG_MULTI_SZ};
    HKEY opened = key;
    DWORD found = REG_NONE, given = size != NULL ? *size : 0;
    LONG result;

    if (subkey != NULL && *subkey != 0) {
        result = RegOpenKeyExW(key, subkey, 0, KEY_QUERY_VALUE, &opened);
        if (result != ERROR_SUCCESS)
            return result;
    }
    result = RegQueryValueExW(opened, (LPWSTR)value, NULL, &found, (LPBYTE)data, size);
    if (opened != key)
        RegCloseKey(opened);
    if (result == ERROR_SUCCESS || result == ERROR_MORE_DATA) {
        DWORD mask = found < sizeof(permitted) / sizeof(permitted[0]) ? permitted[found] : 0;
        if ((flags & RRF_RT_ANY) != RRF_RT_ANY && (flags & mask) == 0)
            result = ERROR_UNSUPPORTED_TYPE;
    }
    /* A text value always ends with a zero. */
    if (result == ERROR_SUCCESS && data != NULL && (found == REG_SZ || found == REG_EXPAND_SZ)) {
        DWORD characters = *size / sizeof(WCHAR);
        if (characters == 0 || ((WCHAR *)data)[characters - 1] != 0) {
            if (*size + sizeof(WCHAR) > given)
                result = ERROR_MORE_DATA;
            else
                ((WCHAR *)data)[characters] = 0;
            *size += sizeof(WCHAR);
        }
    }
    if (result != ERROR_SUCCESS && data != NULL && (flags & RRF_ZEROONFAILURE))
        memset(data, 0, given);
    if (type != NULL)
        *type = found;
    return result;
}

/* --- files --- */

DWORD WINAPI nt31_file_size_w(LPCWSTR name, LPDWORD high) {
    WIN32_FIND_DATAW information;
    HANDLE search = FindFirstFileW(name, &information);
    if (search == INVALID_HANDLE_VALUE)
        return 0xFFFFFFFF;
    FindClose(search);
    if (high != NULL)
        *high = information.nFileSizeHigh;
    SetLastError(NO_ERROR);
    return information.nFileSizeLow;
}

/* One specification of PathMatchSpec: `*` and `?`, letters without case. */
static BOOL matches(LPCWSTR file, LPCWSTR pattern, LPCWSTR end) {
    while (pattern < end) {
        if (*pattern == L'*') {
            while (pattern < end && *pattern == L'*')
                pattern++;
            if (pattern == end)
                return TRUE;
            for (; *file != 0; file++)
                if (matches(file, pattern, end))
                    return TRUE;
            return FALSE;
        }
        if (*file == 0)
            return FALSE;
        if (*pattern != L'?' && CharUpperW((LPWSTR)(ULONG_PTR)*pattern) != CharUpperW((LPWSTR)(ULONG_PTR)*file))
            return FALSE;
        pattern++;
        file++;
    }
    return *file == 0;
}

/* The specification is a list with semicolons; spaces in front of an
   entry do not count. */
BOOL WINAPI nt31_PathMatchSpecW(LPCWSTR file, LPCWSTR specification) {
    if (file == NULL || specification == NULL)
        return FALSE;
    while (*specification != 0) {
        LPCWSTR end;
        while (*specification == L' ')
            specification++;
        for (end = specification; *end != 0 && *end != L';'; end++)
            ;
        if (matches(file, specification, end))
            return TRUE;
        specification = *end != 0 ? end + 1 : end;
    }
    return FALSE;
}

BOOL WINAPI nt31_PathMatchSpecA(LPCSTR file, LPCSTR specification) {
    WCHAR wide_file[MAX_PATH], wide_specification[1024];
    if (file == NULL || specification == NULL ||
        !MultiByteToWideChar(CP_ACP, 0, file, -1, wide_file, MAX_PATH) ||
        !MultiByteToWideChar(CP_ACP, 0, specification, -1, wide_specification, 1024))
        return FALSE;
    return nt31_PathMatchSpecW(wide_file, wide_specification);
}

/* GetConsoleScreenBufferInfoEx of Windows Vista from the information of
   Windows NT 3.1; the console of that system has the 16 fixed colours of
   the text mode and no colour for pop-up windows of its own. */
BOOL WINAPI nt31_console_screen_buffer_info_ex(HANDLE console, PCONSOLE_SCREEN_BUFFER_INFOEX information) {
    static const COLORREF colours[16] = {0x000000, 0x800000, 0x008000, 0x808000, 0x000080, 0x800080,
                                         0x008080, 0xC0C0C0, 0x808080, 0xFF0000, 0x00FF00, 0xFFFF00,
                                         0x0000FF, 0xFF00FF, 0x00FFFF, 0xFFFFFF};
    CONSOLE_SCREEN_BUFFER_INFO plain;
    if (information == NULL || information->cbSize != sizeof(*information)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    if (!GetConsoleScreenBufferInfo(console, &plain))
        return FALSE;
    information->dwSize = plain.dwSize;
    information->dwCursorPosition = plain.dwCursorPosition;
    information->wAttributes = plain.wAttributes;
    information->srWindow = plain.srWindow;
    information->dwMaximumWindowSize = plain.dwMaximumWindowSize;
    information->wPopupAttributes = plain.wAttributes;
#ifdef _M_IX86
    information->bFullscreenSupported = TRUE;
#else
    information->bFullscreenSupported = FALSE;
#endif
    memcpy(information->ColorTable, colours, sizeof(colours));
    return TRUE;
}

BOOL WINAPI nt31_PathIsDirectoryW(LPCWSTR path) {
    DWORD attributes = GetFileAttributesW(path);
    return attributes != 0xFFFFFFFF && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

/* A drive with long file names: a name component can have more than the
   8 + 1 + 3 characters of a FAT name. */
BOOL WINAPI nt31_IsLFNDriveW(LPCWSTR path) {
    WCHAR root[4] = L"A:\\";
    DWORD component = 0;
    if (path == NULL || path[0] == 0 || path[1] != L':')
        return FALSE;
    root[0] = path[0];
    return GetVolumeInformationW(root, NULL, 0, NULL, &component, NULL, NULL, 0) && component > 12;
}

/* 0: not a network drive, 1: a connected network drive. */
int WINAPI nt31_IsNetDrive(int drive) {
    WCHAR root[4] = L"A:\\";
    root[0] = (WCHAR)(L'A' + drive);
    return GetDriveTypeW(root) == DRIVE_REMOTE;
}

/* --- strings --- */

LPWSTR WINAPI nt31_StrChrW(LPCWSTR text, WCHAR character) {
    for (; *text != 0; ++text)
        if (*text == character)
            return (LPWSTR)text;
    return NULL;
}

LPWSTR WINAPI nt31_StrRChrW(LPCWSTR text, LPCWSTR end, WCHAR character) {
    LPCWSTR found = NULL;
    for (; *text != 0 && (end == NULL || text < end); ++text)
        if (*text == character)
            found = text;
    return (LPWSTR)found;
}

/* --- time --- */

/* A date of Automation: days from 1899-12-30, with the time as a
   fraction. Dates before that day are not converted. */
int WINAPI nt31_variant_time_to_system_time(double time, LPSYSTEMTIME result) {
    const double days_from_1601 = 109205.0;
    ULONGLONG ticks;
    FILETIME file_time;
    if (time < 0)
        return FALSE;
    ticks = (ULONGLONG)((time + days_from_1601) * 864000000000.0 + 0.5);
    file_time.dwLowDateTime = (DWORD)ticks;
    file_time.dwHighDateTime = (DWORD)(ticks >> 32);
    return FileTimeToSystemTime(&file_time, result);
}

/* The fallback of GetNumberFormatW: the text without a change. The result
   is the number of characters with the zero, as that function gives it. */
int WINAPI nt31_copy_number_w(LPCWSTR value, LPWSTR result, int size) {
    int needed = lstrlenW(value) + 1;
    if (size == 0)
        return needed;
    if (size < needed) {
        SetLastError(ERROR_INSUFFICIENT_BUFFER);
        return 0;
    }
    memcpy(result, value, needed * sizeof(WCHAR));
    return needed;
}

/* --- timers of the default timer queue --- */

typedef struct {
    HANDLE stop;
    HANDLE thread;
    WAITORTIMERCALLBACK callback;
    PVOID parameter;
    DWORD due;
    DWORD period;
} queue_timer;

static DWORD WINAPI queue_timer_thread(LPVOID argument) {
    queue_timer *timer = (queue_timer *)argument;
    DWORD wait = timer->due;
    while (WaitForSingleObject(timer->stop, wait) == WAIT_TIMEOUT) {
        timer->callback(timer->parameter, TRUE);
        if (timer->period == 0) {
            WaitForSingleObject(timer->stop, INFINITE);
            break;
        }
        wait = timer->period;
    }
    return 0;
}

/* GetLocaleInfoA with the function for wide characters. */
int WINAPI nt31_get_locale_info_a(LCID locale, DWORD type, LPSTR data, int size)
{
    WCHAR wide[256];
    int length = nt31_get_locale_info_w(locale, type, wide, sizeof(wide) / sizeof(wide[0]));

    if (length == 0)
        return 0;
    return WideCharToMultiByte(CP_ACP, 0, wide, length, data, size, NULL, NULL);
}

/* GetComputerNameEx on a system with one computer name: each name kind
   gives that name, the domain kinds an empty text. The size rules are
   those of the later function. */
BOOL WINAPI nt31_get_computer_name_ex_w(int format, LPWSTR buffer, LPDWORD size)
{
    WCHAR name[MAX_COMPUTERNAME_LENGTH + 1];
    DWORD length = MAX_COMPUTERNAME_LENGTH + 1;

    if (size == NULL || format < 0 || format >= ComputerNameMax) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    if (format == ComputerNameDnsDomain || format == ComputerNamePhysicalDnsDomain)
        length = 0;
    else if (!GetComputerNameW(name, &length))
        return FALSE;
    name[length] = 0;
    if (buffer == NULL || *size <= length) {
        *size = length + 1;
        SetLastError(ERROR_MORE_DATA);
        return FALSE;
    }
    memcpy(buffer, name, (length + 1) * sizeof(WCHAR));
    *size = length;
    return TRUE;
}

BOOL WINAPI nt31_get_computer_name_ex_a(int format, LPSTR buffer, LPDWORD size)
{
    WCHAR wide[MAX_COMPUTERNAME_LENGTH + 1];
    char name[2 * MAX_COMPUTERNAME_LENGTH + 2];
    DWORD length = MAX_COMPUTERNAME_LENGTH + 1;

    if (size == NULL) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    if (!nt31_get_computer_name_ex_w(format, wide, &length))
        return FALSE;
    length = WideCharToMultiByte(CP_ACP, 0, wide, length, name, sizeof(name) - 1, NULL, NULL);
    name[length] = 0;
    if (buffer == NULL || *size <= length) {
        *size = length + 1;
        SetLastError(ERROR_MORE_DATA);
        return FALSE;
    }
    memcpy(buffer, name, length + 1);
    *size = length;
    return TRUE;
}

/* Keeps the DLL that has this code loaded until the process ends, because
   the timer thread runs its code; Windows NT 3.x has no
   FreeLibraryAndExitThread. */
static void pin_module(void) {
    extern IMAGE_DOS_HEADER __ImageBase;
    static LONG pinned;
    HMODULE self = (HMODULE)&__ImageBase;
    char path[MAX_PATH];
    if (self != GetModuleHandleA(NULL) && InterlockedExchange(&pinned, 1) == 0 &&
        GetModuleFileNameA(self, path, MAX_PATH))
        LoadLibraryA(path);
}

BOOL WINAPI nt31_create_timer(PHANDLE result, HANDLE queue, WAITORTIMERCALLBACK callback, PVOID parameter, DWORD due,
                              DWORD period, ULONG flags) {
    queue_timer *timer;
    DWORD id;
    if (queue != NULL) {
        SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
        return FALSE;
    }
    timer = (queue_timer *)HeapAlloc(GetProcessHeap(), 0, sizeof(queue_timer));
    if (timer == NULL)
        return FALSE;
    timer->callback = callback;
    timer->parameter = parameter;
    timer->due = due;
    timer->period = (flags & WT_EXECUTEONLYONCE) ? 0 : period;
    timer->stop = CreateEventA(NULL, TRUE, FALSE, NULL);
    pin_module();
    timer->thread = timer->stop != NULL ? CreateThread(NULL, 0, queue_timer_thread, timer, 0, &id) : NULL;
    if (timer->thread == NULL) {
        if (timer->stop != NULL)
            CloseHandle(timer->stop);
        HeapFree(GetProcessHeap(), 0, timer);
        return FALSE;
    }
    *result = (HANDLE)timer;
    return TRUE;
}

/* With INVALID_HANDLE_VALUE as the completion event, the function waits for
   a callback that runs; a callback must not delete its own timer this way. */
BOOL WINAPI nt31_delete_timer(HANDLE queue, HANDLE handle, HANDLE completion) {
    queue_timer *timer = (queue_timer *)handle;
    if (queue != NULL || timer == NULL) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    SetEvent(timer->stop);
    WaitForSingleObject(timer->thread, INFINITE);
    CloseHandle(timer->thread);
    CloseHandle(timer->stop);
    HeapFree(GetProcessHeap(), 0, timer);
    if (completion != NULL && completion != INVALID_HANDLE_VALUE)
        SetEvent(completion);
    return TRUE;
}

/* RegisterWaitForSingleObject of Windows 2000: a thread for each
   registration waits for the object and calls the callback. */
typedef struct wait_registration {
    HANDLE object;
    WAITORTIMERCALLBACK callback;
    PVOID parameter;
    DWORD milliseconds;
    ULONG flags;
    HANDLE stop;
    HANDLE thread;
    DWORD thread_id;
} wait_registration;

static DWORD WINAPI wait_registration_thread(LPVOID argument) {
    wait_registration *wait = (wait_registration *)argument;
    HANDLE handles[2];
    handles[0] = wait->stop;
    handles[1] = wait->object;
    for (;;) {
        DWORD result = WaitForMultipleObjects(2, handles, FALSE, wait->milliseconds);
        if (result != WAIT_OBJECT_0 + 1 && result != WAIT_TIMEOUT)
            break;
        wait->callback(wait->parameter, result == WAIT_TIMEOUT);
        if (wait->flags & WT_EXECUTEONLYONCE) {
            WaitForSingleObject(wait->stop, INFINITE);
            break;
        }
    }
    return 0;
}

BOOL WINAPI nt31_register_wait(PHANDLE result, HANDLE object, WAITORTIMERCALLBACK callback, PVOID parameter,
                               DWORD milliseconds, ULONG flags) {
    wait_registration *wait = (wait_registration *)HeapAlloc(GetProcessHeap(), 0, sizeof(wait_registration));
    if (wait == NULL)
        return FALSE;
    wait->object = object;
    wait->callback = callback;
    wait->parameter = parameter;
    wait->milliseconds = milliseconds;
    wait->flags = flags;
    wait->stop = CreateEventA(NULL, TRUE, FALSE, NULL);
    pin_module();
    wait->thread =
        wait->stop != NULL ? CreateThread(NULL, 0, wait_registration_thread, wait, 0, &wait->thread_id) : NULL;
    if (wait->thread == NULL) {
        if (wait->stop != NULL)
            CloseHandle(wait->stop);
        HeapFree(GetProcessHeap(), 0, wait);
        return FALSE;
    }
    *result = (HANDLE)wait;
    return TRUE;
}

/* The function waits for a callback that runs, but not in the callback
   itself: there the thread ends after the callback. */
BOOL WINAPI nt31_unregister_wait(HANDLE handle, HANDLE completion) {
    wait_registration *wait = (wait_registration *)handle;
    if (wait == NULL) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    SetEvent(wait->stop);
    if (wait->thread_id != GetCurrentThreadId())
        WaitForSingleObject(wait->thread, INFINITE);
    CloseHandle(wait->thread);
    CloseHandle(wait->stop);
    HeapFree(GetProcessHeap(), 0, wait);
    if (completion != NULL && completion != INVALID_HANDLE_VALUE)
        SetEvent(completion);
    return TRUE;
}

/* GetModuleBaseNameW of psapi.dll: the modules of this process only. */
DWORD WINAPI nt31_get_module_base_name_w(HANDLE process, HMODULE module, LPWSTR name, DWORD size) {
    WCHAR path[MAX_PATH];
    DWORD length, start;
    if (process != GetCurrentProcess() && GetProcessId(process) != GetCurrentProcessId()) {
        SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
        return 0;
    }
    length = GetModuleFileNameW(module, path, MAX_PATH);
    if (length == 0 || size == 0)
        return 0;
    for (start = length; start > 0 && path[start - 1] != L'\\' && path[start - 1] != L'/'; --start)
        ;
    length -= start;
    if (length >= size)
        length = size - 1;
    memcpy(name, path + start, length * sizeof(WCHAR));
    name[length] = 0;
    return length;
}

/* GetCPInfoExW of Windows 2000: GetCPInfo, and the number of the code page
   as its name. */
BOOL WINAPI nt31_get_cp_info_ex_w(UINT codePage, DWORD flags, LPCPINFOEXW info) {
    CPINFO base;
    WCHAR defaultChar;
    if (flags != 0 || info == NULL) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    if (codePage == CP_ACP)
        codePage = GetACP();
    else if (codePage == CP_OEMCP)
        codePage = GetOEMCP();
    if (!GetCPInfo(codePage, &base))
        return FALSE;
    info->MaxCharSize = base.MaxCharSize;
    memcpy(info->DefaultChar, base.DefaultChar, sizeof(info->DefaultChar));
    memcpy(info->LeadByte, base.LeadByte, sizeof(info->LeadByte));
    if (MultiByteToWideChar(codePage, 0, (LPCSTR)base.DefaultChar, -1, &defaultChar, 1) != 1)
        defaultChar = L'?';
    info->UnicodeDefaultChar = defaultChar;
    info->CodePage = codePage;
    wsprintfW(info->CodePageName, L"%u", codePage);
    return TRUE;
}

/* QueueUserWorkItem of Windows 2000: a thread for each work item. */
BOOL WINAPI nt31_queue_work_item(LPTHREAD_START_ROUTINE function, PVOID context, ULONG flags) {
    HANDLE thread;
    DWORD id;
    (void)flags;
    pin_module();
    thread = CreateThread(NULL, 0, function, context, 0, &id);
    if (thread == NULL)
        return FALSE;
    CloseHandle(thread);
    return TRUE;
}

/* WaitOnAddress of Windows 8: the wait looks at the value each
   millisecond, so the wake functions have nothing to do. */
BOOL WINAPI nt31_wait_on_address(volatile VOID *address, PVOID compare, SIZE_T size, DWORD milliseconds) {
    DWORD start = GetTickCount();
    while (memcmp((const void *)address, compare, size) == 0) {
        if (milliseconds != INFINITE && GetTickCount() - start >= milliseconds) {
            SetLastError(ERROR_TIMEOUT);
            return FALSE;
        }
        Sleep(1);
    }
    return TRUE;
}

/* Ordinal comparison of later systems (code units, optionally with the
   upper case of the system). */
int WINAPI nt31_compare_string_ordinal(LPCWCH first, int firstSize, LPCWCH second, int secondSize,
                                       BOOL ignoreCase)
{
    int i;

    if (firstSize < 0)
        firstSize = lstrlenW(first);
    if (secondSize < 0)
        secondSize = lstrlenW(second);
    for (i = 0; i < firstSize && i < secondSize; i++) {
        WCHAR a = first[i], b = second[i];

        if (ignoreCase) {
            CharUpperBuffW(&a, 1);
            CharUpperBuffW(&b, 1);
        }
        if (a != b)
            return a < b ? CSTR_LESS_THAN : CSTR_GREATER_THAN;
    }
    if (firstSize == secondSize)
        return CSTR_EQUAL;
    return firstSize < secondSize ? CSTR_LESS_THAN : CSTR_GREATER_THAN;
}

UINT WINAPI nt31_error_mode(void)
{
    UINT mode = SetErrorMode(0);

    SetErrorMode(mode);
    return mode;
}

DWORD WINAPI nt31_processor_count(void)
{
    SYSTEM_INFO info;

    GetSystemInfo(&info);
    return info.dwNumberOfProcessors;
}

static BOOL wants(LOGICAL_PROCESSOR_RELATIONSHIP wanted, LOGICAL_PROCESSOR_RELATIONSHIP relationship)
{
    return wanted == relationship || wanted == RelationAll;
}

BOOL WINAPI nt31_logical_processor_information_ex(LOGICAL_PROCESSOR_RELATIONSHIP relationship,
                                                  PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX buffer, PDWORD length)
{
    SYSTEM_INFO system;
    SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX entries[2 + 32];
    DWORD count = 0, processor, entry, size;

    GetSystemInfo(&system);
    memset(entries, 0, sizeof(entries));
    if (wants(relationship, RelationProcessorCore)) {
        for (processor = 0; processor < 32; ++processor) {
            if (!(system.dwActiveProcessorMask & ((KAFFINITY)1 << processor)))
                continue;
            entries[count].Relationship = RelationProcessorCore;
            entries[count].Processor.GroupCount = 1;
            entries[count].Processor.GroupMask[0].Mask = (KAFFINITY)1 << processor;
            ++count;
        }
    }
    if (wants(relationship, RelationProcessorPackage)) {
        entries[count].Relationship = RelationProcessorPackage;
        entries[count].Processor.GroupCount = 1;
        entries[count].Processor.GroupMask[0].Mask = system.dwActiveProcessorMask;
        ++count;
    }
    if (wants(relationship, RelationGroup)) {
        entries[count].Relationship = RelationGroup;
        entries[count].Group.MaximumGroupCount = 1;
        entries[count].Group.ActiveGroupCount = 1;
        entries[count].Group.GroupInfo[0].MaximumProcessorCount = (BYTE)system.dwNumberOfProcessors;
        entries[count].Group.GroupInfo[0].ActiveProcessorCount = (BYTE)system.dwNumberOfProcessors;
        entries[count].Group.GroupInfo[0].ActiveProcessorMask = system.dwActiveProcessorMask;
        ++count;
    }
    for (entry = 0; entry < count; ++entry)
        entries[entry].Size = sizeof(entries[0]);
    size = count * sizeof(entries[0]);
    if (!buffer || *length < size) {
        *length = size;
        SetLastError(ERROR_INSUFFICIENT_BUFFER);
        return FALSE;
    }
    memcpy(buffer, entries, size);
    *length = size;
    return TRUE;
}

/* The affinity of a thread is not readable before Windows 7: the mask of
   the process stands for it. */
BOOL WINAPI nt31_get_thread_group_affinity(HANDLE thread, PGROUP_AFFINITY affinity)
{
    DWORD process, system;

    (void)thread;
    if (!GetProcessAffinityMask(GetCurrentProcess(), &process, &system))
        return FALSE;
    memset(affinity, 0, sizeof(*affinity));
    affinity->Mask = process;
    return TRUE;
}

BOOL WINAPI nt31_set_thread_group_affinity(HANDLE thread, const GROUP_AFFINITY *affinity, PGROUP_AFFINITY previous)
{
    DWORD old;

    if (affinity->Group != 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    old = SetThreadAffinityMask(thread, (DWORD)affinity->Mask);
    if (old == 0)
        return FALSE;
    if (previous) {
        memset(previous, 0, sizeof(*previous));
        previous->Mask = old;
    }
    return TRUE;
}

BOOL WINAPI nt31_process_group_affinity(PUSHORT count, PUSHORT groups)
{
    if (!groups || *count < 1) {
        *count = 1;
        SetLastError(ERROR_INSUFFICIENT_BUFFER);
        return FALSE;
    }
    groups[0] = 0;
    *count = 1;
    return TRUE;
}

/* Every locale name is the locale of the user. The case mappings use the
   functions of the system that have the full Unicode tables. */
int WINAPI nt31_lcmap_string_ex(LPCWSTR locale, DWORD flags, LPCWSTR from, int fromSize, LPWSTR to, int toSize)
{
    (void)locale;
    if (flags == LCMAP_UPPERCASE || flags == LCMAP_LOWERCASE) {
        if (fromSize < 0)
            fromSize = lstrlenW(from) + 1;
        if (toSize == 0)
            return fromSize;
        if (toSize < fromSize) {
            SetLastError(ERROR_INSUFFICIENT_BUFFER);
            return 0;
        }
        memcpy(to, from, fromSize * sizeof(WCHAR));
        if (flags == LCMAP_UPPERCASE)
            CharUpperBuffW(to, fromSize);
        else
            CharLowerBuffW(to, fromSize);
        return fromSize;
    }
    return LCMapStringW(LOCALE_USER_DEFAULT, flags, from, fromSize, to, toSize);
}

HRESULT WINAPI nt31_copy_file2(PCWSTR from, PCWSTR to, COPYFILE2_EXTENDED_PARAMETERS *parameters)
{
    BOOL failIfExists = parameters != NULL && (parameters->dwCopyFlags & COPY_FILE_FAIL_IF_EXISTS);

    if (!CopyFileW(from, to, failIfExists))
        return HRESULT_FROM_WIN32(GetLastError());
    return S_OK;
}

#undef LoadLibraryExW
#undef LoadLibraryExA

#define NT31_LOAD_FLAGS_OF_THE_SYSTEM (DONT_RESOLVE_DLL_REFERENCES | 0x00000002 | LOAD_WITH_ALTERED_SEARCH_PATH)

/* Windows NT 3.1 does not know LOAD_WITH_ALTERED_SEARCH_PATH: it searches
   the DLLs that a DLL needs in the directory of the program, the current
   directory, the system directories and PATH, not in the directory of the
   DLL. The directory of the DLL goes in front of PATH during the call. */
static HMODULE load_from_directory_of_dll(LPCWSTR name, HANDLE file, DWORD flags)
{
    DWORD version = GetVersion();
    WCHAR directory[MAX_PATH], *end = NULL, *p;
    WCHAR *old_path = NULL, *new_path;
    DWORD old_size, error;
    HMODULE module;

    if (!(flags & LOAD_WITH_ALTERED_SEARCH_PATH) || LOBYTE(LOWORD(version)) != 3 || HIBYTE(LOWORD(version)) >= 50)
        return LoadLibraryExW(name, file, flags);
    lstrcpynW(directory, name, MAX_PATH);
    for (p = directory; *p != 0; ++p)
        if (*p == L'\\' || *p == L'/')
            end = p;
    if (end == NULL)
        return LoadLibraryExW(name, file, flags & ~LOAD_WITH_ALTERED_SEARCH_PATH);
    *end = 0;
    old_size = GetEnvironmentVariableW(L"PATH", NULL, 0);
    new_path = (WCHAR *)HeapAlloc(GetProcessHeap(), 0, (lstrlenW(directory) + 2 + old_size) * sizeof(WCHAR));
    if (old_size != 0)
        old_path = (WCHAR *)HeapAlloc(GetProcessHeap(), 0, old_size * sizeof(WCHAR));
    if (new_path == NULL || (old_size != 0 && old_path == NULL)) {
        if (new_path != NULL)
            HeapFree(GetProcessHeap(), 0, new_path);
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return NULL;
    }
    lstrcpyW(new_path, directory);
    if (old_size != 0) {
        GetEnvironmentVariableW(L"PATH", old_path, old_size);
        lstrcatW(new_path, L";");
        lstrcatW(new_path, old_path);
    }
    SetEnvironmentVariableW(L"PATH", new_path);
    module = LoadLibraryExW(name, file, flags & ~LOAD_WITH_ALTERED_SEARCH_PATH);
    error = GetLastError();
    SetEnvironmentVariableW(L"PATH", old_path);
    HeapFree(GetProcessHeap(), 0, new_path);
    if (old_path != NULL)
        HeapFree(GetProcessHeap(), 0, old_path);
    SetLastError(error);
    return module;
}

HMODULE WINAPI nt31_LoadLibraryExW(LPCWSTR name, HANDLE file, DWORD flags)
{
    DWORD known = flags & NT31_LOAD_FLAGS_OF_THE_SYSTEM;

    if ((flags & LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR) && name != NULL &&
        (wcschr(name, L'\\') != NULL || wcschr(name, L'/') != NULL))
        known |= LOAD_WITH_ALTERED_SEARCH_PATH;
    return name != NULL ? load_from_directory_of_dll(name, file, known) : LoadLibraryExW(name, file, known);
}

HMODULE WINAPI nt31_LoadLibraryExA(LPCSTR name, HANDLE file, DWORD flags)
{
    DWORD known = flags & NT31_LOAD_FLAGS_OF_THE_SYSTEM;
    WCHAR wide[MAX_PATH];

    if ((flags & LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR) && name != NULL &&
        (strchr(name, '\\') != NULL || strchr(name, '/') != NULL))
        known |= LOAD_WITH_ALTERED_SEARCH_PATH;
    if (name != NULL && (known & LOAD_WITH_ALTERED_SEARCH_PATH) &&
        MultiByteToWideChar(CP_ACP, 0, name, -1, wide, MAX_PATH) != 0)
        return load_from_directory_of_dll(wide, file, known);
    return LoadLibraryExA(name, file, known);
}

#define NT31_LATER_PROCESS_FLAGS \
    (EXTENDED_STARTUPINFO_PRESENT | CREATE_BREAKAWAY_FROM_JOB | BELOW_NORMAL_PRIORITY_CLASS | ABOVE_NORMAL_PRIORITY_CLASS)

/* Without inheritance Windows NT 3.x gives a new process only the values
   of the standard handles of the caller. The process starts suspended and
   gets copies of the non-console handles in its process parameters. */
#define PEB_PROCESS_PARAMETERS 0x10
#define PARAMETERS_STANDARD_INPUT 0x18

static BOOL needs_standard_handles(BOOL inheritHandles, DWORD flags, DWORD startupFlags, HANDLE handles[3])
{
    static const DWORD standard[3] = {STD_INPUT_HANDLE, STD_OUTPUT_HANDLE, STD_ERROR_HANDLE};
    BOOL any = FALSE;
    DWORD mode;
    int i;

    if (LOBYTE(LOWORD(GetVersion())) != 3 || inheritHandles || (startupFlags & STARTF_USESTDHANDLES) ||
        (flags & (DETACHED_PROCESS | CREATE_NEW_CONSOLE)))
        return FALSE;
    for (i = 0; i < 3; i++) {
        handles[i] = GetStdHandle(standard[i]);
        if (handles[i] == INVALID_HANDLE_VALUE || GetConsoleMode(handles[i], &mode))
            handles[i] = NULL;
        if (handles[i] != NULL)
            any = TRUE;
    }
    return any;
}

static void give_standard_handles(HANDLE process, HANDLE handles[3])
{
    typedef LONG(WINAPI *query_function)(HANDLE, int, void *, ULONG, ULONG *);
    query_function query = (query_function)nt31_winapi_lookup("ntdll.dll", "NtQueryInformationProcess", 0);
    struct {
        LONG ExitStatus;
        BYTE *PebBaseAddress;
        ULONG_PTR AffinityMask;
        LONG BasePriority;
        ULONG_PTR UniqueProcessId;
        ULONG_PTR InheritedFromUniqueProcessId;
    } basic;
    BYTE *parameters = NULL;
    DWORD done;
    int i;

    /* ProcessBasicInformation */
    if (query == NULL || query(process, 0, &basic, sizeof(basic), NULL) < 0 ||
        !ReadProcessMemory(process, basic.PebBaseAddress + PEB_PROCESS_PARAMETERS, &parameters, sizeof(parameters),
                           &done) ||
        parameters == NULL)
        return;
    for (i = 0; i < 3; i++) {
        HANDLE copy;

        if (handles[i] == NULL ||
            !DuplicateHandle(GetCurrentProcess(), handles[i], process, &copy, 0, FALSE, DUPLICATE_SAME_ACCESS))
            continue;
        WriteProcessMemory(process, parameters + PARAMETERS_STANDARD_INPUT + i * sizeof(HANDLE), &copy, sizeof(copy),
                           &done);
    }
}

BOOL WINAPI nt31_CreateProcessW(LPCWSTR application, LPWSTR commandLine, LPSECURITY_ATTRIBUTES processSecurity,
                                LPSECURITY_ATTRIBUTES threadSecurity, BOOL inheritHandles, DWORD flags,
                                LPVOID environment, LPCWSTR directory, LPSTARTUPINFOW startup,
                                LPPROCESS_INFORMATION information)
{
    STARTUPINFOW plain = *startup;
    HANDLE handles[3];
    BOOL give;

    plain.cb = sizeof(plain);
    flags &= ~(DWORD)NT31_LATER_PROCESS_FLAGS;
    give = needs_standard_handles(inheritHandles, flags, plain.dwFlags, handles);
    if (!__nt31_CreateProcessW(application, commandLine, processSecurity, threadSecurity, inheritHandles,
                               give ? flags | CREATE_SUSPENDED : flags, environment, directory, &plain, information))
        return FALSE;
    if (give) {
        give_standard_handles(information->hProcess, handles);
        if (!(flags & CREATE_SUSPENDED))
            ResumeThread(information->hThread);
    }
    return TRUE;
}

BOOL WINAPI nt31_CreateProcessA(LPCSTR application, LPSTR commandLine, LPSECURITY_ATTRIBUTES processSecurity,
                                LPSECURITY_ATTRIBUTES threadSecurity, BOOL inheritHandles, DWORD flags,
                                LPVOID environment, LPCSTR directory, LPSTARTUPINFOA startup,
                                LPPROCESS_INFORMATION information)
{
    STARTUPINFOA plain = *startup;
    HANDLE handles[3];
    BOOL give;

    plain.cb = sizeof(plain);
    flags &= ~(DWORD)NT31_LATER_PROCESS_FLAGS;
    give = needs_standard_handles(inheritHandles, flags, plain.dwFlags, handles);
    if (!__nt31_CreateProcessA(application, commandLine, processSecurity, threadSecurity, inheritHandles,
                               give ? flags | CREATE_SUSPENDED : flags, environment, directory, &plain, information))
        return FALSE;
    if (give) {
        give_standard_handles(information->hProcess, handles);
        if (!(flags & CREATE_SUSPENDED))
            ResumeThread(information->hThread);
    }
    return TRUE;
}

struct _PROC_THREAD_ATTRIBUTE_LIST {
    DWORD count;
};

BOOL WINAPI nt31_InitializeProcThreadAttributeList(LPPROC_THREAD_ATTRIBUTE_LIST list, DWORD count, DWORD flags,
                                                   PSIZE_T size)
{
    (void)flags;
    if (list == NULL || *size < sizeof(*list)) {
        *size = sizeof(*list);
        SetLastError(ERROR_INSUFFICIENT_BUFFER);
        return FALSE;
    }
    list->count = count;
    return TRUE;
}

BOOL WINAPI nt31_UpdateProcThreadAttribute(LPPROC_THREAD_ATTRIBUTE_LIST list, DWORD flags, DWORD_PTR attribute,
                                           PVOID value, SIZE_T size, PVOID previous, PSIZE_T returned)
{
    (void)list, (void)flags, (void)attribute, (void)value, (void)size, (void)previous, (void)returned;
    return TRUE;
}

/* The language of the installed system: the language of the version
   resource of ntdll.dll, as Microsoft describes it for the systems before
   Windows 2000. */
static BOOL CALLBACK first_language(HMODULE module, LPCWSTR type, LPCWSTR name, WORD language, LONG_PTR result)
{
    (void)module, (void)type, (void)name;
    *(LANGID *)result = language;
    return FALSE;
}

LANGID WINAPI nt31_system_ui_language(void)
{
    LANGID language = 0;
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");

    if (ntdll != NULL)
        EnumResourceLanguagesW(ntdll, (LPCWSTR)RT_VERSION, MAKEINTRESOURCEW(1), (ENUMRESLANGPROC)first_language,
                               (LONG_PTR)&language);
    return language != 0 ? language : GetSystemDefaultLangID();
}

/* The name of a kernel object without the namespace prefix of Windows 2000
   and later systems, on earlier systems. */
static BOOL nt31_has_object_namespaces(void)
{
    return LOBYTE(LOWORD(GetVersion())) >= 5;
}

/* The length of the namespace prefix at the start of the name, or 0. */
static int nt31_namespace_length(const char *prefix, int (*at)(const void *, int), const void *name)
{
    int i;

    for (i = 0; prefix[i] != 0; i++) {
        int c = at(name, i);
        if ((c >= 'A' && c <= 'Z' ? c + 32 : c) != (prefix[i] >= 'A' && prefix[i] <= 'Z' ? prefix[i] + 32 : prefix[i]))
            return 0;
    }
    return i;
}

static int nt31_wide_at(const void *name, int i) { return ((LPCWSTR)name)[i]; }
static int nt31_narrow_at(const void *name, int i) { return (unsigned char)((LPCSTR)name)[i]; }

static LPCWSTR nt31_object_name_w(LPCWSTR name)
{
    int length;

    if (name == NULL || nt31_has_object_namespaces())
        return name;
    length = nt31_namespace_length("local\\", nt31_wide_at, name);
    if (length == 0)
        length = nt31_namespace_length("global\\", nt31_wide_at, name);
    return name + length;
}

static LPCSTR nt31_object_name_a(LPCSTR name)
{
    int length;

    if (name == NULL || nt31_has_object_namespaces())
        return name;
    length = nt31_namespace_length("local\\", nt31_narrow_at, name);
    if (length == 0)
        length = nt31_namespace_length("global\\", nt31_narrow_at, name);
    return name + length;
}

#undef GetEnvironmentVariableW
#undef GetEnvironmentVariableA
#undef CreateMutexW
#undef CreateMutexA
#undef CreateEventW
#undef CreateEventA
#undef CreateSemaphoreW
#undef CreateSemaphoreA
#undef CreateFileMappingW
#undef CreateFileMappingA
#undef OpenMutexW
#undef OpenMutexA
#undef OpenEventW
#undef OpenEventA
#undef OpenSemaphoreW
#undef OpenSemaphoreA
#undef OpenFileMappingW
#undef OpenFileMappingA

HANDLE WINAPI nt31_CreateMutexW(LPSECURITY_ATTRIBUTES security, BOOL owner, LPCWSTR name)
{
    return CreateMutexW(security, owner, (LPWSTR)nt31_object_name_w(name));
}

HANDLE WINAPI nt31_CreateMutexA(LPSECURITY_ATTRIBUTES security, BOOL owner, LPCSTR name)
{
    return CreateMutexA(security, owner, (LPSTR)nt31_object_name_a(name));
}

HANDLE WINAPI nt31_CreateEventW(LPSECURITY_ATTRIBUTES security, BOOL manual, BOOL initial, LPCWSTR name)
{
    return CreateEventW(security, manual, initial, (LPWSTR)nt31_object_name_w(name));
}

HANDLE WINAPI nt31_CreateEventA(LPSECURITY_ATTRIBUTES security, BOOL manual, BOOL initial, LPCSTR name)
{
    return CreateEventA(security, manual, initial, (LPSTR)nt31_object_name_a(name));
}

HANDLE WINAPI nt31_CreateSemaphoreW(LPSECURITY_ATTRIBUTES security, LONG initial, LONG maximum, LPCWSTR name)
{
    return CreateSemaphoreW(security, initial, maximum, (LPWSTR)nt31_object_name_w(name));
}

HANDLE WINAPI nt31_CreateSemaphoreA(LPSECURITY_ATTRIBUTES security, LONG initial, LONG maximum, LPCSTR name)
{
    return CreateSemaphoreA(security, initial, maximum, (LPSTR)nt31_object_name_a(name));
}

HANDLE WINAPI nt31_CreateFileMappingW(HANDLE file, LPSECURITY_ATTRIBUTES security, DWORD protection, DWORD high, DWORD low, LPCWSTR name)
{
    return CreateFileMappingW(file, security, protection, high, low, (LPWSTR)nt31_object_name_w(name));
}

HANDLE WINAPI nt31_CreateFileMappingA(HANDLE file, LPSECURITY_ATTRIBUTES security, DWORD protection, DWORD high, DWORD low, LPCSTR name)
{
    return CreateFileMappingA(file, security, protection, high, low, (LPSTR)nt31_object_name_a(name));
}

HANDLE WINAPI nt31_OpenMutexW(DWORD access, BOOL inherit, LPCWSTR name)
{
    return OpenMutexW(access, inherit, (LPWSTR)nt31_object_name_w(name));
}

HANDLE WINAPI nt31_OpenMutexA(DWORD access, BOOL inherit, LPCSTR name)
{
    return OpenMutexA(access, inherit, (LPSTR)nt31_object_name_a(name));
}

HANDLE WINAPI nt31_OpenEventW(DWORD access, BOOL inherit, LPCWSTR name)
{
    return OpenEventW(access, inherit, (LPWSTR)nt31_object_name_w(name));
}

HANDLE WINAPI nt31_OpenEventA(DWORD access, BOOL inherit, LPCSTR name)
{
    return OpenEventA(access, inherit, (LPSTR)nt31_object_name_a(name));
}

HANDLE WINAPI nt31_OpenSemaphoreW(DWORD access, BOOL inherit, LPCWSTR name)
{
    return OpenSemaphoreW(access, inherit, (LPWSTR)nt31_object_name_w(name));
}

HANDLE WINAPI nt31_OpenSemaphoreA(DWORD access, BOOL inherit, LPCSTR name)
{
    return OpenSemaphoreA(access, inherit, (LPSTR)nt31_object_name_a(name));
}

HANDLE WINAPI nt31_OpenFileMappingW(DWORD access, BOOL inherit, LPCWSTR name)
{
    return OpenFileMappingW(access, inherit, (LPWSTR)nt31_object_name_w(name));
}

HANDLE WINAPI nt31_OpenFileMappingA(DWORD access, BOOL inherit, LPCSTR name)
{
    return OpenFileMappingA(access, inherit, (LPSTR)nt31_object_name_a(name));
}

DWORD WINAPI nt31_GetEnvironmentVariableW(LPCWSTR name, LPWSTR buffer, DWORD size)
{
    DWORD length;

    if (LOBYTE(LOWORD(GetVersion())) >= 4)
        return GetEnvironmentVariableW(name, buffer, size);
    SetLastError(NO_ERROR);
    length = GetEnvironmentVariableW(name, buffer, size);
    if (length == 0 && GetLastError() == NO_ERROR)
        SetLastError(ERROR_ENVVAR_NOT_FOUND);
    return length;
}

DWORD WINAPI nt31_GetEnvironmentVariableA(LPCSTR name, LPSTR buffer, DWORD size)
{
    DWORD length;

    if (LOBYTE(LOWORD(GetVersion())) >= 4)
        return GetEnvironmentVariableA(name, buffer, size);
    SetLastError(NO_ERROR);
    length = GetEnvironmentVariableA(name, buffer, size);
    if (length == 0 && GetLastError() == NO_ERROR)
        SetLastError(ERROR_ENVVAR_NOT_FOUND);
    return length;
}

LPWCH WINAPI nt31_environment_strings_w(void) {
    LPSTR block = (LPSTR)GetEnvironmentStrings();
    LPWCH copy;
    int length = 0, wide;
    if (block == NULL)
        return NULL;
    while (block[length] != 0 || block[length + 1] != 0)
        length++;
    length += 2;
    wide = MultiByteToWideChar(CP_ACP, 0, block, length, NULL, 0);
    copy = (LPWCH)HeapAlloc(GetProcessHeap(), 0, wide * sizeof(WCHAR));
    if (copy != NULL)
        MultiByteToWideChar(CP_ACP, 0, block, length, copy, wide);
    else
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
    return copy;
}

BOOL WINAPI nt31_free_environment_strings_w(LPWCH block) { return HeapFree(GetProcessHeap(), 0, block); }

DWORD WINAPI nt31_wnet_format_network_name(LPCWSTR name, LPWSTR buffer, LPDWORD length) {
    DWORD needed;

    if (name == NULL || length == NULL)
        return ERROR_INVALID_PARAMETER;
    needed = (DWORD)lstrlenW(name) + 1;
    if (buffer == NULL || *length < needed) {
        *length = needed;
        return ERROR_MORE_DATA;
    }
    lstrcpyW(buffer, name);
    return NO_ERROR;
}

/* Splits a command line as CommandLineToArgvW does. With text, the
   arguments are written there; the result is their count. */
static int split_command_line(LPCWSTR line, LPWSTR *argv, LPWSTR text, int *characters) {
    int count = 0, length = 0;
    LPCWSTR p = line;

    if (*p == L'"') {
        for (++p; *p != 0 && *p != L'"'; ++p)
            if (text != NULL)
                text[length++] = *p;
            else
                ++length;
        if (*p == L'"')
            ++p;
    } else {
        for (; *p != 0 && *p != L' ' && *p != L'\t'; ++p)
            if (text != NULL)
                text[length++] = *p;
            else
                ++length;
    }
    if (argv != NULL)
        argv[0] = text;
    if (text != NULL)
        text[length] = 0;
    ++length;
    count = 1;
    for (;;) {
        int quoted = 0, start;

        while (*p == L' ' || *p == L'\t')
            ++p;
        if (*p == 0)
            break;
        start = length;
        while (*p != 0 && (quoted || (*p != L' ' && *p != L'\t'))) {
            int backslashes = 0;

            while (*p == L'\\') {
                ++backslashes;
                ++p;
            }
            if (*p == L'"') {
                int i;
                for (i = 0; i < backslashes / 2; ++i)
                    if (text != NULL)
                        text[length++] = L'\\';
                    else
                        ++length;
                if (backslashes % 2 != 0) {
                    if (text != NULL)
                        text[length] = L'"';
                    ++length;
                } else if (quoted && p[1] == L'"') {
                    if (text != NULL)
                        text[length] = L'"';
                    ++length;
                    ++p;
                    quoted = 0;
                } else {
                    quoted = !quoted;
                }
                ++p;
            } else {
                for (; backslashes > 0; --backslashes)
                    if (text != NULL)
                        text[length++] = L'\\';
                    else
                        ++length;
                if (*p != 0 && (quoted || (*p != L' ' && *p != L'\t'))) {
                    if (text != NULL)
                        text[length] = *p;
                    ++length;
                    ++p;
                }
            }
        }
        if (argv != NULL)
            argv[count] = text + start;
        if (text != NULL)
            text[length] = 0;
        ++length;
        ++count;
    }
    *characters = length;
    return count;
}

/* CommandLineToArgvW of Windows NT 3.5 and later: one block of LocalAlloc
   with the pointers and the strings, which the caller frees with
   LocalFree. An empty command line gives the path of the program. */
LPWSTR *WINAPI nt31_command_line_to_argv(LPCWSTR commandLine, int *count) {
    WCHAR program[MAX_PATH];
    LPWSTR *argv;
    int characters, arguments;

    if (count == NULL) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return NULL;
    }
    if (commandLine == NULL || *commandLine == 0) {
        DWORD length = GetModuleFileNameW(NULL, program, MAX_PATH);
        program[length < MAX_PATH ? length : MAX_PATH - 1] = 0;
        commandLine = program;
        argv = (LPWSTR *)LocalAlloc(LMEM_FIXED, 2 * sizeof(LPWSTR) + (lstrlenW(program) + 1) * sizeof(WCHAR));
        if (argv == NULL)
            return NULL;
        argv[0] = (LPWSTR)(argv + 2);
        argv[1] = NULL;
        lstrcpyW(argv[0], program);
        *count = 1;
        return argv;
    }
    arguments = split_command_line(commandLine, NULL, NULL, &characters);
    argv = (LPWSTR *)LocalAlloc(LMEM_FIXED, (arguments + 1) * sizeof(LPWSTR) + characters * sizeof(WCHAR));
    if (argv == NULL)
        return NULL;
    split_command_line(commandLine, argv, (LPWSTR)(argv + arguments + 1), &characters);
    argv[arguments] = NULL;
    *count = arguments;
    return argv;
}

/* GetModuleHandleEx before Windows XP. A module that is not pinned and
   not taken with an unchanged reference count gets a reference, as with
   LoadLibrary. */
static BOOL module_handle_ex(DWORD flags, LPCVOID name, BOOL wide, HMODULE *module) {
    HMODULE result;
    if (module == NULL) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    *module = NULL;
    if (flags & GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS) {
        MEMORY_BASIC_INFORMATION information;
        if (VirtualQuery(name, &information, sizeof(information)) == 0 || information.AllocationBase == NULL) {
            SetLastError(ERROR_MOD_NOT_FOUND);
            return FALSE;
        }
        result = (HMODULE)information.AllocationBase;
    } else {
        result = wide ? GetModuleHandleW((LPCWSTR)name) : GetModuleHandleA((LPCSTR)name);
        if (result == NULL)
            return FALSE;
    }
    if (!(flags & (GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT | GET_MODULE_HANDLE_EX_FLAG_PIN))) {
        WCHAR path[MAX_PATH];
        if (GetModuleFileNameW(result, path, MAX_PATH) == 0 || LoadLibraryW(path) == NULL)
            return FALSE;
    }
    *module = result;
    return TRUE;
}

BOOL WINAPI nt31_get_module_handle_ex_a(DWORD flags, LPCSTR name, HMODULE *module) {
    return module_handle_ex(flags, name, FALSE, module);
}

BOOL WINAPI nt31_get_module_handle_ex_w(DWORD flags, LPCWSTR name, HMODULE *module) {
    return module_handle_ex(flags, name, TRUE, module);
}

#undef RegQueryInfoKeyW
#undef RegQueryInfoKeyA
/* RegQueryInfoKey of Windows NT 3.x writes each of its results: a NULL
   pointer, which later systems allow for a result that the caller does not
   need, ends in an access violation. The wrapper gives the system its own
   variables for these. */
LONG WINAPI nt31_RegQueryInfoKeyW(HKEY key, LPWSTR className, LPDWORD classSize, LPDWORD reserved,
                                  LPDWORD subKeys, LPDWORD maxSubKey, LPDWORD maxClass, LPDWORD values,
                                  LPDWORD maxValueName, LPDWORD maxValue, LPDWORD securityDescriptor,
                                  PFILETIME lastWrite)
{
    WCHAR own_class[MAX_PATH];
    DWORD own_class_size = MAX_PATH, unused[8];
    FILETIME own_time;

    if (LOBYTE(LOWORD(GetVersion())) >= 4)
        return RegQueryInfoKeyW(key, className, classSize, reserved, subKeys, maxSubKey, maxClass, values,
                                maxValueName, maxValue, securityDescriptor, lastWrite);
    if (className == NULL) {
        className = own_class;
        classSize = &own_class_size;
    }
    return RegQueryInfoKeyW(key, className, classSize, reserved, subKeys ? subKeys : &unused[0],
                            maxSubKey ? maxSubKey : &unused[1], maxClass ? maxClass : &unused[2],
                            values ? values : &unused[3], maxValueName ? maxValueName : &unused[4],
                            maxValue ? maxValue : &unused[5], securityDescriptor ? securityDescriptor : &unused[6],
                            lastWrite ? lastWrite : &own_time);
}

LONG WINAPI nt31_RegQueryInfoKeyA(HKEY key, LPSTR className, LPDWORD classSize, LPDWORD reserved, LPDWORD subKeys,
                                  LPDWORD maxSubKey, LPDWORD maxClass, LPDWORD values, LPDWORD maxValueName,
                                  LPDWORD maxValue, LPDWORD securityDescriptor, PFILETIME lastWrite)
{
    CHAR own_class[MAX_PATH];
    DWORD own_class_size = MAX_PATH, unused[8];
    FILETIME own_time;

    if (LOBYTE(LOWORD(GetVersion())) >= 4)
        return RegQueryInfoKeyA(key, className, classSize, reserved, subKeys, maxSubKey, maxClass, values,
                                maxValueName, maxValue, securityDescriptor, lastWrite);
    if (className == NULL) {
        className = own_class;
        classSize = &own_class_size;
    }
    return RegQueryInfoKeyA(key, className, classSize, reserved, subKeys ? subKeys : &unused[0],
                            maxSubKey ? maxSubKey : &unused[1], maxClass ? maxClass : &unused[2],
                            values ? values : &unused[3], maxValueName ? maxValueName : &unused[4],
                            maxValue ? maxValue : &unused[5], securityDescriptor ? securityDescriptor : &unused[6],
                            lastWrite ? lastWrite : &own_time);
}

/* SignalObjectAndWait of Windows NT 4.0: the object is an event, a mutex or
   a semaphore; the signal and the wait are two calls, not one. */
DWORD WINAPI nt31_signal_object_and_wait(HANDLE signal, HANDLE wait, DWORD milliseconds, BOOL alertable)
{
    if (!SetEvent(signal) && !ReleaseMutex(signal) && !ReleaseSemaphore(signal, 1, NULL))
        return WAIT_FAILED;
    return WaitForSingleObjectEx(wait, milliseconds, alertable);
}
