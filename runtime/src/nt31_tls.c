/* thread_local of the Microsoft C++ ABI: the initializers run on demand
   (__dyn_tls_on_demand_init), so no TLS callback is necessary;
   __tlregdtor registers the destructors. */

#include "nt31_runtime.h"

#include <windows.h>

#include <stdlib.h>

typedef void(__cdecl *Initializer)(void);

#pragma section(".CRT$XDA", read)
#pragma section(".CRT$XDZ", read)
__declspec(allocate(".CRT$XDA")) static const Initializer g_initializersBegin = 0;
__declspec(allocate(".CRT$XDZ")) static const Initializer g_initializersEnd = 0;

__declspec(thread) char __tls_guard = 0;

void WINAPI __dyn_tls_init(PVOID module, DWORD reason, PVOID reserved) {
    const Initializer *f;
    (void)module;
    (void)reserved;
    if (reason != DLL_THREAD_ATTACH || __tls_guard)
        return;
    __tls_guard = 1;
    for (f = &g_initializersBegin + 1; f < &g_initializersEnd; ++f)
        if (*f)
            (*f)();
}

void __cdecl __dyn_tls_on_demand_init(void) { __dyn_tls_init(NULL, DLL_THREAD_ATTACH, NULL); }

typedef struct Destructor {
    struct Destructor *Next;
    void(__cdecl *Function)(void);
} Destructor;

static void run_destructors(Destructor *list) {
    while (list) {
        Destructor *next = list->Next;
        list->Function();
        HeapFree(GetProcessHeap(), 0, list);
        list = next;
    }
}

static VOID WINAPI thread_exit(PVOID list) { run_destructors((Destructor *)list); }

static volatile LONG g_slotState; /* 0 = none, 1 = in allocation, 2 = ready */
static DWORD g_slot;
static DWORD g_mainThread;

static void __cdecl process_exit(void) {
    if (GetCurrentThreadId() == g_mainThread) {
        Destructor *list = (Destructor *)FlsGetValue(g_slot);
        FlsSetValue(g_slot, NULL);
        run_destructors(list);
    }
}

int __cdecl __tlregdtor(void(__cdecl *function)(void)) {
    Destructor *entry;
    while (g_slotState != 2) {
        if (__sync_val_compare_and_swap(&g_slotState, 0, 1) == 0) {
            g_slot = FlsAlloc(thread_exit);
            g_mainThread = GetCurrentThreadId();
            atexit(process_exit);
            g_slotState = 2;
        } else {
            Sleep(0);
        }
    }
    entry = (Destructor *)HeapAlloc(GetProcessHeap(), 0, sizeof(Destructor));
    if (!entry)
        return -1;
    entry->Function = function;
    entry->Next = (Destructor *)FlsGetValue(g_slot);
    FlsSetValue(g_slot, entry);
    return 0;
}

/* Thread-safe initialization of static local variables. Guard values: 0
   not initialized, -1 being initialized, else the epoch of the
   initialization. */

int _Init_global_epoch = (-2147483647 - 1);
__declspec(thread) int _Init_thread_epoch = (-2147483647 - 1);

static volatile LONG g_initLock;

static void init_lock(void) {
    int tries = 0;
    while (__sync_lock_test_and_set(&g_initLock, 1))
        Sleep(++tries < 32 ? 0 : 1);
}

static void init_unlock(void) { __sync_lock_release(&g_initLock); }

void __cdecl _Init_thread_header(int *guard) {
    init_lock();
    while (*guard == -1) {
        /* Another thread initializes the object; wait until it is done. */
        init_unlock();
        Sleep(1);
        init_lock();
    }
    if (*guard == 0)
        *guard = -1;
    else
        _Init_thread_epoch = _Init_global_epoch;
    init_unlock();
}

void __cdecl _Init_thread_footer(int *guard) {
    init_lock();
    ++_Init_global_epoch;
    *guard = _Init_global_epoch;
    _Init_thread_epoch = _Init_global_epoch;
    init_unlock();
}

void __cdecl _Init_thread_abort(int *guard) {
    init_lock();
    *guard = 0;
    init_unlock();
}
