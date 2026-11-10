/* I/O completion ports for Windows NT 3.1, which has none (Windows NT 3.5
   and later have them). A port of the layer is a queue: a semaphore
   handle counts the packets of PostQueuedCompletionStatus, and
   GetQueuedCompletionStatus takes them in their order. A port does not
   take file handles: the system cannot send the end of an I/O operation to
   it, and CreateIoCompletionPort fails for a file handle. */
#include <windows.h>
#include <stdlib.h>

struct packet {
    struct packet *next;
    DWORD bytes;
    ULONG_PTR key;
    LPOVERLAPPED overlapped;
};

struct port {
    struct port *next;
    HANDLE semaphore;
    struct packet *first, *last;
};

static struct port *ports;
static LONG ports_lock;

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

HANDLE WINAPI nt31_create_io_completion_port(HANDLE file, HANDLE existing, ULONG_PTR key, DWORD threads) {
    struct port *port;

    (void)key;
    (void)threads;
    if (file != INVALID_HANDLE_VALUE || existing != NULL) {
        SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
        return NULL;
    }
    port = (struct port *)calloc(1, sizeof(*port));
    if (port == NULL) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return NULL;
    }
    port->semaphore = CreateSemaphoreW(NULL, 0, 0x7FFFFFFF, NULL);
    if (port->semaphore == NULL) {
        free(port);
        return NULL;
    }
    lock_ports();
    port->next = ports;
    ports = port;
    unlock_ports();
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

BOOL WINAPI nt31_get_queued_completion_status(HANDLE handle, LPDWORD bytes, PULONG_PTR key,
                                              LPOVERLAPPED *overlapped, DWORD milliseconds) {
    struct packet *packet = NULL;
    struct port *port;
    DWORD wait;

    *overlapped = NULL;
    lock_ports();
    port = find_port(handle);
    unlock_ports();
    if (port == NULL)
        return FALSE;
    wait = WaitForSingleObject(handle, milliseconds);
    if (wait == WAIT_TIMEOUT) {
        SetLastError(WAIT_TIMEOUT);
        return FALSE;
    }
    if (wait != WAIT_OBJECT_0)
        return FALSE;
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
