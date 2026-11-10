#ifndef NT31_WINAPI_SECURITY_H
#define NT31_WINAPI_SECURITY_H
/* Header of later SDK versions: the security support provider interface.
   The sources use the user name formats only; Windows NT 3.x has the
   account name only (GetUserName), so these calls fail there
   (api/secur.txt). */
#include <windows.h>

#define SEC_ENTRY WINAPI

typedef enum {
    NameUnknown = 0,
    NameFullyQualifiedDN = 1,
    NameSamCompatible = 2,
    NameDisplay = 3,
    NameUniqueId = 6,
    NameCanonical = 7,
    NameUserPrincipal = 8
} EXTENDED_NAME_FORMAT;
#ifndef ERROR_NONE_MAPPED
#define ERROR_NONE_MAPPED 1332L
#endif
#include <nt31_winapi_shims_secur.h>
#endif
