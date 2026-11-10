/* <windows.h> for ported programs: the SDK header, then the names of later
   SDK versions that the sources use (nt31_winapi_win.h). */
#ifndef NT31_WINAPI_WINDOWS_H
#define NT31_WINAPI_WINDOWS_H
#define NT31_WINAPI_IN_WINDOWS_H
#include_next <windows.h>
#undef NT31_WINAPI_IN_WINDOWS_H
#include <nt31_winapi_styles.h>
/* Numbers only: also for the LANGUAGE statement of a resource script. */
#include <nt31_winapi_lang.h>
/* A resource script gets the SDK header and the style numbers only. */
#ifndef RC_INVOKED
#include <nt31_winapi_win.h>
/* As in later SDK versions (winnt.h): the GUID type, also for
   WIN32_LEAN_AND_MEAN. */
#include <guiddef.h>
/* As in later SDK versions: the OLE declarations. */
#ifndef WIN32_LEAN_AND_MEAN
#include <ole2.h>
#include <wincrypt.h>
#endif
#else
/* As in later SDK versions: the control styles. */
#include <commctrl.h>
#endif
#endif
