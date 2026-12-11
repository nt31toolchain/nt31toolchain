#ifndef NT31_WINAPI_AFUNIX_H
#define NT31_WINAPI_AFUNIX_H
/* Header of later SDK versions: the address of a local socket (Windows 10
   1803). Windows NT 3.x has no AF_UNIX: socket() fails with
   WSAEAFNOSUPPORT. */
#include <winsock2.h>

#define UNIX_PATH_MAX 108
typedef struct sockaddr_un {
    unsigned short sun_family;
    char sun_path[UNIX_PATH_MAX];
} SOCKADDR_UN, *PSOCKADDR_UN;
#endif
