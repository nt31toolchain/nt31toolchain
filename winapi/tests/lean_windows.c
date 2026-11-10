/* <windows.h> with WIN32_LEAN_AND_MEAN gives the names that later SDK
   versions give there, and no more: a program can declare the socket
   types itself, as programs for older SDK versions do. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

struct sockaddr {
    unsigned short sa_family;
    char sa_data[14];
};

size_t lean_windows_guid_size(void)
{
    GUID guid;
    return sizeof(guid);
}

int lean_windows_socket_error(void)
{
    return WSAEWOULDBLOCK;
}

#include <pshpack1.h>
struct packed_record {
    char kind;
    DWORD value;
};
#include <poppack.h>

size_t lean_windows_packed_size(void)
{
    return sizeof(struct packed_record);
}
