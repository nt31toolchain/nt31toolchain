#ifndef NT31_WINAPI_INPUTSCOPE_H
#define NT31_WINAPI_INPUTSCOPE_H
/* Header of later SDK versions: input scopes of the text services
   (msctf.dll, Windows XP SP2). Windows NT 3.x has no text services; the
   programs look the function up at run time. */
#include <windows.h>

typedef enum {
    IS_DEFAULT = 0,
    IS_URL = 1,
    IS_FILE_FULLFILEPATH = 2,
    IS_FILE_FILENAME = 3,
    IS_EMAIL_USERNAME = 4,
    IS_EMAIL_SMTPEMAILADDRESS = 5,
    IS_LOGINNAME = 6,
    IS_PERSONALNAME_FULLNAME = 7,
    IS_PASSWORD = 31,
    IS_TELEPHONE_FULLTELEPHONENUMBER = 32,
    IS_TELEPHONE_COUNTRYCODE = 33,
    IS_TELEPHONE_AREACODE = 34,
    IS_TELEPHONE_LOCALNUMBER = 35,
    IS_DATE_FULLDATE = 36,
    IS_TIME_FULLTIME = 46,
    IS_NUMBER = 29,
    IS_SEARCH = 50,
    IS_PRIVATE = 0x1f
} InputScope;

#ifdef __cplusplus
extern "C"
#endif
HRESULT WINAPI SetInputScopes(HWND window, const InputScope *scopes, UINT count, LPWSTR *phrases,
                              UINT phrase_count, LPWSTR regular_expression, LPWSTR grammar);
#endif
