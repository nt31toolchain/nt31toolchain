/* The IPv6 addresses "any" and "loopback" of Windows Sockets 2. In a file
   of their own, as in the library of the system: a program that defines
   them itself (as for MinGW) uses its own definitions. */
#include <winsock2.h>

const struct in6_addr in6addr_any = {{{0}}};
const struct in6_addr in6addr_loopback = {{{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1}}};
