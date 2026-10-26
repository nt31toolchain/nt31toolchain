#include_next <winuser.h>

#ifndef NT31_WINUSER_COMPAT_H
#define NT31_WINUSER_COMPAT_H
/* Names of later SDK versions for values that Windows NT 3.1 has. */
#ifndef MB_ICONERROR
#define MB_ICONERROR MB_ICONHAND
#endif
#ifndef MB_ICONWARNING
#define MB_ICONWARNING MB_ICONEXCLAMATION
#endif
#endif
