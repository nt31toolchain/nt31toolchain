#ifndef NT31_WINSOCK2_H
#define NT31_WINSOCK2_H
/* Windows Sockets 1.1 (wsock32.dll; ws2_32.lib is its import library) with
   a part of version 2 on top of it (nt31_winsock2.c). */
#include <winsock.h>
#ifndef _WINSOCK2API_
#define _WINSOCK2API_
#endif

#ifndef WSAAPI
#define WSAAPI PASCAL FAR
#endif

#ifndef SD_RECEIVE
#define SD_RECEIVE 0
#define SD_SEND 1
#define SD_BOTH 2
#endif
typedef int socklen_t;

/* No IPv6 on this system; the names and types let address-family code
   compile. */
#ifndef AF_INET6
#define AF_INET6 23
#define PF_INET6 AF_INET6
#endif
#ifndef IPPROTO_IPV6
#define IPPROTO_IPV6 41
#endif
#define IPV6_V6ONLY 27
#define INET_ADDRSTRLEN 22
#define INET6_ADDRSTRLEN 65
struct in6_addr {
    union {
        unsigned char Byte[16];
        unsigned short Word[8];
    } u;
};
#define s6_addr u.Byte
#define in_addr6 in6_addr
struct sockaddr_in6 {
    short sin6_family;
    unsigned short sin6_port;
    unsigned long sin6_flowinfo;
    struct in6_addr sin6_addr;
    unsigned long sin6_scope_id;
};
typedef struct sockaddr_in6 SOCKADDR_IN6, *PSOCKADDR_IN6, *LPSOCKADDR_IN6;

extern const struct in6_addr in6addr_any;
extern const struct in6_addr in6addr_loopback;
#define IN6ADDR_ANY_INIT {0}
#define IN6ADDR_LOOPBACK_INIT {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1}
#define IN6_ADDR_EQUAL(a, b) (memcmp((a), (b), sizeof(struct in6_addr)) == 0)
#define IN6_ARE_ADDR_EQUAL IN6_ADDR_EQUAL
#define IN6_IS_ADDR_UNSPECIFIED(a) IN6_ADDR_EQUAL((a), &in6addr_any)
#define IN6_IS_ADDR_LOOPBACK(a) IN6_ADDR_EQUAL((a), &in6addr_loopback)
#define IN6_IS_ADDR_V4MAPPED(a) \
    ((a)->u.Word[0] == 0 && (a)->u.Word[1] == 0 && (a)->u.Word[2] == 0 && (a)->u.Word[3] == 0 && \
     (a)->u.Word[4] == 0 && (a)->u.Word[5] == 0xffff)

struct sockaddr_storage {
    short ss_family;
    char __ss_pad1[6];
    __int64 __ss_align;
    char __ss_pad2[112];
};
typedef struct sockaddr_storage SOCKADDR_STORAGE, *PSOCKADDR_STORAGE;

/* Multicast: setsockopt of wsock32.dll takes the option numbers of Windows
   Sockets 1.1 (version 2 has others). The source filters and IPv6 are not
   there: those options fail. */
#ifndef IP_MULTICAST_IF
#define IP_MULTICAST_IF 2
#define IP_MULTICAST_TTL 3
#define IP_MULTICAST_LOOP 4
#define IP_ADD_MEMBERSHIP 5
#define IP_DROP_MEMBERSHIP 6
#define IP_TTL 7
#endif
#define IP_ADD_SOURCE_MEMBERSHIP 15
#define IP_DROP_SOURCE_MEMBERSHIP 16
#define IPV6_HOPLIMIT 21
#define IPV6_MULTICAST_IF 9
#define IPV6_MULTICAST_HOPS 10
#define IPV6_MULTICAST_LOOP 11
#define IPV6_ADD_MEMBERSHIP 12
#define IPV6_DROP_MEMBERSHIP 13
#define MCAST_JOIN_SOURCE_GROUP 45
#define MCAST_LEAVE_SOURCE_GROUP 46
struct ip_mreq {
    struct in_addr imr_multiaddr;
    struct in_addr imr_interface;
};
struct ip_mreq_source {
    struct in_addr imr_multiaddr;
    struct in_addr imr_sourceaddr;
    struct in_addr imr_interface;
};
struct ipv6_mreq {
    struct in6_addr ipv6mr_multiaddr;
    unsigned int ipv6mr_interface;
};
struct group_source_req {
    ULONG gsr_interface;
    struct sockaddr_storage gsr_group;
    struct sockaddr_storage gsr_source;
};

struct addrinfo {
    int ai_flags;
    int ai_family;
    int ai_socktype;
    int ai_protocol;
    size_t ai_addrlen;
    char *ai_canonname;
    struct sockaddr *ai_addr;
    struct addrinfo *ai_next;
};
typedef struct addrinfo ADDRINFOA, *PADDRINFOA;

#define AI_PASSIVE 0x0001
#define AI_CANONNAME 0x0002
#define AI_NUMERICHOST 0x0004
#define AI_NUMERICSERV 0x0008
#define AI_ADDRCONFIG 0x0400

#define EAI_AGAIN WSATRY_AGAIN
#define EAI_BADFLAGS WSAEINVAL
#define EAI_FAIL WSANO_RECOVERY
#define EAI_FAMILY WSAEAFNOSUPPORT
#define EAI_MEMORY 8
#define EAI_NODATA WSANO_DATA
#define EAI_NONAME WSAHOST_NOT_FOUND
#define EAI_SERVICE 10109
#define EAI_SOCKTYPE WSAESOCKTNOSUPPORT

#define NI_MAXHOST 1025
#define NI_MAXSERV 32
#define NI_NOFQDN 0x01
#define NI_NUMERICHOST 0x02
#define NI_NAMEREQD 0x04
#define NI_NUMERICSERV 0x08
#define NI_DGRAM 0x10

/* WSAIoctl knows one request (the function pointers of <mswsock.h>);
   every other request fails with WSAEOPNOTSUPP. */
#define IOC_UNIX 0x00000000
#define IOC_WS2 0x08000000
#define IOC_PROTOCOL 0x10000000
#define IOC_VENDOR 0x18000000
#define _WSAIO(x, y) (IOC_VOID | (x) | (y))
#define _WSAIOR(x, y) (IOC_OUT | (x) | (y))
#define _WSAIOW(x, y) (IOC_IN | (x) | (y))
#define _WSAIORW(x, y) (IOC_INOUT | (x) | (y))

/* WSASocket makes a socket as socket() does. The only protocol information
   structure that it accepts is one from WSADuplicateSocket. */
#define FROM_PROTOCOL_INFO (-1)
/* getsockopt of version 1.1 does not know this option: it fails. */
#define SO_PROTOCOL_INFOA 0x2004
#define SO_PROTOCOL_INFOW 0x2005
#define XP1_IFS_HANDLES 0x00020000
#define WSATYPE_NOT_FOUND 10109L
#define WSA_FLAG_OVERLAPPED 0x01
#define WSA_FLAG_NO_HANDLE_INHERIT 0x80
#ifndef GUID_DEFINED
#define GUID_DEFINED
typedef struct _GUID {
    unsigned long Data1;
    unsigned short Data2;
    unsigned short Data3;
    unsigned char Data4[8];
} GUID;
#endif
#define MAX_PROTOCOL_CHAIN 7
#define WSAPROTOCOL_LEN 255
typedef struct _WSAPROTOCOLCHAIN {
    int ChainLen;
    DWORD ChainEntries[MAX_PROTOCOL_CHAIN];
} WSAPROTOCOLCHAIN, *LPWSAPROTOCOLCHAIN;
#define NT31_WSAPROTOCOL_INFO_FIELDS \
    DWORD dwServiceFlags1;           \
    DWORD dwServiceFlags2;           \
    DWORD dwServiceFlags3;           \
    DWORD dwServiceFlags4;           \
    DWORD dwProviderFlags;           \
    GUID ProviderId;                 \
    DWORD dwCatalogEntryId;          \
    WSAPROTOCOLCHAIN ProtocolChain;  \
    int iVersion;                    \
    int iAddressFamily;              \
    int iMaxSockAddr;                \
    int iMinSockAddr;                \
    int iSocketType;                 \
    int iProtocol;                   \
    int iProtocolMaxOffset;          \
    int iNetworkByteOrder;           \
    int iSecurityScheme;             \
    DWORD dwMessageSize;             \
    DWORD dwProviderReserved;
typedef struct _WSAPROTOCOL_INFOW {
    NT31_WSAPROTOCOL_INFO_FIELDS
    WCHAR szProtocol[WSAPROTOCOL_LEN + 1];
} WSAPROTOCOL_INFOW, *LPWSAPROTOCOL_INFOW;
typedef struct _WSAPROTOCOL_INFOA {
    NT31_WSAPROTOCOL_INFO_FIELDS
    CHAR szProtocol[WSAPROTOCOL_LEN + 1];
} WSAPROTOCOL_INFOA, *LPWSAPROTOCOL_INFOA;
#undef NT31_WSAPROTOCOL_INFO_FIELDS
typedef WSAPROTOCOL_INFOW WSAPROTOCOL_INFO, *LPWSAPROTOCOL_INFO;

/* The address lists of later systems (GetAdaptersAddresses). */
typedef struct _SOCKET_ADDRESS {
    LPSOCKADDR lpSockaddr;
    INT iSockaddrLength;
} SOCKET_ADDRESS, *PSOCKET_ADDRESS, *LPSOCKET_ADDRESS;
typedef unsigned int GROUP;

/* Overlapped socket I/O. On Windows NT a socket is a file handle: WSARecv
   and WSASend are ReadFile(Ex) and WriteFile(Ex) on it. One buffer for
   each call; no flags. */
typedef struct _WSABUF {
    ULONG len;
    CHAR *buf;
} WSABUF, *LPWSABUF;
typedef OVERLAPPED WSAOVERLAPPED, *LPWSAOVERLAPPED;
typedef void(CALLBACK *LPWSAOVERLAPPED_COMPLETION_ROUTINE)(DWORD error, DWORD transferred,
                                                           LPWSAOVERLAPPED overlapped, DWORD flags);
#define WSA_IO_PENDING ERROR_IO_PENDING
#define WSA_IO_INCOMPLETE ERROR_IO_INCOMPLETE
#define WSA_OPERATION_ABORTED ERROR_OPERATION_ABORTED
#define WSA_INVALID_HANDLE ERROR_INVALID_HANDLE
#define WSA_INVALID_PARAMETER ERROR_INVALID_PARAMETER
#define WSA_NOT_ENOUGH_MEMORY ERROR_NOT_ENOUGH_MEMORY
/* WSAIoctl knows this request for the functions of <mswsock.h>. */
#define SIO_GET_EXTENSION_FUNCTION_POINTER 0xC8000006
/* WSAIoctl fails for this request: the system has no list of its
   interfaces for programs. */
#define SIO_GET_INTERFACE_LIST 0x4004747F
#ifndef SO_EXCLUSIVEADDRUSE
#define SO_EXCLUSIVEADDRUSE ((int)(~SO_REUSEADDR))
#endif

/* The list of SIO_GET_INTERFACE_LIST (ws2ipdef.h of later SDK versions). */
struct sockaddr_in6_old {
    short sin6_family;
    unsigned short sin6_port;
    unsigned long sin6_flowinfo;
    struct in6_addr sin6_addr;
};
typedef union sockaddr_gen {
    struct sockaddr Address;
    struct sockaddr_in AddressIn;
    struct sockaddr_in6_old AddressIn6;
} sockaddr_gen;
typedef struct _INTERFACE_INFO {
    unsigned long iiFlags;
    sockaddr_gen iiAddress;
    sockaddr_gen iiBroadcastAddress;
    sockaddr_gen iiNetmask;
} INTERFACE_INFO, *LPINTERFACE_INFO;
#define IFF_UP 0x00000001
#define IFF_BROADCAST 0x00000002
#define IFF_LOOPBACK 0x00000004
#define IFF_POINTTOPOINT 0x00000008
#define IFF_MULTICAST 0x00000010

typedef struct addrinfoW {
    int ai_flags;
    int ai_family;
    int ai_socktype;
    int ai_protocol;
    size_t ai_addrlen;
    WCHAR *ai_canonname;
    struct sockaddr *ai_addr;
    struct addrinfoW *ai_next;
} ADDRINFOW, *PADDRINFOW;

/* WSAPoll, on select(); see nt31_winsock2.c. */
#define POLLRDNORM 0x0100
#define POLLRDBAND 0x0200
#define POLLIN (POLLRDNORM | POLLRDBAND)
#define POLLPRI 0x0400
#define POLLWRNORM 0x0010
#define POLLOUT POLLWRNORM
#define POLLWRBAND 0x0020
#define POLLERR 0x0001
#define POLLHUP 0x0002
#define POLLNVAL 0x0004
typedef struct pollfd {
    SOCKET fd;
    SHORT events;
    SHORT revents;
} WSAPOLLFD, *PWSAPOLLFD, *LPWSAPOLLFD;

typedef HANDLE WSAEVENT;
#define WSA_INVALID_EVENT ((WSAEVENT)NULL)
#define WSA_INFINITE INFINITE
#define WSA_WAIT_EVENT_0 WAIT_OBJECT_0
#define WSA_WAIT_TIMEOUT WAIT_TIMEOUT
#define WSA_WAIT_FAILED ((DWORD)-1)
#define WSA_MAXIMUM_WAIT_EVENTS MAXIMUM_WAIT_OBJECTS

#define FD_READ_BIT 0
#define FD_WRITE_BIT 1
#define FD_OOB_BIT 2
#define FD_ACCEPT_BIT 3
#define FD_CONNECT_BIT 4
#define FD_CLOSE_BIT 5
#define FD_MAX_EVENTS 10

typedef struct _WSANETWORKEVENTS {
    long lNetworkEvents;
    int iErrorCode[FD_MAX_EVENTS];
} WSANETWORKEVENTS, *LPWSANETWORKEVENTS;

#ifdef __cplusplus
extern "C" {
#endif
int WSAAPI getaddrinfo(const char *node, const char *service,
                       const struct addrinfo *hints, struct addrinfo **result);
void WSAAPI freeaddrinfo(struct addrinfo *info);
int WSAAPI getnameinfo(const struct sockaddr *address, socklen_t length,
                       char *host, DWORD hostSize, char *service,
                       DWORD serviceSize, int flags);
char *WSAAPI gai_strerrorA(int code);
WCHAR *WSAAPI gai_strerrorW(int code);
#ifdef UNICODE
#define gai_strerror gai_strerrorW
#else
#define gai_strerror gai_strerrorA
#endif
int WSAAPI inet_pton(int family, const char *text, void *address);
const char *WSAAPI inet_ntop(int family, const void *address, char *text,
                             size_t size);

/* A program that asks for version 2 gets it reported: it uses the
   emulated part. The system library is started with version 1.1. */
int WSAAPI __nt31_WSAStartup(WORD requested, LPWSADATA data);
#define WSAStartup __nt31_WSAStartup

/* Windows NT 3.1 reports the socket of a non-blocking connect as writable
   some time before getpeername knows the connection: a call of
   getpeername goes to __nt31_getpeername of nt31_winsock2.c (an asm
   label: structures of programs have members with this name, as in NSPR). */
#if defined(_M_IX86)
int WSAAPI getpeername(SOCKET socket, struct sockaddr *name, int *length) __asm__("___nt31_getpeername@12");
#else
int WSAAPI getpeername(SOCKET socket, struct sockaddr *name, int *length) __asm__("__nt31_getpeername");
#endif

int WSAAPI WSAIoctl(SOCKET socket, DWORD code, void *input, DWORD inputSize,
                    void *output, DWORD outputSize, DWORD *returned,
                    void *overlapped, void *completionRoutine);

SOCKET WSAAPI WSASocketW(int family, int type, int protocol,
                         LPWSAPROTOCOL_INFOW info, GROUP group, DWORD flags);
SOCKET WSAAPI WSASocketA(int family, int type, int protocol,
                         LPWSAPROTOCOL_INFOA info, GROUP group, DWORD flags);
int WSAAPI WSADuplicateSocketW(SOCKET socket, DWORD process,
                               LPWSAPROTOCOL_INFOW info);
int WSAAPI WSADuplicateSocketA(SOCKET socket, DWORD process,
                               LPWSAPROTOCOL_INFOA info);
#ifdef UNICODE
#define WSASocket WSASocketW
#define WSADuplicateSocket WSADuplicateSocketW
#else
#define WSASocket WSASocketA
#define WSADuplicateSocket WSADuplicateSocketA
#endif

/* WSAConnect without caller or callee data and without quality of
   service is connect(). */
int WSAAPI WSAConnect(SOCKET socket, const struct sockaddr *name, int nameLength, LPWSABUF callerData,
                      LPWSABUF calleeData, void *socketQos, void *groupQos);
/* Datagrams: one buffer, and no overlapped I/O (the system has no
   overlapped call with an address); the request fails with
   WSAEOPNOTSUPP. */
int WSAAPI WSASendTo(SOCKET socket, LPWSABUF buffers, DWORD count, LPDWORD sent, DWORD flags,
                     const struct sockaddr *to, int toLength, LPWSAOVERLAPPED overlapped,
                     LPWSAOVERLAPPED_COMPLETION_ROUTINE routine);
int WSAAPI WSARecvFrom(SOCKET socket, LPWSABUF buffers, DWORD count, LPDWORD received, LPDWORD flags,
                       struct sockaddr *from, LPINT fromLength, LPWSAOVERLAPPED overlapped,
                       LPWSAOVERLAPPED_COMPLETION_ROUTINE routine);
/* IPv4 text "a.b.c.d[:port]"; other families fail with WSAEAFNOSUPPORT
   (the system has IPv4 only). */
INT WSAAPI WSAStringToAddressA(LPSTR text, INT family, LPWSAPROTOCOL_INFOA info, struct sockaddr *address,
                               LPINT length);
INT WSAAPI WSAStringToAddressW(LPWSTR text, INT family, LPWSAPROTOCOL_INFOW info, struct sockaddr *address,
                               LPINT length);
#ifdef UNICODE
#define WSAStringToAddress WSAStringToAddressW
#else
#define WSAStringToAddress WSAStringToAddressA
#endif
/* IPv4 only (the system has no other family). */
INT WSAAPI WSAAddressToStringA(struct sockaddr *address, DWORD length, LPWSAPROTOCOL_INFOA info, LPSTR text,
                               LPDWORD size);
INT WSAAPI WSAAddressToStringW(struct sockaddr *address, DWORD length, LPWSAPROTOCOL_INFOW info, LPWSTR text,
                               LPDWORD size);
#ifdef UNICODE
#define WSAAddressToString WSAAddressToStringW
#else
#define WSAAddressToString WSAAddressToStringA
#endif
#ifndef ERROR_PORT_UNREACHABLE
#define ERROR_PORT_UNREACHABLE 1234L
#endif

int WSAAPI WSAPoll(LPWSAPOLLFD sockets, ULONG count, INT timeout);
int WSAAPI WSARecv(SOCKET socket, LPWSABUF buffers, DWORD count, LPDWORD received, LPDWORD flags,
                   LPWSAOVERLAPPED overlapped, LPWSAOVERLAPPED_COMPLETION_ROUTINE routine);
int WSAAPI WSASend(SOCKET socket, LPWSABUF buffers, DWORD count, LPDWORD sent, DWORD flags,
                   LPWSAOVERLAPPED overlapped, LPWSAOVERLAPPED_COMPLETION_ROUTINE routine);
BOOL WSAAPI WSAGetOverlappedResult(SOCKET socket, LPWSAOVERLAPPED overlapped, LPDWORD transferred,
                                   BOOL wait, LPDWORD flags);
int WSAAPI GetAddrInfoW(const WCHAR *node, const WCHAR *service, const ADDRINFOW *hints,
                        PADDRINFOW *result);
void WSAAPI FreeAddrInfoW(PADDRINFOW info);

WSAEVENT WSAAPI WSACreateEvent(void);
BOOL WSAAPI WSACloseEvent(WSAEVENT event);
BOOL WSAAPI WSASetEvent(WSAEVENT event);
BOOL WSAAPI WSAResetEvent(WSAEVENT event);
int WSAAPI WSAEventSelect(SOCKET socket, WSAEVENT event, long events);
int WSAAPI WSAEnumNetworkEvents(SOCKET socket, WSAEVENT event,
                                LPWSANETWORKEVENTS result);
DWORD WSAAPI WSAWaitForMultipleEvents(DWORD count, const WSAEVENT *events,
                                      BOOL waitAll, DWORD timeout,
                                      BOOL alertable);
#ifdef __cplusplus
}
#endif

#endif
