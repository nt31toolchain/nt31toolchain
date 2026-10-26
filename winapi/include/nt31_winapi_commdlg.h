#ifndef NT31_WINAPI_COMMDLG_NOTIFY_H
#define NT31_WINAPI_COMMDLG_NOTIFY_H
/* Part of <commdlg.h> that needs NMHDR of nt31_winapi_user.h: included by
   the one of the two headers that comes second. */

/* The notifications of the dialogs of Windows 95. The dialogs of Windows
   NT 3.x do not send them. */
#ifndef CDN_FIRST
#define CDN_FIRST (0U - 601U)
#define CDN_LAST (0U - 699U)
#define CDN_INITDONE (CDN_FIRST - 0x0000)
#define CDN_SELCHANGE (CDN_FIRST - 0x0001)
#define CDN_FOLDERCHANGE (CDN_FIRST - 0x0002)
#define CDN_SHAREVIOLATION (CDN_FIRST - 0x0003)
#define CDN_HELP (CDN_FIRST - 0x0004)
#define CDN_FILEOK (CDN_FIRST - 0x0005)
#define CDN_TYPECHANGE (CDN_FIRST - 0x0006)
#define CDM_FIRST (WM_USER + 100)
#define CDM_GETSPEC (CDM_FIRST + 0x0000)
#define CDM_GETFILEPATH (CDM_FIRST + 0x0001)
#define CDM_GETFOLDERPATH (CDM_FIRST + 0x0002)
#define CDM_SETCONTROLTEXT (CDM_FIRST + 0x0004)
typedef struct _OFNOTIFYA {
    NMHDR hdr;
    LPOPENFILENAMEA lpOFN;
    LPSTR pszFile;
} OFNOTIFYA, *LPOFNOTIFYA;
typedef struct _OFNOTIFYW {
    NMHDR hdr;
    LPOPENFILENAMEW lpOFN;
    LPWSTR pszFile;
} OFNOTIFYW, *LPOFNOTIFYW;
#ifdef UNICODE
typedef OFNOTIFYW OFNOTIFY, *LPOFNOTIFY;
#else
typedef OFNOTIFYA OFNOTIFY, *LPOFNOTIFY;
#endif
#endif
#endif
