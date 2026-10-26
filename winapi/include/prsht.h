#ifndef NT31_WINAPI_PRSHT_H
#define NT31_WINAPI_PRSHT_H
/* Header of later SDK versions: property sheets of comctl32.dll (Windows
   95 and Windows NT 3.51). The structures have the size of the first
   version, which every comctl32.dll accepts; the functions are looked up
   at run time (api/comctl.txt). */
#define PROP_SM_CXDLG 212
#define PROP_SM_CYDLG 188
#define PROP_MED_CXDLG 227
#define PROP_MED_CYDLG 215
#define PROP_LG_CXDLG 252
#define PROP_LG_CYDLG 218

#ifndef RC_INVOKED
struct _PSP;
typedef struct _PSP *HPROPSHEETPAGE;
struct _PROPSHEETPAGEA;
struct _PROPSHEETPAGEW;
typedef UINT(CALLBACK *LPFNPSPCALLBACKA)(HWND window, UINT message, struct _PROPSHEETPAGEA *page);
typedef UINT(CALLBACK *LPFNPSPCALLBACKW)(HWND window, UINT message, struct _PROPSHEETPAGEW *page);
typedef int(CALLBACK *PFNPROPSHEETCALLBACK)(HWND window, UINT message, LPARAM parameter);
typedef BOOL(CALLBACK *LPFNADDPROPSHEETPAGE)(HPROPSHEETPAGE page, LPARAM parameter);
typedef BOOL(CALLBACK *LPFNADDPROPSHEETPAGES)(LPVOID data, LPFNADDPROPSHEETPAGE add, LPARAM parameter);

#define PSP_DEFAULT 0x00000000
#define PSP_DLGINDIRECT 0x00000001
#define PSP_USEHICON 0x00000002
#define PSP_USEICONID 0x00000004
#define PSP_USETITLE 0x00000008
#define PSP_RTLREADING 0x00000010
#define PSP_HASHELP 0x00000020
#define PSP_USEREFPARENT 0x00000040
#define PSP_USECALLBACK 0x00000080
#define PSPCB_RELEASE 1
#define PSPCB_CREATE 2

typedef struct _PROPSHEETPAGEA {
    DWORD dwSize;
    DWORD dwFlags;
    HINSTANCE hInstance;
    union {
        LPCSTR pszTemplate;
        LPCDLGTEMPLATE pResource;
    };
    union {
        HICON hIcon;
        LPCSTR pszIcon;
    };
    LPCSTR pszTitle;
    DLGPROC pfnDlgProc;
    LPARAM lParam;
    LPFNPSPCALLBACKA pfnCallback;
    UINT *pcRefParent;
} PROPSHEETPAGEA, *LPPROPSHEETPAGEA, PROPSHEETPAGEA_V1, *LPPROPSHEETPAGEA_V1;
typedef struct _PROPSHEETPAGEW {
    DWORD dwSize;
    DWORD dwFlags;
    HINSTANCE hInstance;
    union {
        LPCWSTR pszTemplate;
        LPCDLGTEMPLATE pResource;
    };
    union {
        HICON hIcon;
        LPCWSTR pszIcon;
    };
    LPCWSTR pszTitle;
    DLGPROC pfnDlgProc;
    LPARAM lParam;
    LPFNPSPCALLBACKW pfnCallback;
    UINT *pcRefParent;
} PROPSHEETPAGEW, *LPPROPSHEETPAGEW, PROPSHEETPAGEW_V1, *LPPROPSHEETPAGEW_V1;
typedef const PROPSHEETPAGEA *LPCPROPSHEETPAGEA;
typedef const PROPSHEETPAGEW *LPCPROPSHEETPAGEW;
#define PROPSHEETPAGEA_V1_SIZE sizeof(PROPSHEETPAGEA_V1)
#define PROPSHEETPAGEW_V1_SIZE sizeof(PROPSHEETPAGEW_V1)

#define PSH_DEFAULT 0x00000000
#define PSH_PROPTITLE 0x00000001
#define PSH_USEHICON 0x00000002
#define PSH_USEICONID 0x00000004
#define PSH_PROPSHEETPAGE 0x00000008
#define PSH_WIZARD 0x00000020
#define PSH_USEPSTARTPAGE 0x00000040
#define PSH_NOAPPLYNOW 0x00000080
#define PSH_USECALLBACK 0x00000100
#define PSH_HASHELP 0x00000200
#define PSH_MODELESS 0x00000400
#define PSH_RTLREADING 0x00000800
#define PSCB_INITIALIZED 1
#define PSCB_PRECREATE 2

typedef struct _PROPSHEETHEADERA {
    DWORD dwSize;
    DWORD dwFlags;
    HWND hwndParent;
    HINSTANCE hInstance;
    union {
        HICON hIcon;
        LPCSTR pszIcon;
    };
    LPCSTR pszCaption;
    UINT nPages;
    union {
        UINT nStartPage;
        LPCSTR pStartPage;
    };
    union {
        LPCPROPSHEETPAGEA ppsp;
        HPROPSHEETPAGE *phpage;
    };
    PFNPROPSHEETCALLBACK pfnCallback;
} PROPSHEETHEADERA, *LPPROPSHEETHEADERA, PROPSHEETHEADERA_V1, *LPPROPSHEETHEADERA_V1;
typedef struct _PROPSHEETHEADERW {
    DWORD dwSize;
    DWORD dwFlags;
    HWND hwndParent;
    HINSTANCE hInstance;
    union {
        HICON hIcon;
        LPCWSTR pszIcon;
    };
    LPCWSTR pszCaption;
    UINT nPages;
    union {
        UINT nStartPage;
        LPCWSTR pStartPage;
    };
    union {
        LPCPROPSHEETPAGEW ppsp;
        HPROPSHEETPAGE *phpage;
    };
    PFNPROPSHEETCALLBACK pfnCallback;
} PROPSHEETHEADERW, *LPPROPSHEETHEADERW, PROPSHEETHEADERW_V1, *LPPROPSHEETHEADERW_V1;
typedef const PROPSHEETHEADERA *LPCPROPSHEETHEADERA;
typedef const PROPSHEETHEADERW *LPCPROPSHEETHEADERW;

#define PSN_FIRST (0U - 200U)
#define PSN_SETACTIVE (PSN_FIRST - 0)
#define PSN_KILLACTIVE (PSN_FIRST - 1)
#define PSN_APPLY (PSN_FIRST - 2)
#define PSN_RESET (PSN_FIRST - 3)
#define PSN_HELP (PSN_FIRST - 5)
#define PSN_WIZBACK (PSN_FIRST - 6)
#define PSN_WIZNEXT (PSN_FIRST - 7)
#define PSN_WIZFINISH (PSN_FIRST - 8)
#define PSN_QUERYCANCEL (PSN_FIRST - 9)
#define PSNRET_NOERROR 0
#define PSNRET_INVALID 1
#define PSNRET_INVALID_NOCHANGEPAGE 2
typedef struct _PSHNOTIFY {
    NMHDR hdr;
    LPARAM lParam;
} PSHNOTIFY, *LPPSHNOTIFY;

#define PSM_SETCURSEL (WM_USER + 101)
#define PSM_REMOVEPAGE (WM_USER + 102)
#define PSM_ADDPAGE (WM_USER + 103)
#define PSM_CHANGED (WM_USER + 104)
#define PSM_RESTARTWINDOWS (WM_USER + 105)
#define PSM_REBOOTSYSTEM (WM_USER + 106)
#define PSM_CANCELTOCLOSE (WM_USER + 107)
#define PSM_QUERYSIBLINGS (WM_USER + 108)
#define PSM_UNCHANGED (WM_USER + 109)
#define PSM_APPLY (WM_USER + 110)
#define PSM_SETTITLEA (WM_USER + 111)
#define PSM_SETTITLEW (WM_USER + 120)
#define PSM_SETWIZBUTTONS (WM_USER + 112)
#define PSM_PRESSBUTTON (WM_USER + 113)
#define PSM_SETCURSELID (WM_USER + 114)
#define PSM_SETFINISHTEXTA (WM_USER + 115)
#define PSM_SETFINISHTEXTW (WM_USER + 121)
#define PSM_GETTABCONTROL (WM_USER + 116)
#define PSM_ISDIALOGMESSAGE (WM_USER + 117)
#define PSM_GETCURRENTPAGEHWND (WM_USER + 118)
#define PropSheet_SetCurSel(sheet, page, index) \
    SendMessage(sheet, PSM_SETCURSEL, (WPARAM)(index), (LPARAM)(page))
#define PropSheet_RemovePage(sheet, index, page) \
    SendMessage(sheet, PSM_REMOVEPAGE, (WPARAM)(index), (LPARAM)(page))
#define PropSheet_AddPage(sheet, page) SendMessage(sheet, PSM_ADDPAGE, 0, (LPARAM)(page))
#define PropSheet_Changed(sheet, page) SendMessage(sheet, PSM_CHANGED, (WPARAM)(page), 0)
#define PropSheet_UnChanged(sheet, page) SendMessage(sheet, PSM_UNCHANGED, (WPARAM)(page), 0)
#define PropSheet_CancelToClose(sheet) PostMessage(sheet, PSM_CANCELTOCLOSE, 0, 0)
#define PropSheet_Apply(sheet) SendMessage(sheet, PSM_APPLY, 0, 0)
#define PropSheet_GetTabControl(sheet) ((HWND)SendMessage(sheet, PSM_GETTABCONTROL, 0, 0))
#define PropSheet_GetCurrentPageHwnd(sheet) ((HWND)SendMessage(sheet, PSM_GETCURRENTPAGEHWND, 0, 0))
#define PropSheet_IsDialogMessage(sheet, message) \
    ((BOOL)SendMessage(sheet, PSM_ISDIALOGMESSAGE, 0, (LPARAM)(message)))

#ifdef UNICODE
#define PSM_SETTITLE PSM_SETTITLEW
#define PSM_SETFINISHTEXT PSM_SETFINISHTEXTW
typedef PROPSHEETPAGEW PROPSHEETPAGE, *LPPROPSHEETPAGE, PROPSHEETPAGE_V1, *LPPROPSHEETPAGE_V1;
typedef LPCPROPSHEETPAGEW LPCPROPSHEETPAGE;
typedef PROPSHEETHEADERW PROPSHEETHEADER, *LPPROPSHEETHEADER, PROPSHEETHEADER_V1;
typedef LPCPROPSHEETHEADERW LPCPROPSHEETHEADER;
typedef LPFNPSPCALLBACKW LPFNPSPCALLBACK;
#define PROPSHEETPAGE_V1_SIZE PROPSHEETPAGEW_V1_SIZE
#else
#define PSM_SETTITLE PSM_SETTITLEA
#define PSM_SETFINISHTEXT PSM_SETFINISHTEXTA
typedef PROPSHEETPAGEA PROPSHEETPAGE, *LPPROPSHEETPAGE, PROPSHEETPAGE_V1, *LPPROPSHEETPAGE_V1;
typedef LPCPROPSHEETPAGEA LPCPROPSHEETPAGE;
typedef PROPSHEETHEADERA PROPSHEETHEADER, *LPPROPSHEETHEADER, PROPSHEETHEADER_V1;
typedef LPCPROPSHEETHEADERA LPCPROPSHEETHEADER;
typedef LPFNPSPCALLBACKA LPFNPSPCALLBACK;
#define PROPSHEETPAGE_V1_SIZE PROPSHEETPAGEA_V1_SIZE
#endif
/* The functions (api/comctl.txt). */
#include <commctrl.h>
#endif
#endif
