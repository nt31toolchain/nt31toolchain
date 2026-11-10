#ifndef NT31_WINAPI_RICHEDIT_H
#define NT31_WINAPI_RICHEDIT_H
/* Header of later SDK versions: rich edit controls (riched32.dll of
   Windows NT 3.51, riched20.dll of later systems). The messages,
   notifications and structures that the ported programs use. */
#include <windows.h>

#define RICHEDIT_CLASS10A "RICHEDIT"
#define RICHEDIT_CLASSA "RichEdit20A"
#define RICHEDIT_CLASSW L"RichEdit20W"
#ifdef UNICODE
#define RICHEDIT_CLASS RICHEDIT_CLASSW
#else
#define RICHEDIT_CLASS RICHEDIT_CLASSA
#endif

/* The clipboard formats of rich edit controls. */
#define CF_RTF TEXT("Rich Text Format")
#define CF_RTFNOOBJS TEXT("Rich Text Format Without Objects")
#define CF_RETEXTOBJ TEXT("RichEdit Text and Objects")

#define EM_CANPASTE (WM_USER + 50)
#define EM_EXGETSEL (WM_USER + 52)
#define EM_EXLIMITTEXT (WM_USER + 53)
#define EM_EXSETSEL (WM_USER + 55)
#define EM_GETEVENTMASK (WM_USER + 59)
#define EM_SETBKGNDCOLOR (WM_USER + 67)
#define EM_SETEVENTMASK (WM_USER + 69)
#define EM_STREAMIN (WM_USER + 73)
#define EM_STREAMOUT (WM_USER + 74)
#define EM_GETTEXTRANGE (WM_USER + 75)
#define EM_REDO (WM_USER + 84)
#define EM_CANREDO (WM_USER + 85)
#define EM_AUTOURLDETECT (WM_USER + 91)

#define EN_MSGFILTER 0x0700
#define EN_LINK 0x070b
#define ENM_KEYEVENTS 0x00010000
#define ENM_MOUSEEVENTS 0x00020000
#define ENM_LINK 0x04000000

#define SF_TEXT 0x0001
#define SF_RTF 0x0002
#define SF_UNICODE 0x0010

#ifndef RC_INVOKED
typedef struct _charrange {
    LONG cpMin;
    LONG cpMax;
} CHARRANGE;
typedef struct _textrangeA {
    CHARRANGE chrg;
    LPSTR lpstrText;
} TEXTRANGEA;
typedef struct _textrangeW {
    CHARRANGE chrg;
    LPWSTR lpstrText;
} TEXTRANGEW;
typedef DWORD (CALLBACK *EDITSTREAMCALLBACK)(DWORD_PTR cookie, LPBYTE buffer, LONG size, LONG *done);
typedef struct _editstream {
    DWORD_PTR dwCookie;
    DWORD dwError;
    EDITSTREAMCALLBACK pfnCallback;
} EDITSTREAM;
typedef struct _msgfilter {
    NMHDR nmhdr;
    UINT msg;
    WPARAM wParam;
    LPARAM lParam;
} MSGFILTER;
typedef struct _enlink {
    NMHDR nmhdr;
    UINT msg;
    WPARAM wParam;
    LPARAM lParam;
    CHARRANGE chrg;
} ENLINK;
#ifdef UNICODE
typedef TEXTRANGEW TEXTRANGE;
#else
typedef TEXTRANGEA TEXTRANGE;
#endif
#endif
#endif
