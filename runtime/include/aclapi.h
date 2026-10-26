#ifndef NT31_ACLAPI_H
#define NT31_ACLAPI_H
/* Security information of an object by its name: a function of Windows NT
   4.0 and later, for files, on GetFileSecurity and SetFileSecurity; see nt31_security.c. */
#include <windows.h>

typedef enum _SE_OBJECT_TYPE {
    SE_UNKNOWN_OBJECT_TYPE = 0,
    SE_FILE_OBJECT,
    SE_SERVICE,
    SE_PRINTER,
    SE_REGISTRY_KEY,
    SE_LMSHARE,
    SE_KERNEL_OBJECT
} SE_OBJECT_TYPE;

#ifdef __cplusplus
extern "C" {
#endif
DWORD WINAPI GetNamedSecurityInfoW(LPCWSTR name, SE_OBJECT_TYPE type, SECURITY_INFORMATION information,
                                   PSID *owner, PSID *group, PACL *dacl, PACL *sacl,
                                   PSECURITY_DESCRIPTOR *descriptor);
DWORD WINAPI SetNamedSecurityInfoW(LPWSTR name, SE_OBJECT_TYPE type, SECURITY_INFORMATION information, PSID owner,
                                   PSID group, PACL dacl, PACL sacl);
#ifdef __cplusplus
}
#endif
#endif
