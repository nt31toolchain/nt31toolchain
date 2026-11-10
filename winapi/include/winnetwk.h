#ifndef NT31_WINAPI_WINNETWK_H
#define NT31_WINAPI_WINNETWK_H
/* <winnetwk.h> with the connection flags and the functions of later SDK
   versions (api/mpr.txt). Windows NT 3.x ignores the flags that it does
   not know. */
#include_next <winnetwk.h>

#ifndef CONNECT_INTERACTIVE
#define CONNECT_TEMPORARY 0x00000004
#define CONNECT_INTERACTIVE 0x00000008
#define CONNECT_PROMPT 0x00000010
#define CONNECT_NEED_DRIVE 0x00000020
#define CONNECT_REFCOUNT 0x00000040
#define CONNECT_REDIRECT 0x00000080
#define CONNECT_LOCALDRIVE 0x00000100
#define CONNECT_CURRENT_MEDIA 0x00000200
#define CONNECT_DEFERRED 0x00000400
#endif
#ifndef RC_INVOKED
#ifdef __cplusplus
extern "C" {
#endif
/* WNetFormatNetworkNameW without the function of the system: the name as
   it is (nt31_winapi.c). */
DWORD WINAPI nt31_wnet_format_network_name(LPCWSTR name, LPWSTR buffer, LPDWORD length);
#ifdef __cplusplus
}
#endif
#include <nt31_winapi_shims_mpr.h>
#endif
#endif
