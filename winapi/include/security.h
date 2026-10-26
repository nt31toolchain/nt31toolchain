#ifndef NT31_WINAPI_SECURITY_H
#define NT31_WINAPI_SECURITY_H
/* Header of later SDK versions: the security support provider interface.
   The sources use the user name formats only; Windows NT 3.x has the
   account name only (GetUserName), so these calls fail. */
#include <windows.h>

typedef enum {
    NameUnknown = 0,
    NameFullyQualifiedDN = 1,
    NameSamCompatible = 2,
    NameDisplay = 3,
    NameUniqueId = 6,
    NameCanonical = 7,
    NameUserPrincipal = 8
} EXTENDED_NAME_FORMAT;
#define GetUserNameExW(format, name, size) (SetLastError(ERROR_CALL_NOT_IMPLEMENTED), FALSE)
#define GetUserNameExA(format, name, size) (SetLastError(ERROR_CALL_NOT_IMPLEMENTED), FALSE)
#ifndef ERROR_NONE_MAPPED
#define ERROR_NONE_MAPPED 1332L
#endif
#endif
