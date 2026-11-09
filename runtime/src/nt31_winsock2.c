/* A part of Windows Sockets 2 on top of version 1.1; see winsock2.h of this
   directory.

   Name resolution knows IPv4 only and uses the blocking gethostbyname.

   The event functions (WSAEventSelect) get the notifications of the
   system as window messages of WSAAsyncSelect, through a hidden window of
   a thread of this file. At most FD_SETSIZE sockets have an event. */

#include "nt31_runtime.h"

#include <windows.h>
#include <winsock2.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#undef WSAStartup
int WSAAPI __nt31_WSAStartup(WORD requested, LPWSADATA data) {
    int error = WSAStartup(MAKEWORD(1, 1), data);
    if (error == 0 && LOBYTE(requested) >= 2) {
        data->wVersion = requested > MAKEWORD(2, 2) ? MAKEWORD(2, 2) : requested;
        data->wHighVersion = MAKEWORD(2, 2);
    }
    return error;
}

/* Name resolution. */

static struct addrinfo *new_addrinfo(unsigned long address, unsigned short port,
                                     int socktype, int protocol,
                                     const char *canonicalName) {
    size_t nameSize = canonicalName ? strlen(canonicalName) + 1 : 0;
    struct addrinfo *info =
        calloc(1, sizeof(struct addrinfo) + sizeof(struct sockaddr_in) + nameSize);
    struct sockaddr_in *in;
    if (!info)
        return NULL;
    in = (struct sockaddr_in *)(info + 1);
    in->sin_family = AF_INET;
    in->sin_port = port;
    in->sin_addr.s_addr = address;
    info->ai_family = AF_INET;
    info->ai_socktype = socktype;
    info->ai_protocol = protocol;
    info->ai_addrlen = sizeof(struct sockaddr_in);
    info->ai_addr = (struct sockaddr *)in;
    if (canonicalName) {
        info->ai_canonname = (char *)(in + 1);
        memcpy(info->ai_canonname, canonicalName, nameSize);
    }
    return info;
}

/* Returns 1 for a complete dotted address; inet_addr also accepts other
   forms and cannot report 255.255.255.255. */
static int parse_ipv4(const char *text, unsigned long *address) {
    unsigned parts[4];
    char tail;
    if (sscanf(text, "%u.%u.%u.%u%c", &parts[0], &parts[1], &parts[2], &parts[3], &tail) != 4)
        return 0;
    if (parts[0] > 255 || parts[1] > 255 || parts[2] > 255 || parts[3] > 255)
        return 0;
    if (strspn(text, "0123456789.") != strlen(text))
        return 0;
    *address = htonl((parts[0] << 24) | (parts[1] << 16) | (parts[2] << 8) | parts[3]);
    return 1;
}

static int resolve_service(const char *service, int flags, int socktype, unsigned short *port) {
    char *end;
    unsigned long number;
    struct servent *entry;
    *port = 0;
    if (!service || !*service)
        return 0;
    number = strtoul(service, &end, 10);
    if (*end == 0 && number <= 65535) {
        *port = htons((unsigned short)number);
        return 0;
    }
    if (flags & AI_NUMERICSERV)
        return EAI_NONAME;
    entry = getservbyname(service, socktype == SOCK_DGRAM ? "udp" : "tcp");
    if (!entry)
        return EAI_SERVICE;
    *port = (unsigned short)entry->s_port;
    return 0;
}

int WSAAPI getaddrinfo(const char *node, const char *service, const struct addrinfo *hints,
                       struct addrinfo **result) {
    int flags = hints ? hints->ai_flags : 0;
    int family = hints ? hints->ai_family : AF_UNSPEC;
    int socktype = hints ? hints->ai_socktype : 0;
    int protocol = hints ? hints->ai_protocol : 0;
    struct addrinfo *first = NULL, **next = &first;
    unsigned long address;
    unsigned short port;
    int error;

    *result = NULL;
    if (!node && !service)
        return EAI_NONAME;
    if (family != AF_UNSPEC && family != AF_INET)
        return EAI_FAMILY;
    error = resolve_service(service, flags, socktype, &port);
    if (error)
        return error;

    if (!node) {
        address = htonl(flags & AI_PASSIVE ? INADDR_ANY : INADDR_LOOPBACK);
        first = new_addrinfo(address, port, socktype, protocol, NULL);
    } else if (parse_ipv4(node, &address)) {
        first = new_addrinfo(address, port, socktype, protocol, flags & AI_CANONNAME ? node : NULL);
    } else if (flags & AI_NUMERICHOST) {
        return EAI_NONAME;
    } else {
        struct hostent *host = gethostbyname(node);
        int i;
        if (!host) {
            error = WSAGetLastError();
            return error == WSATRY_AGAIN ? EAI_AGAIN : error == WSANO_RECOVERY ? EAI_FAIL : EAI_NONAME;
        }
        if (host->h_addrtype != AF_INET || host->h_length != 4)
            return EAI_FAMILY;
        for (i = 0; host->h_addr_list[i]; ++i) {
            memcpy(&address, host->h_addr_list[i], 4);
            *next = new_addrinfo(address, port, socktype, protocol,
                                 i == 0 && (flags & AI_CANONNAME) ? host->h_name : NULL);
            if (!*next) {
                freeaddrinfo(first);
                return EAI_MEMORY;
            }
            next = &(*next)->ai_next;
        }
    }
    if (!first)
        return EAI_MEMORY;
    *result = first;
    return 0;
}

void WSAAPI freeaddrinfo(struct addrinfo *info) {
    while (info) {
        struct addrinfo *next = info->ai_next;
        free(info);
        info = next;
    }
}

int WSAAPI getnameinfo(const struct sockaddr *address, socklen_t length, char *host, DWORD hostSize,
                       char *service, DWORD serviceSize, int flags) {
    const struct sockaddr_in *in = (const struct sockaddr_in *)address;
    if (!address || length < (socklen_t)sizeof(struct sockaddr_in) || in->sin_family != AF_INET)
        return EAI_FAMILY;
    if (host && hostSize) {
        const char *name = NULL;
        if (!(flags & NI_NUMERICHOST)) {
            struct hostent *entry = gethostbyaddr((const char *)&in->sin_addr, 4, AF_INET);
            if (entry)
                name = entry->h_name;
            else if (flags & NI_NAMEREQD)
                return EAI_NONAME;
        }
        if (!name)
            name = inet_ntoa(in->sin_addr);
        if (strlen(name) >= hostSize)
            return EAI_MEMORY;
        strcpy(host, name);
    }
    if (service && serviceSize) {
        char number[8];
        const char *name = NULL;
        if (!(flags & NI_NUMERICSERV)) {
            struct servent *entry = getservbyport(in->sin_port, flags & NI_DGRAM ? "udp" : "tcp");
            if (entry)
                name = entry->s_name;
        }
        if (!name) {
            sprintf(number, "%u", (unsigned)ntohs(in->sin_port));
            name = number;
        }
        if (strlen(name) >= serviceSize)
            return EAI_MEMORY;
        strcpy(service, name);
    }
    return 0;
}

int WSAAPI GetAddrInfoW(const WCHAR *node, const WCHAR *service, const ADDRINFOW *hints,
                        PADDRINFOW *result) {
    char narrowNode[NI_MAXHOST], narrowService[NI_MAXSERV];
    struct addrinfo narrowHints, *found = NULL, *entry;
    ADDRINFOW *first = NULL, **next = &first;
    int error;

    *result = NULL;
    if (node && !WideCharToMultiByte(CP_ACP, 0, node, -1, narrowNode, sizeof(narrowNode), NULL, NULL))
        return EAI_NONAME;
    if (service &&
        !WideCharToMultiByte(CP_ACP, 0, service, -1, narrowService, sizeof(narrowService), NULL, NULL))
        return EAI_SERVICE;
    if (hints) {
        memset(&narrowHints, 0, sizeof(narrowHints));
        narrowHints.ai_flags = hints->ai_flags;
        narrowHints.ai_family = hints->ai_family;
        narrowHints.ai_socktype = hints->ai_socktype;
        narrowHints.ai_protocol = hints->ai_protocol;
    }
    error = getaddrinfo(node ? narrowNode : NULL, service ? narrowService : NULL,
                        hints ? &narrowHints : NULL, &found);
    if (error)
        return error;
    for (entry = found; entry; entry = entry->ai_next) {
        size_t nameSize = entry->ai_canonname ? strlen(entry->ai_canonname) + 1 : 0;
        ADDRINFOW *wide = calloc(1, sizeof(ADDRINFOW) + entry->ai_addrlen + nameSize * sizeof(WCHAR));
        if (!wide) {
            FreeAddrInfoW(first);
            freeaddrinfo(found);
            return EAI_MEMORY;
        }
        wide->ai_flags = entry->ai_flags;
        wide->ai_family = entry->ai_family;
        wide->ai_socktype = entry->ai_socktype;
        wide->ai_protocol = entry->ai_protocol;
        wide->ai_addrlen = entry->ai_addrlen;
        wide->ai_addr = (struct sockaddr *)(wide + 1);
        memcpy(wide->ai_addr, entry->ai_addr, entry->ai_addrlen);
        if (nameSize) {
            wide->ai_canonname = (WCHAR *)((char *)wide->ai_addr + entry->ai_addrlen);
            MultiByteToWideChar(CP_ACP, 0, entry->ai_canonname, -1, wide->ai_canonname, (int)nameSize);
        }
        *next = wide;
        next = &wide->ai_next;
    }
    freeaddrinfo(found);
    *result = first;
    return 0;
}

void WSAAPI FreeAddrInfoW(PADDRINFOW info) {
    while (info) {
        ADDRINFOW *next = info->ai_next;
        free(info);
        info = next;
    }
}

#define GAI_TEXTS(L) \
    case 0: return L##"no error"; \
    case EAI_AGAIN: return L##"temporary failure in name resolution"; \
    case EAI_BADFLAGS: return L##"invalid argument"; \
    case EAI_FAIL: return L##"name resolution failed"; \
    case EAI_FAMILY: return L##"address family not supported"; \
    case EAI_MEMORY: return L##"out of memory"; \
    case EAI_NODATA: return L##"no address for the name"; \
    case EAI_NONAME: return L##"name not known"; \
    case EAI_SERVICE: return L##"service not known"; \
    case EAI_SOCKTYPE: return L##"socket type not supported"; \
    default: return L##"unknown name resolution error";

char *WSAAPI gai_strerrorA(int code) {
    switch (code) {
    GAI_TEXTS()
    }
}

WCHAR *WSAAPI gai_strerrorW(int code) {
    switch (code) {
    GAI_TEXTS(L)
    }
}

int WSAAPI inet_pton(int family, const char *text, void *address) {
    unsigned long value;
    if (family != AF_INET) {
        WSASetLastError(WSAEAFNOSUPPORT);
        return -1;
    }
    if (!parse_ipv4(text, &value))
        return 0;
    memcpy(address, &value, 4);
    return 1;
}

const char *WSAAPI inet_ntop(int family, const void *address, char *text, size_t size) {
    const unsigned char *bytes = address;
    char buffer[16];
    if (family != AF_INET) {
        WSASetLastError(WSAEAFNOSUPPORT);
        return NULL;
    }
    sprintf(buffer, "%u.%u.%u.%u", bytes[0], bytes[1], bytes[2], bytes[3]);
    if (strlen(buffer) >= size) {
        WSASetLastError(WSAEINVAL);
        return NULL;
    }
    return strcpy(text, buffer);
}

/* Overlapped I/O. */

/* The completion routine of a file operation gets no flags argument, and
   it gets only the OVERLAPPED pointer: the routine of the caller is found
   by that pointer. */
enum { PENDING_COUNT = 64 };
static struct {
    LPOVERLAPPED overlapped;
    LPWSAOVERLAPPED_COMPLETION_ROUTINE routine;
} pendingRoutines[PENDING_COUNT];

static BOOL remember_routine(LPOVERLAPPED overlapped, LPWSAOVERLAPPED_COMPLETION_ROUTINE routine) {
    int i, unused = -1;
    for (i = 0; i < PENDING_COUNT; ++i) {
        if (pendingRoutines[i].overlapped == overlapped) {
            unused = i;
            break;
        }
        if (unused < 0 && pendingRoutines[i].overlapped == NULL)
            unused = i;
    }
    if (unused < 0)
        return FALSE;
    pendingRoutines[unused].overlapped = overlapped;
    pendingRoutines[unused].routine = routine;
    return TRUE;
}

static VOID WINAPI file_completion(DWORD error, DWORD transferred, LPOVERLAPPED overlapped) {
    int i;
    for (i = 0; i < PENDING_COUNT; ++i) {
        if (pendingRoutines[i].overlapped == overlapped) {
            LPWSAOVERLAPPED_COMPLETION_ROUTINE routine = pendingRoutines[i].routine;
            pendingRoutines[i].overlapped = NULL;
            routine(error, transferred, overlapped, 0);
            return;
        }
    }
}

/* 0 if the operation is complete (its routine is queued), SOCKET_ERROR
   with WSA_IO_PENDING if it runs, as the Windows Sockets 2 functions. */
static int overlapped_result(BOOL started, LPOVERLAPPED overlapped, LPDWORD transferred) {
    if (!started) {
        DWORD error = GetLastError();
        /* The end of the data is not an error for a socket. */
        if (error != ERROR_IO_PENDING && error != ERROR_HANDLE_EOF) {
            WSASetLastError(error);
            return SOCKET_ERROR;
        }
    }
    if (overlapped != NULL && !HasOverlappedIoCompleted(overlapped)) {
        WSASetLastError(WSA_IO_PENDING);
        return SOCKET_ERROR;
    }
    if (transferred != NULL && overlapped != NULL)
        *transferred = (DWORD)overlapped->InternalHigh;
    return 0;
}

int WSAAPI WSARecv(SOCKET socket, LPWSABUF buffers, DWORD count, LPDWORD received, LPDWORD flags,
                   LPWSAOVERLAPPED overlapped, LPWSAOVERLAPPED_COMPLETION_ROUTINE routine) {
    DWORD done = 0, i;
    if (overlapped == NULL) {
        /* Without overlapped I/O: one call of recv, into the first buffer
           that has room (WSARecv can give fewer bytes than the buffers
           hold). */
        int length = 0;
        for (i = 0; i < count && buffers[i].len == 0; ++i)
            ;
        if (i < count)
            length = recv(socket, buffers[i].buf, (int)buffers[i].len, flags != NULL ? (int)*flags : 0);
        if (length == SOCKET_ERROR)
            return SOCKET_ERROR;
        if (received != NULL)
            *received = (DWORD)length;
        if (flags != NULL)
            *flags = 0;
        return 0;
    }
    if (count != 1 || (flags != NULL && *flags != 0)) {
        WSASetLastError(WSAEOPNOTSUPP);
        return SOCKET_ERROR;
    }
    if (routine != NULL) {
        if (!remember_routine(overlapped, routine)) {
            WSASetLastError(WSAENOBUFS);
            return SOCKET_ERROR;
        }
        /* ReadFileEx does not mark the operation as pending, as ReadFile
           does; the system writes the final status. */
        overlapped->Internal = 0x103; /* STATUS_PENDING */
        return overlapped_result(ReadFileEx((HANDLE)socket, buffers[0].buf, buffers[0].len, overlapped,
                                            file_completion),
                                 overlapped, received);
    }
    return overlapped_result(ReadFile((HANDLE)socket, buffers[0].buf, buffers[0].len, &done, overlapped),
                             overlapped, received);
}

int WSAAPI WSASend(SOCKET socket, LPWSABUF buffers, DWORD count, LPDWORD sent, DWORD flags,
                   LPWSAOVERLAPPED overlapped, LPWSAOVERLAPPED_COMPLETION_ROUTINE routine) {
    DWORD done = 0, i;
    if (overlapped == NULL) {
        /* Without overlapped I/O: the buffers one after the other, until
           one is sent only in part (a non-blocking socket is full). An
           error after some bytes is reported with the next call. */
        for (i = 0; i < count; ++i) {
            int length = buffers[i].len ? send(socket, buffers[i].buf, (int)buffers[i].len, (int)flags) : 0;
            if (length == SOCKET_ERROR) {
                if (done == 0)
                    return SOCKET_ERROR;
                break;
            }
            done += (DWORD)length;
            if ((ULONG)length < buffers[i].len)
                break;
        }
        if (sent != NULL)
            *sent = done;
        return 0;
    }
    if (count != 1 || flags != 0) {
        WSASetLastError(WSAEOPNOTSUPP);
        return SOCKET_ERROR;
    }
    if (routine != NULL) {
        if (!remember_routine(overlapped, routine)) {
            WSASetLastError(WSAENOBUFS);
            return SOCKET_ERROR;
        }
        overlapped->Internal = 0x103; /* STATUS_PENDING */
        return overlapped_result(WriteFileEx((HANDLE)socket, buffers[0].buf, buffers[0].len, overlapped,
                                             file_completion),
                                 overlapped, sent);
    }
    return overlapped_result(WriteFile((HANDLE)socket, buffers[0].buf, buffers[0].len, &done, overlapped),
                             overlapped, sent);
}

BOOL WSAAPI WSAGetOverlappedResult(SOCKET socket, LPWSAOVERLAPPED overlapped, LPDWORD transferred,
                                   BOOL wait, LPDWORD flags) {
    if (flags != NULL)
        *flags = 0;
    if (GetOverlappedResult((HANDLE)socket, overlapped, transferred, wait))
        return TRUE;
    WSASetLastError(GetLastError());
    return FALSE;
}

/* ConnectEx of <mswsock.h>: the connection is made before the function
   returns; the OVERLAPPED structure then says "complete". */
static BOOL PASCAL connect_ex(SOCKET socket, const struct sockaddr *name, int nameLength, PVOID sendBuffer,
                              DWORD sendSize, LPDWORD sent, LPOVERLAPPED overlapped) {
    u_long blocking = 0;
    if (sendBuffer != NULL && sendSize != 0) {
        WSASetLastError(WSAEOPNOTSUPP);
        return FALSE;
    }
    ioctlsocket(socket, FIONBIO, &blocking);
    if (connect(socket, name, nameLength) == SOCKET_ERROR)
        return FALSE;
    if (sent != NULL)
        *sent = 0;
    if (overlapped != NULL) {
        overlapped->Internal = 0;
        overlapped->InternalHigh = 0;
        if (overlapped->hEvent != NULL)
            SetEvent(overlapped->hEvent);
    }
    return TRUE;
}

/* getpeername of the system; the header gives the name getpeername to the
   function below. */
#if defined(_M_IX86)
int WSAAPI nt31_system_getpeername(SOCKET socket, struct sockaddr *name, int *length) __asm__("_getpeername@12");
#else
int WSAAPI nt31_system_getpeername(SOCKET socket, struct sockaddr *name, int *length) __asm__("getpeername");
#endif

int WSAAPI __nt31_getpeername(SOCKET socket, struct sockaddr *name, int *length) {
    int attempt;

    for (attempt = 0;; attempt++) {
        struct timeval now = {0, 0};
        fd_set writable;
        int error = 0, size = sizeof(error);
        int result = nt31_system_getpeername(socket, name, length);

        if (result == 0 || WSAGetLastError() != WSAENOTCONN || attempt == 200)
            return result;
        FD_ZERO(&writable);
        FD_SET(socket, &writable);
        if (select(0, NULL, &writable, NULL, &now) != 1 ||
            getsockopt(socket, SOL_SOCKET, SO_ERROR, (char *)&error, &size) != 0 || error != 0) {
            WSASetLastError(WSAENOTCONN);
            return result;
        }
        Sleep(10);
    }
}

int WSAAPI __nt31_setsockopt(SOCKET socket, int level, int option, const char *value, int length) {
    if (level == SOL_SOCKET && option == 0x7010 /* SO_UPDATE_CONNECT_CONTEXT */)
        return 0;
    return setsockopt(socket, level, option, value, length);
}

int WSAAPI WSAIoctl(SOCKET socket, DWORD code, void *input, DWORD inputSize, void *output,
                    DWORD outputSize, DWORD *returned, void *overlapped, void *completionRoutine) {
    static const GUID acceptEx = {0xb5367df1, 0xcbac, 0x11cf, {0x95, 0xca, 0x00, 0x80, 0x5f, 0x48, 0xa1, 0x92}};
    static const GUID acceptAddresses = {0xb5367df2, 0xcbac, 0x11cf, {0x95, 0xca, 0x00, 0x80, 0x5f, 0x48, 0xa1, 0x92}};
    static const GUID connectEx = {0x25a207b9, 0xddf3, 0x4660, {0x8e, 0xe9, 0x76, 0xe5, 0x8c, 0x74, 0x06, 0x3e}};
    static const GUID transmitFile = {0xb5367df0, 0xcbac, 0x11cf, {0x95, 0xca, 0x00, 0x80, 0x5f, 0x48, 0xa1, 0x92}};
    (void)socket, (void)overlapped, (void)completionRoutine;
    if (code == SIO_GET_EXTENSION_FUNCTION_POINTER && inputSize == sizeof(GUID) &&
        outputSize >= sizeof(FARPROC)) {
        FARPROC function = NULL;
        HMODULE library = GetModuleHandleA("wsock32.dll");
        if (memcmp(input, &connectEx, sizeof(GUID)) == 0)
            function = (FARPROC)connect_ex;
        else if (library != NULL && memcmp(input, &acceptEx, sizeof(GUID)) == 0)
            function = GetProcAddress(library, "AcceptEx");
        else if (library != NULL && memcmp(input, &acceptAddresses, sizeof(GUID)) == 0)
            function = GetProcAddress(library, "GetAcceptExSockaddrs");
        else if (library != NULL && memcmp(input, &transmitFile, sizeof(GUID)) == 0)
            function = GetProcAddress(library, "TransmitFile");
        if (function != NULL) {
            memcpy(output, &function, sizeof(function));
            if (returned != NULL)
                *returned = sizeof(function);
            return 0;
        }
    }
    WSASetLastError(WSAEOPNOTSUPP);
    return SOCKET_ERROR;
}

int WSAAPI WSAConnect(SOCKET socket, const struct sockaddr *name, int nameLength, LPWSABUF callerData,
                      LPWSABUF calleeData, void *socketQos, void *groupQos) {
    if (callerData != NULL || calleeData != NULL || socketQos != NULL || groupQos != NULL) {
        WSASetLastError(WSAEOPNOTSUPP);
        return SOCKET_ERROR;
    }
    return connect(socket, name, nameLength);
}

int WSAAPI WSASendTo(SOCKET socket, LPWSABUF buffers, DWORD count, LPDWORD sent, DWORD flags,
                     const struct sockaddr *to, int toLength, LPWSAOVERLAPPED overlapped,
                     LPWSAOVERLAPPED_COMPLETION_ROUTINE routine) {
    int result;
    if (count != 1 || overlapped != NULL || routine != NULL) {
        WSASetLastError(WSAEOPNOTSUPP);
        return SOCKET_ERROR;
    }
    result = sendto(socket, buffers[0].buf, (int)buffers[0].len, (int)flags, to, toLength);
    if (result == SOCKET_ERROR)
        return SOCKET_ERROR;
    if (sent != NULL)
        *sent = (DWORD)result;
    return 0;
}

int WSAAPI WSARecvFrom(SOCKET socket, LPWSABUF buffers, DWORD count, LPDWORD received, LPDWORD flags,
                       struct sockaddr *from, LPINT fromLength, LPWSAOVERLAPPED overlapped,
                       LPWSAOVERLAPPED_COMPLETION_ROUTINE routine) {
    int result;
    if (count != 1 || overlapped != NULL || routine != NULL) {
        WSASetLastError(WSAEOPNOTSUPP);
        return SOCKET_ERROR;
    }
    result = recvfrom(socket, buffers[0].buf, (int)buffers[0].len, flags != NULL ? (int)*flags : 0, from,
                      fromLength);
    if (result == SOCKET_ERROR)
        return SOCKET_ERROR;
    if (received != NULL)
        *received = (DWORD)result;
    if (flags != NULL)
        *flags = 0;
    return 0;
}

INT WSAAPI WSAStringToAddressA(LPSTR text, INT family, LPWSAPROTOCOL_INFOA info, struct sockaddr *address,
                               LPINT length) {
    struct sockaddr_in *in = (struct sockaddr_in *)address;
    const char *colon;
    char host[64];
    size_t size;
    (void)info;
    if (text == NULL || address == NULL || length == NULL) {
        WSASetLastError(WSAEFAULT);
        return SOCKET_ERROR;
    }
    if (family != AF_INET) {
        WSASetLastError(WSAEAFNOSUPPORT);
        return SOCKET_ERROR;
    }
    if (*length < (int)sizeof(*in)) {
        *length = sizeof(*in);
        WSASetLastError(WSAEFAULT);
        return SOCKET_ERROR;
    }
    colon = strchr(text, ':');
    size = colon ? (size_t)(colon - text) : strlen(text);
    if (size >= sizeof(host)) {
        WSASetLastError(WSAEINVAL);
        return SOCKET_ERROR;
    }
    memcpy(host, text, size);
    host[size] = 0;
    memset(in, 0, sizeof(*in));
    if (inet_pton(AF_INET, host, &in->sin_addr) != 1) {
        WSASetLastError(WSAEINVAL);
        return SOCKET_ERROR;
    }
    in->sin_family = AF_INET;
    in->sin_port = colon ? htons((u_short)atoi(colon + 1)) : 0;
    *length = sizeof(*in);
    return 0;
}

INT WSAAPI WSAStringToAddressW(LPWSTR text, INT family, LPWSAPROTOCOL_INFOW info, struct sockaddr *address,
                               LPINT length) {
    char narrow[128];
    (void)info;
    if (text == NULL || !WideCharToMultiByte(CP_ACP, 0, text, -1, narrow, sizeof(narrow), NULL, NULL)) {
        WSASetLastError(WSAEINVAL);
        return SOCKET_ERROR;
    }
    return WSAStringToAddressA(narrow, family, NULL, address, length);
}

/* IPv4 only: "a.b.c.d", with ":port" if the port is not 0. */
INT WSAAPI WSAAddressToStringA(struct sockaddr *address, DWORD length, LPWSAPROTOCOL_INFOA info, LPSTR text,
                               LPDWORD size) {
    const struct sockaddr_in *in = (const struct sockaddr_in *)address;
    char buffer[INET_ADDRSTRLEN + 6];
    DWORD needed;
    (void)info;
    if (address == NULL || size == NULL || length < sizeof(*in)) {
        WSASetLastError(WSAEFAULT);
        return SOCKET_ERROR;
    }
    if (in->sin_family != AF_INET) {
        WSASetLastError(WSAEINVAL);
        return SOCKET_ERROR;
    }
    inet_ntop(AF_INET, &in->sin_addr, buffer, sizeof(buffer));
    if (in->sin_port != 0)
        sprintf(buffer + strlen(buffer), ":%u", ntohs(in->sin_port));
    needed = (DWORD)strlen(buffer) + 1;
    if (text == NULL || *size < needed) {
        *size = needed;
        WSASetLastError(WSAEFAULT);
        return SOCKET_ERROR;
    }
    memcpy(text, buffer, needed);
    *size = needed;
    return 0;
}

INT WSAAPI WSAAddressToStringW(struct sockaddr *address, DWORD length, LPWSAPROTOCOL_INFOW info, LPWSTR text,
                               LPDWORD size) {
    char narrow[INET_ADDRSTRLEN + 6];
    DWORD narrowSize = sizeof(narrow), needed;
    (void)info;
    if (size == NULL) {
        WSASetLastError(WSAEFAULT);
        return SOCKET_ERROR;
    }
    if (WSAAddressToStringA(address, length, NULL, narrow, &narrowSize) != 0)
        return SOCKET_ERROR;
    needed = narrowSize;
    if (text == NULL || *size < needed) {
        *size = needed;
        WSASetLastError(WSAEFAULT);
        return SOCKET_ERROR;
    }
    MultiByteToWideChar(CP_ACP, 0, narrow, -1, text, (int)needed);
    *size = needed;
    return 0;
}

/* A socket of Windows NT is a file handle of the system, so a duplicate of
   the handle is a socket of the same connection. WSADuplicateSocket makes
   the handle in the target process and passes its value in the protocol
   information. */
#define DUPLICATE_MARK 0x4E543331

SOCKET WSAAPI WSASocketW(int family, int type, int protocol, LPWSAPROTOCOL_INFOW info, GROUP group,
                         DWORD flags) {
    (void)group, (void)flags;
    if (info != NULL) {
        if (info->dwProviderReserved != DUPLICATE_MARK) {
            WSASetLastError(WSAEOPNOTSUPP);
            return INVALID_SOCKET;
        }
        return (SOCKET)info->dwCatalogEntryId;
    }
    return socket(family, type, protocol);
}

SOCKET WSAAPI WSASocketA(int family, int type, int protocol, LPWSAPROTOCOL_INFOA info, GROUP group,
                         DWORD flags) {
    return WSASocketW(family, type, protocol, info, group, flags);
}

int WSAAPI WSADuplicateSocketW(SOCKET socket, DWORD process, LPWSAPROTOCOL_INFOW info) {
    HANDLE target = OpenProcess(PROCESS_DUP_HANDLE, FALSE, process);
    HANDLE duplicate = NULL;
    BOOL done;
    if (target == NULL) {
        WSASetLastError(WSAEINVAL);
        return SOCKET_ERROR;
    }
    done = DuplicateHandle(GetCurrentProcess(), (HANDLE)socket, target, &duplicate, 0, TRUE, DUPLICATE_SAME_ACCESS);
    CloseHandle(target);
    if (!done) {
        WSASetLastError(WSAENOTSOCK);
        return SOCKET_ERROR;
    }
    memset(info, 0, sizeof(*info));
    info->dwProviderReserved = DUPLICATE_MARK;
    info->dwCatalogEntryId = (DWORD)(size_t)duplicate;
    return 0;
}

int WSAAPI WSADuplicateSocketA(SOCKET socket, DWORD process, LPWSAPROTOCOL_INFOA info) {
    return WSADuplicateSocketW(socket, process, info);
}

int WSAAPI WSAPoll(LPWSAPOLLFD sockets, ULONG count, INT timeout) {
    fd_set readable, writable, failed;
    struct timeval wait, *waitPointer = NULL;
    int ready, result = 0;
    ULONG i;

    if (count > FD_SETSIZE) {
        WSASetLastError(WSAEINVAL);
        return SOCKET_ERROR;
    }
    FD_ZERO(&readable);
    FD_ZERO(&writable);
    FD_ZERO(&failed);
    for (i = 0; i < count; ++i) {
        sockets[i].revents = 0;
        if (sockets[i].fd == INVALID_SOCKET)
            continue;
        if (sockets[i].events & (POLLRDNORM | POLLRDBAND))
            FD_SET(sockets[i].fd, &readable);
        if (sockets[i].events & POLLWRNORM)
            FD_SET(sockets[i].fd, &writable);
        FD_SET(sockets[i].fd, &failed);
    }
    if (timeout >= 0) {
        wait.tv_sec = timeout / 1000;
        wait.tv_usec = (timeout % 1000) * 1000;
        waitPointer = &wait;
    }
    ready = select(0, &readable, &writable, &failed, waitPointer);
    if (ready == SOCKET_ERROR)
        return SOCKET_ERROR;
    for (i = 0; i < count; ++i) {
        if (sockets[i].fd == INVALID_SOCKET)
            continue;
        if (FD_ISSET(sockets[i].fd, &readable))
            sockets[i].revents |= sockets[i].events & (POLLRDNORM | POLLRDBAND);
        if (FD_ISSET(sockets[i].fd, &writable))
            sockets[i].revents |= POLLWRNORM;
        if (FD_ISSET(sockets[i].fd, &failed))
            sockets[i].revents |= POLLERR;
        if (sockets[i].revents)
            ++result;
    }
    return result;
}

/* Events. Version 1.1 reports the network events of a socket as window
   messages (WSAAsyncSelect), with the rules of version 2: an event is
   reported again after the call that re-enables it (recv for FD_READ,
   send for FD_WRITE after WSAEWOULDBLOCK, ...). A thread of this file has
   a hidden window: for each message it records the event and sets the
   event object of the socket. user32.dll is loaded only with the first
   call of WSAEventSelect, so programs without events do not need it. */

#define EVENT_MESSAGE (WM_USER + 0x4E54)

static struct selection {
    SOCKET socket;
    WSAEVENT event;
    long events;
    long recorded;
    int errors[FD_MAX_EVENTS];
} selections[FD_SETSIZE];
static int selectionCount;
static CRITICAL_SECTION selectionLock;
static HWND eventWindow;

static int find_selection(SOCKET socket) {
    int i;
    for (i = 0; i < selectionCount; ++i)
        if (selections[i].socket == socket)
            return i;
    return -1;
}

static struct {
    ATOM(WINAPI *RegisterClassA)(const WNDCLASSA *windowClass);
    HWND(WINAPI *CreateWindowExA)(DWORD exStyle, LPCSTR className, LPCSTR name, DWORD style, int x, int y,
                                  int width, int height, HWND parent, HMENU menu, HINSTANCE instance,
                                  LPVOID parameter);
    BOOL(WINAPI *GetMessageA)(LPMSG message, HWND window, UINT first, UINT last);
    LRESULT(WINAPI *DispatchMessageA)(const MSG *message);
    LRESULT(WINAPI *DefWindowProcA)(HWND window, UINT message, WPARAM w, LPARAM l);
} user;

static LRESULT CALLBACK event_window_procedure(HWND window, UINT message, WPARAM w, LPARAM l) {
    int index, bit;
    long event = WSAGETSELECTEVENT(l);
    if (message != EVENT_MESSAGE)
        return user.DefWindowProcA(window, message, w, l);
    EnterCriticalSection(&selectionLock);
    index = find_selection((SOCKET)w);
    if (index >= 0 && (selections[index].events & event)) {
        selections[index].recorded |= event;
        for (bit = 0; bit < FD_MAX_EVENTS; ++bit)
            if (event == 1L << bit)
                selections[index].errors[bit] = WSAGETSELECTERROR(l);
        SetEvent(selections[index].event);
    }
    LeaveCriticalSection(&selectionLock);
    return 0;
}

extern IMAGE_DOS_HEADER __ImageBase;
void __nt31_pin_module(void);

static DWORD WINAPI event_thread(LPVOID ready) {
    static const char className[] = "nt31_winsock2_events";
    WNDCLASSA windowClass;
    MSG message;
    memset(&windowClass, 0, sizeof(windowClass));
    windowClass.lpfnWndProc = event_window_procedure;
    /* The module of this code: each module (program, DLL) that has it has
       its own class, with its own window procedure. */
    windowClass.hInstance = (HINSTANCE)&__ImageBase;
    windowClass.lpszClassName = className;
    user.RegisterClassA(&windowClass);
    eventWindow = user.CreateWindowExA(0, className, NULL, WS_POPUP, 0, 0, 0, 0, NULL, NULL,
                                       windowClass.hInstance, NULL);
    SetEvent((HANDLE)ready);
    if (eventWindow == NULL)
        return 1;
    while (user.GetMessageA(&message, NULL, 0, 0) > 0)
        user.DispatchMessageA(&message);
    return 0;
}

/* The window of the event thread, made at the first call. Another thread
   that calls at the same time waits until the event "ready" exists. From
   DllMain the new thread cannot start before DllMain returns: the wait has
   a limit, and the call fails. */
static HWND event_window(void) {
    static volatile LONG started;
    static HANDLE ready;
    if (InterlockedCompareExchange(&started, 1, 0) == 0) {
        HMODULE module = LoadLibraryA("user32.dll");
        HANDLE thread;
        DWORD id;
        InitializeCriticalSection(&selectionLock);
        ready = CreateEvent(NULL, TRUE, FALSE, NULL);
        InterlockedExchange(&started, 2);
        *(FARPROC *)&user.RegisterClassA = GetProcAddress(module, "RegisterClassA");
        *(FARPROC *)&user.CreateWindowExA = GetProcAddress(module, "CreateWindowExA");
        *(FARPROC *)&user.GetMessageA = GetProcAddress(module, "GetMessageA");
        *(FARPROC *)&user.DispatchMessageA = GetProcAddress(module, "DispatchMessageA");
        *(FARPROC *)&user.DefWindowProcA = GetProcAddress(module, "DefWindowProcA");
        if (user.RegisterClassA && user.CreateWindowExA && user.GetMessageA && user.DispatchMessageA &&
            user.DefWindowProcA) {
            __nt31_pin_module();
            thread = CreateThread(NULL, 0, event_thread, ready, 0, &id);
        } else {
            thread = NULL;
        }
        if (thread != NULL)
            CloseHandle(thread);
        else
            SetEvent(ready);
    }
    while (started != 2)
        Sleep(0);
    if (WaitForSingleObject(ready, 10000) != WAIT_OBJECT_0)
        return NULL;
    return eventWindow;
}

WSAEVENT WSAAPI WSACreateEvent(void) { return CreateEvent(NULL, TRUE, FALSE, NULL); }

BOOL WSAAPI WSACloseEvent(WSAEVENT event) {
    int i;
    if (eventWindow != NULL) {
        EnterCriticalSection(&selectionLock);
        for (i = 0; i < selectionCount;) {
            if (selections[i].event == event)
                selections[i] = selections[--selectionCount];
            else
                ++i;
        }
        LeaveCriticalSection(&selectionLock);
    }
    return CloseHandle(event);
}

BOOL WSAAPI WSASetEvent(WSAEVENT event) { return SetEvent(event); }

BOOL WSAAPI WSAResetEvent(WSAEVENT event) { return ResetEvent(event); }

int WSAAPI WSAEventSelect(SOCKET socket, WSAEVENT event, long events) {
    HWND window = event_window();
    int index, result;
    if (window == NULL) {
        WSASetLastError(WSAENOBUFS);
        return SOCKET_ERROR;
    }
    EnterCriticalSection(&selectionLock);
    index = find_selection(socket);
    if (events == 0) {
        if (index >= 0)
            selections[index] = selections[--selectionCount];
    } else {
        if (index < 0) {
            if (selectionCount == FD_SETSIZE) {
                LeaveCriticalSection(&selectionLock);
                WSASetLastError(WSAENOBUFS);
                return SOCKET_ERROR;
            }
            index = selectionCount++;
        }
        memset(&selections[index], 0, sizeof(selections[index]));
        selections[index].socket = socket;
        selections[index].event = event;
        selections[index].events = events;
    }
    LeaveCriticalSection(&selectionLock);
    /* Also makes the socket non-blocking, as version 2 does. */
    result = WSAAsyncSelect(socket, window, EVENT_MESSAGE, events);
    if (result != 0 && events != 0) {
        EnterCriticalSection(&selectionLock);
        index = find_selection(socket);
        if (index >= 0)
            selections[index] = selections[--selectionCount];
        LeaveCriticalSection(&selectionLock);
    }
    return result;
}

int WSAAPI WSAEnumNetworkEvents(SOCKET socket, WSAEVENT event, LPWSANETWORKEVENTS result) {
    int index;
    memset(result, 0, sizeof(*result));
    if (eventWindow != NULL) {
        EnterCriticalSection(&selectionLock);
        index = find_selection(socket);
        if (index >= 0) {
            result->lNetworkEvents = selections[index].recorded;
            memcpy(result->iErrorCode, selections[index].errors, sizeof(result->iErrorCode));
            selections[index].recorded = 0;
        }
        if (event)
            ResetEvent(event);
        LeaveCriticalSection(&selectionLock);
    } else if (event) {
        ResetEvent(event);
    }
    return 0;
}

DWORD WSAAPI WSAWaitForMultipleEvents(DWORD count, const WSAEVENT *events, BOOL waitAll, DWORD timeout,
                                      BOOL alertable) {
    DWORD result = WaitForMultipleObjectsEx(count, events, waitAll, timeout, alertable);
    return result == WAIT_FAILED ? WSA_WAIT_FAILED : result;
}
