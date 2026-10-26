/* User APCs, waitable timers, thread handles by identifier and I/O
   cancellation: functions of Windows NT 4.0 and later on Windows NT 3.x;
   see winbase.h of this directory.

   QueueUserAPC: Windows NT 3.x queues a user APC only for the completion
   of an I/O operation, in the thread that started the operation. So each
   thread that can get APCs has a "mailbox": a pipe with a pending read of
   that thread. QueueUserAPC writes the function and its argument to the
   pipe; the read completes in the target thread, and its completion
   routine calls the function. A thread starts its read when it does an
   alertable wait (SleepEx, WaitForSingleObjectEx, WaitForMultipleObjectsEx
   through the macros of winbase.h); an APC for a thread that does no such
   wait stays in the pipe.

   A waitable timer is an event, with a helper thread while it is active. */

#include "nt31_runtime.h"

#include <windows.h>

#include <stdio.h>
#include <string.h>

#undef SleepEx
#undef WaitForSingleObjectEx
#undef WaitForMultipleObjectsEx

static volatile LONG lock;

static void acquire(void) {
    while (__sync_lock_test_and_set(&lock, 1))
        Sleep(0);
}

static void release(void) { __sync_lock_release(&lock); }

static FARPROC ntdll_function(const char *name) {
    HMODULE ntdll = GetModuleHandleA("ntdll.dll");
    return ntdll ? GetProcAddress(ntdll, name) : NULL;
}

/* Mailboxes. */

typedef struct {
    PAPCFUNC Function;
    ULONG_PTR Argument;
} ApcMessage;

typedef struct Mailbox {
    struct Mailbox *Next;
    DWORD Thread;
    HANDLE Read, Write;
    OVERLAPPED Overlapped;
    ApcMessage Message;
    BOOL Armed;
} Mailbox;

static Mailbox *mailboxes;

static Mailbox *mailbox_of(DWORD thread) {
    Mailbox *mailbox;
    char name[64];

    acquire();
    for (mailbox = mailboxes; mailbox; mailbox = mailbox->Next)
        if (mailbox->Thread == thread)
            break;
    if (!mailbox) {
        mailbox = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(Mailbox));
        if (mailbox) {
            sprintf(name, "\\\\.\\pipe\\nt31apc-%lx-%lx", GetCurrentProcessId(), thread);
            mailbox->Thread = thread;
            mailbox->Read = CreateNamedPipeA(name, PIPE_ACCESS_INBOUND | FILE_FLAG_OVERLAPPED,
                                             PIPE_TYPE_BYTE | PIPE_WAIT, 1, 0, 4096, 0, NULL);
            mailbox->Write = mailbox->Read == INVALID_HANDLE_VALUE
                                 ? INVALID_HANDLE_VALUE
                                 : CreateFileA(name, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
            if (mailbox->Write == INVALID_HANDLE_VALUE) {
                if (mailbox->Read != INVALID_HANDLE_VALUE)
                    CloseHandle(mailbox->Read);
                HeapFree(GetProcessHeap(), 0, mailbox);
                mailbox = NULL;
            } else {
                mailbox->Next = mailboxes;
                mailboxes = mailbox;
            }
        }
    }
    release();
    return mailbox;
}

static VOID WINAPI mailbox_completion(DWORD error, DWORD transferred, LPOVERLAPPED overlapped);

/* Starts the read of the mailbox; only its thread may do that. */
static void arm(Mailbox *mailbox) {
    if (mailbox->Armed)
        return;
    mailbox->Armed = TRUE;
    memset(&mailbox->Overlapped, 0, sizeof(mailbox->Overlapped));
    mailbox->Overlapped.Internal = 0x103; /* STATUS_PENDING; ReadFileEx does not set it */
    if (!ReadFileEx(mailbox->Read, &mailbox->Message, sizeof(mailbox->Message), &mailbox->Overlapped,
                    mailbox_completion))
        mailbox->Armed = FALSE;
}

static VOID WINAPI mailbox_completion(DWORD error, DWORD transferred, LPOVERLAPPED overlapped) {
    Mailbox *mailbox = (Mailbox *)((char *)overlapped - offsetof(Mailbox, Overlapped));
    ApcMessage message = mailbox->Message;

    mailbox->Armed = FALSE;
    if (error != 0)
        return;
    arm(mailbox);
    if (transferred == sizeof(message))
        message.Function(message.Argument);
}

static void arm_current_thread(void) {
    static DWORD known = TLS_OUT_OF_INDEXES;
    Mailbox *mailbox = mailbox_of(GetCurrentThreadId());

    if (!mailbox)
        return;
    acquire();
    if (known == TLS_OUT_OF_INDEXES)
        known = TlsAlloc();
    release();
    /* A new thread can have the identifier of an ended thread. The read of
       the ended thread was cancelled, without a call of its completion
       routine. */
    if (TlsGetValue(known) != mailbox) {
        TlsSetValue(known, mailbox);
        mailbox->Armed = FALSE;
    }
    arm(mailbox);
}

DWORD WINAPI QueueUserAPC(PAPCFUNC function, HANDLE thread, ULONG_PTR argument) {
    DWORD id = GetThreadId(thread);
    Mailbox *mailbox = id ? mailbox_of(id) : NULL;
    ApcMessage message;
    DWORD written;

    if (!mailbox) {
        SetLastError(ERROR_INVALID_HANDLE);
        return 0;
    }
    message.Function = function;
    message.Argument = argument;
    return WriteFile(mailbox->Write, &message, sizeof(message), &written, NULL) && written == sizeof(message);
}

DWORD WINAPI __nt31_SleepEx(DWORD milliseconds, BOOL alertable) {
    if (alertable)
        arm_current_thread();
    return SleepEx(milliseconds, alertable);
}

DWORD WINAPI __nt31_WaitForSingleObjectEx(HANDLE handle, DWORD milliseconds, BOOL alertable) {
    if (alertable)
        arm_current_thread();
    return WaitForSingleObjectEx(handle, milliseconds, alertable);
}

DWORD WINAPI __nt31_WaitForMultipleObjectsEx(DWORD count, const HANDLE *handles, BOOL waitAll,
                                             DWORD milliseconds, BOOL alertable) {
    if (alertable)
        arm_current_thread();
    return WaitForMultipleObjectsEx(count, (HANDLE *)handles, waitAll, milliseconds, alertable);
}

/* Thread handles. */

HANDLE WINAPI OpenThread(DWORD access, BOOL inherit, DWORD threadId) {
    typedef LONG(WINAPI * OpenFn)(HANDLE *, ULONG, void *, void *);
    struct {
        ULONG Length;
        HANDLE RootDirectory;
        void *ObjectName;
        ULONG Attributes;
        void *SecurityDescriptor;
        void *SecurityQualityOfService;
    } attributes;
    struct {
        HANDLE UniqueProcess;
        HANDLE UniqueThread;
    } client;
    OpenFn open = (OpenFn)ntdll_function("NtOpenThread");
    HANDLE thread = NULL;

    if (threadId == GetCurrentThreadId()) {
        if (DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &thread, 0,
                            inherit, DUPLICATE_SAME_ACCESS))
            return thread;
        return NULL;
    }
    if (!open) {
        SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
        return NULL;
    }
    memset(&attributes, 0, sizeof(attributes));
    attributes.Length = sizeof(attributes);
    attributes.Attributes = inherit ? 2 /* OBJ_INHERIT */ : 0;
    client.UniqueProcess = NULL;
    client.UniqueThread = (HANDLE)(size_t)threadId;
    if (open(&thread, access, &attributes, &client) < 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return NULL;
    }
    return thread;
}

/* I/O cancellation. Windows NT 3.x can cancel only the operations that
   the calling thread started on the handle. */

BOOL WINAPI CancelIo(HANDLE file) {
    typedef LONG(WINAPI * CancelFn)(HANDLE, void *);
    struct {
        LONG Status;
        ULONG Information;
    } status;
    CancelFn cancel = (CancelFn)ntdll_function("NtCancelIoFile");

    if (!cancel) {
        SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
        return FALSE;
    }
    if (cancel(file, &status) < 0) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    return TRUE;
}

BOOL WINAPI CancelIoEx(HANDLE file, LPOVERLAPPED overlapped) {
    (void)overlapped;
    return CancelIo(file);
}

BOOL WINAPI CancelSynchronousIo(HANDLE thread) {
    (void)thread;
    SetLastError(ERROR_NOT_SUPPORTED);
    return FALSE;
}

/* Waitable timers. */

typedef VOID(CALLBACK *TimerRoutine)(LPVOID argument, DWORD timeLow, DWORD timeHigh);

typedef struct Timer {
    struct Timer *Next;
    HANDLE Event;   /* the handle that the program has; NULL: closed */
    HANDLE Fire;    /* the helper thread's own handle of the event */
    HANDLE Changed; /* tells the helper thread that the state is new */
    HANDLE Owner;   /* the thread that set the timer */
    BOOL Running;   /* the helper thread exists */
    BOOL Active;
    DWORD Due;      /* GetTickCount() value */
    LONG Period;
    TimerRoutine Routine;
    LPVOID Argument;
} Timer;

static Timer *timers;

static Timer *timer_of(HANDLE event) {
    Timer *timer;
    acquire();
    for (timer = timers; timer; timer = timer->Next)
        if (timer->Event == event)
            break;
    release();
    return timer;
}

typedef struct {
    TimerRoutine Routine;
    LPVOID Argument;
} TimerCall;

static VOID CALLBACK timer_apc(ULONG_PTR parameter) {
    TimerCall call = *(TimerCall *)parameter;
    FILETIME now;
    HeapFree(GetProcessHeap(), 0, (void *)parameter);
    GetSystemTimeAsFileTime(&now);
    call.Routine(call.Argument, now.dwLowDateTime, now.dwHighDateTime);
}

static void unlink_timer(Timer *timer) {
    Timer **link;
    for (link = &timers; *link; link = &(*link)->Next) {
        if (*link == timer) {
            *link = timer->Next;
            break;
        }
    }
}

/* Lives while the timer is active. */
static DWORD WINAPI timer_thread(LPVOID parameter) {
    Timer *timer = parameter;

    for (;;) {
        DWORD wait = 0;
        BOOL fire = FALSE, end = FALSE;
        TimerRoutine routine = NULL;
        LPVOID argument = NULL;
        HANDLE owner = NULL;

        acquire();
        if (!timer->Active) {
            end = TRUE;
            timer->Running = FALSE;
            if (!timer->Event)
                unlink_timer(timer);
        } else {
            LONG remaining = (LONG)(timer->Due - GetTickCount());
            if (remaining <= 0) {
                fire = TRUE;
                routine = timer->Routine;
                argument = timer->Argument;
                owner = timer->Owner;
                if (timer->Period > 0)
                    timer->Due += timer->Period;
                else
                    timer->Active = FALSE;
            } else {
                wait = (DWORD)remaining;
            }
        }
        release();

        if (end) {
            CloseHandle(timer->Fire);
            if (!timer->Event) {
                CloseHandle(timer->Changed);
                if (timer->Owner)
                    CloseHandle(timer->Owner);
                HeapFree(GetProcessHeap(), 0, timer);
            }
            return 0;
        }
        if (fire) {
            SetEvent(timer->Fire);
            if (routine && owner) {
                TimerCall *call = HeapAlloc(GetProcessHeap(), 0, sizeof(TimerCall));
                if (call) {
                    call->Routine = routine;
                    call->Argument = argument;
                    if (!QueueUserAPC(timer_apc, owner, (ULONG_PTR)call))
                        HeapFree(GetProcessHeap(), 0, call);
                }
            }
            continue;
        }
        WaitForSingleObject(timer->Changed, wait);
    }
}

HANDLE WINAPI CreateWaitableTimerW(LPSECURITY_ATTRIBUTES security, BOOL manualReset, LPCWSTR name) {
    Timer *timer, *old, **link;
    HANDLE event = CreateEventW(security, manualReset, FALSE, name);

    if (!event)
        return NULL;
    timer = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(Timer));
    if (timer)
        timer->Changed = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (!timer || !timer->Changed) {
        if (timer)
            HeapFree(GetProcessHeap(), 0, timer);
        CloseHandle(event);
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return NULL;
    }
    timer->Event = event;

    /* A timer with the same handle value was closed by the program: the
       system uses the value again. */
    acquire();
    for (link = &timers; (old = *link) != NULL; link = &old->Next) {
        if (old->Event != event)
            continue;
        if (old->Running) {
            /* Its thread removes it. */
            old->Event = NULL;
            old->Active = FALSE;
            SetEvent(old->Changed);
        } else {
            *link = old->Next;
            CloseHandle(old->Changed);
            if (old->Owner)
                CloseHandle(old->Owner);
            HeapFree(GetProcessHeap(), 0, old);
        }
        break;
    }
    timer->Next = timers;
    timers = timer;
    release();
    return event;
}

HANDLE WINAPI CreateWaitableTimerA(LPSECURITY_ATTRIBUTES security, BOOL manualReset, LPCSTR name) {
    WCHAR wide[MAX_PATH];
    if (name && !MultiByteToWideChar(CP_ACP, 0, name, -1, wide, MAX_PATH))
        return NULL;
    return CreateWaitableTimerW(security, manualReset, name ? wide : NULL);
}

HANDLE WINAPI CreateWaitableTimerExW(LPSECURITY_ATTRIBUTES security, LPCWSTR name, DWORD flags, DWORD access) {
    (void)access;
    /* 2: CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, of Windows 10. */
    if (flags & 2) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return NULL;
    }
    return CreateWaitableTimerW(security, (flags & 1) != 0, name);
}

BOOL WINAPI SetWaitableTimer(HANDLE handle, const LARGE_INTEGER *dueTime, LONG period, TimerRoutine routine,
                             LPVOID argument, BOOL resume) {
    Timer *timer = timer_of(handle);
    HANDLE owner = NULL, oldOwner;
    LONGLONG delay;
    BOOL start, failed = FALSE;

    (void)resume;
    if (!timer) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    if (dueTime->QuadPart <= 0) {
        /* Relative, in units of 100 ns. */
        delay = (-dueTime->QuadPart + 9999) / 10000;
    } else {
        FILETIME now;
        ULARGE_INTEGER current;
        GetSystemTimeAsFileTime(&now);
        current.LowPart = now.dwLowDateTime;
        current.HighPart = now.dwHighDateTime;
        delay = ((LONGLONG)dueTime->QuadPart - (LONGLONG)current.QuadPart) / 10000;
        if (delay < 0)
            delay = 0;
    }
    if (routine)
        DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &owner, 0, FALSE,
                        DUPLICATE_SAME_ACCESS);
    ResetEvent(timer->Event);
    acquire();
    oldOwner = timer->Owner;
    timer->Owner = owner;
    timer->Routine = routine;
    timer->Argument = argument;
    timer->Period = period;
    timer->Due = GetTickCount() + (DWORD)delay;
    timer->Active = TRUE;
    start = !timer->Running;
    if (start) {
        timer->Running = TRUE;
        if (!DuplicateHandle(GetCurrentProcess(), timer->Event, GetCurrentProcess(), &timer->Fire, 0, FALSE,
                             DUPLICATE_SAME_ACCESS)) {
            timer->Running = FALSE;
            timer->Active = FALSE;
            start = FALSE;
            failed = TRUE;
        }
    }
    release();
    if (oldOwner)
        CloseHandle(oldOwner);
    if (failed)
        return FALSE;
    if (start) {
        DWORD id;
        HANDLE thread = CreateThread(NULL, 16384, timer_thread, timer, 0, &id);
        if (!thread) {
            acquire();
            timer->Running = FALSE;
            timer->Active = FALSE;
            release();
            CloseHandle(timer->Fire);
            return FALSE;
        }
        CloseHandle(thread);
    } else {
        SetEvent(timer->Changed);
    }
    return TRUE;
}

BOOL WINAPI SetWaitableTimerEx(HANDLE handle, const LARGE_INTEGER *dueTime, LONG period, TimerRoutine routine,
                               LPVOID argument, void *wakeContext, ULONG tolerableDelay) {
    (void)wakeContext, (void)tolerableDelay;
    return SetWaitableTimer(handle, dueTime, period, routine, argument, FALSE);
}

BOOL WINAPI CancelWaitableTimer(HANDLE handle) {
    Timer *timer = timer_of(handle);
    if (!timer) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    acquire();
    timer->Active = FALSE;
    release();
    SetEvent(timer->Changed);
    return TRUE;
}
