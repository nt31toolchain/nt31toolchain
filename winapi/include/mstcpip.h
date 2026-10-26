#ifndef NT31_WINAPI_MSTCPIP_H
#define NT31_WINAPI_MSTCPIP_H
/* Header of later SDK versions: the keep-alive setting of a TCP socket.
   The Windows Sockets of Windows NT 3.x do not have this control code:
   WSAIoctl fails for it, and the socket keeps the settings of the system. */
#include <winsock2.h>

struct tcp_keepalive {
    unsigned long onoff;
    unsigned long keepalivetime;
    unsigned long keepaliveinterval;
};
#ifndef SIO_KEEPALIVE_VALS
#define SIO_KEEPALIVE_VALS 0x98000004
#endif
#endif
