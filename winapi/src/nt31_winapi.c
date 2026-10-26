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

/* VerSetConditionMask and VerifyVersionInfo of Windows 2000, with the version
   that GetVersionEx gives.

   The mask has three bits for each field, at the place of the bit of the
   field in the field mask. The version numbers are compared in the order
   major version, minor version, service pack: while two numbers are equal
   the next field decides, and a number that differs decides with the
   condition of the most significant field. The build number and the
   platform are conditions of their own. Product type and suite are not
   known on Windows NT 3.x: a request for them fails. */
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
/* Windows NT 3.x and 4.0 do not keep the SSE registers of a thread: the
   processor then refuses each SSE instruction. */
BOOL WINAPI nt31_SystemKeepsSSE(void) {
    static int state;
    if (state == 0) {
        state = 1;
        __try {
            /* xorps %xmm0, %xmm0 */
            __asm__ volatile(".byte 0x0f, 0x57, 0xc0");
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
    int length = GetLocaleInfoW(locale, type, wide, sizeof(wide) / sizeof(wide[0]));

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

HMODULE WINAPI nt31_LoadLibraryExW(LPCWSTR name, HANDLE file, DWORD flags)
{
    DWORD known = flags & NT31_LOAD_FLAGS_OF_THE_SYSTEM;

    if ((flags & LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR) && name != NULL &&
        (wcschr(name, L'\\') != NULL || wcschr(name, L'/') != NULL))
        known |= LOAD_WITH_ALTERED_SEARCH_PATH;
    return LoadLibraryExW(name, file, known);
}

HMODULE WINAPI nt31_LoadLibraryExA(LPCSTR name, HANDLE file, DWORD flags)
{
    DWORD known = flags & NT31_LOAD_FLAGS_OF_THE_SYSTEM;

    if ((flags & LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR) && name != NULL &&
        (strchr(name, '\\') != NULL || strchr(name, '/') != NULL))
        known |= LOAD_WITH_ALTERED_SEARCH_PATH;
    return LoadLibraryExA(name, file, known);
}

#undef CreateProcessW
#undef CreateProcessA

#define NT31_LATER_PROCESS_FLAGS \
    (EXTENDED_STARTUPINFO_PRESENT | CREATE_BREAKAWAY_FROM_JOB | BELOW_NORMAL_PRIORITY_CLASS | ABOVE_NORMAL_PRIORITY_CLASS)

BOOL WINAPI nt31_CreateProcessW(LPCWSTR application, LPWSTR commandLine, LPSECURITY_ATTRIBUTES processSecurity,
                                LPSECURITY_ATTRIBUTES threadSecurity, BOOL inheritHandles, DWORD flags,
                                LPVOID environment, LPCWSTR directory, LPSTARTUPINFOW startup,
                                LPPROCESS_INFORMATION information)
{
    STARTUPINFOW plain = *startup;

    plain.cb = sizeof(plain);
    return CreateProcessW(application, commandLine, processSecurity, threadSecurity, inheritHandles,
                          flags & ~(DWORD)NT31_LATER_PROCESS_FLAGS, environment, directory, &plain, information);
}

BOOL WINAPI nt31_CreateProcessA(LPCSTR application, LPSTR commandLine, LPSECURITY_ATTRIBUTES processSecurity,
                                LPSECURITY_ATTRIBUTES threadSecurity, BOOL inheritHandles, DWORD flags,
                                LPVOID environment, LPCSTR directory, LPSTARTUPINFOA startup,
                                LPPROCESS_INFORMATION information)
{
    STARTUPINFOA plain = *startup;

    plain.cb = sizeof(plain);
    return CreateProcessA(application, commandLine, processSecurity, threadSecurity, inheritHandles,
                          flags & ~(DWORD)NT31_LATER_PROCESS_FLAGS, environment, directory, &plain, information);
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
