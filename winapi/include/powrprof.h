#ifndef NT31_WINAPI_POWRPROF_H
#define NT31_WINAPI_POWRPROF_H
/* Header of later SDK versions: power profiles (powrprof.dll, Windows
   2000). The system does not know the kind of computer: a desktop. */
#include <windows.h>

#define PowerDeterminePlatformRole() PlatformRoleDesktop
#endif
