#ifndef NT31_WINAPI_WIN_H
#define NT31_WINAPI_WIN_H
/* Names of later SDK versions for ported programs, after <windows.h>.

   A function that Windows NT 3.51 has, but the import libraries of the
   Windows NT 3.1 SDK do not, is looked up at run time (nt31_winapi.c): the
   program still loads on a system without it and uses the fallback. */
#include <nt31_utf8.h>
/* The socket error codes: later SDK versions have them in <winerror.h>,
   the socket types only in <winsock.h> and <winsock2.h>. The same
   definitions as in <winsock.h>, so that both headers can be used. */
#ifndef WSABASEERR
#define WSABASEERR 10000
#define WSAEINTR (WSABASEERR+4)
#define WSAEBADF (WSABASEERR+9)
#define WSAEACCES (WSABASEERR+13)
#define WSAEFAULT (WSABASEERR+14)
#define WSAEINVAL (WSABASEERR+22)
#define WSAEMFILE (WSABASEERR+24)
#define WSAEWOULDBLOCK (WSABASEERR+35)
#define WSAEINPROGRESS (WSABASEERR+36)
#define WSAEALREADY (WSABASEERR+37)
#define WSAENOTSOCK (WSABASEERR+38)
#define WSAEDESTADDRREQ (WSABASEERR+39)
#define WSAEMSGSIZE (WSABASEERR+40)
#define WSAEPROTOTYPE (WSABASEERR+41)
#define WSAENOPROTOOPT (WSABASEERR+42)
#define WSAEPROTONOSUPPORT (WSABASEERR+43)
#define WSAESOCKTNOSUPPORT (WSABASEERR+44)
#define WSAEOPNOTSUPP (WSABASEERR+45)
#define WSAEPFNOSUPPORT (WSABASEERR+46)
#define WSAEAFNOSUPPORT (WSABASEERR+47)
#define WSAEADDRINUSE (WSABASEERR+48)
#define WSAEADDRNOTAVAIL (WSABASEERR+49)
#define WSAENETDOWN (WSABASEERR+50)
#define WSAENETUNREACH (WSABASEERR+51)
#define WSAENETRESET (WSABASEERR+52)
#define WSAECONNABORTED (WSABASEERR+53)
#define WSAECONNRESET (WSABASEERR+54)
#define WSAENOBUFS (WSABASEERR+55)
#define WSAEISCONN (WSABASEERR+56)
#define WSAENOTCONN (WSABASEERR+57)
#define WSAESHUTDOWN (WSABASEERR+58)
#define WSAETOOMANYREFS (WSABASEERR+59)
#define WSAETIMEDOUT (WSABASEERR+60)
#define WSAECONNREFUSED (WSABASEERR+61)
#define WSAELOOP (WSABASEERR+62)
#define WSAENAMETOOLONG (WSABASEERR+63)
#define WSAEHOSTDOWN (WSABASEERR+64)
#define WSAEHOSTUNREACH (WSABASEERR+65)
#define WSAENOTEMPTY (WSABASEERR+66)
#define WSAEPROCLIM (WSABASEERR+67)
#define WSAEUSERS (WSABASEERR+68)
#define WSAEDQUOT (WSABASEERR+69)
#define WSAESTALE (WSABASEERR+70)
#define WSAEREMOTE (WSABASEERR+71)
#define WSAEDISCON (WSABASEERR+101)
#define WSASYSNOTREADY (WSABASEERR+91)
#define WSAVERNOTSUPPORTED (WSABASEERR+92)
#define WSANOTINITIALISED (WSABASEERR+93)
#define WSAHOST_NOT_FOUND (WSABASEERR+1001)
#define WSATRY_AGAIN (WSABASEERR+1002)
#define WSANO_RECOVERY (WSABASEERR+1003)
#define WSANO_DATA (WSABASEERR+1004)
#define WSANO_ADDRESS WSANO_DATA
#endif
#include <nt31_winapi_gui.h>
#include <nt31_winapi_user.h>

#ifndef LOAD_WITH_ALTERED_SEARCH_PATH
#define LOAD_WITH_ALTERED_SEARCH_PATH 0x00000008
#endif
#ifndef LOAD_LIBRARY_AS_DATAFILE
#define LOAD_LIBRARY_AS_DATAFILE 0x00000002
#endif
#ifndef ERROR_UNSUPPORTED_TYPE
#define ERROR_UNSUPPORTED_TYPE 1630L
#endif
#ifndef ERROR_INVALID_DLL
#define ERROR_INVALID_DLL 1154L
#endif
#ifndef ERROR_DLL_NOT_FOUND
#define ERROR_DLL_NOT_FOUND 1157L
#endif
typedef ULONG_PTR KAFFINITY;
/* As in later SDK versions: the names for unions and structures without a
   name, which this compiler has. */
#ifndef DUMMYUNIONNAME
#define DUMMYUNIONNAME
#define DUMMYUNIONNAME2
#define DUMMYSTRUCTNAME
#define DUMMYSTRUCTNAME2
#endif
/* Console modes and mouse events of later systems; Windows NT 3.x does not
   know them. */
#ifndef ENABLE_INSERT_MODE
#define ENABLE_INSERT_MODE 0x0020
#define ENABLE_QUICK_EDIT_MODE 0x0040
#define ENABLE_EXTENDED_FLAGS 0x0080
#endif
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#define ENABLE_VIRTUAL_TERMINAL_INPUT 0x0200
#endif
#ifndef COMMON_LVB_LEADING_BYTE
#define COMMON_LVB_LEADING_BYTE 0x0100
#define COMMON_LVB_TRAILING_BYTE 0x0200
#define COMMON_LVB_GRID_HORIZONTAL 0x0400
#define COMMON_LVB_GRID_LVERTICAL 0x0800
#define COMMON_LVB_GRID_RVERTICAL 0x1000
#define COMMON_LVB_REVERSE_VIDEO 0x4000
#define COMMON_LVB_UNDERSCORE 0x8000
#endif
/* <winnls.h> of later SDK versions: the two halves of a character above
   U+FFFF in UTF-16. */
#ifndef IS_HIGH_SURROGATE
#define IS_HIGH_SURROGATE(c) ((c) >= 0xD800 && (c) <= 0xDBFF)
#define IS_LOW_SURROGATE(c) ((c) >= 0xDC00 && (c) <= 0xDFFF)
#define IS_SURROGATE_PAIR(high, low) (IS_HIGH_SURROGATE(high) && IS_LOW_SURROGATE(low))
#endif
/* <winnt.h> of later SDK versions has this status code. */
#ifndef STATUS_ASSERTION_FAILURE
#define STATUS_ASSERTION_FAILURE ((DWORD)0xC0000420L)
#endif
#ifndef ERROR_GRACEFUL_DISCONNECT
#define ERROR_GRACEFUL_DISCONNECT 1226L
#endif
#ifndef ERROR_DEVICE_REQUIRES_CLEANING
#define ERROR_DEVICE_REQUIRES_CLEANING 1165L
#define ERROR_DEVICE_DOOR_OPEN 1166L
#endif
#ifndef ERROR_ADDRESS_ALREADY_ASSOCIATED
#define ERROR_ADDRESS_ALREADY_ASSOCIATED 1227L
#define ERROR_ADDRESS_NOT_ASSOCIATED 1228L
#endif
#ifndef ERROR_CANT_RESOLVE_FILENAME
#define ERROR_CANT_RESOLVE_FILENAME 1921L
#endif
#ifndef ERROR_REPARSE_TAG_MISMATCH
#define ERROR_REPARSE_TAG_MISMATCH 4394L
#endif
/* A token class of Windows 8: GetTokenInformation of earlier systems
   fails for it. */
#define TokenIsAppContainer ((TOKEN_INFORMATION_CLASS)29)
#ifndef STATUS_INVALID_HANDLE
#define STATUS_INVALID_HANDLE ((DWORD)0xC0000008L)
#endif
#ifndef _QUOTA_LIMITS_DEFINED
#define _QUOTA_LIMITS_DEFINED
typedef struct _QUOTA_LIMITS {
    SIZE_T PagedPoolLimit;
    SIZE_T NonPagedPoolLimit;
    SIZE_T MinimumWorkingSetSize;
    SIZE_T MaximumWorkingSetSize;
    SIZE_T PagefileLimit;
    LARGE_INTEGER TimeLimit;
} QUOTA_LIMITS, *PQUOTA_LIMITS;
#endif
#ifndef MOUSE_WHEELED
#define MOUSE_WHEELED 0x0004
#define MOUSE_HWHEELED 0x0008
#endif
typedef struct _CONSOLE_FONT_INFOEX {
    ULONG cbSize;
    DWORD nFont;
    COORD dwFontSize;
    UINT FontFamily;
    UINT FontWeight;
    WCHAR FaceName[32];
} CONSOLE_FONT_INFOEX, *PCONSOLE_FONT_INFOEX;
typedef struct _CONSOLE_SCREEN_BUFFER_INFOEX {
    ULONG cbSize;
    COORD dwSize;
    COORD dwCursorPosition;
    WORD wAttributes;
    SMALL_RECT srWindow;
    COORD dwMaximumWindowSize;
    WORD wPopupAttributes;
    BOOL bFullscreenSupported;
    COLORREF ColorTable[16];
} CONSOLE_SCREEN_BUFFER_INFOEX, *PCONSOLE_SCREEN_BUFFER_INFOEX;
/* The 64-bit helper macros of <winnt.h>. */
#ifndef Int32x32To64
#define Int32x32To64(a, b) ((LONGLONG)(LONG)(a) * (LONGLONG)(LONG)(b))
#define UInt32x32To64(a, b) ((ULONGLONG)(DWORD)(a) * (ULONGLONG)(DWORD)(b))
#define Int64ShllMod32(a, b) ((ULONGLONG)(a) << (b))
#define Int64ShraMod32(a, b) ((LONGLONG)(a) >> (b))
#define Int64ShrlMod32(a, b) ((ULONGLONG)(a) >> (b))
#endif
#ifndef HKEY_CURRENT_CONFIG
#define HKEY_CURRENT_CONFIG ((HKEY)0x80000005)
#define HKEY_DYN_DATA ((HKEY)0x80000006)
#endif
#ifndef EXCEPTION_GUARD_PAGE
#define EXCEPTION_GUARD_PAGE ((DWORD)0x80000001L)
#define EXCEPTION_INVALID_HANDLE ((DWORD)0xC0000008L)
#endif
typedef enum _COMPUTER_NAME_FORMAT {
    ComputerNameNetBIOS,
    ComputerNameDnsHostname,
    ComputerNameDnsDomain,
    ComputerNameDnsFullyQualified,
    ComputerNamePhysicalNetBIOS,
    ComputerNamePhysicalDnsHostname,
    ComputerNamePhysicalDnsDomain,
    ComputerNamePhysicalDnsFullyQualified,
    ComputerNameMax
} COMPUTER_NAME_FORMAT;
typedef VOID(CALLBACK *WAITORTIMERCALLBACK)(PVOID parameter, BOOLEAN timerOrWaitFired);
#define WT_EXECUTEDEFAULT 0x00000000
#define WT_EXECUTEINWAITTHREAD 0x00000004
#define WT_EXECUTEINTIMERTHREAD 0x00000020
#define WT_EXECUTEONLYONCE 0x00000008
#define WT_EXECUTELONGFUNCTION 0x00000010
/* GetCPInfoExW of Windows 2000. */
typedef struct _cpinfoexW {
    UINT MaxCharSize;
    BYTE DefaultChar[MAX_DEFAULTCHAR];
    BYTE LeadByte[MAX_LEADBYTES];
    WCHAR UnicodeDefaultChar;
    UINT CodePage;
    WCHAR CodePageName[MAX_PATH];
} CPINFOEXW, *LPCPINFOEXW;
#ifdef __cplusplus
extern "C" {
#endif
BOOL WINAPI nt31_create_timer(PHANDLE timer, HANDLE queue, WAITORTIMERCALLBACK callback, PVOID parameter, DWORD due,
                              DWORD period, ULONG flags);
BOOL WINAPI nt31_delete_timer(HANDLE queue, HANDLE timer, HANDLE completion);
BOOL WINAPI nt31_register_wait(PHANDLE result, HANDLE object, WAITORTIMERCALLBACK callback, PVOID parameter,
                               DWORD milliseconds, ULONG flags);
BOOL WINAPI nt31_unregister_wait(HANDLE wait, HANDLE completion);
BOOL WINAPI nt31_queue_work_item(LPTHREAD_START_ROUTINE function, PVOID context, ULONG flags);
DWORD WINAPI nt31_get_module_base_name_w(HANDLE process, HMODULE module, LPWSTR name, DWORD size);
BOOL WINAPI nt31_get_cp_info_ex_w(UINT codePage, DWORD flags, LPCPINFOEXW info);
BOOL WINAPI nt31_wait_on_address(volatile VOID *address, PVOID compare, SIZE_T size, DWORD milliseconds);
BOOL WINAPI nt31_get_computer_name_ex_w(int format, LPWSTR buffer, LPDWORD size);
int WINAPI nt31_get_locale_info_w(LCID locale, DWORD type, LPWSTR data, int size);
int WINAPI nt31_get_locale_info_a(LCID locale, DWORD type, LPSTR data, int size);
BOOL WINAPI nt31_get_computer_name_ex_a(int format, LPSTR buffer, LPDWORD size);
#ifdef __cplusplus
}
#endif
#ifndef INHERITED_ACE
#define INHERITED_ACE 0x10
#endif
#ifndef LR_LOADMAP3DCOLORS
#define LR_LOADMAP3DCOLORS 0x1000
#endif

/* Names and types of later SDK versions for the file system, the registry
   and the native interface. */
#ifndef NTSYSAPI
#define NTSYSAPI DECLSPEC_IMPORT
#endif
#ifndef IO_REPARSE_TAG_MOUNT_POINT
#define IO_REPARSE_TAG_MOUNT_POINT 0xA0000003L
#endif
#define IO_REPARSE_TAG_RESERVED_ZERO 0
#define IsReparseTagMicrosoft(tag) ((tag) & 0x80000000)
#define FSCTL_GET_COMPRESSION 0x0009003C
#define FSCTL_SET_COMPRESSION 0x0009C040
#define FSCTL_SET_REPARSE_POINT 0x000900A4
/* The ranges of a sparse file (Windows 2000); Windows NT 3.x does not know
   the request. */
#define FSCTL_QUERY_ALLOCATED_RANGES 0x000940CF
typedef struct _FILE_ALLOCATED_RANGE_BUFFER {
    LARGE_INTEGER FileOffset;
    LARGE_INTEGER Length;
} FILE_ALLOCATED_RANGE_BUFFER, *PFILE_ALLOCATED_RANGE_BUFFER;
#define FSCTL_GET_REPARSE_POINT 0x000900A8
#define FSCTL_DELETE_REPARSE_POINT 0x000900AC
#define COMPRESSION_FORMAT_NONE 0x0000
#define COMPRESSION_FORMAT_DEFAULT 0x0001
#ifndef FS_FILE_COMPRESSION
#define FS_FILE_COMPRESSION 0x00000010
#endif
#ifndef FS_VOL_IS_COMPRESSED
#define FS_VOL_IS_COMPRESSED 0x00008000
#endif
#define FS_FILE_ENCRYPTION 0x00020000
#ifndef ERROR_SYMLINK_CLASS_DISABLED
#define ERROR_SYMLINK_CLASS_DISABLED 1463L
#endif
#ifndef ERROR_SYMLINK_NOT_SUPPORTED
#define ERROR_SYMLINK_NOT_SUPPORTED 1464L
#endif
#ifndef ERROR_CANT_ACCESS_FILE
#define ERROR_CANT_ACCESS_FILE 1920L
#endif
#ifndef LOCALE_SLOCALIZEDDISPLAYNAME
#define LOCALE_SLOCALIZEDDISPLAYNAME 0x00000002
#endif
typedef UINT *LPUINT;

/* GetNumberFormat (Windows NT 3.5 and later). */
typedef struct _numberfmtA {
    UINT NumDigits;
    UINT LeadingZero;
    UINT Grouping;
    LPSTR lpDecimalSep;
    LPSTR lpThousandSep;
    UINT NegativeOrder;
} NUMBERFMTA, *LPNUMBERFMTA;
typedef struct _numberfmtW {
    UINT NumDigits;
    UINT LeadingZero;
    UINT Grouping;
    LPWSTR lpDecimalSep;
    LPWSTR lpThousandSep;
    UINT NegativeOrder;
} NUMBERFMTW, *LPNUMBERFMTW;
#ifdef UNICODE
typedef NUMBERFMTW NUMBERFMT, *LPNUMBERFMT;
#else
typedef NUMBERFMTA NUMBERFMT, *LPNUMBERFMT;
#endif
#ifdef __cplusplus
extern "C"
#endif
int WINAPI nt31_copy_number_w(LPCWSTR value, LPWSTR result, int size);

typedef enum _FINDEX_INFO_LEVELS { FindExInfoStandard, FindExInfoBasic, FindExInfoMaxInfoLevel } FINDEX_INFO_LEVELS;
typedef enum _FINDEX_SEARCH_OPS {
    FindExSearchNameMatch,
    FindExSearchLimitToDirectories,
    FindExSearchLimitToDevices,
    FindExSearchMaxSearchOp
} FINDEX_SEARCH_OPS;
#define FIND_FIRST_EX_CASE_SENSITIVE 0x00000001
#define FIND_FIRST_EX_LARGE_FETCH 0x00000002

/* RegGetValue, with the functions that the system has. */
#define RRF_RT_REG_NONE 0x00000001
#define RRF_RT_REG_SZ 0x00000002
#define RRF_RT_REG_EXPAND_SZ 0x00000004
#define RRF_RT_REG_BINARY 0x00000008
#define RRF_RT_REG_DWORD 0x00000010
#define RRF_RT_REG_MULTI_SZ 0x00000020
#define RRF_RT_REG_QWORD 0x00000040
#define RRF_RT_DWORD (RRF_RT_REG_BINARY | RRF_RT_REG_DWORD)
#define RRF_RT_QWORD (RRF_RT_REG_BINARY | RRF_RT_REG_QWORD)
#define RRF_RT_ANY 0x0000ffff
#define RRF_NOEXPAND 0x10000000
#define RRF_ZEROONFAILURE 0x20000000
#ifdef __cplusplus
extern "C" {
#endif
LONG WINAPI nt31_RegGetValueW(HKEY key, LPCWSTR subkey, LPCWSTR value, DWORD flags, LPDWORD type, PVOID data,
                              LPDWORD size);
DWORD WINAPI nt31_file_size_w(LPCWSTR name, LPDWORD high);
int WINAPI nt31_variant_time_to_system_time(double time, LPSYSTEMTIME result);
#ifdef __cplusplus
}
#endif
#define RegGetValueW nt31_RegGetValueW
/* The names without A or W of functions that the SDK has for wide
   characters only. */
#ifdef UNICODE
#define RegGetValue nt31_RegGetValueW
#ifndef CompareString
#define CompareString CompareStringW
#endif
#ifndef GetLocaleInfo
#define GetLocaleInfo GetLocaleInfoW
#endif
#ifndef GetDiskFreeSpaceEx
#define GetDiskFreeSpaceEx GetDiskFreeSpaceExW
#endif
#ifndef CreateHardLink
#define CreateHardLink CreateHardLinkW
#endif
#define GetCompressedFileSize GetCompressedFileSizeW
#define GetNumberFormat GetNumberFormatW
#define FindFirstFileEx FindFirstFileExW
#else
#ifndef GetLocaleInfo
#define GetLocaleInfo GetLocaleInfoA
#endif
#endif

#ifdef __cplusplus
/* As in later SDK versions: the counter can be an unsigned variable. */
extern "C++" {
inline unsigned long InterlockedIncrement(unsigned long volatile *target) {
    return (unsigned long)InterlockedIncrement((LPLONG)target);
}
inline unsigned long InterlockedDecrement(unsigned long volatile *target) {
    return (unsigned long)InterlockedDecrement((LPLONG)target);
}
}
#endif
/* File attributes and error codes of later systems; Windows NT 3.x does not
   give them. */
#ifndef FILE_ATTRIBUTE_COMPRESSED
#define FILE_ATTRIBUTE_COMPRESSED 0x00000800
#endif
#ifndef FILE_ATTRIBUTE_DEVICE
#define FILE_ATTRIBUTE_DEVICE 0x00000040
#endif
#ifndef FILE_ATTRIBUTE_SPARSE_FILE
#define FILE_ATTRIBUTE_SPARSE_FILE 0x00000200
#endif
#ifndef FILE_ATTRIBUTE_OFFLINE
#define FILE_ATTRIBUTE_OFFLINE 0x00001000
#endif
#ifndef FILE_ATTRIBUTE_NOT_CONTENT_INDEXED
#define FILE_ATTRIBUTE_NOT_CONTENT_INDEXED 0x00002000
#endif
#ifndef FILE_ATTRIBUTE_ENCRYPTED
#define FILE_ATTRIBUTE_ENCRYPTED 0x00004000
#endif
#ifndef FILE_SPECIAL_ACCESS
#define FILE_SPECIAL_ACCESS FILE_ANY_ACCESS
#endif
#ifndef ERROR_NO_SYSTEM_RESOURCES
#define ERROR_NO_SYSTEM_RESOURCES 1450L
#endif
#ifndef ERROR_MENU_ITEM_NOT_FOUND
#define ERROR_MENU_ITEM_NOT_FOUND 1456L
#endif
#ifndef ERROR_REQUEST_ABORTED
#define ERROR_REQUEST_ABORTED 1235L
#endif
#ifndef ERROR_INVALID_REPARSE_DATA
#define ERROR_INVALID_REPARSE_DATA 4392L
#endif
/* Flags that the system does not know and rejects. */
#define STACK_SIZE_PARAM_IS_A_RESERVATION 0
#define CRITICAL_SECTION_NO_DEBUG_INFO 0x01000000
/* VirtualAlloc of Windows NT 3.x rejects this type: the caller sees a
   failure, and the pages stay as they are. */
#ifndef MEM_RESET
#define MEM_RESET 0x00080000
#endif
#ifndef MEM_LARGE_PAGES
#define MEM_LARGE_PAGES 0x20000000
#endif
/* A critical section has no spin count here. */
#define SetCriticalSectionSpinCount(section, count) ((void)(section), 0UL)

#ifndef IS_INTRESOURCE
#define IS_INTRESOURCE(resource) (((ULONG_PTR)(resource) >> 16) == 0)
#endif
#ifndef FORCEINLINE
#define FORCEINLINE static __inline __attribute__((always_inline))
#endif
#ifndef CREATE_DEFAULT_ERROR_MODE
#define CREATE_DEFAULT_ERROR_MODE 0x04000000
#endif
#ifndef ERROR_CANCELLED
#define ERROR_CANCELLED 1223L
#endif
#ifndef ERROR_INCORRECT_ADDRESS
#define ERROR_ALREADY_INITIALIZED 1247L
#define ERROR_INCORRECT_ADDRESS 1241L
#define ERROR_CONNECTION_REFUSED 1225L
#define ERROR_HOST_UNREACHABLE 1232L
#define ERROR_CONNECTION_ABORTED 1236L
#define ERROR_NETWORK_UNREACHABLE 1231L
#endif
#ifndef ERROR_OLD_WIN_VERSION
#define ERROR_OLD_WIN_VERSION 1150L
#endif
#ifndef ERROR_FILENAME_EXCED_RANGE
#define ERROR_FILENAME_EXCED_RANGE 206L
#endif
#ifndef ERROR_FILE_TOO_LARGE
#define ERROR_FILE_TOO_LARGE 223L
#endif
#ifndef ERROR_ABANDONED_WAIT_0
#define ERROR_ABANDONED_WAIT_0 735L
#endif
#ifndef STATUS_FLOAT_MULTIPLE_FAULTS
#define STATUS_FLOAT_MULTIPLE_FAULTS ((DWORD)0xC00002B4L)
#define STATUS_FLOAT_MULTIPLE_TRAPS ((DWORD)0xC00002B5L)
#endif

/* Values that the system does not know. A function that gets one of them
   fails or ignores it; the comment says which. */
/* SetPriorityClass: fails. */
#define BELOW_NORMAL_PRIORITY_CLASS 0x00004000
#define ABOVE_NORMAL_PRIORITY_CLASS 0x00008000
/* SetThreadPriority: fails. */
#define THREAD_MODE_BACKGROUND_BEGIN 0x00010000
#define THREAD_MODE_BACKGROUND_END 0x00020000
/* VirtualAlloc and CreateNamedPipe reject unknown bits: no bit here. */
#define PAGE_WRITECOMBINE 0
#define FILE_FLAG_FIRST_PIPE_INSTANCE 0
#ifndef DRIVE_UNKNOWN
#define DRIVE_UNKNOWN 0
#define DRIVE_NO_ROOT_DIR 1
#endif
#ifndef INVALID_SET_FILE_POINTER
#define INVALID_SET_FILE_POINTER ((DWORD)-1)
#endif
#ifndef REG_QWORD
#define REG_QWORD 11
#endif
/* RegOpenKeyEx rejects unknown access bits: no bit here. */
#define KEY_WOW64_64KEY 0
#define KEY_WOW64_32KEY 0
/* Flags of CompareString of later versions; Windows NT 3.x has no kana
   and width differences in its tables. */
#ifndef NORM_IGNOREKANATYPE
#define NORM_IGNOREKANATYPE 0x00010000
#define NORM_IGNOREWIDTH 0x00020000
#endif
/* FindNLSStringEx (Windows Vista). */
#ifndef FIND_FROMSTART
#define FIND_STARTSWITH 0x00100000
#define FIND_ENDSWITH 0x00200000
#define FIND_FROMSTART 0x00400000
#define FIND_FROMEND 0x00800000
#endif
#ifndef LINGUISTIC_IGNORECASE
#define LINGUISTIC_IGNORECASE 0x00000010
#define LINGUISTIC_IGNOREDIACRITIC 0x00000020
#endif
#ifndef STATUS_UNWIND_CONSOLIDATE
#define STATUS_UNWIND_CONSOLIDATE ((DWORD)0x80000029L)
#endif
/* Access rights of a process: Windows NT 3.x checks these bits too. */
#ifndef PROCESS_SET_QUOTA
#define PROCESS_SET_QUOTA 0x0100
#define PROCESS_SUSPEND_RESUME 0x0800
#endif
#ifndef PROCESS_QUERY_LIMITED_INFORMATION
#define PROCESS_QUERY_LIMITED_INFORMATION 0x1000
#endif
#ifndef UNPROTECTED_DACL_SECURITY_INFORMATION
#define PROTECTED_DACL_SECURITY_INFORMATION 0x80000000L
#define UNPROTECTED_DACL_SECURITY_INFORMATION 0x20000000L
#endif
#define ATTACH_PARENT_PROCESS ((DWORD)-1)
#define WT_EXECUTEDEFAULT 0x00000000
#define WT_EXECUTEONLYONCE 0x00000008
#ifdef _X86_
#define CONTEXT_EXTENDED_REGISTERS (CONTEXT_i386 | 0x00000020L)
#endif

#include <nt31_winapi_lang.h>

#include <nt31_winapi_hresult.h>

#ifndef HRESULT_FROM_WIN32
#define HRESULT_FROM_WIN32(code) ((HRESULT)(code) <= 0 ? (HRESULT)(code) : (HRESULT)(((code)&0x0000FFFF) | 0x80070000))
#endif
#ifndef E_OUTOFMEMORY
#define E_OUTOFMEMORY ((HRESULT)0x8007000EL)
#endif

/* The size of a locale name buffer in later systems. */
#define LOCALE_NAME_MAX_LENGTH 85

#ifdef __cplusplus
extern "C++" {
/* Later SDK versions declare the address as a pointer to const. */
inline BOOL UnmapViewOfFile(const void *address) { return UnmapViewOfFile(const_cast<void *>(address)); }
/* Later SDK versions declare the target as a pointer to volatile. */
inline LONG InterlockedExchange(volatile LONG *target, LONG value) {
    return InterlockedExchange(const_cast<LONG *>(target), value);
}
/* Later SDK versions declare the names as pointers to const. */
inline LONG RegQueryValueExW(HKEY key, LPCWSTR name, LPDWORD reserved, LPDWORD type, LPBYTE data, LPDWORD size) {
    return RegQueryValueExW(key, const_cast<LPWSTR>(name), reserved, type, data, size);
}
inline LONG RegQueryValueExA(HKEY key, LPCSTR name, LPDWORD reserved, LPDWORD type, LPBYTE data, LPDWORD size) {
    return RegQueryValueExA(key, const_cast<LPSTR>(name), reserved, type, data, size);
}
inline DWORD GetFileVersionInfoSizeW(LPCWSTR name, LPDWORD handle) {
    return GetFileVersionInfoSizeW(const_cast<LPWSTR>(name), handle);
}
inline BOOL GetFileVersionInfoW(LPCWSTR name, DWORD handle, DWORD size, LPVOID data) {
    return GetFileVersionInfoW(const_cast<LPWSTR>(name), handle, size, data);
}
inline BOOL VerQueryValueW(LPCVOID block, LPCWSTR name, LPVOID *data, PUINT size) {
    return VerQueryValueW(const_cast<LPVOID>(block), const_cast<LPWSTR>(name), data, size);
}
inline LONG RegDeleteValueW(HKEY key, LPCWSTR name) { return RegDeleteValueW(key, const_cast<LPWSTR>(name)); }
/* A function, not a macro: sources have methods with the name GetObject. */
#ifndef NOGDI
#undef GetObject
#ifdef UNICODE
inline int GetObject(HANDLE object, int size, LPVOID data) { return GetObjectW(object, size, data); }
#else
inline int GetObject(HANDLE object, int size, LPVOID data) { return GetObjectA(object, size, data); }
#endif
#endif
}
#endif

typedef struct _NT_TIB {
    struct _EXCEPTION_REGISTRATION_RECORD *ExceptionList;
    PVOID StackBase;
    PVOID StackLimit;
    PVOID SubSystemTib;
    PVOID FiberData;
    PVOID ArbitraryUserPointer;
    struct _NT_TIB *Self;
} NT_TIB, *PNT_TIB;

typedef OSVERSIONINFOEXW OSVERSIONINFOEX, *LPOSVERSIONINFOEX;
/* Machine types of later processors, for programs that read images. */
#ifndef IMAGE_FILE_MACHINE_AMD64
#define IMAGE_FILE_MACHINE_ARM 0x01c0
#define IMAGE_FILE_MACHINE_ARMNT 0x01c4
#define IMAGE_FILE_MACHINE_IA64 0x0200
#define IMAGE_FILE_MACHINE_ALPHA64 0x0284
#define IMAGE_FILE_MACHINE_AMD64 0x8664
#define IMAGE_FILE_MACHINE_ARM64 0xAA64
#endif
/* The status type of the native functions (ntdef.h). */
#ifndef _NTDEF_
typedef LONG NTSTATUS;
#endif
typedef OSVERSIONINFOW RTL_OSVERSIONINFOW, *PRTL_OSVERSIONINFOW;
typedef OSVERSIONINFOEXW RTL_OSVERSIONINFOEXW, *PRTL_OSVERSIONINFOEXW;
#define VER_NT_WORKSTATION 1
#define VER_NT_DOMAIN_CONTROLLER 2
#define VER_SUITE_SMALLBUSINESS 0x0001
#define VER_SUITE_ENTERPRISE 0x0002
#define VER_SUITE_BACKOFFICE 0x0004
#define VER_SUITE_TERMINAL 0x0010
#define VER_SUITE_DATACENTER 0x0080
#define VER_SUITE_SINGLEUSERTS 0x0100
#define VER_SUITE_PERSONAL 0x0200
#define VER_SUITE_BLADE 0x0400
#define VER_NT_SERVER 3
#define VER_MINORVERSION 0x0000001
#define VER_MAJORVERSION 0x0000002
#define VER_BUILDNUMBER 0x0000004
#define VER_PLATFORMID 0x0000008
#define VER_SERVICEPACKMINOR 0x0000010
#define VER_SERVICEPACKMAJOR 0x0000020
#define VER_SUITENAME 0x0000040
#define VER_PRODUCT_TYPE 0x0000080
#define VER_EQUAL 1
#define VER_GREATER 2
#define VER_GREATER_EQUAL 3
#define VER_LESS 4
#define VER_LESS_EQUAL 5
#define VER_AND 6
#define VER_OR 7
#define VER_SET_CONDITION(mask, type, condition) ((mask) = nt31_VerSetConditionMask((mask), (type), (condition)))
#define VerSetConditionMask nt31_VerSetConditionMask

typedef struct _PROCESS_MEMORY_COUNTERS_EX {
    DWORD cb;
    DWORD PageFaultCount;
    SIZE_T PeakWorkingSetSize;
    SIZE_T WorkingSetSize;
    SIZE_T QuotaPeakPagedPoolUsage;
    SIZE_T QuotaPagedPoolUsage;
    SIZE_T QuotaPeakNonPagedPoolUsage;
    SIZE_T QuotaNonPagedPoolUsage;
    SIZE_T PagefileUsage;
    SIZE_T PeakPagefileUsage;
    SIZE_T PrivateUsage;
} PROCESS_MEMORY_COUNTERS_EX, *PPROCESS_MEMORY_COUNTERS_EX;

typedef union _PSAPI_WORKING_SET_BLOCK {
    ULONG_PTR Flags;
    struct {
        ULONG_PTR Protection : 5;
        ULONG_PTR ShareCount : 3;
        ULONG_PTR Shared : 1;
        ULONG_PTR Reserved : 3;
        ULONG_PTR VirtualPage : 20;
    };
} PSAPI_WORKING_SET_BLOCK, *PPSAPI_WORKING_SET_BLOCK;

typedef struct _PSAPI_WORKING_SET_INFORMATION {
    ULONG_PTR NumberOfEntries;
    PSAPI_WORKING_SET_BLOCK WorkingSetInfo[1];
} PSAPI_WORKING_SET_INFORMATION, *PPSAPI_WORKING_SET_INFORMATION;

#ifndef FILE_ACTION_ADDED
typedef struct _FILE_NOTIFY_INFORMATION {
    DWORD NextEntryOffset;
    DWORD Action;
    DWORD FileNameLength;
    WCHAR FileName[1];
} FILE_NOTIFY_INFORMATION, *PFILE_NOTIFY_INFORMATION;
#define FILE_ACTION_ADDED 0x00000001
#define FILE_ACTION_REMOVED 0x00000002
#define FILE_ACTION_MODIFIED 0x00000003
#define FILE_ACTION_RENAMED_OLD_NAME 0x00000004
#define FILE_ACTION_RENAMED_NEW_NAME 0x00000005
#endif
#ifndef FILE_NOTIFY_CHANGE_CREATION
#define FILE_NOTIFY_CHANGE_LAST_ACCESS 0x00000020
#define FILE_NOTIFY_CHANGE_CREATION 0x00000040
#endif

#ifndef PROCESS_HEAP_REGION
typedef struct _PROCESS_HEAP_ENTRY {
    PVOID lpData;
    DWORD cbData;
    BYTE cbOverhead;
    BYTE iRegionIndex;
    WORD wFlags;
    union {
        struct {
            HANDLE hMem;
            DWORD dwReserved[3];
        } Block;
        struct {
            DWORD dwCommittedSize;
            DWORD dwUnCommittedSize;
            LPVOID lpFirstBlock;
            LPVOID lpLastBlock;
        } Region;
    };
} PROCESS_HEAP_ENTRY, *LPPROCESS_HEAP_ENTRY, *PPROCESS_HEAP_ENTRY;
#define PROCESS_HEAP_REGION 0x0001
#define PROCESS_HEAP_UNCOMMITTED_RANGE 0x0002
#define PROCESS_HEAP_ENTRY_BUSY 0x0004
#define PROCESS_HEAP_ENTRY_MOVEABLE 0x0010
#define PROCESS_HEAP_ENTRY_DDESHARE 0x0020
#endif

typedef VOID(CALLBACK *WAITORTIMERCALLBACK)(PVOID parameter, BOOLEAN timedOut);

typedef enum _HEAP_INFORMATION_CLASS {
    HeapCompatibilityInformation = 0,
    HeapEnableTerminationOnCorruption = 1
} HEAP_INFORMATION_CLASS;

/* Process creation with an attribute list (Windows Vista and later):
   the list cannot be made, and the callers then start the process in the
   plain way or fail. */
typedef struct _PROC_THREAD_ATTRIBUTE_LIST *PPROC_THREAD_ATTRIBUTE_LIST, *LPPROC_THREAD_ATTRIBUTE_LIST;
typedef struct _STARTUPINFOEXW {
    STARTUPINFOW StartupInfo;
    LPPROC_THREAD_ATTRIBUTE_LIST lpAttributeList;
} STARTUPINFOEXW, *LPSTARTUPINFOEXW;
typedef STARTUPINFOEXW STARTUPINFOEX, *LPSTARTUPINFOEX;
#define PROC_THREAD_ATTRIBUTE_HANDLE_LIST 0x00020002
#define EXTENDED_STARTUPINFO_PRESENT 0
#define STARTF_USEHOTKEY 0x00000200

/* Job objects (Windows 2000 and later). Before, the layer has jobs in the
   process (nt31_winapi_job.c): a job ends the processes assigned to it
   and their descendants with TerminateJobObject, and with
   JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE at the normal end of the process that
   made it. */
typedef struct _IO_COUNTERS {
    ULONGLONG ReadOperationCount;
    ULONGLONG WriteOperationCount;
    ULONGLONG OtherOperationCount;
    ULONGLONG ReadTransferCount;
    ULONGLONG WriteTransferCount;
    ULONGLONG OtherTransferCount;
} IO_COUNTERS, *PIO_COUNTERS;
typedef struct _JOBOBJECT_BASIC_LIMIT_INFORMATION {
    LARGE_INTEGER PerProcessUserTimeLimit;
    LARGE_INTEGER PerJobUserTimeLimit;
    DWORD LimitFlags;
    SIZE_T MinimumWorkingSetSize;
    SIZE_T MaximumWorkingSetSize;
    DWORD ActiveProcessLimit;
    ULONG_PTR Affinity;
    DWORD PriorityClass;
    DWORD SchedulingClass;
} JOBOBJECT_BASIC_LIMIT_INFORMATION, *PJOBOBJECT_BASIC_LIMIT_INFORMATION;
typedef struct _JOBOBJECT_EXTENDED_LIMIT_INFORMATION {
    JOBOBJECT_BASIC_LIMIT_INFORMATION BasicLimitInformation;
    IO_COUNTERS IoInfo;
    SIZE_T ProcessMemoryLimit;
    SIZE_T JobMemoryLimit;
    SIZE_T PeakProcessMemoryUsed;
    SIZE_T PeakJobMemoryUsed;
} JOBOBJECT_EXTENDED_LIMIT_INFORMATION, *PJOBOBJECT_EXTENDED_LIMIT_INFORMATION;
typedef enum _JOBOBJECTINFOCLASS {
    JobObjectBasicAccountingInformation = 1,
    JobObjectBasicLimitInformation,
    JobObjectBasicProcessIdList,
    JobObjectBasicUIRestrictions,
    JobObjectSecurityLimitInformation,
    JobObjectEndOfJobTimeInformation,
    JobObjectAssociateCompletionPortInformation,
    JobObjectBasicAndIoAccountingInformation,
    JobObjectExtendedLimitInformation,
    JobObjectCpuRateControlInformation = 15
} JOBOBJECTINFOCLASS;
typedef struct _JOBOBJECT_CPU_RATE_CONTROL_INFORMATION {
    DWORD ControlFlags;
    union {
        DWORD CpuRate;
        DWORD Weight;
    };
} JOBOBJECT_CPU_RATE_CONTROL_INFORMATION, *PJOBOBJECT_CPU_RATE_CONTROL_INFORMATION;
#define JOB_OBJECT_CPU_RATE_CONTROL_ENABLE 0x1
#define JOB_OBJECT_CPU_RATE_CONTROL_WEIGHT_BASED 0x2
#define JOB_OBJECT_CPU_RATE_CONTROL_HARD_CAP 0x4
#define JOB_OBJECT_LIMIT_PROCESS_MEMORY 0x00000100
#define JOB_OBJECT_LIMIT_JOB_MEMORY 0x00000200
#define JOB_OBJECT_LIMIT_BREAKAWAY_OK 0x00000800
#define JOB_OBJECT_LIMIT_SILENT_BREAKAWAY_OK 0x00001000
#define JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE 0x00002000
#define JOB_OBJECT_LIMIT_DIE_ON_UNHANDLED_EXCEPTION 0x00000400
#ifdef __cplusplus
extern "C" {
#endif
HANDLE WINAPI nt31_create_job_object_w(LPSECURITY_ATTRIBUTES security, LPCWSTR name);
HANDLE WINAPI nt31_create_job_object_a(LPSECURITY_ATTRIBUTES security, LPCSTR name);
BOOL WINAPI nt31_set_information_job_object(HANDLE job, JOBOBJECTINFOCLASS type, LPVOID information, DWORD size);
BOOL WINAPI nt31_query_information_job_object(HANDLE job, JOBOBJECTINFOCLASS type, LPVOID information, DWORD size,
                                              LPDWORD written);
BOOL WINAPI nt31_assign_process_to_job_object(HANDLE job, HANDLE process);
BOOL WINAPI nt31_terminate_job_object(HANDLE job, UINT code);
/* I/O completion ports before Windows NT 3.5 (nt31_winapi_iocp.c): queues
   of PostQueuedCompletionStatus, and the ends of the overlapped operations
   of the handles of a port. When a handle is given to a port, the import
   table of the program gets the functions below in the place of those of
   the system. */
HANDLE WINAPI nt31_create_io_completion_port(HANDLE file, HANDLE existing, ULONG_PTR key, DWORD threads);
BOOL WINAPI nt31_post_queued_completion_status(HANDLE port, DWORD bytes, ULONG_PTR key, LPOVERLAPPED overlapped);
BOOL WINAPI nt31_get_queued_completion_status(HANDLE port, LPDWORD bytes, PULONG_PTR key, LPOVERLAPPED *overlapped,
                                              DWORD milliseconds);
typedef struct _OVERLAPPED_ENTRY {
    ULONG_PTR lpCompletionKey;
    LPOVERLAPPED lpOverlapped;
    ULONG_PTR Internal;
    DWORD dwNumberOfBytesTransferred;
} OVERLAPPED_ENTRY, *LPOVERLAPPED_ENTRY;
BOOL WINAPI nt31_get_queued_completion_status_ex(HANDLE port, LPOVERLAPPED_ENTRY entries, ULONG count,
                                                 PULONG removed, DWORD milliseconds, BOOL alertable);
BOOL WINAPI nt31_ReadFile(HANDLE file, LPVOID buffer, DWORD size, LPDWORD done, LPOVERLAPPED overlapped);
BOOL WINAPI nt31_WriteFile(HANDLE file, LPCVOID buffer, DWORD size, LPDWORD done, LPOVERLAPPED overlapped);
BOOL WINAPI nt31_ConnectNamedPipe(HANDLE pipe, LPOVERLAPPED overlapped);
BOOL WINAPI nt31_CloseHandle(HANDLE handle);
BOOL WINAPI nt31_GetOverlappedResult(HANDLE file, LPOVERLAPPED overlapped, LPDWORD bytes, BOOL wait);
#ifdef __cplusplus
}
#endif

typedef enum _LOGICAL_PROCESSOR_RELATIONSHIP {
    RelationProcessorCore,
    RelationNumaNode,
    RelationCache,
    RelationProcessorPackage,
    RelationGroup,
    RelationAll = 0xffff
} LOGICAL_PROCESSOR_RELATIONSHIP;
typedef enum _PROCESSOR_CACHE_TYPE { CacheUnified, CacheInstruction, CacheData, CacheTrace } PROCESSOR_CACHE_TYPE;
typedef struct _CACHE_DESCRIPTOR {
    BYTE Level;
    BYTE Associativity;
    WORD LineSize;
    DWORD Size;
    PROCESSOR_CACHE_TYPE Type;
} CACHE_DESCRIPTOR, *PCACHE_DESCRIPTOR;
typedef struct _SYSTEM_LOGICAL_PROCESSOR_INFORMATION {
    ULONG_PTR ProcessorMask;
    LOGICAL_PROCESSOR_RELATIONSHIP Relationship;
    union {
        struct {
            BYTE Flags;
        } ProcessorCore;
        struct {
            DWORD NodeNumber;
        } NumaNode;
        CACHE_DESCRIPTOR Cache;
        ULONGLONG Reserved[2];
    };
} SYSTEM_LOGICAL_PROCESSOR_INFORMATION, *PSYSTEM_LOGICAL_PROCESSOR_INFORMATION;
/* The processor information of Windows 7 (GetLogicalProcessorInformationEx):
   on Windows NT 3.x one group, one core for each processor. */
typedef struct _GROUP_AFFINITY {
    KAFFINITY Mask;
    WORD Group;
    WORD Reserved[3];
} GROUP_AFFINITY, *PGROUP_AFFINITY;
#define LTP_PC_SMT 0x1
typedef struct _PROCESSOR_RELATIONSHIP {
    BYTE Flags;
    BYTE EfficiencyClass;
    BYTE Reserved[20];
    WORD GroupCount;
    GROUP_AFFINITY GroupMask[ANYSIZE_ARRAY];
} PROCESSOR_RELATIONSHIP, *PPROCESSOR_RELATIONSHIP;
typedef struct _NUMA_NODE_RELATIONSHIP {
    DWORD NodeNumber;
    BYTE Reserved[18];
    WORD GroupCount;
    union {
        GROUP_AFFINITY GroupMask;
        GROUP_AFFINITY GroupMasks[ANYSIZE_ARRAY];
    };
} NUMA_NODE_RELATIONSHIP, *PNUMA_NODE_RELATIONSHIP;
typedef struct _CACHE_RELATIONSHIP {
    BYTE Level;
    BYTE Associativity;
    WORD LineSize;
    DWORD CacheSize;
    PROCESSOR_CACHE_TYPE Type;
    BYTE Reserved[18];
    WORD GroupCount;
    union {
        GROUP_AFFINITY GroupMask;
        GROUP_AFFINITY GroupMasks[ANYSIZE_ARRAY];
    };
} CACHE_RELATIONSHIP, *PCACHE_RELATIONSHIP;
typedef struct _PROCESSOR_GROUP_INFO {
    BYTE MaximumProcessorCount;
    BYTE ActiveProcessorCount;
    BYTE Reserved[38];
    KAFFINITY ActiveProcessorMask;
} PROCESSOR_GROUP_INFO, *PPROCESSOR_GROUP_INFO;
typedef struct _GROUP_RELATIONSHIP {
    WORD MaximumGroupCount;
    WORD ActiveGroupCount;
    BYTE Reserved[20];
    PROCESSOR_GROUP_INFO GroupInfo[ANYSIZE_ARRAY];
} GROUP_RELATIONSHIP, *PGROUP_RELATIONSHIP;
typedef struct _SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX {
    LOGICAL_PROCESSOR_RELATIONSHIP Relationship;
    DWORD Size;
    union {
        PROCESSOR_RELATIONSHIP Processor;
        NUMA_NODE_RELATIONSHIP NumaNode;
        CACHE_RELATIONSHIP Cache;
        GROUP_RELATIONSHIP Group;
    };
} SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX, *PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX;
#ifdef __cplusplus
extern "C" {
#endif
BOOL WINAPI nt31_logical_processor_information_ex(LOGICAL_PROCESSOR_RELATIONSHIP relationship,
                                                  PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX buffer, PDWORD length);
BOOL WINAPI nt31_process_group_affinity(PUSHORT count, PUSHORT groups);
BOOL WINAPI nt31_get_thread_group_affinity(HANDLE thread, PGROUP_AFFINITY affinity);
BOOL WINAPI nt31_set_thread_group_affinity(HANDLE thread, const GROUP_AFFINITY *affinity, PGROUP_AFFINITY previous);
#ifdef __cplusplus
}
#endif

/* The storage property query of later systems (DeviceIoControl fails). */
#ifndef IOCTL_STORAGE_QUERY_PROPERTY
#define IOCTL_STORAGE_QUERY_PROPERTY 0x002D1400
typedef enum _STORAGE_PROPERTY_ID { StorageDeviceProperty = 0, StorageAdapterProperty } STORAGE_PROPERTY_ID;
typedef enum _STORAGE_QUERY_TYPE { PropertyStandardQuery = 0, PropertyExistsQuery } STORAGE_QUERY_TYPE;
typedef struct _STORAGE_PROPERTY_QUERY {
    STORAGE_PROPERTY_ID PropertyId;
    STORAGE_QUERY_TYPE QueryType;
    BYTE AdditionalParameters[1];
} STORAGE_PROPERTY_QUERY, *PSTORAGE_PROPERTY_QUERY;
typedef struct _STORAGE_DEVICE_DESCRIPTOR {
    DWORD Version;
    DWORD Size;
    BYTE DeviceType;
    BYTE DeviceTypeModifier;
    BOOLEAN RemovableMedia;
    BOOLEAN CommandQueueing;
    DWORD VendorIdOffset;
    DWORD ProductIdOffset;
    DWORD ProductRevisionOffset;
    DWORD SerialNumberOffset;
    DWORD BusType;
    DWORD RawPropertiesLength;
    BYTE RawDeviceProperties[1];
} STORAGE_DEVICE_DESCRIPTOR, *PSTORAGE_DEVICE_DESCRIPTOR;
#endif

typedef struct _PROCESS_MEMORY_COUNTERS {
    DWORD cb;
    DWORD PageFaultCount;
    SIZE_T PeakWorkingSetSize;
    SIZE_T WorkingSetSize;
    SIZE_T QuotaPeakPagedPoolUsage;
    SIZE_T QuotaPagedPoolUsage;
    SIZE_T QuotaPeakNonPagedPoolUsage;
    SIZE_T QuotaNonPagedPoolUsage;
    SIZE_T PagefileUsage;
    SIZE_T PeakPagefileUsage;
} PROCESS_MEMORY_COUNTERS, *PPROCESS_MEMORY_COUNTERS;

/* The time zone information of later systems. The key name is empty here:
   a caller then looks for the zone in the registry by its standard name. */
typedef struct _TIME_DYNAMIC_ZONE_INFORMATION {
    LONG Bias;
    WCHAR StandardName[32];
    SYSTEMTIME StandardDate;
    LONG StandardBias;
    WCHAR DaylightName[32];
    SYSTEMTIME DaylightDate;
    LONG DaylightBias;
    WCHAR TimeZoneKeyName[128];
    BOOLEAN DynamicDaylightTimeDisabled;
} DYNAMIC_TIME_ZONE_INFORMATION, *PDYNAMIC_TIME_ZONE_INFORMATION;


typedef struct _MEMORYSTATUSEX {
    DWORD dwLength;
    DWORD dwMemoryLoad;
    DWORDLONG ullTotalPhys;
    DWORDLONG ullAvailPhys;
    DWORDLONG ullTotalPageFile;
    DWORDLONG ullAvailPageFile;
    DWORDLONG ullTotalVirtual;
    DWORDLONG ullAvailVirtual;
    DWORDLONG ullAvailExtendedVirtual;
} MEMORYSTATUSEX, *LPMEMORYSTATUSEX;

#ifndef LOGON32_LOGON_INTERACTIVE
#define LOGON32_LOGON_INTERACTIVE 2
#define LOGON32_LOGON_NETWORK 3
#define LOGON32_LOGON_BATCH 4
#define LOGON32_LOGON_SERVICE 5
#define LOGON32_PROVIDER_DEFAULT 0
#define LOGON32_PROVIDER_WINNT35 1
#endif

#ifdef __cplusplus
extern "C" {
#endif
BOOL WINAPI nt31_SystemTimeToTzSpecificLocalTime(LPTIME_ZONE_INFORMATION zone, LPSYSTEMTIME universal,
                                                 LPSYSTEMTIME local);
BOOL WINAPI nt31_GlobalMemoryStatusEx(LPMEMORYSTATUSEX status);
DWORD WINAPI nt31_GetDynamicTimeZoneInformation(PDYNAMIC_TIME_ZONE_INFORMATION information);
BOOL WINAPI nt31_VerifyVersionInfoW(LPOSVERSIONINFOEXW wanted, DWORD fields, DWORDLONG conditions);
ULONGLONG WINAPI nt31_VerSetConditionMask(ULONGLONG mask, DWORD fields, BYTE condition);
/* LogonUser and CreateProcessAsUser before Windows NT 3.51 (and, for
   CreateProcessAsUser, the access to the window station on Windows NT
   3.x); see src/nt31_winapi_logon.c. */
BOOL WINAPI nt31_logon_user_w(LPCWSTR user, LPCWSTR domain, LPCWSTR password, DWORD type, DWORD provider,
                              PHANDLE token);
BOOL WINAPI nt31_logon_user_a(LPCSTR user, LPCSTR domain, LPCSTR password, DWORD type, DWORD provider,
                              PHANDLE token);
BOOL WINAPI nt31_create_process_as_user_w(HANDLE token, LPCWSTR application, LPWSTR command,
                                          LPSECURITY_ATTRIBUTES process, LPSECURITY_ATTRIBUTES thread, BOOL inherit,
                                          DWORD flags, LPVOID environment, LPCWSTR directory,
                                          LPSTARTUPINFOW startup, LPPROCESS_INFORMATION information);
BOOL WINAPI nt31_create_process_as_user_a(HANDLE token, LPCSTR application, LPSTR command,
                                          LPSECURITY_ATTRIBUTES process, LPSECURITY_ATTRIBUTES thread, BOOL inherit,
                                          DWORD flags, LPVOID environment, LPCSTR directory, LPSTARTUPINFOA startup,
                                          LPPROCESS_INFORMATION information);
BOOL WINAPI nt31_console_screen_buffer_info_ex(HANDLE console, PCONSOLE_SCREEN_BUFFER_INFOEX information);
int WINAPI nt31_lcid_to_locale_name(LCID lcid, LPWSTR name, int size, DWORD flags);
LCID WINAPI nt31_locale_name_to_lcid(LPCWSTR name, DWORD flags);
int WINAPI nt31_get_locale_info_ex(LPCWSTR name, LCTYPE type, LPWSTR data, int size);
int WINAPI nt31_user_default_locale_name(LPWSTR name, int size);
int WINAPI nt31_system_default_locale_name(LPWSTR name, int size);
DWORD WINAPI nt31_short_path_a(LPCSTR path, LPSTR result, DWORD size);
DWORD WINAPI nt31_short_path_w(LPCWSTR path, LPWSTR result, DWORD size);
LPSTR WINAPI nt31_copy_string_a(LPSTR target, LPCSTR source, int size);
LPWSTR WINAPI nt31_copy_string_w(LPWSTR target, LPCWSTR source, int size);
BOOLEAN WINAPI nt31_RtlGenRandom(PVOID buffer, ULONG size);
BOOL WINAPI nt31_GetFileAttributesExA(LPCSTR path, GET_FILEEX_INFO_LEVELS level, LPVOID data);
struct _TEB *WINAPI nt31_NtCurrentTeb(void);
/* Not a macro: sources have methods with this name. */
DWORD WINAPI GetProcessId(HANDLE process);
BOOL WINAPI nt31_GetVolumePathNameW(LPCWSTR path, LPWSTR volume, DWORD size);
LPVOID WINAPI nt31_VirtualAllocEx(HANDLE process, LPVOID address, SIZE_T size, DWORD type, DWORD protection);
BOOL WINAPI nt31_VirtualFreeEx(HANDLE process, LPVOID address, SIZE_T size, DWORD type);
BOOL WINAPI nt31_GetFileSizeEx(HANDLE file, PLARGE_INTEGER size);
#ifdef _M_IX86
/* FALSE: the program must not use SSE instructions (see nt31_winapi.c). */
BOOL WINAPI nt31_SystemKeepsSSE(void);
#endif
#ifdef __cplusplus
}
#endif
#ifdef UNICODE
#define FreeEnvironmentStrings nt31_FreeEnvironmentStringsW
#else
#define FreeEnvironmentStrings nt31_FreeEnvironmentStringsA
#endif
/* Names of Windows Vista to Windows 10 for strings, the registry, files,
   volumes, processes and locales. */
#ifndef C3_HIGHSURROGATE
#define C3_HIGHSURROGATE 0x0800
#define C3_LOWSURROGATE 0x1000
#endif
#ifndef CSTR_EQUAL
#define CSTR_LESS_THAN 1
#define CSTR_EQUAL 2
#define CSTR_GREATER_THAN 3
#endif
#ifndef REG_QWORD_LITTLE_ENDIAN
#define REG_QWORD_LITTLE_ENDIAN 11
#endif
#ifndef REG_RESOURCE_REQUIREMENTS_LIST
#define REG_RESOURCE_REQUIREMENTS_LIST 10
#endif
#ifndef REG_FULL_RESOURCE_DESCRIPTOR
#define REG_FULL_RESOURCE_DESCRIPTOR 9
#endif
#ifndef REG_OPTION_OPEN_LINK
#define REG_OPTION_OPEN_LINK 0x00000008
#endif
#ifndef REG_NO_LAZY_FLUSH
#define REG_NO_LAZY_FLUSH 0x00000004
#endif
#ifndef LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR
#define LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR 0x00000100
#define LOAD_LIBRARY_SEARCH_APPLICATION_DIR 0x00000200
#define LOAD_LIBRARY_SEARCH_USER_DIRS 0x00000400
#define LOAD_LIBRARY_SEARCH_DEFAULT_DIRS 0x00001000
#endif
typedef PVOID DLL_DIRECTORY_COOKIE, *PDLL_DIRECTORY_COOKIE;
#ifndef ALL_PROCESSOR_GROUPS
#define ALL_PROCESSOR_GROUPS 0xffff
#endif
typedef struct _FILE_ID_128 {
    BYTE Identifier[16];
} FILE_ID_128, *PFILE_ID_128;
typedef struct _FILE_ID_INFO {
    ULONGLONG VolumeSerialNumber;
    FILE_ID_128 FileId;
} FILE_ID_INFO, *PFILE_ID_INFO;
#define FileIdInfo ((FILE_INFO_BY_HANDLE_CLASS)18)
#ifndef FILE_ATTRIBUTE_INTEGRITY_STREAM
#define FILE_ATTRIBUTE_INTEGRITY_STREAM 0x00008000
#define FILE_ATTRIBUTE_VIRTUAL 0x00010000
#define FILE_ATTRIBUTE_NO_SCRUB_DATA 0x00020000
#endif
#ifndef LOCALE_SISO639LANGNAME
#define LOCALE_SISO639LANGNAME 0x00000059
#define LOCALE_SISO3166CTRYNAME 0x0000005A
#endif
#ifndef SEM_NOALIGNMENTFAULTEXCEPT
#define SEM_NOALIGNMENTFAULTEXCEPT 0x0004
#endif
#ifndef SEC_LARGE_PAGES
#define SEC_LARGE_PAGES 0x80000000
#define SEC_WRITECOMBINE 0x40000000
#endif
#ifndef FILE_MAP_EXECUTE
#define FILE_MAP_EXECUTE 0x0020
#endif
#ifndef FILE_DEVICE_CONSOLE
#define FILE_DEVICE_CONSOLE 0x00000050
#endif
#ifndef FILE_DEVICE_MODEM
#define FILE_DEVICE_MODEM 0x0000002b
#endif
#ifndef IsReparseTagNameSurrogate
#define IsReparseTagNameSurrogate(tag) ((tag) & 0x20000000)
#endif
#ifndef FSCTL_QUERY_PERSISTENT_VOLUME_STATE
#define FSCTL_QUERY_PERSISTENT_VOLUME_STATE 0x0009023C
#endif
typedef struct _FILE_FS_PERSISTENT_VOLUME_INFORMATION {
    ULONG VolumeFlags;
    ULONG FlagMask;
    ULONG Version;
    ULONG Reserved;
} FILE_FS_PERSISTENT_VOLUME_INFORMATION, *PFILE_FS_PERSISTENT_VOLUME_INFORMATION;
#ifndef ERROR_CONTROL_C_EXIT
#define ERROR_CONTROL_C_EXIT 572
#endif
#ifndef ERROR_NOT_FOUND
#define ERROR_NOT_FOUND 1168
#endif
#ifndef CREATE_UNICODE_ENVIRONMENT
#define CREATE_UNICODE_ENVIRONMENT 0x00000400
#endif
#ifndef CREATE_BREAKAWAY_FROM_JOB
#define CREATE_BREAKAWAY_FROM_JOB 0x01000000
#endif
/* Locale names came with Windows Vista. LCIDToLocaleName,
   LocaleNameToLCID and GetLocaleInfoEx know the names of a table
   (nt31_winapi_locale.c); the other functions with a locale name take
   every name as the locale of the user. */
#ifndef LOCALE_SNAME
#define LOCALE_SNAME 0x0000005C
#endif
#ifndef LOCALE_CUSTOM_DEFAULT
#define LOCALE_CUSTOM_DEFAULT 0x0C00
#define LOCALE_CUSTOM_UNSPECIFIED 0x1000
#define LOCALE_CUSTOM_UI_DEFAULT 0x1400
#endif
#ifndef LOCALE_ALLOW_NEUTRAL_NAMES
#define LOCALE_ALLOW_NEUTRAL_NAMES 0x08000000
#endif
#ifndef ERROR_INVALID_FLAGS
#define ERROR_INVALID_FLAGS 1004L
#endif
#define LOCALE_NAME_INVARIANT L""
#define LOCALE_NAME_USER_DEFAULT NULL
#define LOCALE_NAME_SYSTEM_DEFAULT L"!x-sys-default-locale"
#ifndef LCMAP_SORTHANDLE
#define LCMAP_SORTHANDLE 0x20000000
#define LCMAP_HASH 0x00040000
#define LCMAP_TITLECASE 0x00000300
#define LCMAP_LINGUISTIC_CASING 0x01000000
#define LCMAP_SIMPLIFIED_CHINESE 0x02000000
#define LCMAP_TRADITIONAL_CHINESE 0x04000000
#endif
#ifndef LCMAP_HIRAGANA
#define LCMAP_HIRAGANA 0x00100000
#define LCMAP_KATAKANA 0x00200000
#define LCMAP_HALFWIDTH 0x00400000
#define LCMAP_FULLWIDTH 0x00800000
#endif
typedef struct _nlsversioninfo {
    DWORD dwNLSVersionInfoSize;
    DWORD dwNLSVersion;
    DWORD dwDefinedVersion;
} NLSVERSIONINFO, *LPNLSVERSIONINFO;
/* CopyFile2 copies with CopyFileW and does not call the progress routine. */
#ifndef COPY_FILE_COPY_SYMLINK
#define COPY_FILE_COPY_SYMLINK 0x00000800
#define COPY_FILE_NO_BUFFERING 0x00001000
#define COPY_FILE_REQUEST_SECURITY_PRIVILEGES 0x00002000
#define COPY_FILE_RESUME_FROM_PAUSE 0x00004000
#define COPY_FILE_NO_OFFLOAD 0x00040000
#endif
typedef enum _COPYFILE2_MESSAGE_TYPE {
    COPYFILE2_CALLBACK_NONE,
    COPYFILE2_CALLBACK_CHUNK_STARTED,
    COPYFILE2_CALLBACK_CHUNK_FINISHED,
    COPYFILE2_CALLBACK_STREAM_STARTED,
    COPYFILE2_CALLBACK_STREAM_FINISHED,
    COPYFILE2_CALLBACK_POLL_CONTINUE,
    COPYFILE2_CALLBACK_ERROR
} COPYFILE2_MESSAGE_TYPE;
typedef enum _COPYFILE2_MESSAGE_ACTION {
    COPYFILE2_PROGRESS_CONTINUE,
    COPYFILE2_PROGRESS_CANCEL,
    COPYFILE2_PROGRESS_STOP,
    COPYFILE2_PROGRESS_QUIET,
    COPYFILE2_PROGRESS_PAUSE
} COPYFILE2_MESSAGE_ACTION;
typedef struct COPYFILE2_MESSAGE {
    COPYFILE2_MESSAGE_TYPE Type;
    DWORD dwPadding;
} COPYFILE2_MESSAGE;
typedef COPYFILE2_MESSAGE_ACTION(CALLBACK *PCOPYFILE2_PROGRESS_ROUTINE)(const COPYFILE2_MESSAGE *message,
                                                                       PVOID context);
typedef struct COPYFILE2_EXTENDED_PARAMETERS {
    DWORD dwSize;
    DWORD dwCopyFlags;
    BOOL *pfCancel;
    PCOPYFILE2_PROGRESS_ROUTINE pProgressRoutine;
    PVOID pvCallbackContext;
} COPYFILE2_EXTENDED_PARAMETERS;
#ifndef SND_PURGE
#define SND_PURGE 0x0040
#define SND_APPLICATION 0x0080
#endif
typedef LONG LSTATUS;
#ifndef __cplusplus
/* swprintf and vswprintf of C99, as later SDK versions have them in C: with
   the size of the buffer (the C runtime of 1993 has the forms without it;
   C++ has both, see wchar.h of the run-time library). */
#include <wchar.h>
#undef swprintf
#undef vswprintf
#define swprintf __nt31_swprintf
#define vswprintf __nt31_vswprintf
#endif
#ifdef __cplusplus
extern "C" {
#endif
int WINAPI nt31_compare_string_ordinal(LPCWCH first, int firstSize, LPCWCH second, int secondSize,
                                       BOOL ignoreCase);
UINT WINAPI nt31_error_mode(void);
LANGID WINAPI nt31_system_ui_language(void);
DWORD WINAPI nt31_processor_count(void);
DWORD WINAPI nt31_signal_object_and_wait(HANDLE signal, HANDLE wait, DWORD milliseconds, BOOL alertable);
int WINAPI nt31_lcmap_string_ex(LPCWSTR locale, DWORD flags, LPCWSTR from, int fromSize, LPWSTR to, int toSize);
HRESULT WINAPI nt31_copy_file2(PCWSTR from, PCWSTR to, COPYFILE2_EXTENDED_PARAMETERS *parameters);
/* LoadLibraryEx without the search flags of Windows 8, which the system
   rejects: LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR becomes
   LOAD_WITH_ALTERED_SEARCH_PATH for a full path. */
HMODULE WINAPI nt31_LoadLibraryExW(LPCWSTR name, HANDLE file, DWORD flags);
HMODULE WINAPI nt31_LoadLibraryExA(LPCSTR name, HANDLE file, DWORD flags);
/* RegQueryInfoKey with NULL for the results that the caller does not need,
   which Windows NT 3.x does not allow. */
LONG WINAPI nt31_RegQueryInfoKeyW(HKEY key, LPWSTR className, LPDWORD classSize, LPDWORD reserved,
                                  LPDWORD subKeys, LPDWORD maxSubKey, LPDWORD maxClass, LPDWORD values,
                                  LPDWORD maxValueName, LPDWORD maxValue, LPDWORD securityDescriptor,
                                  PFILETIME lastWrite);
LONG WINAPI nt31_RegQueryInfoKeyA(HKEY key, LPSTR className, LPDWORD classSize, LPDWORD reserved, LPDWORD subKeys,
                                  LPDWORD maxSubKey, LPDWORD maxClass, LPDWORD values, LPDWORD maxValueName,
                                  LPDWORD maxValue, LPDWORD securityDescriptor, PFILETIME lastWrite);
/* CreateProcess without the flags of later systems: the extended start-up
   information (the attribute list has no effect), job and priority
   classes. On Windows NT 3.x a process that inherits no handles gets
   copies of the standard handles of the caller, as on later systems. */
BOOL WINAPI nt31_CreateProcessW(LPCWSTR application, LPWSTR commandLine, LPSECURITY_ATTRIBUTES processSecurity,
                                LPSECURITY_ATTRIBUTES threadSecurity, BOOL inheritHandles, DWORD flags,
                                LPVOID environment, LPCWSTR directory, LPSTARTUPINFOW startup,
                                LPPROCESS_INFORMATION information);
BOOL WINAPI nt31_CreateProcessA(LPCSTR application, LPSTR commandLine, LPSECURITY_ATTRIBUTES processSecurity,
                                LPSECURITY_ATTRIBUTES threadSecurity, BOOL inheritHandles, DWORD flags,
                                LPVOID environment, LPCSTR directory, LPSTARTUPINFOA startup,
                                LPPROCESS_INFORMATION information);
/* GetProcAddress that gives the function of this layer for a function of a
   later system (the tables in api/): for a call by name, as the System
   plug-in of NSIS makes it. */
FARPROC WINAPI nt31_winapi_GetProcAddress(HMODULE module, LPCSTR name);
/* Attribute lists for CreateProcess: the list exists, its attributes have
   no effect. */
BOOL WINAPI nt31_InitializeProcThreadAttributeList(LPPROC_THREAD_ATTRIBUTE_LIST list, DWORD count, DWORD flags,
                                                   PSIZE_T size);
BOOL WINAPI nt31_UpdateProcThreadAttribute(LPPROC_THREAD_ATTRIBUTE_LIST list, DWORD flags, DWORD_PTR attribute,
                                           PVOID value, SIZE_T size, PVOID previous, PSIZE_T returned);
#ifdef __cplusplus
}
#endif
/* The object namespaces of Terminal Services ("Local\\", "Global\\") came
   with Windows 2000: on earlier systems the name is without them. */
#ifdef __cplusplus
extern "C" {
#endif
HANDLE WINAPI nt31_CreateMutexW(LPSECURITY_ATTRIBUTES security, BOOL owner, LPCWSTR name);
HANDLE WINAPI nt31_CreateMutexA(LPSECURITY_ATTRIBUTES security, BOOL owner, LPCSTR name);
HANDLE WINAPI nt31_CreateEventW(LPSECURITY_ATTRIBUTES security, BOOL manual, BOOL initial, LPCWSTR name);
HANDLE WINAPI nt31_CreateEventA(LPSECURITY_ATTRIBUTES security, BOOL manual, BOOL initial, LPCSTR name);
HANDLE WINAPI nt31_CreateSemaphoreW(LPSECURITY_ATTRIBUTES security, LONG initial, LONG maximum, LPCWSTR name);
HANDLE WINAPI nt31_CreateSemaphoreA(LPSECURITY_ATTRIBUTES security, LONG initial, LONG maximum, LPCSTR name);
HANDLE WINAPI nt31_CreateFileMappingW(HANDLE file, LPSECURITY_ATTRIBUTES security, DWORD protection, DWORD high, DWORD low, LPCWSTR name);
HANDLE WINAPI nt31_CreateFileMappingA(HANDLE file, LPSECURITY_ATTRIBUTES security, DWORD protection, DWORD high, DWORD low, LPCSTR name);
HANDLE WINAPI nt31_OpenMutexW(DWORD access, BOOL inherit, LPCWSTR name);
HANDLE WINAPI nt31_OpenMutexA(DWORD access, BOOL inherit, LPCSTR name);
HANDLE WINAPI nt31_OpenEventW(DWORD access, BOOL inherit, LPCWSTR name);
HANDLE WINAPI nt31_OpenEventA(DWORD access, BOOL inherit, LPCSTR name);
HANDLE WINAPI nt31_OpenSemaphoreW(DWORD access, BOOL inherit, LPCWSTR name);
HANDLE WINAPI nt31_OpenSemaphoreA(DWORD access, BOOL inherit, LPCSTR name);
HANDLE WINAPI nt31_OpenFileMappingW(DWORD access, BOOL inherit, LPCWSTR name);
HANDLE WINAPI nt31_OpenFileMappingA(DWORD access, BOOL inherit, LPCSTR name);
/* Before Windows NT 4.0 a missing variable does not set the error code
   ERROR_ENVVAR_NOT_FOUND, which callers test. */
DWORD WINAPI nt31_GetEnvironmentVariableW(LPCWSTR name, LPWSTR buffer, DWORD size);
DWORD WINAPI nt31_GetEnvironmentVariableA(LPCSTR name, LPSTR buffer, DWORD size);
#ifdef __cplusplus
}
#endif
#define CreateMutexW nt31_CreateMutexW
#define CreateMutexA nt31_CreateMutexA
#define CreateEventW nt31_CreateEventW
#define CreateEventA nt31_CreateEventA
#define CreateSemaphoreW nt31_CreateSemaphoreW
#define CreateSemaphoreA nt31_CreateSemaphoreA
#define CreateFileMappingW nt31_CreateFileMappingW
#define CreateFileMappingA nt31_CreateFileMappingA
#define OpenMutexW nt31_OpenMutexW
#define OpenMutexA nt31_OpenMutexA
#define OpenEventW nt31_OpenEventW
#define OpenEventA nt31_OpenEventA
#define OpenSemaphoreW nt31_OpenSemaphoreW
#define OpenSemaphoreA nt31_OpenSemaphoreA
#define OpenFileMappingW nt31_OpenFileMappingW
#define OpenFileMappingA nt31_OpenFileMappingA
#define GetEnvironmentVariableW nt31_GetEnvironmentVariableW
#define GetEnvironmentVariableA nt31_GetEnvironmentVariableA
#define LoadLibraryExW nt31_LoadLibraryExW
#define LoadLibraryExA nt31_LoadLibraryExA
#undef RegQueryInfoKeyW
#undef RegQueryInfoKeyA
#undef RegQueryInfoKey
#define RegQueryInfoKeyW nt31_RegQueryInfoKeyW
#define RegQueryInfoKeyA nt31_RegQueryInfoKeyA
#ifdef UNICODE
#define RegQueryInfoKey nt31_RegQueryInfoKeyW
#else
#define RegQueryInfoKey nt31_RegQueryInfoKeyA
#endif
#undef CreateProcessW
#undef CreateProcessA
#define CreateProcessW nt31_CreateProcessW
#define CreateProcessA nt31_CreateProcessA
#ifdef UNICODE
#undef LoadLibraryEx
#define LoadLibraryEx nt31_LoadLibraryExW
#undef CreateProcess
#define CreateProcess nt31_CreateProcessW
#else
#undef LoadLibraryEx
#define LoadLibraryEx nt31_LoadLibraryExA
#undef CreateProcess
#define CreateProcess nt31_CreateProcessA
#endif
/* Power status (Windows NT 3.51 and later). */
#ifndef AC_LINE_OFFLINE
typedef struct _SYSTEM_POWER_STATUS {
    BYTE ACLineStatus;
    BYTE BatteryFlag;
    BYTE BatteryLifePercent;
    BYTE SystemStatusFlag;
    DWORD BatteryLifeTime;
    DWORD BatteryFullLifeTime;
} SYSTEM_POWER_STATUS, *LPSYSTEM_POWER_STATUS;
#define AC_LINE_OFFLINE 0x00
#define AC_LINE_ONLINE 0x01
#define AC_LINE_BACKUP_POWER 0x02
#define AC_LINE_UNKNOWN 0xFF
#define BATTERY_FLAG_HIGH 0x01
#define BATTERY_FLAG_LOW 0x02
#define BATTERY_FLAG_CRITICAL 0x04
#define BATTERY_FLAG_CHARGING 0x08
#define BATTERY_FLAG_NO_BATTERY 0x80
#define BATTERY_FLAG_UNKNOWN 0xFF
#define BATTERY_PERCENTAGE_UNKNOWN 0xFF
#define BATTERY_LIFE_UNKNOWN 0xFFFFFFFF
#endif
/* The environment block in UTF-16 for Windows NT 3.1: a copy of the block
   of GetEnvironmentStrings. */
#ifdef __cplusplus
extern "C" {
#endif
LPWCH WINAPI nt31_environment_strings_w(void);
BOOL WINAPI nt31_free_environment_strings_w(LPWCH block);
/* CommandLineToArgvW for a system whose shell32.dll does not have it
   (Windows NT 3.1). */
LPWSTR *WINAPI nt31_command_line_to_argv(LPCWSTR commandLine, int *count);
#ifdef __cplusplus
}
#endif
#ifndef GET_MODULE_HANDLE_EX_FLAG_PIN
#define GET_MODULE_HANDLE_EX_FLAG_PIN 0x00000001
#define GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT 0x00000002
#define GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS 0x00000004
#endif
#ifdef __cplusplus
extern "C" {
#endif
BOOL WINAPI nt31_get_module_handle_ex_a(DWORD flags, LPCSTR name, HMODULE *module);
BOOL WINAPI nt31_get_module_handle_ex_w(DWORD flags, LPCWSTR name, HMODULE *module);
#ifdef __cplusplus
}
#endif
/* The replacements with a fixed fallback result (gen_shims.py makes this
   header from api/base.txt). */
#include <nt31_winapi_shims.h>
#define SystemTimeToTzSpecificLocalTime nt31_SystemTimeToTzSpecificLocalTime
#define GlobalMemoryStatusEx nt31_GlobalMemoryStatusEx
#define GetDynamicTimeZoneInformation nt31_GetDynamicTimeZoneInformation
#define VerifyVersionInfoW nt31_VerifyVersionInfoW
#define VerifyVersionInfo nt31_VerifyVersionInfoW
#define RtlGenRandom nt31_RtlGenRandom
/* The system has no memory counters for a process and no vectored
   exception handlers: these calls fail. */
#define GetProcessMemoryInfo(process, counters, size) (SetLastError(ERROR_CALL_NOT_IMPLEMENTED), FALSE)
#define AddVectoredExceptionHandler(first, handler) ((void)(handler), (PVOID)NULL)
#define RemoveVectoredExceptionHandler(handle) ((void)(handle), 0UL)
/* The thread information block: the real one for x86; for the other
   processors a copy with the stack bounds of the thread. */
#define NtCurrentTeb nt31_NtCurrentTeb
#define GetVolumePathNameW nt31_GetVolumePathNameW
#define VirtualAllocEx nt31_VirtualAllocEx
#define VirtualFreeEx nt31_VirtualFreeEx
#define GetFileSizeEx nt31_GetFileSizeEx
/* The system information has no separate form for a 32-bit process on a
   64-bit system. */
#define GetNativeSystemInfo GetSystemInfo
/* No name of a mapped file: this call fails. */
#define GetMappedFileNameW(process, address, name, size) (SetLastError(ERROR_CALL_NOT_IMPLEMENTED), 0UL)
#define QueryWorkingSet(process, buffer, size) (SetLastError(ERROR_CALL_NOT_IMPLEMENTED), FALSE)
#define HeapSetInformation(heap, kind, data, size) (SetLastError(ERROR_CALL_NOT_IMPLEMENTED), FALSE)
#define InitializeProcThreadAttributeList nt31_InitializeProcThreadAttributeList
#define UpdateProcThreadAttribute nt31_UpdateProcThreadAttribute
#define DeleteProcThreadAttributeList(list) ((void)(list))
#define SetThreadIdealProcessor(thread, processor) (SetLastError(ERROR_CALL_NOT_IMPLEMENTED), (DWORD)-1)
#define GetLogicalProcessorInformation(buffer, length) (SetLastError(ERROR_CALL_NOT_IMPLEMENTED), FALSE)
#define GetFileAttributesExA nt31_GetFileAttributesExA
#ifdef UNICODE
#define GetFileAttributesEx GetFileAttributesExW
#else
#define GetFileAttributesEx nt31_GetFileAttributesExA
#endif
/* Lists with interlocked access (Windows XP); nt31_winapi.c has them with a
   lock. Not macros: the names are the real ones. */
typedef struct _SLIST_ENTRY {
    struct _SLIST_ENTRY *Next;
} SLIST_ENTRY, *PSLIST_ENTRY;
typedef union _SLIST_HEADER {
    ULONGLONG Alignment;
    struct {
        SLIST_ENTRY Next;
        WORD Depth;
        WORD Sequence;
    };
} SLIST_HEADER, *PSLIST_HEADER;
#ifdef __cplusplus
extern "C" {
#endif
void WINAPI InitializeSListHead(PSLIST_HEADER head);
PSLIST_ENTRY WINAPI InterlockedPushEntrySList(PSLIST_HEADER head, PSLIST_ENTRY entry);
PSLIST_ENTRY WINAPI InterlockedPopEntrySList(PSLIST_HEADER head);
PSLIST_ENTRY WINAPI InterlockedFlushSList(PSLIST_HEADER head);
USHORT WINAPI QueryDepthSList(PSLIST_HEADER head);
#ifdef __cplusplus
}
#endif
/* The system has no geographic location of the user. */
typedef LONG GEOID;
typedef DWORD GEOTYPE, GEOCLASS;
#define GEOID_NOT_AVAILABLE (-1)
#define GEOCLASS_NATION 16
#define GEO_ISO2 4
#define GEO_ISO3 5
#define GetUserGeoID(geo_class) ((GEOID)GEOID_NOT_AVAILABLE)
#define GetGeoInfoW(id, type, data, size, language) (SetLastError(ERROR_CALL_NOT_IMPLEMENTED), 0)
#ifndef STDMETHODCALLTYPE
#define STDMETHODCALLTYPE __stdcall
#endif
#ifdef UNICODE
#define GetLongPathName GetLongPathNameW
#endif
/* No search path change for DLLs. */
#define SetDllDirectoryW(path) ((void)(path), FALSE)
/* Sources declare functions of later systems with this macro; the port
   has these functions in its library, not as imports. */
#ifndef DECLSPEC_IMPORT
#define DECLSPEC_IMPORT
#endif
#endif
