/* <winerror.h> for ported programs. A file that includes this part of
   <windows.h> alone gets all of <windows.h>, with the names of later SDK
   versions (nt31_winapi_win.h). */
#ifdef NT31_WINAPI_IN_WINDOWS_H
#include_next <winerror.h>
#else
#include <windows.h>
#endif
