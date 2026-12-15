#include_next <winbase.h>

#ifndef NT31_WINBASE_COMPAT_H
#define NT31_WINBASE_COMPAT_H
#include <basetsd.h>
#include <sal.h>

/* Names of later SDK versions that declarations in programs use. */
#ifndef WINBASEAPI
#define WINBASEAPI
#endif
#ifndef WINUSERAPI
#define WINUSERAPI
#endif
#ifndef WINADVAPI
#define WINADVAPI
#endif
#ifndef _W64
#define _W64
#endif

/* GetSystemTimeAsFileTime is newer than the SDK; <chrono> needs it. */
#ifdef __cplusplus
extern "C" {
#endif
VOID WINAPI GetSystemTimeAsFileTime(LPFILETIME lpFileTime);

/* Functions of Windows 7 and Vista that libc++ uses; see
   nt31_win32_compat.c. */
#ifndef ALL_PROCESSOR_GROUPS
#define ALL_PROCESSOR_GROUPS 0xffff
#endif
DWORD WINAPI GetActiveProcessorCount(WORD group);
#define LOCALE_NAME_MAX_LENGTH 85
#define LOCALE_NAME_INVARIANT L""
#define LOCALE_NAME_USER_DEFAULT NULL
#define LOCALE_NAME_SYSTEM_DEFAULT L"!x-sys-default-locale"
#ifndef LOCALE_IDEFAULTANSICODEPAGE
#define LOCALE_IDEFAULTANSICODEPAGE 0x00001004
#endif
int WINAPI GetLocaleInfoEx(LPCWSTR name, DWORD type, LPWSTR data, int size);

/* File API of later Windows versions that libc++'s <filesystem> uses.
   Implemented in nt31_win32_compat.c: by-handle queries go to the native
   NT calls in ntdll.dll, which Windows NT 3.1 already has. Symbolic and
   hard links do not exist here; those calls fail with
   ERROR_CALL_NOT_IMPLEMENTED. */

/* Flags that Windows NT 3.x does not know are defined as 0, so that
   CreateFileW and the others do not reject the call. */
#ifndef FILE_SHARE_DELETE
#define FILE_SHARE_DELETE 0
#endif
#ifndef FILE_FLAG_OPEN_REPARSE_POINT
#define FILE_FLAG_OPEN_REPARSE_POINT 0
#endif
#ifndef MOVEFILE_WRITE_THROUGH
#define MOVEFILE_WRITE_THROUGH 0
#endif
#ifndef MB_ERR_INVALID_CHARS
#define MB_ERR_INVALID_CHARS 0
#endif

#ifndef INVALID_FILE_ATTRIBUTES
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)
#endif
#ifndef FILE_ATTRIBUTE_REPARSE_POINT
#define FILE_ATTRIBUTE_REPARSE_POINT 0x00000400
#endif
#ifndef IO_REPARSE_TAG_SYMLINK
#define IO_REPARSE_TAG_SYMLINK 0xA000000CL
#endif
#ifndef MAXIMUM_REPARSE_DATA_BUFFER_SIZE
#define MAXIMUM_REPARSE_DATA_BUFFER_SIZE (16 * 1024)
#endif
#ifndef FSCTL_GET_REPARSE_POINT
#define FSCTL_GET_REPARSE_POINT 0x000900A8
#endif
#ifndef SYMBOLIC_LINK_FLAG_DIRECTORY
#define SYMBOLIC_LINK_FLAG_DIRECTORY 0x1
#define SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE 0x2
#endif
#ifndef FILE_NAME_NORMALIZED
#define FILE_NAME_NORMALIZED 0x0
#define FILE_NAME_OPENED 0x8
#define VOLUME_NAME_DOS 0x0
#define VOLUME_NAME_GUID 0x1
#define VOLUME_NAME_NT 0x2
#define VOLUME_NAME_NONE 0x4
#endif
#ifndef FSCTL_SET_SPARSE
#define FSCTL_SET_SPARSE 0x000900C4
#endif
#ifndef ERROR_NOT_A_REPARSE_POINT
#define ERROR_NOT_A_REPARSE_POINT 4390L
#endif
#ifndef ERROR_RETRY
#define ERROR_RETRY 1237L
#endif
#ifndef ERROR_TIMEOUT
#define ERROR_TIMEOUT 1460L
#endif
#ifndef ERROR_REPARSE_TAG_INVALID
#define ERROR_REPARSE_TAG_INVALID 4393L
#endif

typedef enum _FILE_INFO_BY_HANDLE_CLASS {
    FileBasicInfo = 0,
    FileStandardInfo = 1,
    FileNameInfo = 2,
    FileRenameInfo = 3,
    FileDispositionInfo = 4,
    FileAttributeTagInfo = 9
} FILE_INFO_BY_HANDLE_CLASS;

typedef struct _FILE_NAME_INFO {
    DWORD FileNameLength;
    WCHAR FileName[1];
} FILE_NAME_INFO, *PFILE_NAME_INFO;

typedef struct _FILE_RENAME_INFO {
    BOOLEAN ReplaceIfExists;
    HANDLE RootDirectory;
    DWORD FileNameLength;
    WCHAR FileName[1];
} FILE_RENAME_INFO, *PFILE_RENAME_INFO;

typedef struct _FILE_BASIC_INFO {
    LARGE_INTEGER CreationTime;
    LARGE_INTEGER LastAccessTime;
    LARGE_INTEGER LastWriteTime;
    LARGE_INTEGER ChangeTime;
    DWORD FileAttributes;
} FILE_BASIC_INFO;

typedef struct _FILE_STANDARD_INFO {
    LARGE_INTEGER AllocationSize;
    LARGE_INTEGER EndOfFile;
    DWORD NumberOfLinks;
    BOOLEAN DeletePending;
    BOOLEAN Directory;
} FILE_STANDARD_INFO;

typedef struct _FILE_DISPOSITION_INFO {
    BOOLEAN DeleteFile;
} FILE_DISPOSITION_INFO;

typedef struct _FILE_ATTRIBUTE_TAG_INFO {
    DWORD FileAttributes;
    DWORD ReparseTag;
} FILE_ATTRIBUTE_TAG_INFO;

BOOL WINAPI GetFileInformationByHandleEx(HANDLE file, FILE_INFO_BY_HANDLE_CLASS infoClass, LPVOID info, DWORD size);
BOOL WINAPI SetFileInformationByHandle(HANDLE file, FILE_INFO_BY_HANDLE_CLASS infoClass, LPVOID info, DWORD size);
DWORD WINAPI GetFinalPathNameByHandleW(HANDLE file, LPWSTR path, DWORD size, DWORD flags);
BOOL WINAPI SetFilePointerEx(HANDLE file, LARGE_INTEGER distance, PLARGE_INTEGER newPosition, DWORD method);
BOOL WINAPI GetDiskFreeSpaceExW(LPCWSTR directory, PULARGE_INTEGER freeToCaller, PULARGE_INTEGER total,
                                PULARGE_INTEGER totalFree);
BOOLEAN WINAPI CreateSymbolicLinkW(LPCWSTR link, LPCWSTR target, DWORD flags);
BOOLEAN WINAPI CreateSymbolicLinkA(LPCSTR link, LPCSTR target, DWORD flags);
#ifndef SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE
#define SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE 0x2
#endif
BOOL WINAPI GetDiskFreeSpaceExA(LPCSTR directory, PULARGE_INTEGER freeToCaller, PULARGE_INTEGER total,
                                PULARGE_INTEGER totalFree);
BOOL WINAPI CreateHardLinkW(LPCWSTR link, LPCWSTR target, LPSECURITY_ATTRIBUTES security);
BOOL WINAPI CreateHardLinkA(LPCSTR link, LPCSTR target, LPSECURITY_ATTRIBUTES security);
BOOL WINAPI AreFileApisANSI(VOID);
VOID WINAPI SetFileApisToANSI(VOID);

/* Thread API of later Windows versions that libc++'s thread support uses.
   Implemented in nt31_threads.c with Windows NT 3.1 primitives (events,
   thread-local storage) and atomic instructions. The slim reader/writer
   lock is a spin-and-yield lock for short critical sections. */
typedef struct _RTL_SRWLOCK {
    PVOID Ptr;
} SRWLOCK, *PSRWLOCK;
typedef struct _RTL_CONDITION_VARIABLE {
    PVOID Ptr;
} CONDITION_VARIABLE, *PCONDITION_VARIABLE;
typedef union _RTL_RUN_ONCE {
    PVOID Ptr;
} INIT_ONCE, *PINIT_ONCE;
#define RTL_SRWLOCK_INIT {0}
#define RTL_CONDITION_VARIABLE_INIT {0}
#define RTL_RUN_ONCE_INIT {0}
#define SRWLOCK_INIT RTL_SRWLOCK_INIT
#define CONDITION_VARIABLE_INIT RTL_CONDITION_VARIABLE_INIT
#define INIT_ONCE_STATIC_INIT RTL_RUN_ONCE_INIT
#define CONDITION_VARIABLE_LOCKMODE_SHARED 0x1
typedef BOOL(WINAPI *PINIT_ONCE_FN)(PINIT_ONCE initOnce, PVOID parameter, PVOID *context);
typedef VOID(WINAPI *PFLS_CALLBACK_FUNCTION)(PVOID data);
#ifndef FLS_OUT_OF_INDEXES
#define FLS_OUT_OF_INDEXES ((DWORD)0xFFFFFFFF)
#endif

VOID WINAPI AcquireSRWLockExclusive(PSRWLOCK lock);
BOOLEAN WINAPI TryAcquireSRWLockExclusive(PSRWLOCK lock);
VOID WINAPI ReleaseSRWLockExclusive(PSRWLOCK lock);
VOID WINAPI AcquireSRWLockShared(PSRWLOCK lock);
BOOLEAN WINAPI TryAcquireSRWLockShared(PSRWLOCK lock);
VOID WINAPI ReleaseSRWLockShared(PSRWLOCK lock);
VOID WINAPI WakeConditionVariable(PCONDITION_VARIABLE condition);
VOID WINAPI WakeAllConditionVariable(PCONDITION_VARIABLE condition);
BOOL WINAPI SleepConditionVariableSRW(PCONDITION_VARIABLE condition, PSRWLOCK lock, DWORD milliseconds, ULONG flags);
BOOL WINAPI SleepConditionVariableCS(PCONDITION_VARIABLE condition, PCRITICAL_SECTION section, DWORD milliseconds);
BOOL WINAPI InitOnceExecuteOnce(PINIT_ONCE initOnce, PINIT_ONCE_FN function, PVOID parameter, PVOID *context);
/* The synchronous form; INIT_ONCE_ASYNC is handled as synchronous. */
#define INIT_ONCE_CHECK_ONLY 0x00000001UL
#define INIT_ONCE_ASYNC 0x00000002UL
#define INIT_ONCE_INIT_FAILED 0x00000004UL
BOOL WINAPI InitOnceBeginInitialize(PINIT_ONCE initOnce, DWORD flags, PBOOL pending, PVOID *context);
BOOL WINAPI InitOnceComplete(PINIT_ONCE initOnce, DWORD flags, PVOID context);
BOOL WINAPI TryEnterCriticalSection(LPCRITICAL_SECTION section);
DWORD WINAPI GetThreadId(HANDLE thread);
BOOL WINAPI SwitchToThread(VOID);
/* Fiber-local storage is thread-local storage here (no fibers are used).
   The callbacks run when a thread that _beginthreadex started ends. */
DWORD WINAPI FlsAlloc(PFLS_CALLBACK_FUNCTION callback);
PVOID WINAPI FlsGetValue(DWORD index);
BOOL WINAPI FlsSetValue(DWORD index, PVOID value);
BOOL WINAPI FlsFree(DWORD index);
/* Windows NT 3.x writes the thread identifier through lpThreadId without a
   check; later systems accept NULL, and current programs pass it: a call of
   CreateThread goes to __nt31_CreateThread of nt31_threads.c (an asm label:
   structures have members with this name, for example DEBUG_EVENT). */
#if defined(_M_IX86)
HANDLE WINAPI CreateThread(LPSECURITY_ATTRIBUTES security, DWORD stackSize, LPTHREAD_START_ROUTINE start,
                           LPVOID parameter, DWORD flags, LPDWORD threadId) __asm__("___nt31_CreateThread@24");
#else
HANDLE WINAPI CreateThread(LPSECURITY_ATTRIBUTES security, DWORD stackSize, LPTHREAD_START_ROUTINE start,
                           LPVOID parameter, DWORD flags, LPDWORD threadId) __asm__("__nt31_CreateThread");
#endif
/* Windows NT 3.1 does not fill the processor architecture, level and
   revision of SYSTEM_INFO (members of later SDK versions; the header overlay
   has them). */
#ifndef PROCESSOR_ARCHITECTURE_INTEL
#define PROCESSOR_ARCHITECTURE_INTEL 0
#define PROCESSOR_ARCHITECTURE_MIPS 1
#define PROCESSOR_ARCHITECTURE_ALPHA 2
#define PROCESSOR_ARCHITECTURE_PPC 3
#define PROCESSOR_ARCHITECTURE_UNKNOWN 0xFFFF
#endif
#ifndef PROCESSOR_ARCHITECTURE_AMD64
#define PROCESSOR_ARCHITECTURE_SHX 4
#define PROCESSOR_ARCHITECTURE_ARM 5
#define PROCESSOR_ARCHITECTURE_IA64 6
#define PROCESSOR_ARCHITECTURE_ALPHA64 7
#define PROCESSOR_ARCHITECTURE_MSIL 8
#define PROCESSOR_ARCHITECTURE_AMD64 9
#define PROCESSOR_ARCHITECTURE_IA32_ON_WIN64 10
#define PROCESSOR_ARCHITECTURE_ARM64 12
#endif
VOID WINAPI __nt31_GetSystemInfo(LPSYSTEM_INFO information);
#define GetSystemInfo __nt31_GetSystemInfo
/* The SDK C runtime has only _beginthread. */
unsigned long _beginthreadex(void *security, unsigned stackSize, unsigned(WINAPI *start)(void *), void *argument,
                             unsigned flags, unsigned *threadId);
void _endthreadex(unsigned code);
/* Functions and types of Windows NT 3.5 and later; see
   nt31_win32_compat.c. */
#ifndef HasOverlappedIoCompleted
#define HasOverlappedIoCompleted(overlapped) ((overlapped)->Internal != 0x103 /* STATUS_PENDING */)
#endif
#ifndef SecureZeroMemory
#define SecureZeroMemory(pointer, size) ((void)memset((void *volatile)(pointer), 0, (size)))
#endif
#define GetTickCount64() ((ULONGLONG)GetTickCount())

#ifndef VER_PLATFORM_WIN32_NT
#define VER_PLATFORM_WIN32s 0
#define VER_PLATFORM_WIN32_WINDOWS 1
#define VER_PLATFORM_WIN32_NT 2
#define VER_NT_WORKSTATION 1
typedef struct _OSVERSIONINFOA {
    DWORD dwOSVersionInfoSize;
    DWORD dwMajorVersion;
    DWORD dwMinorVersion;
    DWORD dwBuildNumber;
    DWORD dwPlatformId;
    CHAR szCSDVersion[128];
} OSVERSIONINFOA, *LPOSVERSIONINFOA;
typedef struct _OSVERSIONINFOW {
    DWORD dwOSVersionInfoSize;
    DWORD dwMajorVersion;
    DWORD dwMinorVersion;
    DWORD dwBuildNumber;
    DWORD dwPlatformId;
    WCHAR szCSDVersion[128];
} OSVERSIONINFOW, *LPOSVERSIONINFOW;
typedef struct _OSVERSIONINFOEXW {
    DWORD dwOSVersionInfoSize;
    DWORD dwMajorVersion;
    DWORD dwMinorVersion;
    DWORD dwBuildNumber;
    DWORD dwPlatformId;
    WCHAR szCSDVersion[128];
    WORD wServicePackMajor;
    WORD wServicePackMinor;
    WORD wSuiteMask;
    BYTE wProductType;
    BYTE wReserved;
} OSVERSIONINFOEXW, *LPOSVERSIONINFOEXW;
typedef struct _OSVERSIONINFOEXA {
    DWORD dwOSVersionInfoSize;
    DWORD dwMajorVersion;
    DWORD dwMinorVersion;
    DWORD dwBuildNumber;
    DWORD dwPlatformId;
    CHAR szCSDVersion[128];
    WORD wServicePackMajor;
    WORD wServicePackMinor;
    WORD wSuiteMask;
    BYTE wProductType;
    BYTE wReserved;
} OSVERSIONINFOEXA, *LPOSVERSIONINFOEXA;
#ifdef UNICODE
typedef OSVERSIONINFOW OSVERSIONINFO, *LPOSVERSIONINFO;
#define GetVersionEx GetVersionExW
#else
typedef OSVERSIONINFOA OSVERSIONINFO, *LPOSVERSIONINFO;
#define GetVersionEx GetVersionExA
#endif
/* From GetVersion(): Windows NT 3.1 has no GetVersionEx. */
BOOL WINAPI GetVersionExW(LPOSVERSIONINFOW info);
BOOL WINAPI GetVersionExA(LPOSVERSIONINFOA info);
#endif

/* Without the system function, a handle keeps the inheritance that it was
   opened with. */
#ifndef HANDLE_FLAG_INHERIT
#define HANDLE_FLAG_INHERIT 0x00000001
#define HANDLE_FLAG_PROTECT_FROM_CLOSE 0x00000002
#endif
BOOL WINAPI GetHandleInformation(HANDLE handle, LPDWORD flags);
BOOL WINAPI SetHandleInformation(HANDLE handle, DWORD mask, DWORD flags);

typedef enum _GET_FILEEX_INFO_LEVELS { GetFileExInfoStandard } GET_FILEEX_INFO_LEVELS;
typedef struct _WIN32_FILE_ATTRIBUTE_DATA {
    DWORD dwFileAttributes;
    FILETIME ftCreationTime;
    FILETIME ftLastAccessTime;
    FILETIME ftLastWriteTime;
    DWORD nFileSizeHigh;
    DWORD nFileSizeLow;
} WIN32_FILE_ATTRIBUTE_DATA, *LPWIN32_FILE_ATTRIBUTE_DATA;
/* From FindFirstFileW. */
BOOL WINAPI GetFileAttributesExW(LPCWSTR path, GET_FILEEX_INFO_LEVELS level, LPVOID data);

/* Well-known security identifiers; see nt31_security.c. */
#define SECURITY_MAX_SID_SIZE 68
typedef enum {
    WinNullSid = 0,
    WinWorldSid = 1,
    WinLocalSid = 2,
    WinCreatorOwnerSid = 3,
    WinCreatorGroupSid = 4,
    WinNtAuthoritySid = 7,
    WinNetworkSid = 9,
    WinInteractiveSid = 13,
    WinServiceSid = 14,
    WinAnonymousSid = 15,
    WinSelfSid = 16,
    WinAuthenticatedUserSid = 17,
    WinLocalSystemSid = 22,
    WinLocalServiceSid = 23,
    WinNetworkServiceSid = 24,
    WinBuiltinAdministratorsSid = 26,
    WinBuiltinUsersSid = 27,
    WinBuiltinGuestsSid = 28
} WELL_KNOWN_SID_TYPE;
BOOL WINAPI CreateWellKnownSid(WELL_KNOWN_SID_TYPE type, PSID domain, PSID sid, DWORD *size);
BOOL WINAPI IsWellKnownSid(PSID sid, WELL_KNOWN_SID_TYPE type);
BOOL WINAPI CheckTokenMembership(HANDLE token, PSID sid, PBOOL member);

/* CreateProcess that also starts a program whose name is in quotes at the
   start of the command line, which Windows NT 3.1 does not find. */
BOOL WINAPI __nt31_CreateProcessW(LPCWSTR application, LPWSTR commandLine, LPSECURITY_ATTRIBUTES processSecurity,
                                  LPSECURITY_ATTRIBUTES threadSecurity, BOOL inheritHandles, DWORD flags,
                                  LPVOID environment, LPCWSTR directory, LPSTARTUPINFOW startup,
                                  LPPROCESS_INFORMATION information);
BOOL WINAPI __nt31_CreateProcessA(LPCSTR application, LPSTR commandLine, LPSECURITY_ATTRIBUTES processSecurity,
                                  LPSECURITY_ATTRIBUTES threadSecurity, BOOL inheritHandles, DWORD flags,
                                  LPVOID environment, LPCSTR directory, LPSTARTUPINFOA startup,
                                  LPPROCESS_INFORMATION information);
#define CreateProcessW __nt31_CreateProcessW
#define CreateProcessA __nt31_CreateProcessA

/* User APCs, thread handles by identifier, I/O cancellation and waitable
   timers; see nt31_apc.c for how they work on this system and for their
   limits. */
typedef VOID(CALLBACK *PAPCFUNC)(ULONG_PTR argument);
typedef VOID(CALLBACK *PTIMERAPCROUTINE)(LPVOID argument, DWORD timeLow, DWORD timeHigh);
DWORD WINAPI QueueUserAPC(PAPCFUNC function, HANDLE thread, ULONG_PTR argument);
DWORD WINAPI __nt31_SleepEx(DWORD milliseconds, BOOL alertable);
DWORD WINAPI __nt31_WaitForSingleObjectEx(HANDLE handle, DWORD milliseconds, BOOL alertable);
DWORD WINAPI __nt31_WaitForMultipleObjectsEx(DWORD count, const HANDLE *handles, BOOL waitAll,
                                             DWORD milliseconds, BOOL alertable);
#define SleepEx __nt31_SleepEx
#define WaitForSingleObjectEx __nt31_WaitForSingleObjectEx
#define WaitForMultipleObjectsEx __nt31_WaitForMultipleObjectsEx
HANDLE WINAPI OpenThread(DWORD access, BOOL inherit, DWORD threadId);
BOOL WINAPI CancelIo(HANDLE file);
BOOL WINAPI CancelIoEx(HANDLE file, LPOVERLAPPED overlapped);
BOOL WINAPI CancelSynchronousIo(HANDLE thread);
#ifndef TIMER_ALL_ACCESS
#define TIMER_ALL_ACCESS EVENT_ALL_ACCESS
#endif
#define CREATE_WAITABLE_TIMER_MANUAL_RESET 0x00000001
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
HANDLE WINAPI CreateWaitableTimerW(LPSECURITY_ATTRIBUTES security, BOOL manualReset, LPCWSTR name);
HANDLE WINAPI CreateWaitableTimerA(LPSECURITY_ATTRIBUTES security, BOOL manualReset, LPCSTR name);
HANDLE WINAPI CreateWaitableTimerExW(LPSECURITY_ATTRIBUTES security, LPCWSTR name, DWORD flags, DWORD access);
BOOL WINAPI SetWaitableTimer(HANDLE timer, const LARGE_INTEGER *dueTime, LONG period,
                             PTIMERAPCROUTINE routine, LPVOID argument, BOOL resume);
BOOL WINAPI SetWaitableTimerEx(HANDLE timer, const LARGE_INTEGER *dueTime, LONG period,
                               PTIMERAPCROUTINE routine, LPVOID argument, void *wakeContext,
                               ULONG tolerableDelay);
BOOL WINAPI CancelWaitableTimer(HANDLE timer);
#ifdef UNICODE
#define CreateWaitableTimer CreateWaitableTimerW
#else
#define CreateWaitableTimer CreateWaitableTimerA
#endif

/* Without the system function, the path comes back as it is. */
DWORD WINAPI GetLongPathNameW(LPCWSTR path, LPWSTR buffer, DWORD size);
DWORD WINAPI GetShortPathNameW(LPCWSTR path, LPWSTR buffer, DWORD size);
#ifdef __cplusplus
}
#endif
/* Interlocked functions that came after Windows NT 3.1 (which has only
   InterlockedIncrement, InterlockedDecrement and InterlockedExchange), as
   inline functions on the atomic operations of the compiler. The 64-bit
   ones use the lock-based helpers of nt31_atomic.c on processors that have
   no 64-bit atomic instruction. */
#define NT31_INTERLOCKED static __inline__ __attribute__((__always_inline__, __unused__))
/* A lock or condition variable of all zero bits is ready for use. */
NT31_INTERLOCKED VOID WINAPI InitializeSRWLock(PSRWLOCK lock) { lock->Ptr = 0; }
NT31_INTERLOCKED VOID WINAPI InitializeConditionVariable(PCONDITION_VARIABLE condition) { condition->Ptr = 0; }
NT31_INTERLOCKED LONG WINAPI InterlockedCompareExchange(LONG volatile *target, LONG exchange, LONG comparand) {
    return __sync_val_compare_and_swap(target, comparand, exchange);
}
NT31_INTERLOCKED LONG WINAPI InterlockedExchangeAdd(LONG volatile *target, LONG value) {
    return __sync_fetch_and_add(target, value);
}
NT31_INTERLOCKED LONG WINAPI InterlockedAdd(LONG volatile *target, LONG value) {
    return __sync_add_and_fetch(target, value);
}
NT31_INTERLOCKED LONG WINAPI InterlockedOr(LONG volatile *target, LONG value) { return __sync_fetch_and_or(target, value); }
NT31_INTERLOCKED LONG WINAPI InterlockedAnd(LONG volatile *target, LONG value) { return __sync_fetch_and_and(target, value); }
NT31_INTERLOCKED LONG WINAPI InterlockedXor(LONG volatile *target, LONG value) { return __sync_fetch_and_xor(target, value); }
NT31_INTERLOCKED LONG WINAPI InterlockedExchangeNoFence(LONG volatile *target, LONG value) {
    return __atomic_exchange_n(target, value, __ATOMIC_RELAXED);
}
NT31_INTERLOCKED PVOID WINAPI InterlockedExchangePointer(PVOID volatile *target, PVOID value) {
    return __atomic_exchange_n(target, value, __ATOMIC_SEQ_CST);
}
NT31_INTERLOCKED PVOID WINAPI InterlockedCompareExchangePointer(PVOID volatile *target, PVOID exchange, PVOID comparand) {
    return __sync_val_compare_and_swap(target, comparand, exchange);
}
/* A macro in later SDK versions; sources test it with #ifdef. */
#define InterlockedCompareExchangePointer InterlockedCompareExchangePointer
NT31_INTERLOCKED LONGLONG WINAPI InterlockedCompareExchange64(LONGLONG volatile *target, LONGLONG exchange,
                                                       LONGLONG comparand) {
    __atomic_compare_exchange_n(target, &comparand, exchange, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    return comparand;
}
NT31_INTERLOCKED LONGLONG WINAPI InterlockedExchange64(LONGLONG volatile *target, LONGLONG value) {
    return __atomic_exchange_n(target, value, __ATOMIC_SEQ_CST);
}
NT31_INTERLOCKED LONGLONG WINAPI InterlockedExchangeAdd64(LONGLONG volatile *target, LONGLONG value) {
    return __atomic_fetch_add(target, value, __ATOMIC_SEQ_CST);
}
NT31_INTERLOCKED LONGLONG WINAPI InterlockedAdd64(LONGLONG volatile *target, LONGLONG value) {
    return __atomic_fetch_add(target, value, __ATOMIC_SEQ_CST) + value;
}
/* Windows NT 3.1 to 3.51 for Intel 386 give only the sign of the result. */
NT31_INTERLOCKED LONG WINAPI nt31_InterlockedIncrement(LONG volatile *target) {
    return __atomic_add_fetch(target, 1, __ATOMIC_SEQ_CST);
}
NT31_INTERLOCKED LONG WINAPI nt31_InterlockedDecrement(LONG volatile *target) {
    return __atomic_sub_fetch(target, 1, __ATOMIC_SEQ_CST);
}
#define InterlockedIncrement nt31_InterlockedIncrement
#define InterlockedDecrement nt31_InterlockedDecrement
NT31_INTERLOCKED LONGLONG WINAPI InterlockedIncrement64(LONGLONG volatile *target) {
    return __atomic_fetch_add(target, 1, __ATOMIC_SEQ_CST) + 1;
}
NT31_INTERLOCKED LONGLONG WINAPI InterlockedDecrement64(LONGLONG volatile *target) {
    return __atomic_fetch_sub(target, 1, __ATOMIC_SEQ_CST) - 1;
}
NT31_INTERLOCKED LONGLONG WINAPI InterlockedOr64(LONGLONG volatile *target, LONGLONG value) {
    return __atomic_fetch_or(target, value, __ATOMIC_SEQ_CST);
}
NT31_INTERLOCKED LONGLONG WINAPI InterlockedAnd64(LONGLONG volatile *target, LONGLONG value) {
    return __atomic_fetch_and(target, value, __ATOMIC_SEQ_CST);
}
NT31_INTERLOCKED LONGLONG WINAPI InterlockedXor64(LONGLONG volatile *target, LONGLONG value) {
    return __atomic_fetch_xor(target, value, __ATOMIC_SEQ_CST);
}
NT31_INTERLOCKED VOID MemoryBarrier(VOID) { __sync_synchronize(); }
#ifndef YieldProcessor
#define YieldProcessor() ((void)0)
#endif
/* The spin count is for systems with more than one processor: ignored. */
NT31_INTERLOCKED BOOL WINAPI InitializeCriticalSectionAndSpinCount(LPCRITICAL_SECTION section, DWORD spinCount) {
    (void)spinCount;
    InitializeCriticalSection(section);
    return TRUE;
}
#undef NT31_INTERLOCKED
#endif
