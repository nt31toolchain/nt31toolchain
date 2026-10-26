/* <windef.h> for ported programs. A file that includes it alone gets the
   SDK header without the rest of <windows.h>. */
#ifdef NT31_WINAPI_IN_WINDOWS_H
#include_next <windef.h>
#else
#define NT31_WINAPI_IN_WINDOWS_H
#include_next <windef.h>
#undef NT31_WINAPI_IN_WINDOWS_H
#endif
