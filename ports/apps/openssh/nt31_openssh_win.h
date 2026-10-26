/*
 * Declarations of the OpenSSH port that need <windows.h>; see
 * nt31_openssh.h.
 *
 */
#ifndef NT31_OPENSSH_WIN_H
#define NT31_OPENSSH_WIN_H

#ifndef ARRAYSIZE
#define ARRAYSIZE(array) (sizeof(array) / sizeof((array)[0]))
#endif
#define IS_HIGH_SURROGATE(c) ((c) >= 0xD800 && (c) <= 0xDBFF)
#define IS_LOW_SURROGATE(c) ((c) >= 0xDC00 && (c) <= 0xDFFF)
#define IS_SURROGATE_PAIR(high, low) (IS_HIGH_SURROGATE(high) && IS_LOW_SURROGATE(low))

/* --- C runtime --- */

#define _O_U16TEXT 0x20000
#ifndef SIGSEGV
#define SIGSEGV 11
#endif

/* As in sys/stat.h of the compatibility layer, which the POSIX layer of
   OpenSSH does not include. */
typedef __int64 __time64_t;
#ifndef _STAT64_DEFINED
#define _STAT64_DEFINED
struct _stat64 {
    short st_dev;
    unsigned short st_ino;
    unsigned short st_mode;
    short st_nlink;
    short st_uid;
    short st_gid;
    short st_rdev;
    __int64 st_size;
    __time64_t st_atime;
    __time64_t st_mtime;
    __time64_t st_ctime;
};
#endif
int _stat64(const char *path, struct _stat64 *status);
int _wstat64(const wchar_t *path, struct _stat64 *status);
/* The _fstat64 of the run-time library fills its own struct _stat64, which
   has 32-bit device numbers. */
#define _fstat64 nt31_openssh_fstat64
int _fstat64(int fd, struct _stat64 *status);

/* --- status codes and small constants --- */

#ifndef _NTSTATUS_DEFINED
#define _NTSTATUS_DEFINED
typedef LONG NTSTATUS;
#endif
#ifndef STATUS_SUCCESS
#define STATUS_SUCCESS ((NTSTATUS)0)
#endif
#define STATUS_ASSERTION_FAILURE ((NTSTATUS)0xC0000420L)
#ifndef S_OK
#define S_OK 0L
#endif
#define ERROR_GRACEFUL_DISCONNECT 1226
#define IPV6_V6ONLY 27
#ifndef IPPROTO_IPV6
#define IPPROTO_IPV6 41
#endif
#ifndef DRIVE_UNKNOWN
#define DRIVE_UNKNOWN 0
#define DRIVE_NO_ROOT_DIR 1
#endif
#ifndef KEY_WOW64_64KEY
#define KEY_WOW64_64KEY 0x0100
#endif
#define LOAD_LIBRARY_SEARCH_SYSTEM32 0x00000800
#define MAPVK_VK_TO_VSC 0

/* --- console --- */

#define COMMON_LVB_LEADING_BYTE 0x0100
#define COMMON_LVB_TRAILING_BYTE 0x0200
#define COMMON_LVB_REVERSE_VIDEO 0x4000
#define COMMON_LVB_UNDERSCORE 0x8000
typedef struct {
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
typedef struct {
    ULONG cbSize;
    DWORD nFont;
    COORD dwFontSize;
    UINT FontFamily;
    UINT FontWeight;
    WCHAR FaceName[32];
} CONSOLE_FONT_INFOEX, *PCONSOLE_FONT_INFOEX;

/* Console events for other programs came with Windows XP. */
typedef HANDLE HWINEVENTHOOK;
typedef VOID(CALLBACK *WINEVENTPROC)(HWINEVENTHOOK hook, DWORD event, HWND window, LONG object,
                                     LONG child, DWORD thread, DWORD time);
#define WINEVENT_OUTOFCONTEXT 0
#define EVENT_CONSOLE_CARET 0x4001
#define EVENT_CONSOLE_UPDATE_REGION 0x4002
#define EVENT_CONSOLE_UPDATE_SIMPLE 0x4003
#define EVENT_CONSOLE_UPDATE_SCROLL 0x4004
#define EVENT_CONSOLE_LAYOUT 0x4005
#define EVENT_CONSOLE_START_APPLICATION 0x4006
#define EVENT_CONSOLE_END_APPLICATION 0x4007

HWND WINAPI GetConsoleWindow(void);
BOOL WINAPI GetConsoleScreenBufferInfoEx(HANDLE console, PCONSOLE_SCREEN_BUFFER_INFOEX info);

/* --- helpers of other system libraries --- */

BOOL WINAPI PathMatchSpecW(LPCWSTR file, LPCWSTR pattern);
BOOL WINAPI CreateProcessAsUserW(HANDLE token, LPCWSTR application, LPWSTR commandLine,
                                 LPSECURITY_ATTRIBUTES processSecurity,
                                 LPSECURITY_ATTRIBUTES threadSecurity, BOOL inheritHandles,
                                 DWORD flags, LPVOID environment, LPCWSTR directory,
                                 LPSTARTUPINFOW startup, LPPROCESS_INFORMATION information);
#ifndef UInt32x32To64
#define UInt32x32To64(a, b) ((unsigned __int64)(unsigned int)(a) * (unsigned __int64)(unsigned int)(b))
#endif
int _get_wpgmptr(wchar_t **program);
int _wsopen_s(int *fd, const wchar_t *path, int flags, int share, int mode);

HANDLE WINAPI CreateJobObjectW(LPSECURITY_ATTRIBUTES security, LPCWSTR name);
BOOL WINAPI SetInformationJobObject(HANDLE job, int informationClass, LPVOID information, DWORD size);
BOOL WINAPI AssignProcessToJobObject(HANDLE job, HANDLE process);
BOOL WINAPI AttachConsole(DWORD process);
#ifndef _HRESULT_DEFINED
#define _HRESULT_DEFINED
typedef LONG HRESULT;
#endif
HRESULT __cdecl StringCbPrintfExA(char *buffer, size_t size, char **end, size_t *remaining, DWORD flags,
                                  const char *format, ...);

/* nt31_usertoken.c */
int nt31_home_directory(const wchar_t *user, const wchar_t *domain, wchar_t *home, size_t size);
int nt31_accept_wait(unsigned int listener, HANDLE event);
void nt31_prepend_path(const wchar_t *directory);
void nt31_job_add(HANDLE process);
void nt31_end_jobs(void);
void nt31_end_jobs_at_exit(void);

/* --- job objects (Windows 2000) --- */

typedef struct {
    LARGE_INTEGER PerProcessUserTimeLimit;
    LARGE_INTEGER PerJobUserTimeLimit;
    DWORD LimitFlags;
    SIZE_T MinimumWorkingSetSize;
    SIZE_T MaximumWorkingSetSize;
    DWORD ActiveProcessLimit;
    ULONG_PTR Affinity;
    DWORD PriorityClass;
    DWORD SchedulingClass;
} JOBOBJECT_BASIC_LIMIT_INFORMATION;
typedef struct {
    JOBOBJECT_BASIC_LIMIT_INFORMATION BasicLimitInformation;
    ULONGLONG IoInfo[6];
    SIZE_T ProcessMemoryLimit;
    SIZE_T JobMemoryLimit;
    SIZE_T PeakProcessMemoryUsed;
    SIZE_T PeakJobMemoryUsed;
} JOBOBJECT_EXTENDED_LIMIT_INFORMATION;
#define JobObjectExtendedLimitInformation 9
#define JOB_OBJECT_LIMIT_BREAKAWAY_OK 0x00000800
#define JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE 0x00002000

/* --- text encodings of the CryptoAPI helpers --- */

#define CryptBinaryToString CryptBinaryToStringA
#define CryptStringToBinary CryptStringToBinaryA
#define CRYPT_STRING_BASE64 0x00000001
#define CRYPT_STRING_STRICT 0x20000000
#define CRYPT_STRING_NOCRLF 0x40000000
BOOL WINAPI CryptBinaryToStringA(const BYTE *binary, DWORD size, DWORD flags, LPSTR text, DWORD *textSize);
BOOL WINAPI CryptStringToBinaryA(LPCSTR text, DWORD textSize, DWORD flags, BYTE *binary, DWORD *size,
                                 DWORD *skipped, DWORD *usedFlags);

#define SEC_ENTRY WINAPI

/* --- LSA and name translation, for the function pointer types of
       w32api_proxies.h --- */

typedef struct {
    USHORT Length;
    USHORT MaximumLength;
    PWSTR Buffer;
} LSA_UNICODE_STRING, *PLSA_UNICODE_STRING, UNICODE_STRING, *PUNICODE_STRING;
typedef struct {
    ULONG Length;
    HANDLE RootDirectory;
    PLSA_UNICODE_STRING ObjectName;
    ULONG Attributes;
    PVOID SecurityDescriptor;
    PVOID SecurityQualityOfService;
} LSA_OBJECT_ATTRIBUTES, *PLSA_OBJECT_ATTRIBUTES;
typedef PVOID LSA_HANDLE, *PLSA_HANDLE;
typedef enum {
    NameUnknown = 0,
    NameFullyQualifiedDN = 1,
    NameSamCompatible = 2,
    NameDisplay = 3,
    NameUniqueId = 6,
    NameCanonical = 7,
    NameUserPrincipal = 8
} EXTENDED_NAME_FORMAT;
typedef struct {
    SIZE_T PagedPoolLimit;
    SIZE_T NonPagedPoolLimit;
    SIZE_T MinimumWorkingSetSize;
    SIZE_T MaximumWorkingSetSize;
    SIZE_T PagefileLimit;
    LARGE_INTEGER TimeLimit;
} QUOTA_LIMITS, *PQUOTA_LIMITS;

#endif
