#ifndef NT31_WINAPI_WINDOWSX_H
#define NT31_WINAPI_WINDOWSX_H
/* <windowsx.h> with macros of later SDK versions. */
#include_next <windowsx.h>

#ifndef GET_X_LPARAM
#define GET_X_LPARAM(value) ((int)(short)LOWORD(value))
#define GET_Y_LPARAM(value) ((int)(short)HIWORD(value))
#endif
#endif
