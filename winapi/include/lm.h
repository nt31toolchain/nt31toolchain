#ifndef NT31_WINAPI_LM_H
#define NT31_WINAPI_LM_H
/* <lm.h> for ported programs: a user information level of later systems
   (the function gives an error for it on this system). */
#include_next <lm.h>

typedef struct _USER_INFO_24 {
    BOOL usri24_internet_identity;
    DWORD usri24_flags;
    LPWSTR usri24_internet_provider_name;
    LPWSTR usri24_internet_principal_name;
    PSID usri24_user_sid;
} USER_INFO_24, *PUSER_INFO_24, *LPUSER_INFO_24;
#endif
