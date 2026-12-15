/* Thread API of later Windows versions on Windows NT 3.x; see the
   declarations in the winbase.h of this directory. */

#include "nt31_runtime.h"

#include <windows.h>

/* ---- spin-and-yield lock ---- */

static void spin_acquire(volatile LONG *lock) {
    int tries = 0;
    while (__sync_lock_test_and_set(lock, 1))
        Sleep(++tries < 32 ? 0 : 1);
}

static void spin_release(volatile LONG *lock) { __sync_lock_release(lock); }

/* ---- slim reader/writer lock ----
   The lock word is 0 when the lock is free, -1 for a writer, and the number
   of readers otherwise. */

#define SRW_WORD(lock) ((volatile LONG *)&(lock)->Ptr)

BOOLEAN WINAPI TryAcquireSRWLockExclusive(PSRWLOCK lock) {
    return (BOOLEAN)__sync_bool_compare_and_swap(SRW_WORD(lock), 0, -1);
}

VOID WINAPI AcquireSRWLockExclusive(PSRWLOCK lock) {
    int tries = 0;
    while (!TryAcquireSRWLockExclusive(lock))
        Sleep(++tries < 32 ? 0 : 1);
}

VOID WINAPI ReleaseSRWLockExclusive(PSRWLOCK lock) { __sync_lock_release(SRW_WORD(lock)); }

BOOLEAN WINAPI TryAcquireSRWLockShared(PSRWLOCK lock) {
    LONG readers;
    while ((readers = *SRW_WORD(lock)) >= 0) {
        if (__sync_bool_compare_and_swap(SRW_WORD(lock), readers, readers + 1))
            return TRUE;
    }
    return FALSE;
}

VOID WINAPI AcquireSRWLockShared(PSRWLOCK lock) {
    int tries = 0;
    while (!TryAcquireSRWLockShared(lock))
        Sleep(++tries < 32 ? 0 : 1);
}

VOID WINAPI ReleaseSRWLockShared(PSRWLOCK lock) { __sync_fetch_and_sub(SRW_WORD(lock), 1); }

BOOL WINAPI SwitchToThread(VOID) {
    Sleep(0);
    return TRUE;
}

/* ---- per-thread data ---- */

#define NT31_FLS_SLOTS 64

/* The data of all threads are in one list, for FlsFree. */
typedef struct ThreadData {
    struct ThreadData *Next, *Prev;
    HANDLE WaitEvent;
    PVOID Fls[NT31_FLS_SLOTS];
} ThreadData;

/* Keeps the DLL that has this code loaded until the process ends: a thread
   that runs its code must not outlive it, and Windows NT 3.x has no
   FreeLibraryAndExitThread. Called before such a thread starts. */
void __nt31_pin_module(void) {
    extern IMAGE_DOS_HEADER __ImageBase;
    static volatile LONG pinned;
    HMODULE self = (HMODULE)&__ImageBase;
    char path[MAX_PATH];
    if (self != GetModuleHandleA(NULL) && InterlockedExchange(&pinned, 1) == 0 &&
        GetModuleFileNameA(self, path, MAX_PATH))
        LoadLibraryA(path);
}

static volatile LONG g_setupLock;
static volatile LONG g_listLock;
static ThreadData *g_threads;
static DWORD g_threadDataIndex = 0xFFFFFFFF;
static PFLS_CALLBACK_FUNCTION g_flsCallback[NT31_FLS_SLOTS];
static unsigned char g_flsUsed[NT31_FLS_SLOTS];

static ThreadData *thread_data(void) {
    ThreadData *data;
    if (g_threadDataIndex == 0xFFFFFFFF) {
        spin_acquire(&g_setupLock);
        if (g_threadDataIndex == 0xFFFFFFFF)
            g_threadDataIndex = TlsAlloc();
        spin_release(&g_setupLock);
        /* Windows NT 3.x has 64 TLS slots for the whole process. */
        if (g_threadDataIndex == 0xFFFFFFFF)
            FatalAppExitA(0, "The run-time library has no TLS slot (TlsAlloc): all slots are in use.");
    }
    data = (ThreadData *)TlsGetValue(g_threadDataIndex);
    if (!data) {
        data = (ThreadData *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(ThreadData));
        if (!data)
            FatalAppExitA(0, "The run-time library has no memory for the data of a thread.");
        TlsSetValue(g_threadDataIndex, data);
        spin_acquire(&g_listLock);
        data->Next = g_threads;
        if (g_threads)
            g_threads->Prev = data;
        g_threads = data;
        spin_release(&g_listLock);
    }
    return data;
}

static void thread_data_release(void) {
    ThreadData *data;
    int round, i;
    if (g_threadDataIndex == 0xFFFFFFFF)
        return;
    data = (ThreadData *)TlsGetValue(g_threadDataIndex);
    if (!data)
        return;
    /* A callback can set another slot again; a few rounds, as POSIX does. */
    for (round = 0; round < 4; ++round) {
        int called = 0;
        for (i = 0; i < NT31_FLS_SLOTS; ++i) {
            PVOID value = data->Fls[i];
            PFLS_CALLBACK_FUNCTION callback = g_flsCallback[i];
            if (value && callback) {
                data->Fls[i] = NULL;
                callback(value);
                called = 1;
            }
        }
        if (!called)
            break;
    }
    if (data->WaitEvent)
        CloseHandle(data->WaitEvent);
    TlsSetValue(g_threadDataIndex, NULL);
    spin_acquire(&g_listLock);
    if (data->Prev)
        data->Prev->Next = data->Next;
    else
        g_threads = data->Next;
    if (data->Next)
        data->Next->Prev = data->Prev;
    spin_release(&g_listLock);
    HeapFree(GetProcessHeap(), 0, data);
}

/* ---- fiber-local storage ---- */

DWORD WINAPI FlsAlloc(PFLS_CALLBACK_FUNCTION callback) {
    DWORD i, index = FLS_OUT_OF_INDEXES;
    spin_acquire(&g_setupLock);
    for (i = 0; i < NT31_FLS_SLOTS; ++i) {
        if (!g_flsUsed[i]) {
            g_flsUsed[i] = 1;
            g_flsCallback[i] = callback;
            index = i;
            break;
        }
    }
    spin_release(&g_setupLock);
    if (index == FLS_OUT_OF_INDEXES)
        SetLastError(ERROR_NO_MORE_ITEMS);
    return index;
}

PVOID WINAPI FlsGetValue(DWORD index) {
    if (index >= NT31_FLS_SLOTS) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return NULL;
    }
    SetLastError(NO_ERROR);
    return thread_data()->Fls[index];
}

BOOL WINAPI FlsSetValue(DWORD index, PVOID value) {
    if (index >= NT31_FLS_SLOTS || !g_flsUsed[index]) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    thread_data()->Fls[index] = value;
    return TRUE;
}

/* As on Windows: the callback of the slot gets the value of each thread
   that has one, and the slot is empty in all threads for its next user. */
BOOL WINAPI FlsFree(DWORD index) {
    PFLS_CALLBACK_FUNCTION callback;
    if (index >= NT31_FLS_SLOTS || !g_flsUsed[index]) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    callback = g_flsCallback[index];
    for (;;) {
        ThreadData *data;
        PVOID value = NULL;
        spin_acquire(&g_listLock);
        for (data = g_threads; data && !value; data = data->Next) {
            value = data->Fls[index];
            data->Fls[index] = NULL;
        }
        spin_release(&g_listLock);
        if (!value)
            break;
        if (callback)
            callback(value);
    }
    spin_acquire(&g_setupLock);
    g_flsCallback[index] = NULL;
    g_flsUsed[index] = 0;
    spin_release(&g_setupLock);
    return TRUE;
}

/* ---- condition variable ----
   The variable holds a list of waiters. Each waiter is on the stack of its
   thread and waits for the event of that thread. */

typedef struct Waiter {
    struct Waiter *Next;
    HANDLE Event;
    int Signalled;
} Waiter;

static volatile LONG g_conditionLock;

static HANDLE wait_event(void) {
    ThreadData *data = thread_data();
    if (!data->WaitEvent)
        data->WaitEvent = CreateEventA(NULL, FALSE, FALSE, NULL);
    return data->WaitEvent;
}

/* The lock of a wait: an SRW lock in either mode, or a critical section. */
typedef enum { LOCK_SRW_EXCLUSIVE, LOCK_SRW_SHARED, LOCK_SECTION } LockKind;

static void lock_release(void *lock, LockKind kind) {
    if (kind == LOCK_SRW_EXCLUSIVE)
        ReleaseSRWLockExclusive(lock);
    else if (kind == LOCK_SRW_SHARED)
        ReleaseSRWLockShared(lock);
    else
        LeaveCriticalSection(lock);
}

static void lock_acquire(void *lock, LockKind kind) {
    if (kind == LOCK_SRW_EXCLUSIVE)
        AcquireSRWLockExclusive(lock);
    else if (kind == LOCK_SRW_SHARED)
        AcquireSRWLockShared(lock);
    else
        EnterCriticalSection(lock);
}

static BOOL sleep_condition(PCONDITION_VARIABLE condition, void *lock, LockKind kind, DWORD milliseconds) {
    Waiter self;
    Waiter **link;
    BOOL timedOut = FALSE;
    self.Next = NULL;
    self.Event = wait_event();
    self.Signalled = 0;

    spin_acquire(&g_conditionLock);
    for (link = (Waiter **)&condition->Ptr; *link; link = &(*link)->Next)
        ;
    *link = &self;
    spin_release(&g_conditionLock);

    lock_release(lock, kind);
    /* The system rounds a timeout down to its clock tick, so the wait can
       end before a deadline that the caller measures with a finer clock;
       wait one tick more. */
    if (milliseconds != INFINITE)
        milliseconds += 16;
    if (WaitForSingleObject(self.Event, milliseconds) != WAIT_OBJECT_0) {
        spin_acquire(&g_conditionLock);
        if (!self.Signalled) {
            for (link = (Waiter **)&condition->Ptr; *link; link = &(*link)->Next) {
                if (*link == &self) {
                    *link = self.Next;
                    break;
                }
            }
            timedOut = TRUE;
        }
        spin_release(&g_conditionLock);
        /* A wake that came at the same time has set or will set the event. */
        if (!timedOut)
            WaitForSingleObject(self.Event, INFINITE);
    }
    lock_acquire(lock, kind);
    if (timedOut) {
        SetLastError(ERROR_TIMEOUT);
        return FALSE;
    }
    return TRUE;
}

BOOL WINAPI SleepConditionVariableSRW(PCONDITION_VARIABLE condition, PSRWLOCK lock, DWORD milliseconds, ULONG flags) {
    return sleep_condition(condition, lock,
                           (flags & CONDITION_VARIABLE_LOCKMODE_SHARED) ? LOCK_SRW_SHARED : LOCK_SRW_EXCLUSIVE,
                           milliseconds);
}

BOOL WINAPI SleepConditionVariableCS(PCONDITION_VARIABLE condition, PCRITICAL_SECTION section, DWORD milliseconds) {
    return sleep_condition(condition, section, LOCK_SECTION, milliseconds);
}

static void wake(PCONDITION_VARIABLE condition, int all) {
    Waiter *list;
    spin_acquire(&g_conditionLock);
    list = (Waiter *)condition->Ptr;
    if (list && !all) {
        condition->Ptr = list->Next;
        list->Next = NULL;
    } else {
        condition->Ptr = NULL;
    }
    /* The waiter can go away as soon as its event is set; read all fields
       before that, with the lock held. */
    while (list) {
        Waiter *next = list->Next;
        HANDLE event = list->Event;
        list->Signalled = 1;
        SetEvent(event);
        list = next;
    }
    spin_release(&g_conditionLock);
}

VOID WINAPI WakeConditionVariable(PCONDITION_VARIABLE condition) { wake(condition, 0); }
VOID WINAPI WakeAllConditionVariable(PCONDITION_VARIABLE condition) { wake(condition, 1); }

/* ---- one-time initialization ---- */

enum { ONCE_NEW = 0, ONCE_RUNNING = 1, ONCE_DONE = 2 };

BOOL WINAPI InitOnceExecuteOnce(PINIT_ONCE initOnce, PINIT_ONCE_FN function, PVOID parameter, PVOID *context) {
    volatile LONG *state = (volatile LONG *)&initOnce->Ptr;
    for (;;) {
        LONG seen = __sync_val_compare_and_swap(state, ONCE_NEW, ONCE_RUNNING);
        if (seen == ONCE_DONE)
            return TRUE;
        if (seen == ONCE_NEW) {
            BOOL ok = function(initOnce, parameter, context);
            __sync_lock_test_and_set(state, ok ? ONCE_DONE : ONCE_NEW);
            if (!ok)
                SetLastError(ERROR_GEN_FAILURE);
            return ok;
        }
        Sleep(0);
    }
}

BOOL WINAPI InitOnceBeginInitialize(PINIT_ONCE initOnce, DWORD flags, PBOOL pending, PVOID *context) {
    volatile LONG *state = (volatile LONG *)&initOnce->Ptr;
    if (context)
        *context = NULL;
    if (flags & INIT_ONCE_CHECK_ONLY) {
        if (*state != ONCE_DONE) {
            SetLastError(ERROR_GEN_FAILURE);
            return FALSE;
        }
        *pending = FALSE;
        return TRUE;
    }
    for (;;) {
        LONG seen = __sync_val_compare_and_swap(state, ONCE_NEW, ONCE_RUNNING);
        if (seen == ONCE_DONE || seen == ONCE_NEW) {
            *pending = seen == ONCE_NEW;
            return TRUE;
        }
        Sleep(0);
    }
}

BOOL WINAPI InitOnceComplete(PINIT_ONCE initOnce, DWORD flags, PVOID context) {
    (void)context;
    __sync_lock_test_and_set((volatile LONG *)&initOnce->Ptr, (flags & INIT_ONCE_INIT_FAILED) ? ONCE_NEW : ONCE_DONE);
    return TRUE;
}

/* ---- critical section and thread functions that Windows NT 3.x lacks ---- */

/* Windows NT 4.0 and later have the function. The emulation knows the
   LockCount of Windows NT 3.x (-1: free); from Windows Server 2003 SP1 on,
   bit 0 means free, and the emulation would corrupt it. */
BOOL WINAPI TryEnterCriticalSection(LPCRITICAL_SECTION section) {
    typedef BOOL(WINAPI * TryEnterFn)(LPCRITICAL_SECTION);
    static TryEnterFn system_function;
    static LONG looked_up;
    HANDLE self = (HANDLE)(size_t)GetCurrentThreadId();
    if (!looked_up) {
        system_function = (TryEnterFn)GetProcAddress(GetModuleHandleA("kernel32.dll"), "TryEnterCriticalSection");
        InterlockedExchange(&looked_up, 1);
    }
    if (system_function)
        return system_function(section);
    if (__sync_val_compare_and_swap(&section->LockCount, -1, 0) == -1) {
        section->OwningThread = self;
        section->RecursionCount = 1;
        return TRUE;
    }
    if (section->OwningThread == self) {
        __sync_fetch_and_add(&section->LockCount, 1);
        ++section->RecursionCount;
        return TRUE;
    }
    return FALSE;
}

DWORD WINAPI GetThreadId(HANDLE thread) {
    typedef LONG(WINAPI * QueryFn)(HANDLE, int, void *, ULONG, ULONG *);
    struct {
        LONG ExitStatus;
        PVOID TebBaseAddress;
        HANDLE UniqueProcess;
        HANDLE UniqueThread;
        ULONG AffinityMask;
        LONG Priority;
        LONG BasePriority;
    } info;
    HMODULE ntdll = GetModuleHandleA("ntdll.dll");
    QueryFn query = ntdll ? (QueryFn)GetProcAddress(ntdll, "NtQueryInformationThread") : NULL;
    if (!query || query(thread, 0, &info, sizeof(info), NULL) < 0) {
        SetLastError(ERROR_INVALID_HANDLE);
        return 0;
    }
    return (DWORD)(size_t)info.UniqueThread;
}

/* CreateThread of the system (<winbase.h> gives the name to the function
   below). */
#if defined(_M_IX86)
HANDLE WINAPI nt31_system_CreateThread(LPSECURITY_ATTRIBUTES security, DWORD stackSize, LPTHREAD_START_ROUTINE start,
                                       LPVOID parameter, DWORD flags, LPDWORD threadId) __asm__("_CreateThread@24");
#else
HANDLE WINAPI nt31_system_CreateThread(LPSECURITY_ATTRIBUTES security, DWORD stackSize, LPTHREAD_START_ROUTINE start,
                                       LPVOID parameter, DWORD flags, LPDWORD threadId) __asm__("CreateThread");
#endif

/* The start of a thread of CreateThread or _beginthreadex: the data of the
   thread are released when its start routine returns. */
typedef struct {
    LPTHREAD_START_ROUTINE Start;
    void *Argument;
} ThreadStart;

static DWORD WINAPI thread_entry(LPVOID parameter) {
    ThreadStart start = *(ThreadStart *)parameter;
    DWORD result;
    HeapFree(GetProcessHeap(), 0, parameter);
    result = start.Start(start.Argument);
    thread_data_release();
    return result;
}

NT31_CRT_WEAK unsigned long _beginthreadex(void *security, unsigned stackSize, unsigned(WINAPI *start)(void *), void *argument,
                             unsigned flags, unsigned *threadId) {
    ThreadStart *data = (ThreadStart *)HeapAlloc(GetProcessHeap(), 0, sizeof(ThreadStart));
    DWORD id;
    HANDLE thread;
    if (!data)
        return 0;
    data->Start = (LPTHREAD_START_ROUTINE)start;
    data->Argument = argument;
    thread = nt31_system_CreateThread((LPSECURITY_ATTRIBUTES)security, stackSize, thread_entry, data, flags, &id);
    if (!thread) {
        HeapFree(GetProcessHeap(), 0, data);
        return 0;
    }
    if (threadId)
        *threadId = id;
    return (unsigned long)(size_t)thread;
}

NT31_CRT_WEAK void _endthreadex(unsigned code) {
    thread_data_release();
    ExitThread(code);
}

#undef GetSystemInfo
VOID WINAPI __nt31_GetSystemInfo(LPSYSTEM_INFO information) {
    GetSystemInfo(information);
    if (information->wProcessorLevel != 0)
        return;
    /* Windows NT 3.1 fills in dwProcessorType only; the level as the later
       versions give it. */
#if defined(_M_IX86)
    information->wProcessorArchitecture = PROCESSOR_ARCHITECTURE_INTEL;
    information->wProcessorLevel = (WORD)(information->dwProcessorType / 100 % 10);
#elif defined(_M_ALPHA)
    information->wProcessorArchitecture = PROCESSOR_ARCHITECTURE_ALPHA;
    information->wProcessorLevel = (WORD)information->dwProcessorType; /* 21064 */
#elif defined(_M_PPC)
    information->wProcessorArchitecture = PROCESSOR_ARCHITECTURE_PPC;
    information->wProcessorLevel = (WORD)(information->dwProcessorType - 600); /* 601: 1 */
#else
    information->wProcessorArchitecture = PROCESSOR_ARCHITECTURE_MIPS;
    information->wProcessorLevel = 4; /* R4000 */
#endif
}

HANDLE WINAPI __nt31_CreateThread(LPSECURITY_ATTRIBUTES security, DWORD stackSize, LPTHREAD_START_ROUTINE start,
                                  LPVOID parameter, DWORD flags, LPDWORD threadId) {
    ThreadStart *data = (ThreadStart *)HeapAlloc(GetProcessHeap(), 0, sizeof(ThreadStart));
    DWORD unused;
    HANDLE thread;
    if (!data) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return NULL;
    }
    data->Start = start;
    data->Argument = parameter;
    thread = nt31_system_CreateThread(security, stackSize, thread_entry, data, flags, threadId ? threadId : &unused);
    if (!thread)
        HeapFree(GetProcessHeap(), 0, data);
    return thread;
}
