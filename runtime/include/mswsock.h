#ifndef NT31_MSWSOCK_H
#define NT31_MSWSOCK_H
/* The Microsoft extensions of Windows Sockets, on Windows Sockets 1.1; see
   nt31_winsock2.c. A program gets the functions from WSAIoctl with
   SIO_GET_EXTENSION_FUNCTION_POINTER.

   AcceptEx, GetAcceptExSockaddrs and TransmitFile come from wsock32.dll
   if the system has them (TransmitFile: Windows NT 3.51; AcceptEx: later
   versions); otherwise the request fails. ConnectEx is emulated: it
   connects before it returns. DisconnectEx (Windows XP) is not available. */
#include <winsock2.h>

#define SO_UPDATE_ACCEPT_CONTEXT 0x700B
#define SO_UPDATE_CONNECT_CONTEXT 0x7010

#define WSAID_ACCEPTEX {0xb5367df1, 0xcbac, 0x11cf, {0x95, 0xca, 0x00, 0x80, 0x5f, 0x48, 0xa1, 0x92}}
#define WSAID_CONNECTEX {0x25a207b9, 0xddf3, 0x4660, {0x8e, 0xe9, 0x76, 0xe5, 0x8c, 0x74, 0x06, 0x3e}}
#define WSAID_GETACCEPTEXSOCKADDRS \
    {0xb5367df2, 0xcbac, 0x11cf, {0x95, 0xca, 0x00, 0x80, 0x5f, 0x48, 0xa1, 0x92}}
#define WSAID_TRANSMITFILE {0xb5367df0, 0xcbac, 0x11cf, {0x95, 0xca, 0x00, 0x80, 0x5f, 0x48, 0xa1, 0x92}}
#define WSAID_DISCONNECTEX {0x7fda2e11, 0x8630, 0x436f, {0xa0, 0x31, 0xf5, 0x36, 0xa6, 0xee, 0xc1, 0x57}}
#define TF_DISCONNECT 0x01
#define TF_REUSE_SOCKET 0x02
#define TF_WRITE_BEHIND 0x04

/* A program sets SO_UPDATE_CONNECT_CONTEXT after ConnectEx. The emulated
   ConnectEx needs no such step, and the system does not know the option:
   setsockopt accepts it. */
int WSAAPI __nt31_setsockopt(SOCKET socket, int level, int option, const char *value, int length);
#define setsockopt __nt31_setsockopt

typedef BOOL(PASCAL *LPFN_ACCEPTEX)(SOCKET listener, SOCKET accepted, PVOID output, DWORD receiveSize,
                                    DWORD localSize, DWORD remoteSize, LPDWORD received,
                                    LPOVERLAPPED overlapped);
typedef VOID(PASCAL *LPFN_GETACCEPTEXSOCKADDRS)(PVOID output, DWORD receiveSize, DWORD localSize,
                                                DWORD remoteSize, struct sockaddr **local,
                                                LPINT localLength, struct sockaddr **remote,
                                                LPINT remoteLength);
typedef struct _TRANSMIT_FILE_BUFFERS {
    LPVOID Head;
    DWORD HeadLength;
    LPVOID Tail;
    DWORD TailLength;
} TRANSMIT_FILE_BUFFERS, *PTRANSMIT_FILE_BUFFERS, *LPTRANSMIT_FILE_BUFFERS;
typedef BOOL(PASCAL *LPFN_TRANSMITFILE)(SOCKET socket, HANDLE file, DWORD writeSize, DWORD sendSize,
                                        LPOVERLAPPED overlapped, LPTRANSMIT_FILE_BUFFERS buffers, DWORD flags);
typedef BOOL(PASCAL *LPFN_DISCONNECTEX)(SOCKET socket, LPOVERLAPPED overlapped, DWORD flags, DWORD reserved);
typedef BOOL(PASCAL *LPFN_CONNECTEX)(SOCKET socket, const struct sockaddr *name, int nameLength,
                                     PVOID sendBuffer, DWORD sendSize, LPDWORD sent,
                                     LPOVERLAPPED overlapped);
#endif
