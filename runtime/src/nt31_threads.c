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

VOID WINAPI AcquireSRWLockExclusive(PSRWLOCK lock) { spin_acquire((volatile LONG *)&lock->Ptr); }

BOOLEAN WINAPI TryAcquireSRWLockExclusive(PSRWLOCK lock) {
    return (BOOLEAN)(__sync_lock_test_and_set((volatile LONG *)&lock->Ptr, 1) == 0);
}

VOID WINAPI ReleaseSRWLockExclusive(PSRWLOCK lock) { spin_release((volatile LONG *)&lock->Ptr); }

BOOL WINAPI SwitchToThread(VOID) {
    Sleep(0);
    return TRUE;
}

/* ---- per-thread data ---- */

#define NT31_FLS_SLOTS 64

typedef struct {
    HANDLE WaitEvent;
    PVOID Fls[NT31_FLS_SLOTS];
} ThreadData;

static volatile LONG g_setupLock;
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
    }
    data = (ThreadData *)TlsGetValue(g_threadDataIndex);
    if (!data) {
        data = (ThreadData *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(ThreadData));
        TlsSetValue(g_threadDataIndex, data);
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

BOOL WINAPI FlsFree(DWORD index) {
    if (index >= NT31_FLS_SLOTS || !g_flsUsed[index]) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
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

BOOL WINAPI SleepConditionVariableSRW(PCONDITION_VARIABLE condition, PSRWLOCK lock, DWORD milliseconds, ULONG flags) {
    Waiter self;
    Waiter **link;
    BOOL timedOut = FALSE;
    (void)flags;
    self.Next = NULL;
    self.Event = wait_event();
    self.Signalled = 0;

    spin_acquire(&g_conditionLock);
    for (link = (Waiter **)&condition->Ptr; *link; link = &(*link)->Next)
        ;
    *link = &self;
    spin_release(&g_conditionLock);

    ReleaseSRWLockExclusive(lock);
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
    AcquireSRWLockExclusive(lock);
    if (timedOut) {
        SetLastError(ERROR_TIMEOUT);
        return FALSE;
    }
    return TRUE;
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

BOOL WINAPI TryEnterCriticalSection(LPCRITICAL_SECTION section) {
    HANDLE self = (HANDLE)(size_t)GetCurrentThreadId();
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

typedef struct {
    unsigned(WINAPI *Start)(void *);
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
    data->Start = start;
    data->Argument = argument;
    thread = CreateThread((LPSECURITY_ATTRIBUTES)security, stackSize, thread_entry, data, flags, &id);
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
#if defined(_M_IX86)
    information->wProcessorArchitecture = PROCESSOR_ARCHITECTURE_INTEL;
    information->wProcessorLevel = (WORD)(information->dwProcessorType / 100 % 10);
#else
    information->wProcessorArchitecture = PROCESSOR_ARCHITECTURE_MIPS;
    information->wProcessorLevel = 4;
#endif
}

#undef CreateThread
HANDLE WINAPI __nt31_CreateThread(LPSECURITY_ATTRIBUTES security, DWORD stackSize, LPTHREAD_START_ROUTINE start,
                                  LPVOID parameter, DWORD flags, LPDWORD threadId) {
    DWORD unused;
    return CreateThread(security, stackSize, start, parameter, flags, threadId ? threadId : &unused);
}
