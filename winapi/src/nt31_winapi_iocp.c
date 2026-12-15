/* I/O completion ports for Windows NT 3.1, which has none (Windows NT 3.5
   and later have them). A port of the layer is a queue: a semaphore counts
   the packets of PostQueuedCompletionStatus. A handle given to a port gets
   its packets from the wrappers of ReadFile, WriteFile and ConnectNamedPipe:
   they start the overlapped operation with an event of the layer, and
   GetQueuedCompletionStatus waits for these events too. The wrappers take
   the places of the functions in the import table of the program. */
#include <windows.h>
#include <stdlib.h>
#include <string.h>

struct packet {
    struct packet *next;
    DWORD bytes;
    ULONG_PTR key;
    LPOVERLAPPED overlapped;
};

struct operation {
    struct operation *next;
    struct port *port;
    HANDLE file;
    LPOVERLAPPED overlapped;
    HANDLE event;
    HANDLE given_event;
    ULONG_PTR key;
};

struct port {
    struct port *next;
    HANDLE semaphore;
    /* Set when an operation starts, so that a waiting thread waits for it
       too. */
    HANDLE changed;
    struct packet *first, *last;
    struct operation *operations;
};

struct association {
    struct association *next;
    HANDLE file;
    struct port *port;
    ULONG_PTR key;
};

static struct port *ports;
static struct association *associations;
static LONG ports_lock;

/* The functions of the system: after the redirection, a call of ReadFile
   in this program reaches the wrapper. */
static BOOL(WINAPI *system_read)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);
static BOOL(WINAPI *system_write)(HANDLE, LPCVOID, DWORD, LPDWORD, LPOVERLAPPED);
static BOOL(WINAPI *system_connect)(HANDLE, LPOVERLAPPED);
static BOOL(WINAPI *system_close)(HANDLE);
static BOOL(WINAPI *system_result)(HANDLE, LPOVERLAPPED, LPDWORD, BOOL);
static HANDLE set_event;

static void lock_ports(void) {
    while (InterlockedExchange(&ports_lock, 1) != 0)
        Sleep(0);
}

static void unlock_ports(void) { InterlockedExchange(&ports_lock, 0); }

static struct port *find_port(HANDLE handle) {
    struct port *port;

    for (port = ports; port != NULL; port = port->next)
        if (port->semaphore == handle)
            return port;
    SetLastError(ERROR_INVALID_HANDLE);
    return NULL;
}

static struct port *new_port(void) {
    struct port *port = (struct port *)calloc(1, sizeof(*port));

    if (port == NULL) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return NULL;
    }
    port->semaphore = CreateSemaphoreW(NULL, 0, 0x7FFFFFFF, NULL);
    port->changed = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (port->semaphore == NULL || port->changed == NULL) {
        if (port->semaphore != NULL)
            system_close(port->semaphore);
        free(port);
        return NULL;
    }
    lock_ports();
    port->next = ports;
    ports = port;
    unlock_ports();
    return port;
}

static void load_system_functions(void) {
    HMODULE kernel32 = GetModuleHandleA("kernel32.dll");

    if (system_close != NULL)
        return;
    set_event = CreateEventW(NULL, TRUE, TRUE, NULL);
    system_read = (BOOL(WINAPI *)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED))GetProcAddress(kernel32, "ReadFile");
    system_write = (BOOL(WINAPI *)(HANDLE, LPCVOID, DWORD, LPDWORD, LPOVERLAPPED))GetProcAddress(kernel32, "WriteFile");
    system_connect = (BOOL(WINAPI *)(HANDLE, LPOVERLAPPED))GetProcAddress(kernel32, "ConnectNamedPipe");
    system_result = (BOOL(WINAPI *)(HANDLE, LPOVERLAPPED, LPDWORD, BOOL))GetProcAddress(kernel32, "GetOverlappedResult");
    system_close = (BOOL(WINAPI *)(HANDLE))GetProcAddress(kernel32, "CloseHandle");
}

/* The import table of the program (not of its DLLs) gets the wrappers, once:
   the entries that hold a function of the system. */
static void redirect_imports(void) {
    static LONG done;
    struct import_descriptor {
        DWORD lookup, time, forwarder, name, first_thunk;
    } *import;
    BYTE *module = (BYTE *)GetModuleHandleW(NULL);
    PIMAGE_NT_HEADERS headers = (PIMAGE_NT_HEADERS)(module + ((PIMAGE_DOS_HEADER)module)->e_lfanew);
    PIMAGE_DATA_DIRECTORY directory = &headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    const FARPROC system[] = {(FARPROC)system_read, (FARPROC)system_write, (FARPROC)system_connect,
                              (FARPROC)system_close, (FARPROC)system_result};
    const FARPROC wrapper[] = {(FARPROC)nt31_ReadFile, (FARPROC)nt31_WriteFile, (FARPROC)nt31_ConnectNamedPipe,
                               (FARPROC)nt31_CloseHandle, (FARPROC)nt31_GetOverlappedResult};
    FARPROC *entry;
    DWORD protection;
    unsigned i;

    if (InterlockedExchange(&done, 1) != 0 || directory->VirtualAddress == 0)
        return;
    for (import = (struct import_descriptor *)(module + directory->VirtualAddress); import->name != 0; ++import) {
        for (entry = (FARPROC *)(module + import->first_thunk); *entry != NULL; ++entry) {
            for (i = 0; i < sizeof(system) / sizeof(system[0]); ++i) {
                if (*entry == system[i] &&
                    VirtualProtect(entry, sizeof(*entry), PAGE_READWRITE, &protection)) {
                    *entry = wrapper[i];
                    VirtualProtect(entry, sizeof(*entry), protection, &protection);
                }
            }
        }
    }
}

HANDLE WINAPI nt31_create_io_completion_port(HANDLE file, HANDLE existing, ULONG_PTR key, DWORD threads) {
    struct association *association;
    struct port *port;

    (void)threads;
    load_system_functions();
    if (file == INVALID_HANDLE_VALUE) {
        if (existing != NULL) {
            SetLastError(ERROR_INVALID_PARAMETER);
            return NULL;
        }
        port = new_port();
        return port != NULL ? port->semaphore : NULL;
    }
    association = (struct association *)malloc(sizeof(*association));
    if (association == NULL) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return NULL;
    }
    if (existing == NULL) {
        port = new_port();
    } else {
        lock_ports();
        port = find_port(existing);
        unlock_ports();
    }
    if (port == NULL) {
        free(association);
        return NULL;
    }
    association->file = file;
    association->port = port;
    association->key = key;
    lock_ports();
    association->next = associations;
    associations = association;
    unlock_ports();
    redirect_imports();
    return port->semaphore;
}

BOOL WINAPI nt31_post_queued_completion_status(HANDLE handle, DWORD bytes, ULONG_PTR key, LPOVERLAPPED overlapped) {
    struct packet *packet = (struct packet *)malloc(sizeof(*packet));
    struct port *port;

    if (packet == NULL) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return FALSE;
    }
    packet->next = NULL;
    packet->bytes = bytes;
    packet->key = key;
    packet->overlapped = overlapped;
    lock_ports();
    port = find_port(handle);
    if (port != NULL) {
        if (port->last != NULL)
            port->last->next = packet;
        else
            port->first = packet;
        port->last = packet;
    }
    unlock_ports();
    if (port == NULL) {
        free(packet);
        return FALSE;
    }
    ReleaseSemaphore(handle, 1, NULL);
    return TRUE;
}

/* 1: an operation of a handle of a port, with its event in the OVERLAPPED;
   0: a handle without a port; -1: no event. */
static int begin_operation(HANDLE file, LPOVERLAPPED overlapped, struct operation **result) {
    struct association *association;
    struct operation *operation;

    /* A set low bit of the event: no packet, as with a port of the system. */
    if (overlapped == NULL || associations == NULL || ((ULONG_PTR)overlapped->hEvent & 1) != 0)
        return 0;
    lock_ports();
    for (association = associations; association != NULL; association = association->next)
        if (association->file == file)
            break;
    operation = association != NULL ? (struct operation *)calloc(1, sizeof(*operation)) : NULL;
    if (operation != NULL) {
        operation->file = file;
        operation->overlapped = overlapped;
        operation->key = association->key;
        operation->port = association->port;
    }
    unlock_ports();
    if (association == NULL)
        return 0;
    if (operation != NULL)
        operation->event = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (operation == NULL || operation->event == NULL) {
        free(operation);
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return -1;
    }
    operation->given_event = overlapped->hEvent;
    overlapped->hEvent = operation->event;
    *result = operation;
    return 1;
}

/* The end of an operation: the event of the program, as with a port of the
   system. */
static void free_operation(struct operation *operation, BOOL ended) {
    operation->overlapped->hEvent = operation->given_event;
    if (ended && operation->given_event != NULL)
        SetEvent(operation->given_event);
    system_close(operation->event);
    free(operation);
}

/* As with a port of the system: an operation that ends at once also gives a
   packet, one that fails at once gives none. */
static BOOL end_operation(struct operation *operation, BOOL started) {
    struct port *port = operation->port;
    DWORD error = GetLastError(), bytes = 0;

    if (started) {
        system_result(operation->file, operation->overlapped, &bytes, FALSE);
        nt31_post_queued_completion_status(port->semaphore, bytes, operation->key, operation->overlapped);
        free_operation(operation, TRUE);
        return TRUE;
    }
    if (error != ERROR_IO_PENDING) {
        free_operation(operation, FALSE);
        SetLastError(error);
        return FALSE;
    }
    lock_ports();
    operation->next = port->operations;
    port->operations = operation;
    unlock_ports();
    SetEvent(port->changed);
    SetLastError(ERROR_IO_PENDING);
    return FALSE;
}

/* Windows NT 3.x writes the count also for an overlapped operation: a
   program for later systems can give NULL. */
BOOL WINAPI nt31_ReadFile(HANDLE file, LPVOID buffer, DWORD size, LPDWORD done, LPOVERLAPPED overlapped) {
    struct operation *operation;
    int state = begin_operation(file, overlapped, &operation);
    DWORD count;

    if (done == NULL)
        done = &count;
    load_system_functions();
    if (state == 0)
        return system_read(file, buffer, size, done, overlapped);
    return state > 0 && end_operation(operation, system_read(file, buffer, size, done, overlapped));
}

BOOL WINAPI nt31_WriteFile(HANDLE file, LPCVOID buffer, DWORD size, LPDWORD done, LPOVERLAPPED overlapped) {
    struct operation *operation;
    int state = begin_operation(file, overlapped, &operation);
    DWORD count;

    if (done == NULL)
        done = &count;
    load_system_functions();
    if (state == 0)
        return system_write(file, buffer, size, done, overlapped);
    return state > 0 && end_operation(operation, system_write(file, buffer, size, done, overlapped));
}

BOOL WINAPI nt31_ConnectNamedPipe(HANDLE pipe, LPOVERLAPPED overlapped) {
    struct operation *operation;
    int state = begin_operation(pipe, overlapped, &operation);

    load_system_functions();
    if (state == 0)
        return system_connect(pipe, overlapped);
    return state > 0 && end_operation(operation, system_connect(pipe, overlapped));
}

/* An operation of the layer ends with the event of the layer, so the system
   does not signal the handle, and Windows NT 3.1 takes the result of an
   operation without an event from the handle: a set event takes its place. */
BOOL WINAPI nt31_GetOverlappedResult(HANDLE file, LPOVERLAPPED overlapped, LPDWORD bytes, BOOL wait) {
    BOOL result;

    load_system_functions();
    if (overlapped->hEvent != NULL || overlapped->Internal == STATUS_PENDING)
        return system_result(file, overlapped, bytes, wait);
    overlapped->hEvent = set_event;
    result = system_result(file, overlapped, bytes, FALSE);
    overlapped->hEvent = NULL;
    return result;
}

/* The layer forgets a closed handle: the system can give its value to a
   new handle. */
BOOL WINAPI nt31_CloseHandle(HANDLE handle) {
    struct association **link;
    struct port **port_link, *port = NULL;

    load_system_functions();
    if (associations == NULL && ports == NULL)
        return system_close(handle);
    lock_ports();
    for (link = &associations; *link != NULL;) {
        struct association *association = *link;
        if (association->file == handle) {
            *link = association->next;
            free(association);
        } else {
            link = &association->next;
        }
    }
    for (port_link = &ports; *port_link != NULL; port_link = &(*port_link)->next) {
        if ((*port_link)->semaphore == handle) {
            port = *port_link;
            *port_link = port->next;
            break;
        }
    }
    unlock_ports();
    if (port != NULL) {
        while (port->first != NULL) {
            struct packet *packet = port->first;
            port->first = packet->next;
            free(packet);
        }
        system_close(port->changed);
        free(port);
    }
    return system_close(handle);
}

/* A wait takes 64 handles: the queue, the change event and 62 operations.
   With more operations, the waits take turns. */
#define WAITED_OPERATIONS (MAXIMUM_WAIT_OBJECTS - 2)

BOOL WINAPI nt31_get_queued_completion_status(HANDLE handle, LPDWORD bytes, PULONG_PTR key,
                                              LPOVERLAPPED *overlapped, DWORD milliseconds) {
    HANDLE handles[MAXIMUM_WAIT_OBJECTS];
    struct operation *waited[WAITED_OPERATIONS], *operation, **link;
    struct packet *packet = NULL;
    struct port *port;
    DWORD start = GetTickCount(), wait, count, index, skip = 0, error;
    BOOL more, found, result;

    *overlapped = NULL;
    for (;;) {
        DWORD left = milliseconds;
        if (milliseconds != INFINITE) {
            DWORD passed = GetTickCount() - start;
            left = passed < milliseconds ? milliseconds - passed : 0;
        }
        lock_ports();
        port = find_port(handle);
        count = 0;
        more = skip != 0;
        if (port != NULL) {
            handles[0] = port->semaphore;
            handles[1] = port->changed;
            for (operation = port->operations, index = 0; operation != NULL; operation = operation->next, ++index) {
                if (index < skip)
                    continue;
                if (count == WAITED_OPERATIONS) {
                    more = TRUE;
                    break;
                }
                waited[count] = operation;
                handles[2 + count++] = operation->event;
            }
        }
        unlock_ports();
        if (port == NULL)
            return FALSE;
        skip = more && operation != NULL ? skip + count : 0;
        wait = WaitForMultipleObjects(2 + count, handles, FALSE, more && left > 50 ? 50 : left);
        if (wait == WAIT_OBJECT_0)
            break;
        if (wait == WAIT_OBJECT_0 + 1 || (wait == WAIT_TIMEOUT && more && left > 50))
            continue;
        if (wait == WAIT_TIMEOUT) {
            SetLastError(WAIT_TIMEOUT);
            return FALSE;
        }
        if (wait < WAIT_OBJECT_0 + 2 || wait >= WAIT_OBJECT_0 + 2 + count)
            return FALSE;
        /* An other thread can take the same operation first. */
        operation = waited[wait - WAIT_OBJECT_0 - 2];
        found = FALSE;
        lock_ports();
        for (link = &port->operations; *link != NULL; link = &(*link)->next) {
            if (*link == operation) {
                *link = operation->next;
                found = TRUE;
                break;
            }
        }
        unlock_ports();
        if (!found)
            continue;
        *key = operation->key;
        *overlapped = operation->overlapped;
        result = system_result(operation->file, operation->overlapped, bytes, FALSE);
        error = GetLastError();
        free_operation(operation, TRUE);
        SetLastError(error);
        return result;
    }
    lock_ports();
    packet = port->first;
    if (packet != NULL) {
        port->first = packet->next;
        if (port->first == NULL)
            port->last = NULL;
    }
    unlock_ports();
    if (packet == NULL) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    *bytes = packet->bytes;
    *key = packet->key;
    *overlapped = packet->overlapped;
    free(packet);
    return TRUE;
}

/* GetQueuedCompletionStatusEx of Windows Vista: one wait for the first
   packet, then the packets that are there already. A failed operation is a
   packet too; its status is in its OVERLAPPED. No alertable wait. */
BOOL WINAPI nt31_get_queued_completion_status_ex(HANDLE port, LPOVERLAPPED_ENTRY entries, ULONG count,
                                                 PULONG removed, DWORD milliseconds, BOOL alertable) {
    ULONG taken = 0;
    (void)alertable;
    while (taken < count) {
        DWORD bytes = 0;
        ULONG_PTR key = 0;
        LPOVERLAPPED overlapped = NULL;
        BOOL done = nt31_GetQueuedCompletionStatus(port, &bytes, &key, &overlapped, taken == 0 ? milliseconds : 0);
        if (!done && overlapped == NULL)
            break;
        entries[taken].lpCompletionKey = key;
        entries[taken].lpOverlapped = overlapped;
        entries[taken].Internal = overlapped != NULL ? overlapped->Internal : 0;
        entries[taken].dwNumberOfBytesTransferred = bytes;
        ++taken;
    }
    *removed = taken;
    if (taken == 0)
        return FALSE;
    SetLastError(ERROR_SUCCESS);
    return TRUE;
}
