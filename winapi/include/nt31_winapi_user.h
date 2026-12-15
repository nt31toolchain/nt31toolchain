#ifndef NT31_WINAPI_USER_H
#define NT31_WINAPI_USER_H
/* Window functions of Windows 95 and later for ported programs. Windows NT
   3.51 has many of them, but the headers of the Windows NT 3.1 SDK do not:
   the functions are looked up at run time (api/user.txt). The
   others are in nt31_winapi_gui.c. */

/* Not for a file that takes <windows.h> without USER or GDI. */
#if !defined(NOUSER) && !defined(NOGDI)

#ifndef STN_CLICKED
#define STN_CLICKED 0
#define STN_DBLCLK 1
#define STN_ENABLE 2
#define STN_DISABLE 3
#endif
#ifndef DT_RTLREADING
#define DT_RTLREADING 0x00020000
#endif
#ifndef BST_CHECKED
#define BST_UNCHECKED 0
#define BST_CHECKED 1
#define BST_INDETERMINATE 2
#endif
#ifndef DWLP_MSGRESULT
#define DWLP_MSGRESULT 0
#define DWLP_DLGPROC 4
#define DWLP_USER 8
#endif
#ifndef STM_SETIMAGE
#define STM_SETIMAGE 0x0172
#define STM_GETIMAGE 0x0173
#endif
#ifndef MB_RIGHT
#define MB_RIGHT 0x00080000L
#define MB_RTLREADING 0x00100000L
#endif
#ifndef MB_USERICON
#define MB_USERICON 0x00000080L
#endif
#ifndef NM_FIRST
typedef struct tagNMHDR {
    HWND hwndFrom;
    UINT_PTR idFrom;
    UINT code;
} NMHDR, *LPNMHDR;
#define NT31_WINAPI_NMHDR

/* Scroll bars with a page size, and menu items by structure (Windows 95;
   Windows NT 3.51 has the functions, see api/user.txt). */
#ifndef SIF_RANGE
#define SIF_RANGE 0x0001
#define SIF_PAGE 0x0002
#define SIF_POS 0x0004
#define SIF_DISABLENOSCROLL 0x0008
#define SIF_TRACKPOS 0x0010
#define SIF_ALL (SIF_RANGE | SIF_PAGE | SIF_POS | SIF_TRACKPOS)
#endif
typedef struct tagSCROLLINFO {
    UINT cbSize;
    UINT fMask;
    int nMin;
    int nMax;
    UINT nPage;
    int nPos;
    int nTrackPos;
} SCROLLINFO, *LPSCROLLINFO;
typedef const SCROLLINFO *LPCSCROLLINFO;
typedef struct tagTPMPARAMS {
    UINT cbSize;
    RECT rcExclude;
} TPMPARAMS, *LPTPMPARAMS;
#ifndef MAPVK_VK_TO_VSC
#define MAPVK_VK_TO_VSC 0
#define MAPVK_VSC_TO_VK 1
#define MAPVK_VK_TO_CHAR 2
#define MAPVK_VSC_TO_VK_EX 3
#define MAPVK_VK_TO_VSC_EX 4
#endif
#ifndef LR_CREATEDIBSECTION
#define LR_CREATEDIBSECTION 0x2000
#endif
#ifndef GET_WHEEL_DELTA_WPARAM
#define GET_WHEEL_DELTA_WPARAM(wParam) ((short)HIWORD(wParam))
#define GET_KEYSTATE_WPARAM(wParam) (LOWORD(wParam))
#endif
#ifndef ARRAYSIZE
#define ARRAYSIZE(array) (sizeof(array) / sizeof((array)[0]))
#endif
#define HandleToLong(handle) ((long)(LONG_PTR)(handle))
#define HandleToULong(handle) ((unsigned long)(ULONG_PTR)(handle))
#define LongToHandle(value) ((HANDLE)(LONG_PTR)(value))
#ifdef __cplusplus
extern "C" {
#endif
struct tagMENUITEMINFOW;
BOOL WINAPI nt31_insert_menu_item(HMENU menu, UINT item, BOOL by_position, const struct tagMENUITEMINFOW *information,
                                  BOOL wide);
BOOL WINAPI nt31_get_menu_item_info(HMENU menu, UINT item, BOOL by_position, struct tagMENUITEMINFOW *information,
                                    BOOL wide);
BOOL WINAPI nt31_set_menu_item_info(HMENU menu, UINT item, BOOL by_position,
                                    const struct tagMENUITEMINFOW *information, BOOL wide);
BOOL WINAPI nt31_get_menu_item_rect(HWND window, HMENU menu, UINT item, LPRECT rectangle);
BOOL WINAPI nt31_check_menu_radio_item(HMENU menu, UINT first, UINT last, UINT check, UINT flags);
int WINAPI nt31_set_scroll_info(HWND window, int bar, LPCSCROLLINFO information, BOOL redraw);
BOOL WINAPI nt31_get_scroll_info(HWND window, int bar, LPSCROLLINFO information);
HWND WINAPI nt31_find_window_ex_a(HWND parent, HWND after, LPCSTR class_name, LPCSTR title);
HWND WINAPI nt31_find_window_ex_w(HWND parent, HWND after, LPCWSTR class_name, LPCWSTR title);
#ifdef __cplusplus
}
#endif

/* Drag and drop of the File Manager kind (DragObject, WM_DROPOBJECT). */
typedef struct tagDROPSTRUCT {
    HWND hwndSource;
    HWND hwndSink;
    DWORD wFmt;
    ULONG_PTR dwData;
    POINT ptDrop;
    DWORD dwControlData;
} DROPSTRUCT, *PDROPSTRUCT, *LPDROPSTRUCT;
#define DOF_EXECUTABLE 0x8001
#define DOF_DOCUMENT 0x8002
#define DOF_DIRECTORY 0x8003
#define DOF_MULTIPLE 0x8004
#define DOF_PROGMAN 0x0001
#define DOF_SHELLDATA 0x0002
#define DO_DROPFILE 0x454C4946L
#define DO_PRINTFILE 0x544E5250L

#ifndef DI_NORMAL
#define DI_MASK 0x0001
#define DI_IMAGE 0x0002
#define DI_NORMAL 0x0003
#define DI_COMPAT 0x0004
#define DI_DEFAULTSIZE 0x0008
#endif
/* No mirroring of bitmaps on this system; BitBlt does not know the flag. */
#define NOMIRRORBITMAP 0
/* One screen: the virtual screen is the screen. */
#ifndef SM_XVIRTUALSCREEN
#define SM_XVIRTUALSCREEN 76
#define SM_YVIRTUALSCREEN 77
#define SM_CXVIRTUALSCREEN 78
#define SM_CYVIRTUALSCREEN 79
#endif
#ifdef __cplusplus
extern "C"
#endif
int WINAPI nt31_GetSystemMetrics(int index);
#define GetSystemMetrics nt31_GetSystemMetrics
#endif
#ifndef NT31_WINAPI_MSGBOXPARAMS
#define NT31_WINAPI_MSGBOXPARAMS
typedef struct tagHELPINFO *NT31_LPHELPINFO;
typedef void (CALLBACK *MSGBOXCALLBACK)(NT31_LPHELPINFO information);
typedef struct tagMSGBOXPARAMSA {
    UINT cbSize;
    HWND hwndOwner;
    HINSTANCE hInstance;
    LPCSTR lpszText;
    LPCSTR lpszCaption;
    DWORD dwStyle;
    LPCSTR lpszIcon;
    DWORD_PTR dwContextHelpId;
    MSGBOXCALLBACK lpfnMsgBoxCallback;
    DWORD dwLanguageId;
} MSGBOXPARAMSA, *PMSGBOXPARAMSA, *LPMSGBOXPARAMSA;
typedef struct tagMSGBOXPARAMSW {
    UINT cbSize;
    HWND hwndOwner;
    HINSTANCE hInstance;
    LPCWSTR lpszText;
    LPCWSTR lpszCaption;
    DWORD dwStyle;
    LPCWSTR lpszIcon;
    DWORD_PTR dwContextHelpId;
    MSGBOXCALLBACK lpfnMsgBoxCallback;
    DWORD dwLanguageId;
} MSGBOXPARAMSW, *PMSGBOXPARAMSW, *LPMSGBOXPARAMSW;
#ifdef UNICODE
typedef MSGBOXPARAMSW MSGBOXPARAMS;
#else
typedef MSGBOXPARAMSA MSGBOXPARAMS;
#endif
#endif
#ifndef WM_SETTINGCHANGE
#define WM_SETTINGCHANGE WM_WININICHANGE
#endif
#ifndef WM_DISPLAYCHANGE
#define WM_DISPLAYCHANGE 0x007E
#endif
#ifndef WM_CAPTURECHANGED
#define WM_CAPTURECHANGED 0x0215
#endif
#ifndef WM_POWERBROADCAST
#define WM_POWERBROADCAST 0x0218
#endif
#ifndef WM_DEVICECHANGE
#define WM_DEVICECHANGE 0x0219
#endif
#ifndef USER_TIMER_MINIMUM
#define USER_TIMER_MINIMUM 0x0000000A
#define USER_TIMER_MAXIMUM 0x7FFFFFFF
#endif
#ifndef PM_QS_INPUT
#define PM_QS_INPUT (QS_INPUT << 16)
#define PM_QS_POSTMESSAGE ((QS_POSTMESSAGE | QS_HOTKEY | QS_TIMER) << 16)
#define PM_QS_PAINT (QS_PAINT << 16)
#define PM_QS_SENDMESSAGE (QS_SENDMESSAGE << 16)
#endif
#ifndef SM_REMOTESESSION
#define SM_REMOTESESSION 0x1000
#endif
#ifndef SM_CLEANBOOT
#define SM_CLEANBOOT 67
#endif
#ifndef SM_SERVERR2
#define SM_SERVERR2 89
#endif
#ifndef SPI_GETFONTSMOOTHINGTYPE
#define SPI_GETFONTSMOOTHINGTYPE 0x200A
#define FE_FONTSMOOTHINGSTANDARD 0x0001
#define FE_FONTSMOOTHINGCLEARTYPE 0x0002
#endif
#ifndef SPIF_SENDCHANGE
#define SPIF_SENDCHANGE SPIF_SENDWININICHANGE
#endif
#ifndef FR_PRIVATE
#define FR_PRIVATE 0x10
#define FR_NOT_ENUM 0x20
#endif
#ifndef CLEARTYPE_QUALITY
#define CLEARTYPE_QUALITY 5
#endif
#ifndef ETO_PDY
#define ETO_PDY 0x2000
#endif
#ifndef PD_USEDEVMODECOPIESANDCOLLATE
#define PD_USEDEVMODECOPIESANDCOLLATE 0x00040000
#endif
#ifndef ERROR_UNKNOWN_FEATURE
#define ERROR_UNKNOWN_FEATURE 1606L
#endif

/* The system has no windows for messages only: such a window is a
   top-level window that is not shown. */
#ifndef HWND_MESSAGE
#define HWND_MESSAGE ((HWND)NULL)
#endif

/* Window data of pointer size. */
#ifndef GWLP_WNDPROC
#define GWLP_WNDPROC (-4)
#define GWLP_HINSTANCE (-6)
#define GWLP_HWNDPARENT (-8)
#define GWLP_ID (-12)
#define GWLP_USERDATA (-21)
#define GCLP_MENUNAME (-8)
#define GCLP_HBRBACKGROUND (-10)
#define GCLP_HCURSOR (-12)
#define GCLP_HICON (-14)
#define GCLP_HMODULE (-16)
#define GCLP_WNDPROC (-24)
#define GetWindowLongPtrA GetWindowLongA
#define GetWindowLongPtrW GetWindowLongW
#define SetWindowLongPtrA SetWindowLongA
#define SetWindowLongPtrW SetWindowLongW
#define GetClassLongPtrA GetClassLongA
#define GetClassLongPtrW GetClassLongW
#define SetClassLongPtrA SetClassLongA
#define SetClassLongPtrW SetClassLongW
#ifdef UNICODE
#define GetWindowLongPtr GetWindowLongW
#define SetWindowLongPtr SetWindowLongW
#define GetClassLongPtr GetClassLongW
#define SetClassLongPtr SetClassLongW
#else
#define GetWindowLongPtr GetWindowLongA
#define SetWindowLongPtr SetWindowLongA
#define GetClassLongPtr GetClassLongA
#define SetClassLongPtr SetClassLongA
#endif
#endif

/* Window classes with a small icon (Windows NT 3.51). */
typedef struct tagWNDCLASSEXA {
    UINT cbSize;
    UINT style;
    WNDPROC lpfnWndProc;
    int cbClsExtra;
    int cbWndExtra;
    HINSTANCE hInstance;
    HICON hIcon;
    HCURSOR hCursor;
    HBRUSH hbrBackground;
    LPCSTR lpszMenuName;
    LPCSTR lpszClassName;
    HICON hIconSm;
} WNDCLASSEXA, *PWNDCLASSEXA, *LPWNDCLASSEXA;
typedef struct tagWNDCLASSEXW {
    UINT cbSize;
    UINT style;
    WNDPROC lpfnWndProc;
    int cbClsExtra;
    int cbWndExtra;
    HINSTANCE hInstance;
    HICON hIcon;
    HCURSOR hCursor;
    HBRUSH hbrBackground;
    LPCWSTR lpszMenuName;
    LPCWSTR lpszClassName;
    HICON hIconSm;
} WNDCLASSEXW, *PWNDCLASSEXW, *LPWNDCLASSEXW;
#ifdef UNICODE
typedef WNDCLASSEXW WNDCLASSEX, *PWNDCLASSEX, *LPWNDCLASSEX;
#define RegisterClassEx RegisterClassExW
#define GetClassInfoEx GetClassInfoExW
#else
typedef WNDCLASSEXA WNDCLASSEX, *PWNDCLASSEX, *LPWNDCLASSEX;
#define RegisterClassEx RegisterClassExA
#define GetClassInfoEx GetClassInfoExA
#endif
#ifdef __cplusplus
extern "C" {
#endif
/* RegisterClassEx and GetClassInfoEx for Windows NT 3.1: the classes have
   no small icon. */
ATOM WINAPI nt31_register_class_ex_a(const WNDCLASSEXA *window_class);
ATOM WINAPI nt31_register_class_ex_w(const WNDCLASSEXW *window_class);
BOOL WINAPI nt31_get_class_info_ex_a(HINSTANCE instance, LPCSTR name, LPWNDCLASSEXA window_class);
BOOL WINAPI nt31_get_class_info_ex_w(HINSTANCE instance, LPCWSTR name, LPWNDCLASSEXW window_class);
#ifdef __cplusplus
}
#endif

typedef const RECT *LPCRECT;
#ifdef STRICT
typedef OLDFONTENUMPROC FONTENUMPROCA, FONTENUMPROCW;
#else
typedef FARPROC FONTENUMPROCA, FONTENUMPROCW;
#endif

/* Monitors: the system has one (nt31_winapi_gui.c). HMONITOR is in
   nt31_winapi_gui.h. */
#define MONITOR_DEFAULTTONULL 0x00000000
#define MONITOR_DEFAULTTOPRIMARY 0x00000001
#define MONITOR_DEFAULTTONEAREST 0x00000002
#define MONITORINFOF_PRIMARY 0x00000001
typedef struct tagMONITORINFO {
    DWORD cbSize;
    RECT rcMonitor;
    RECT rcWork;
    DWORD dwFlags;
} MONITORINFO, *LPMONITORINFO;
/* As in later SDK versions: in C++ the extended structure is derived from
   MONITORINFO, so that GetMonitorInfo takes it. */
#ifdef __cplusplus
typedef struct tagMONITORINFOEXW : public tagMONITORINFO {
    WCHAR szDevice[32];
} MONITORINFOEXW, *LPMONITORINFOEXW;
typedef struct tagMONITORINFOEXA : public tagMONITORINFO {
    CHAR szDevice[32];
} MONITORINFOEXA, *LPMONITORINFOEXA;
#else
typedef struct tagMONITORINFOEXW {
    DWORD cbSize;
    RECT rcMonitor;
    RECT rcWork;
    DWORD dwFlags;
    WCHAR szDevice[32];
} MONITORINFOEXW, *LPMONITORINFOEXW;
typedef struct tagMONITORINFOEXA {
    DWORD cbSize;
    RECT rcMonitor;
    RECT rcWork;
    DWORD dwFlags;
    CHAR szDevice[32];
} MONITORINFOEXA, *LPMONITORINFOEXA;
#endif
#ifdef UNICODE
typedef MONITORINFOEXW MONITORINFOEX, *LPMONITORINFOEX;
#else
typedef MONITORINFOEXA MONITORINFOEX, *LPMONITORINFOEX;
#endif
typedef BOOL(CALLBACK *MONITORENUMPROC)(HMONITOR monitor, HDC dc, LPRECT rect, LPARAM data);

/* Ancestors of a window (nt31_winapi_gui.c). */
#define GA_PARENT 1
#define GA_ROOT 2
#define GA_ROOTOWNER 3

/* Accessibility events: the system has none. */
DECLARE_HANDLE(HWINEVENTHOOK);
typedef VOID(CALLBACK *WINEVENTPROC)(HWINEVENTHOOK hook, DWORD event, HWND window, LONG object, LONG child,
                                     DWORD thread, DWORD time);
#define EVENT_CONSOLE_LAYOUT 0x4005
#define EVENT_OBJECT_CREATE 0x8000
#define EVENT_OBJECT_DESTROY 0x8001
#define EVENT_OBJECT_SHOW 0x8002
#define EVENT_OBJECT_HIDE 0x8003
#define EVENT_OBJECT_FOCUS 0x8005
#define WINEVENT_OUTOFCONTEXT 0x0000
#define WINEVENT_SKIPOWNTHREAD 0x0001
#define WINEVENT_SKIPOWNPROCESS 0x0002
#define WINEVENT_INCONTEXT 0x0004
#define OBJID_WINDOW ((LONG)0x00000000)
#define OBJID_CLIENT ((LONG)0xFFFFFFFC)
#define CHILDID_SELF 0
#define SetWinEventHook(first, last, module, procedure, process, thread, flags) \
    ((void)(procedure), (HWINEVENTHOOK)NULL)
#define UnhookWinEvent(hook) ((void)(hook), FALSE)
#define NotifyWinEvent(event, window, object, child) ((void)0)

/* Power and session information that the system does not have. */
typedef enum _POWER_PLATFORM_ROLE {
    PlatformRoleUnspecified,
    PlatformRoleDesktop,
    PlatformRoleMobile,
    PlatformRoleWorkstation,
    PlatformRoleEnterpriseServer,
    PlatformRoleSOHOServer,
    PlatformRoleAppliancePC,
    PlatformRolePerformanceServer,
    PlatformRoleSlate,
    PlatformRoleMaximum
} POWER_PLATFORM_ROLE;
#define SetCurrentProcessExplicitAppUserModelID(id) ((void)(id), (HRESULT)0x80004001L)

/* CopyFileEx and MoveFileWithProgress (api/user.txt): without them, no
   progress report and no cancel. */
#define COPY_FILE_FAIL_IF_EXISTS 0x00000001
#define COPY_FILE_RESTARTABLE 0x00000002
#define COPY_FILE_OPEN_SOURCE_FOR_WRITE 0x00000004
#define COPY_FILE_ALLOW_DECRYPTED_DESTINATION 0x00000008
#define PROGRESS_CONTINUE 0
#define PROGRESS_CANCEL 1
#define PROGRESS_STOP 2
#define PROGRESS_QUIET 3
typedef DWORD(WINAPI *LPPROGRESS_ROUTINE)(LARGE_INTEGER totalSize, LARGE_INTEGER totalTransferred,
                                          LARGE_INTEGER streamSize, LARGE_INTEGER streamTransferred,
                                          DWORD streamNumber, DWORD reason, HANDLE source, HANDLE destination,
                                          LPVOID data);

#ifdef __cplusplus
extern "C" {
#endif
HMONITOR WINAPI MonitorFromWindow(HWND window, DWORD flags);
HMONITOR WINAPI MonitorFromPoint(POINT point, DWORD flags);
HMONITOR WINAPI MonitorFromRect(LPCRECT rect, DWORD flags);
BOOL WINAPI GetMonitorInfoW(HMONITOR monitor, LPMONITORINFO information);
BOOL WINAPI GetMonitorInfoA(HMONITOR monitor, LPMONITORINFO information);
BOOL WINAPI nt31_enum_display_settings(DWORD mode, LPVOID information, BOOL wide);
/* LoadImage on Windows NT 3.x (nt31_winapi_image.c): bitmaps, icons and
   cursors of resources, and bitmap files (LR_LOADFROMFILE). */
HANDLE WINAPI nt31_load_image(HINSTANCE instance, const void *name, UINT type, int width, int height, UINT flags,
                              BOOL wide);
BOOL WINAPI EnumDisplayMonitors(HDC dc, LPCRECT clip, MONITORENUMPROC procedure, LPARAM data);
HWND WINAPI GetAncestor(HWND window, UINT kind);
/* Dialogs that also take extended templates (DIALOGEX) on Windows NT 3.1
   (nt31_winapi_dialog.c). */
HWND WINAPI nt31_CreateDialogParamW(HINSTANCE instance, LPCWSTR name, HWND parent, DLGPROC procedure,
                                    LPARAM parameter);
HWND WINAPI nt31_CreateDialogParamA(HINSTANCE instance, LPCSTR name, HWND parent, DLGPROC procedure,
                                    LPARAM parameter);
HWND WINAPI nt31_CreateDialogIndirectParamW(HINSTANCE instance, LPCDLGTEMPLATEW dialog_template, HWND parent,
                                            DLGPROC procedure, LPARAM parameter);
HWND WINAPI nt31_CreateDialogIndirectParamA(HINSTANCE instance, LPCDLGTEMPLATEA dialog_template, HWND parent,
                                            DLGPROC procedure, LPARAM parameter);
int WINAPI nt31_DialogBoxParamW(HINSTANCE instance, LPCWSTR name, HWND parent, DLGPROC procedure, LPARAM parameter);
int WINAPI nt31_DialogBoxParamA(HINSTANCE instance, LPCSTR name, HWND parent, DLGPROC procedure, LPARAM parameter);
int WINAPI nt31_DialogBoxIndirectParamW(HINSTANCE instance, LPCDLGTEMPLATEW dialog_template, HWND parent,
                                       DLGPROC procedure, LPARAM parameter);
int WINAPI nt31_DialogBoxIndirectParamA(HINSTANCE instance, LPCDLGTEMPLATEA dialog_template, HWND parent,
                                       DLGPROC procedure, LPARAM parameter);
/* TrackPopupMenu with the flags of later versions on Windows NT 3.x
   (nt31_winapi_gui.c). */
BOOL WINAPI nt31_TrackPopupMenu(HMENU menu, UINT flags, int x, int y, int reserved, HWND window, const RECT *rectangle);
/* CreateWindowEx: before Windows NT 4.0 a child window with a sunken edge
   of later versions gets the frame of Windows NT 3.x (nt31_winapi_gui.c). */
HWND WINAPI nt31_CreateWindowExA(DWORD ex_style, LPCSTR class_name, LPCSTR name, DWORD style, int x, int y,
                                 int width, int height, HWND parent, HMENU menu, HINSTANCE instance, LPVOID parameter);
HWND WINAPI nt31_CreateWindowExW(DWORD ex_style, LPCWSTR class_name, LPCWSTR name, DWORD style, int x, int y,
                                 int width, int height, HWND parent, HMENU menu, HINSTANCE instance, LPVOID parameter);
#ifdef __cplusplus
}
#endif
#ifdef UNICODE
#define GetMonitorInfo GetMonitorInfoW
#else
#define GetMonitorInfo GetMonitorInfoA
#endif
#define CreateDialogParamW nt31_CreateDialogParamW
#define CreateDialogParamA nt31_CreateDialogParamA
#define CreateDialogIndirectParamW nt31_CreateDialogIndirectParamW
#define CreateDialogIndirectParamA nt31_CreateDialogIndirectParamA
#define DialogBoxParamW nt31_DialogBoxParamW
#define DialogBoxParamA nt31_DialogBoxParamA
#define DialogBoxIndirectParamW nt31_DialogBoxIndirectParamW
#define DialogBoxIndirectParamA nt31_DialogBoxIndirectParamA
#define TrackPopupMenu nt31_TrackPopupMenu
#define CreateWindowExA nt31_CreateWindowExA
#define CreateWindowExW nt31_CreateWindowExW
#define CWP_ALL 0x0000
#define CWP_SKIPINVISIBLE 0x0001
#define CWP_SKIPDISABLED 0x0002
#define CWP_SKIPTRANSPARENT 0x0004


/* Bitmap header of Windows 95. */
#ifndef LCS_CALIBRATED_RGB
typedef long FXPT2DOT30;
typedef struct tagCIEXYZ {
    FXPT2DOT30 ciexyzX;
    FXPT2DOT30 ciexyzY;
    FXPT2DOT30 ciexyzZ;
} CIEXYZ;
typedef struct tagICEXYZTRIPLE {
    CIEXYZ ciexyzRed;
    CIEXYZ ciexyzGreen;
    CIEXYZ ciexyzBlue;
} CIEXYZTRIPLE;
typedef struct {
    DWORD bV4Size;
    LONG bV4Width;
    LONG bV4Height;
    WORD bV4Planes;
    WORD bV4BitCount;
    DWORD bV4V4Compression;
    DWORD bV4SizeImage;
    LONG bV4XPelsPerMeter;
    LONG bV4YPelsPerMeter;
    DWORD bV4ClrUsed;
    DWORD bV4ClrImportant;
    DWORD bV4RedMask;
    DWORD bV4GreenMask;
    DWORD bV4BlueMask;
    DWORD bV4AlphaMask;
    DWORD bV4CSType;
    CIEXYZTRIPLE bV4Endpoints;
    DWORD bV4GammaRed;
    DWORD bV4GammaGreen;
    DWORD bV4GammaBlue;
} BITMAPV4HEADER, *LPBITMAPV4HEADER, *PBITMAPV4HEADER;
#define LCS_CALIBRATED_RGB 0x00000000L
#endif


/* Window messages, positions and clipboard formats of Windows 95. */
#ifndef WM_STYLECHANGED
#define WM_STYLECHANGING 0x007C
#define WM_STYLECHANGED 0x007D
#define WM_GETICON 0x007F
#define WM_SETICON 0x0080
#define WM_SYNCPAINT 0x0088
typedef struct tagSTYLESTRUCT {
    DWORD styleOld;
    DWORD styleNew;
} STYLESTRUCT, *LPSTYLESTRUCT;
#endif
#ifndef ICON_BIG
#define ICON_SMALL 0
#define ICON_BIG 1
#endif
#ifndef SWP_NOSENDCHANGING
#define SWP_NOSENDCHANGING 0x0400
#define SWP_DEFERERASE 0x2000
#define SWP_ASYNCWINDOWPOS 0x4000
#endif
#ifndef CF_HDROP
#define CF_HDROP 15
#define CF_LOCALE 16
#define CF_DIBV5 17
#endif
#ifndef SPI_GETFONTSMOOTHINGCONTRAST
#define SPI_GETFONTSMOOTHINGCONTRAST 0x200C
#endif
#ifndef ERROR_USER_MAPPED_FILE
#define ERROR_USER_MAPPED_FILE 1224L
#endif

/* Fonts: character sets, font types and the long enumeration structures
   of Windows 95. */
#ifndef GB2312_CHARSET
#define HANGUL_CHARSET 129
#define GB2312_CHARSET 134
#define JOHAB_CHARSET 130
#define HEBREW_CHARSET 177
#define ARABIC_CHARSET 178
#define GREEK_CHARSET 161
#define TURKISH_CHARSET 162
#define VIETNAMESE_CHARSET 163
#define THAI_CHARSET 222
#define EASTEUROPE_CHARSET 238
#define RUSSIAN_CHARSET 204
#define MAC_CHARSET 77
#define BALTIC_CHARSET 186
#endif
#ifndef NTM_TYPE1
#define NTM_NONNEGATIVE_AC 0x00010000
#define NTM_PS_OPENTYPE 0x00020000
#define NTM_TT_OPENTYPE 0x00040000
#define NTM_MULTIPLEMASTER 0x00080000
#define NTM_TYPE1 0x00100000
#define NTM_DSIG 0x00200000
#endif
#ifndef OUT_PS_ONLY_PRECIS
#define OUT_SCREEN_OUTLINE_PRECIS 9
#define OUT_PS_ONLY_PRECIS 10
#endif
#ifndef GGO_UNHINTED
#define GGO_UNHINTED 0x0100
#endif
#ifndef LF_FULLFACESIZE
#define LF_FULLFACESIZE 64
#endif
typedef struct tagENUMLOGFONTEXA {
    LOGFONTA elfLogFont;
    BYTE elfFullName[LF_FULLFACESIZE];
    BYTE elfStyle[LF_FACESIZE];
    BYTE elfScript[LF_FACESIZE];
} ENUMLOGFONTEXA, *LPENUMLOGFONTEXA;
typedef struct tagENUMLOGFONTEXW {
    LOGFONTW elfLogFont;
    WCHAR elfFullName[LF_FULLFACESIZE];
    WCHAR elfStyle[LF_FACESIZE];
    WCHAR elfScript[LF_FACESIZE];
} ENUMLOGFONTEXW, *LPENUMLOGFONTEXW;
typedef struct tagNEWTEXTMETRICEXA {
    NEWTEXTMETRICA ntmTm;
    FONTSIGNATURE ntmFontSig;
} NEWTEXTMETRICEXA;
typedef struct tagNEWTEXTMETRICEXW {
    NEWTEXTMETRICW ntmTm;
    FONTSIGNATURE ntmFontSig;
} NEWTEXTMETRICEXW;
#ifdef UNICODE
typedef ENUMLOGFONTEXW ENUMLOGFONTEX, *LPENUMLOGFONTEX;
typedef NEWTEXTMETRICEXW NEWTEXTMETRICEX;
#define EnumFontFamiliesEx EnumFontFamiliesExW
#else
typedef ENUMLOGFONTEXA ENUMLOGFONTEX, *LPENUMLOGFONTEX;
typedef NEWTEXTMETRICEXA NEWTEXTMETRICEX;
#endif

/* Touch and gesture input (Windows 7): the system has none. */
DECLARE_HANDLE(HGESTUREINFO);
typedef struct tagGESTUREINFO {
    UINT cbSize;
    DWORD dwFlags;
    DWORD dwID;
    HWND hwndTarget;
    POINTS ptsLocation;
    DWORD dwInstanceID;
    DWORD dwSequenceID;
    ULONGLONG ullArguments;
    UINT cbExtraArgs;
} GESTUREINFO, *PGESTUREINFO;
typedef struct tagGESTURECONFIG {
    DWORD dwID;
    DWORD dwWant;
    DWORD dwBlock;
} GESTURECONFIG, *PGESTURECONFIG;
/* As in later SDK versions, only for Windows 7 and later, if the program
   sets WINVER: some programs declare it themselves for an older WINVER. The
   default of the SDK (3.10) means no WINVER of the program. */
#if WINVER >= 0x0601 || WINVER == 0x030A
DECLARE_HANDLE(HTOUCHINPUT);
typedef struct tagTOUCHINPUT {
    LONG x;
    LONG y;
    HANDLE hSource;
    DWORD dwID;
    DWORD dwFlags;
    DWORD dwMask;
    DWORD dwTime;
    ULONG_PTR dwExtraInfo;
    DWORD cxContact;
    DWORD cyContact;
} TOUCHINPUT, *PTOUCHINPUT;
#endif


#ifndef VK_PROCESSKEY
#define VK_PROCESSKEY 0xE5
#endif
#include <imm.h>

/* System parameters and metrics of Windows 95. */
#ifndef SPI_GETNONCLIENTMETRICS
#define SPI_GETNONCLIENTMETRICS 41
#define SPI_SETNONCLIENTMETRICS 42
#endif
#ifndef SPI_GETWHEELSCROLLLINES
#define SPI_GETWHEELSCROLLLINES 104
#define SPI_SETWHEELSCROLLLINES 105
#endif
typedef struct tagNONCLIENTMETRICSA {
    UINT cbSize;
    int iBorderWidth;
    int iScrollWidth;
    int iScrollHeight;
    int iCaptionWidth;
    int iCaptionHeight;
    LOGFONTA lfCaptionFont;
    int iSmCaptionWidth;
    int iSmCaptionHeight;
    LOGFONTA lfSmCaptionFont;
    int iMenuWidth;
    int iMenuHeight;
    LOGFONTA lfMenuFont;
    LOGFONTA lfStatusFont;
    LOGFONTA lfMessageFont;
} NONCLIENTMETRICSA, *LPNONCLIENTMETRICSA;
typedef struct tagNONCLIENTMETRICSW {
    UINT cbSize;
    int iBorderWidth;
    int iScrollWidth;
    int iScrollHeight;
    int iCaptionWidth;
    int iCaptionHeight;
    LOGFONTW lfCaptionFont;
    int iSmCaptionWidth;
    int iSmCaptionHeight;
    LOGFONTW lfSmCaptionFont;
    int iMenuWidth;
    int iMenuHeight;
    LOGFONTW lfMenuFont;
    LOGFONTW lfStatusFont;
    LOGFONTW lfMessageFont;
} NONCLIENTMETRICSW, *LPNONCLIENTMETRICSW;
#ifdef UNICODE
typedef NONCLIENTMETRICSW NONCLIENTMETRICS, *LPNONCLIENTMETRICS;
#else
typedef NONCLIENTMETRICSA NONCLIENTMETRICS, *LPNONCLIENTMETRICS;
#endif
/* SystemParametersInfo: before Windows NT 4.0, the layer answers the
   queries of later systems that Windows NT 3.x does not know (non-client
   metrics, work area, wheel lines) with the values of Windows NT 3.x;
   nt31_winapi_gui.c. */
#ifdef __cplusplus
extern "C" {
#endif
BOOL WINAPI nt31_SystemParametersInfoA(UINT action, UINT parameter, PVOID data, UINT flags);
BOOL WINAPI nt31_SystemParametersInfoW(UINT action, UINT parameter, PVOID data, UINT flags);
#ifdef __cplusplus
}
#endif
#define SystemParametersInfoA nt31_SystemParametersInfoA
#define SystemParametersInfoW nt31_SystemParametersInfoW
#undef SystemParametersInfo
#ifdef UNICODE
#define SystemParametersInfo nt31_SystemParametersInfoW
#else
#define SystemParametersInfo nt31_SystemParametersInfoA
#endif
#ifndef DEFAULT_GUI_FONT
#define DEFAULT_GUI_FONT 17
#endif
#ifndef CLR_NONE
#define CLR_NONE 0xFFFFFFFFL
#define CLR_DEFAULT 0xFF000000L
#endif

/* Windows with an alpha channel (Windows 2000): the system has none. */
typedef struct _BLENDFUNCTION {
    BYTE BlendOp;
    BYTE BlendFlags;
    BYTE SourceConstantAlpha;
    BYTE AlphaFormat;
} BLENDFUNCTION, *PBLENDFUNCTION;
#define AC_SRC_OVER 0x00
#define AC_SRC_ALPHA 0x01
#define ULW_COLORKEY 0x00000001
#define ULW_ALPHA 0x00000002
#define ULW_OPAQUE 0x00000004
#define NT31_WINAPI_USER_FUNCTIONS

typedef struct {
    DWORD bV5Size;
    LONG bV5Width;
    LONG bV5Height;
    WORD bV5Planes;
    WORD bV5BitCount;
    DWORD bV5Compression;
    DWORD bV5SizeImage;
    LONG bV5XPelsPerMeter;
    LONG bV5YPelsPerMeter;
    DWORD bV5ClrUsed;
    DWORD bV5ClrImportant;
    DWORD bV5RedMask;
    DWORD bV5GreenMask;
    DWORD bV5BlueMask;
    DWORD bV5AlphaMask;
    DWORD bV5CSType;
    CIEXYZTRIPLE bV5Endpoints;
    DWORD bV5GammaRed;
    DWORD bV5GammaGreen;
    DWORD bV5GammaBlue;
    DWORD bV5Intent;
    DWORD bV5ProfileData;
    DWORD bV5ProfileSize;
    DWORD bV5Reserved;
} BITMAPV5HEADER, *LPBITMAPV5HEADER, *PBITMAPV5HEADER;

/* Gesture and touch numbers (Windows 7). */
#define WM_GESTURE 0x0119
#define WM_GESTURENOTIFY 0x011A
#define WM_TOUCH 0x0240
#define GID_BEGIN 1
#define GID_END 2
#define GID_ZOOM 3
#define GID_PAN 4
#define GID_ROTATE 5
#define GID_TWOFINGERTAP 6
#define GID_PRESSANDTAP 7
#define GF_BEGIN 0x00000001
#define GF_INERTIA 0x00000002
#define GF_END 0x00000004
#define GC_ALLGESTURES 0x00000001
#define GC_ZOOM 0x00000001
#define GC_PAN 0x00000001
#define GC_PAN_WITH_SINGLE_FINGER_VERTICALLY 0x00000002
#define GC_PAN_WITH_SINGLE_FINGER_HORIZONTALLY 0x00000004
#define GC_PAN_WITH_GUTTER 0x00000008
#define GC_PAN_WITH_INERTIA 0x00000010
#define GC_ROTATE 0x00000001
#define GC_TWOFINGERTAP 0x00000001
#define GC_PRESSANDTAP 0x00000001
#define TWF_FINETOUCH 0x00000001
#define TWF_WANTPALM 0x00000002
#define TOUCHEVENTF_MOVE 0x0001
#define TOUCHEVENTF_DOWN 0x0002
#define TOUCHEVENTF_UP 0x0004
#define TOUCHEVENTF_INRANGE 0x0008
#define TOUCHEVENTF_PRIMARY 0x0010
#define TOUCHEVENTF_NOCOALESCE 0x0020
#define TOUCHEVENTF_PEN 0x0040
#define TOUCHEVENTF_PALM 0x0080
#define TOUCHINPUTMASKF_TIMEFROMSYSTEM 0x0001
#define TOUCHINPUTMASKF_EXTRAINFO 0x0002
#define TOUCHINPUTMASKF_CONTACTAREA 0x0004


/* System colours of Windows 95. The system has the numbers to 20 only:
   nt31_GetSysColor (nt31_winapi_gui.c) gives related colours for the others. */
#ifndef COLOR_3DDKSHADOW
#define COLOR_3DDKSHADOW 21
#define COLOR_3DLIGHT 22
#define COLOR_INFOTEXT 23
#define COLOR_INFOBK 24
#define COLOR_HOTLIGHT 26
#define COLOR_GRADIENTACTIVECAPTION 27
#define COLOR_GRADIENTINACTIVECAPTION 28
#define COLOR_MENUHILIGHT 29
#define COLOR_MENUBAR 30
#define COLOR_DESKTOP COLOR_BACKGROUND
#define COLOR_3DFACE COLOR_BTNFACE
#define COLOR_3DSHADOW COLOR_BTNSHADOW
#define COLOR_3DHIGHLIGHT COLOR_BTNHIGHLIGHT
#define COLOR_3DHILIGHT COLOR_BTNHIGHLIGHT
#define COLOR_BTNHILIGHT COLOR_BTNHIGHLIGHT
#endif
/* With glyph indices and distance pairs on Windows NT 3.x. */
#define GetGlyphOutlineW nt31_GetGlyphOutlineW
#define ExtTextOutW nt31_ExtTextOutW
#define GetSysColor nt31_GetSysColor
#define GetSysColorBrush nt31_GetSysColorBrush

#ifndef WM_INPUTLANGCHANGE
#define WM_INPUTLANGCHANGEREQUEST 0x0050
#define WM_INPUTLANGCHANGE 0x0051
#endif
#ifndef SM_CXDRAG
#define SM_CXDRAG 68
#define SM_CYDRAG 69
#endif
#ifndef LOCALE_RETURN_NUMBER
#define LOCALE_RETURN_NUMBER 0x20000000
#endif
#ifndef UI_CAP_2700
#define UI_CAP_2700 0x00000001
#define UI_CAP_ROT90 0x00000002
#define UI_CAP_ROTANY 0x00000004
#endif
#define GID_ROTATE_ANGLE_FROM_ARGUMENT(argument) ((((double)(argument) / 65535.0) * 4.0 * 3.14159265) - 2.0 * 3.14159265)
#define GID_ROTATE_ANGLE_TO_ARGUMENT(angle) ((USHORT)((((angle) + 2.0 * 3.14159265) / (4.0 * 3.14159265)) * 65535.0))

/* Display devices and the time of the last input (Windows 2000). */
typedef struct _DISPLAY_DEVICEA {
    DWORD cb;
    CHAR DeviceName[32];
    CHAR DeviceString[128];
    DWORD StateFlags;
    CHAR DeviceID[128];
    CHAR DeviceKey[128];
} DISPLAY_DEVICEA, *PDISPLAY_DEVICEA, *LPDISPLAY_DEVICEA;
typedef struct _DISPLAY_DEVICEW {
    DWORD cb;
    WCHAR DeviceName[32];
    WCHAR DeviceString[128];
    DWORD StateFlags;
    WCHAR DeviceID[128];
    WCHAR DeviceKey[128];
} DISPLAY_DEVICEW, *PDISPLAY_DEVICEW, *LPDISPLAY_DEVICEW;
#define DISPLAY_DEVICE_ATTACHED_TO_DESKTOP 0x00000001
#define DISPLAY_DEVICE_ACTIVE 0x00000001
#define DISPLAY_DEVICE_PRIMARY_DEVICE 0x00000004
#define DISPLAY_DEVICE_MIRRORING_DRIVER 0x00000008
#define ENUM_CURRENT_SETTINGS ((DWORD)-1)
#define ENUM_REGISTRY_SETTINGS ((DWORD)-2)
typedef struct tagLASTINPUTINFO {
    UINT cbSize;
    DWORD dwTime;
} LASTINPUTINFO, *PLASTINPUTINFO;

/* Sessions of the terminal services (Windows XP): the system has one. */
#define WM_WTSSESSION_CHANGE 0x02B1
#define NOTIFY_FOR_THIS_SESSION 0
#define NOTIFY_FOR_ALL_SESSIONS 1
#define WTS_CONSOLE_CONNECT 0x1
#define WTS_CONSOLE_DISCONNECT 0x2
#define WTS_REMOTE_CONNECT 0x3
#define WTS_REMOTE_DISCONNECT 0x4
#define WTS_SESSION_LOGON 0x5
#define WTS_SESSION_LOGOFF 0x6
#define WTS_SESSION_LOCK 0x7
#define WTS_SESSION_UNLOCK 0x8

#ifdef __cplusplus
extern "C" {
#endif
DWORD WINAPI nt31_GetSysColor(int index);
int WINAPI nt31_enum_font_families_ex(HDC dc, LPLOGFONTW font, FONTENUMPROCW procedure, LPARAM data);
/* The glyph index functions on the character map of the font
   (nt31_winapi_font.c). */
DWORD WINAPI nt31_font_glyph_indices(HDC dc, LPCWSTR text, int count, LPWORD glyphs, DWORD flags);
BOOL WINAPI nt31_font_char_width_i(HDC dc, UINT first, UINT count, LPWORD glyphs, LPINT widths);
BOOL WINAPI nt31_font_text_extent_i(HDC dc, LPWORD glyphs, int count, LPSIZE size);
DWORD WINAPI nt31_font_character_placement(HDC dc, LPCWSTR text, int count, int maximum, LPGCP_RESULTSW results,
                                           DWORD flags);
DWORD WINAPI nt31_GetGlyphOutlineW(HDC dc, UINT code, UINT format, LPGLYPHMETRICS metrics, DWORD size,
                                   LPVOID buffer, const MAT2 *matrix);
BOOL WINAPI nt31_ExtTextOutW(HDC dc, int x, int y, UINT options, const RECT *rectangle, LPCWSTR text, UINT count,
                             const INT *distances);
HBRUSH WINAPI nt31_GetSysColorBrush(int index);
#ifdef __cplusplus
}
/* Functions, not macros: sources call them with the scope operator. */
inline BOOL WINAPI UpdateLayeredWindow(HWND, HDC, POINT *, SIZE *, HDC, POINT *, COLORREF, BLENDFUNCTION *, DWORD) {
    SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
    return FALSE;
}
inline DWORD WINAPI GetProcessImageFileNameW(HANDLE, LPWSTR, DWORD) {
    SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
    return 0;
}
inline BOOL WINAPI WTSRegisterSessionNotification(HWND, DWORD) { return FALSE; }
inline BOOL WINAPI WTSUnRegisterSessionNotification(HWND) { return FALSE; }
#endif


#ifndef WM_UNICHAR
#define WM_UNICHAR 0x0109
#define UNICODE_NOCHAR 0xFFFF
#endif
#ifndef SM_CXMENUCHECK
#define SM_CXMENUCHECK 71
#define SM_CYMENUCHECK 72
#endif

/* Control frames and edges (Windows NT 3.51). */
#ifndef DFC_CAPTION
#define DFC_CAPTION 1
#define DFC_MENU 2
#define DFC_SCROLL 3
#define DFC_BUTTON 4
#define DFC_POPUPMENU 5
#define DFCS_CAPTIONCLOSE 0x0000
#define DFCS_CAPTIONMIN 0x0001
#define DFCS_CAPTIONMAX 0x0002
#define DFCS_CAPTIONRESTORE 0x0003
#define DFCS_CAPTIONHELP 0x0004
#define DFCS_MENUARROW 0x0000
#define DFCS_MENUCHECK 0x0001
#define DFCS_MENUBULLET 0x0002
#define DFCS_MENUARROWRIGHT 0x0004
#define DFCS_SCROLLUP 0x0000
#define DFCS_SCROLLDOWN 0x0001
#define DFCS_SCROLLLEFT 0x0002
#define DFCS_SCROLLRIGHT 0x0003
#define DFCS_SCROLLCOMBOBOX 0x0005
#define DFCS_SCROLLSIZEGRIP 0x0008
#define DFCS_SCROLLSIZEGRIPRIGHT 0x0010
#define DFCS_BUTTONCHECK 0x0000
#define DFCS_BUTTONRADIOIMAGE 0x0001
#define DFCS_BUTTONRADIOMASK 0x0002
#define DFCS_BUTTONRADIO 0x0004
#define DFCS_BUTTON3STATE 0x0008
#define DFCS_BUTTONPUSH 0x0010
#define DFCS_INACTIVE 0x0100
#define DFCS_PUSHED 0x0200
#define DFCS_CHECKED 0x0400
#define DFCS_TRANSPARENT 0x0800
#define DFCS_HOT 0x1000
#define DFCS_ADJUSTRECT 0x2000
#define DFCS_FLAT 0x4000
#define DFCS_MONO 0x8000
#define BDR_RAISEDOUTER 0x0001
#define BDR_SUNKENOUTER 0x0002
#define BDR_RAISEDINNER 0x0004
#define BDR_SUNKENINNER 0x0008
#define EDGE_RAISED (BDR_RAISEDOUTER | BDR_RAISEDINNER)
#define EDGE_SUNKEN (BDR_SUNKENOUTER | BDR_SUNKENINNER)
#define EDGE_ETCHED (BDR_SUNKENOUTER | BDR_RAISEDINNER)
#define EDGE_BUMP (BDR_RAISEDOUTER | BDR_SUNKENINNER)
#define BF_LEFT 0x0001
#define BF_TOP 0x0002
#define BF_RIGHT 0x0004
#define BF_BOTTOM 0x0008
#define BF_TOPLEFT (BF_TOP | BF_LEFT)
#define BF_TOPRIGHT (BF_TOP | BF_RIGHT)
#define BF_BOTTOMLEFT (BF_BOTTOM | BF_LEFT)
#define BF_BOTTOMRIGHT (BF_BOTTOM | BF_RIGHT)
#define BF_RECT (BF_LEFT | BF_TOP | BF_RIGHT | BF_BOTTOM)
#define BF_DIAGONAL 0x0010
#define BF_MIDDLE 0x0800
#define BF_SOFT 0x1000
#define BF_ADJUST 0x2000
#define BF_FLAT 0x4000
#define BF_MONO 0x8000
#endif

/* Right-to-left device contexts (Windows 2000). */
#ifndef LAYOUT_RTL
#define LAYOUT_RTL 0x00000001
#define LAYOUT_BITMAPORIENTATIONPRESERVED 0x00000008
#endif

/* Application command keys (Windows 2000). */
#define WM_APPCOMMAND 0x0319
#define FAPPCOMMAND_MASK 0xF000
#define GET_APPCOMMAND_LPARAM(lParam) ((short)(HIWORD(lParam) & ~FAPPCOMMAND_MASK))
#define APPCOMMAND_BROWSER_BACKWARD 1
#define APPCOMMAND_BROWSER_FORWARD 2
#define APPCOMMAND_BROWSER_REFRESH 3
#define APPCOMMAND_BROWSER_STOP 4
#define APPCOMMAND_BROWSER_SEARCH 5
#define APPCOMMAND_BROWSER_FAVORITES 6
#define APPCOMMAND_BROWSER_HOME 7
#define APPCOMMAND_VOLUME_MUTE 8
#define APPCOMMAND_VOLUME_DOWN 9
#define APPCOMMAND_VOLUME_UP 10
#define APPCOMMAND_MEDIA_NEXTTRACK 11
#define APPCOMMAND_MEDIA_PREVIOUSTRACK 12
#define APPCOMMAND_MEDIA_STOP 13
#define APPCOMMAND_MEDIA_PLAY_PAUSE 14
#define APPCOMMAND_LAUNCH_MAIL 15
#define APPCOMMAND_LAUNCH_MEDIA_SELECT 16
#define APPCOMMAND_LAUNCH_APP1 17
#define APPCOMMAND_LAUNCH_APP2 18
#define APPCOMMAND_BASS_DOWN 19
#define APPCOMMAND_BASS_BOOST 20
#define APPCOMMAND_BASS_UP 21
#define APPCOMMAND_TREBLE_DOWN 22
#define APPCOMMAND_TREBLE_UP 23
#define APPCOMMAND_MICROPHONE_VOLUME_MUTE 24
#define APPCOMMAND_MICROPHONE_VOLUME_DOWN 25
#define APPCOMMAND_MICROPHONE_VOLUME_UP 26
#define APPCOMMAND_HELP 27
#define APPCOMMAND_FIND 28
#define APPCOMMAND_NEW 29
#define APPCOMMAND_OPEN 30
#define APPCOMMAND_CLOSE 31
#define APPCOMMAND_SAVE 32
#define APPCOMMAND_PRINT 33
#define APPCOMMAND_UNDO 34
#define APPCOMMAND_REDO 35
#define APPCOMMAND_COPY 36
#define APPCOMMAND_CUT 37
#define APPCOMMAND_PASTE 38
#define APPCOMMAND_REPLY_TO_MAIL 39
#define APPCOMMAND_FORWARD_MAIL 40
#define APPCOMMAND_SEND_MAIL 41
#define APPCOMMAND_SPELL_CHECK 42
#define APPCOMMAND_DICTATE_OR_COMMAND_CONTROL_TOGGLE 43
#define APPCOMMAND_MIC_ON_OFF_TOGGLE 44
#define APPCOMMAND_CORRECTION_LIST 45
#define APPCOMMAND_MEDIA_PLAY 46
#define APPCOMMAND_MEDIA_PAUSE 47
#define APPCOMMAND_MEDIA_RECORD 48
#define APPCOMMAND_MEDIA_FAST_FORWARD 49
#define APPCOMMAND_MEDIA_REWIND 50
#define APPCOMMAND_MEDIA_CHANNEL_UP 51
#define APPCOMMAND_MEDIA_CHANNEL_DOWN 52

/* Virtual keys and extended window styles of later systems. The system
   ignores the styles that it does not know. */
#ifndef VK_KANA
#define VK_KANA 0x15
#endif
#ifndef VK_HANGUL
#define VK_HANGUL 0x15
#endif
#ifndef VK_JUNJA
#define VK_JUNJA 0x17
#endif
#ifndef VK_FINAL
#define VK_FINAL 0x18
#endif
#ifndef VK_HANJA
#define VK_HANJA 0x19
#endif
#ifndef VK_KANJI
#define VK_KANJI 0x19
#endif
#ifndef VK_CONVERT
#define VK_CONVERT 0x1C
#endif
#ifndef VK_NONCONVERT
#define VK_NONCONVERT 0x1D
#endif
#ifndef VK_ACCEPT
#define VK_ACCEPT 0x1E
#endif
#ifndef VK_MODECHANGE
#define VK_MODECHANGE 0x1F
#endif
#ifndef VK_XBUTTON1
#define VK_XBUTTON1 0x05
#endif
#ifndef VK_XBUTTON2
#define VK_XBUTTON2 0x06
#endif
#ifndef VK_LWIN
#define VK_LWIN 0x5B
#endif
#ifndef VK_RWIN
#define VK_RWIN 0x5C
#endif
#ifndef VK_APPS
#define VK_APPS 0x5D
#endif
#ifndef VK_SLEEP
#define VK_SLEEP 0x5F
#endif
#ifndef VK_BROWSER_BACK
#define VK_BROWSER_BACK 0xA6
#endif
#ifndef VK_BROWSER_FORWARD
#define VK_BROWSER_FORWARD 0xA7
#endif
#ifndef VK_BROWSER_REFRESH
#define VK_BROWSER_REFRESH 0xA8
#endif
#ifndef VK_BROWSER_STOP
#define VK_BROWSER_STOP 0xA9
#endif
#ifndef VK_BROWSER_SEARCH
#define VK_BROWSER_SEARCH 0xAA
#endif
#ifndef VK_BROWSER_FAVORITES
#define VK_BROWSER_FAVORITES 0xAB
#endif
#ifndef VK_BROWSER_HOME
#define VK_BROWSER_HOME 0xAC
#endif
#ifndef VK_VOLUME_MUTE
#define VK_VOLUME_MUTE 0xAD
#endif
#ifndef VK_VOLUME_DOWN
#define VK_VOLUME_DOWN 0xAE
#endif
#ifndef VK_VOLUME_UP
#define VK_VOLUME_UP 0xAF
#endif
#ifndef VK_MEDIA_NEXT_TRACK
#define VK_MEDIA_NEXT_TRACK 0xB0
#endif
#ifndef VK_MEDIA_PREV_TRACK
#define VK_MEDIA_PREV_TRACK 0xB1
#endif
#ifndef VK_MEDIA_STOP
#define VK_MEDIA_STOP 0xB2
#endif
#ifndef VK_MEDIA_PLAY_PAUSE
#define VK_MEDIA_PLAY_PAUSE 0xB3
#endif
#ifndef VK_LAUNCH_MAIL
#define VK_LAUNCH_MAIL 0xB4
#endif
#ifndef VK_LAUNCH_MEDIA_SELECT
#define VK_LAUNCH_MEDIA_SELECT 0xB5
#endif
#ifndef VK_LAUNCH_APP1
#define VK_LAUNCH_APP1 0xB6
#endif
#ifndef VK_LAUNCH_APP2
#define VK_LAUNCH_APP2 0xB7
#endif
#ifndef VK_OEM_1
#define VK_OEM_1 0xBA
#endif
#ifndef VK_OEM_PLUS
#define VK_OEM_PLUS 0xBB
#endif
#ifndef VK_OEM_COMMA
#define VK_OEM_COMMA 0xBC
#endif
#ifndef VK_OEM_MINUS
#define VK_OEM_MINUS 0xBD
#endif
#ifndef VK_OEM_PERIOD
#define VK_OEM_PERIOD 0xBE
#endif
#ifndef VK_OEM_2
#define VK_OEM_2 0xBF
#endif
#ifndef VK_OEM_3
#define VK_OEM_3 0xC0
#endif
#ifndef VK_OEM_4
#define VK_OEM_4 0xDB
#endif
#ifndef VK_OEM_5
#define VK_OEM_5 0xDC
#endif
#ifndef VK_OEM_6
#define VK_OEM_6 0xDD
#endif
#ifndef VK_OEM_7
#define VK_OEM_7 0xDE
#endif
#ifndef VK_OEM_8
#define VK_OEM_8 0xDF
#endif
#ifndef VK_OEM_102
#define VK_OEM_102 0xE2
#endif
#ifndef VK_PACKET
#define VK_PACKET 0xE7
#endif
#ifndef WS_EX_MDICHILD
#define WS_EX_MDICHILD 0x00000040L
#endif
#ifndef WS_EX_TOOLWINDOW
#define WS_EX_TOOLWINDOW 0x00000080L
#endif
#ifndef WS_EX_WINDOWEDGE
#define WS_EX_WINDOWEDGE 0x00000100L
#endif
#ifndef WS_EX_CLIENTEDGE
#define WS_EX_CLIENTEDGE 0x00000200L
#endif
#ifndef WS_EX_CONTEXTHELP
#define WS_EX_CONTEXTHELP 0x00000400L
#endif
#ifndef WS_EX_RIGHT
#define WS_EX_RIGHT 0x00001000L
#endif
#ifndef WS_EX_LEFT
#define WS_EX_LEFT 0x00000000L
#endif
#ifndef WS_EX_RTLREADING
#define WS_EX_RTLREADING 0x00002000L
#endif
#ifndef WS_EX_LTRREADING
#define WS_EX_LTRREADING 0x00000000L
#endif
#ifndef WS_EX_LEFTSCROLLBAR
#define WS_EX_LEFTSCROLLBAR 0x00004000L
#endif
#ifndef WS_EX_RIGHTSCROLLBAR
#define WS_EX_RIGHTSCROLLBAR 0x00000000L
#endif
#ifndef WS_EX_CONTROLPARENT
#define WS_EX_CONTROLPARENT 0x00010000L
#endif
#ifndef WS_EX_STATICEDGE
#define WS_EX_STATICEDGE 0x00020000L
#endif
#ifndef WS_EX_APPWINDOW
#define WS_EX_APPWINDOW 0x00040000L
#endif
#ifndef WS_EX_LAYERED
#define WS_EX_LAYERED 0x00080000L
#endif
#ifndef WS_EX_NOINHERITLAYOUT
#define WS_EX_NOINHERITLAYOUT 0x00100000L
#endif
#ifndef WS_EX_LAYOUTRTL
#define WS_EX_LAYOUTRTL 0x00400000L
#endif
#ifndef WS_EX_COMPOSITED
#define WS_EX_COMPOSITED 0x02000000L
#endif
#ifndef WS_EX_NOACTIVATE
#define WS_EX_NOACTIVATE 0x08000000L
#endif

#define FAPPCOMMAND_MOUSE 0x8000
#define FAPPCOMMAND_KEY 0
#define FAPPCOMMAND_OEM 0x1000
#define GET_DEVICE_LPARAM(lParam) ((WORD)(HIWORD(lParam) & FAPPCOMMAND_MASK))
#define GET_KEYSTATE_LPARAM(lParam) (LOWORD(lParam))
#ifndef MK_XBUTTON1
#define MK_XBUTTON1 0x0020
#define MK_XBUTTON2 0x0040
#endif
#define BF_DIAGONAL_ENDTOPRIGHT (BF_DIAGONAL | BF_TOP | BF_RIGHT)
#define BF_DIAGONAL_ENDTOPLEFT (BF_DIAGONAL | BF_TOP | BF_LEFT)
#define BF_DIAGONAL_ENDBOTTOMLEFT (BF_DIAGONAL | BF_BOTTOM | BF_LEFT)
#define BF_DIAGONAL_ENDBOTTOMRIGHT (BF_DIAGONAL | BF_BOTTOM | BF_RIGHT)
#ifndef SPI_GETWORKAREA
#define SPI_SETWORKAREA 47
#define SPI_GETWORKAREA 48
#endif
#ifndef SPI_GETHIGHCONTRAST
#define SPI_GETHIGHCONTRAST 66
#define SPI_SETHIGHCONTRAST 67
#endif
#ifndef SPI_GETGRADIENTCAPTIONS
#define SPI_GETGRADIENTCAPTIONS 0x1008
#endif
typedef struct tagHIGHCONTRASTA {
    UINT cbSize;
    DWORD dwFlags;
    LPSTR lpszDefaultScheme;
} HIGHCONTRASTA, *LPHIGHCONTRASTA;
typedef struct tagHIGHCONTRASTW {
    UINT cbSize;
    DWORD dwFlags;
    LPWSTR lpszDefaultScheme;
} HIGHCONTRASTW, *LPHIGHCONTRASTW;
#ifdef UNICODE
typedef HIGHCONTRASTW HIGHCONTRAST, *LPHIGHCONTRAST;
#else
typedef HIGHCONTRASTA HIGHCONTRAST, *LPHIGHCONTRAST;
#endif
#define HCF_HIGHCONTRASTON 0x00000001
#define HCF_AVAILABLE 0x00000002
#ifndef VK_OEM_NEC_EQUAL
#define VK_OEM_NEC_EQUAL 0x92
#endif
#ifndef VK_OEM_FJ_JISHO
#define VK_OEM_FJ_JISHO 0x92
#endif
#ifndef VK_OEM_FJ_MASSHOU
#define VK_OEM_FJ_MASSHOU 0x93
#endif
#ifndef VK_OEM_FJ_TOUROKU
#define VK_OEM_FJ_TOUROKU 0x94
#endif
#ifndef VK_OEM_FJ_LOYA
#define VK_OEM_FJ_LOYA 0x95
#endif
#ifndef VK_OEM_FJ_ROYA
#define VK_OEM_FJ_ROYA 0x96
#endif
#ifndef VK_ABNT_C1
#define VK_ABNT_C1 0xC1
#endif
#ifndef VK_ABNT_C2
#define VK_ABNT_C2 0xC2
#endif
#ifndef VK_OEM_AX
#define VK_OEM_AX 0xE1
#endif
#ifndef VK_ICO_HELP
#define VK_ICO_HELP 0xE3
#endif
#ifndef VK_ICO_00
#define VK_ICO_00 0xE4
#endif
#ifndef VK_ICO_CLEAR
#define VK_ICO_CLEAR 0xE6
#endif
#ifndef VK_OEM_RESET
#define VK_OEM_RESET 0xE9
#endif
#ifndef VK_OEM_JUMP
#define VK_OEM_JUMP 0xEA
#endif
#ifndef VK_OEM_PA1
#define VK_OEM_PA1 0xEB
#endif
#ifndef VK_OEM_PA2
#define VK_OEM_PA2 0xEC
#endif
#ifndef VK_OEM_PA3
#define VK_OEM_PA3 0xED
#endif
#ifndef VK_OEM_WSCTRL
#define VK_OEM_WSCTRL 0xEE
#endif
#ifndef VK_OEM_CUSEL
#define VK_OEM_CUSEL 0xEF
#endif
#ifndef VK_OEM_ATTN
#define VK_OEM_ATTN 0xF0
#endif
#ifndef VK_OEM_FINISH
#define VK_OEM_FINISH 0xF1
#endif
#ifndef VK_OEM_COPY
#define VK_OEM_COPY 0xF2
#endif
#ifndef VK_OEM_AUTO
#define VK_OEM_AUTO 0xF3
#endif
#ifndef VK_OEM_ENLW
#define VK_OEM_ENLW 0xF4
#endif
#ifndef VK_OEM_BACKTAB
#define VK_OEM_BACKTAB 0xF5
#endif

/* Synthesized input (Windows NT 4.0 SP3). */
typedef struct tagMOUSEINPUT {
    LONG dx;
    LONG dy;
    DWORD mouseData;
    DWORD dwFlags;
    DWORD time;
    ULONG_PTR dwExtraInfo;
} MOUSEINPUT, *PMOUSEINPUT, *LPMOUSEINPUT;
typedef struct tagKEYBDINPUT {
    WORD wVk;
    WORD wScan;
    DWORD dwFlags;
    DWORD time;
    ULONG_PTR dwExtraInfo;
} KEYBDINPUT, *PKEYBDINPUT, *LPKEYBDINPUT;
typedef struct tagHARDWAREINPUT {
    DWORD uMsg;
    WORD wParamL;
    WORD wParamH;
} HARDWAREINPUT, *PHARDWAREINPUT, *LPHARDWAREINPUT;
typedef struct tagINPUT {
    DWORD type;
    union {
        MOUSEINPUT mi;
        KEYBDINPUT ki;
        HARDWAREINPUT hi;
    };
} INPUT, *PINPUT, *LPINPUT;
#define INPUT_MOUSE 0
#define INPUT_KEYBOARD 1
#define INPUT_HARDWARE 2
#ifndef KEYEVENTF_UNICODE
#define KEYEVENTF_UNICODE 0x0004
#define KEYEVENTF_SCANCODE 0x0008
#endif
#ifdef UNICODE
#define MapVirtualKeyEx MapVirtualKeyExW
#else
#define MapVirtualKeyEx MapVirtualKeyExA
#endif
#ifndef KLF_NOTELLSHELL
#define KLF_NOTELLSHELL 0x00000080
#endif

/* Window information, regions, and more messages and styles of later
   systems. */
typedef struct tagWINDOWINFO {
    DWORD cbSize;
    RECT rcWindow;
    RECT rcClient;
    DWORD dwStyle;
    DWORD dwExStyle;
    DWORD dwWindowStatus;
    UINT cxWindowBorders;
    UINT cyWindowBorders;
    ATOM atomWindowType;
    WORD wCreatorVersion;
} WINDOWINFO, *PWINDOWINFO, *LPWINDOWINFO;
#ifndef WS_ACTIVECAPTION
#define WS_ACTIVECAPTION 0x0001
#endif
#ifndef WMSZ_LEFT
#define WMSZ_LEFT 1
#define WMSZ_RIGHT 2
#define WMSZ_TOP 3
#define WMSZ_TOPLEFT 4
#define WMSZ_TOPRIGHT 5
#define WMSZ_BOTTOM 6
#define WMSZ_BOTTOMLEFT 7
#define WMSZ_BOTTOMRIGHT 8
#endif
#ifndef WM_CHANGEUISTATE
#define WM_CHANGEUISTATE 0x0127
#define WM_UPDATEUISTATE 0x0128
#define WM_QUERYUISTATE 0x0129
#define UIS_SET 1
#define UIS_CLEAR 2
#define UIS_INITIALIZE 3
#define UISF_HIDEFOCUS 0x1
#define UISF_HIDEACCEL 0x2
#endif
#ifndef DS_3DLOOK
#define DS_3DLOOK 0x0004L
#endif
#ifndef CS_DROPSHADOW
#define CS_DROPSHADOW 0x00020000
#endif

/* Numbers of later systems: messages, flags and control messages. */
#ifndef WM_NOTIFY
#define WM_NOTIFY 0x4E
#endif
#ifndef WM_TCARD
#define WM_TCARD 0x52
#endif
#ifndef WM_HELP
#define WM_HELP 0x53
#endif
#ifndef WM_USERCHANGED
#define WM_USERCHANGED 0x54
#endif
#ifndef WM_NOTIFYFORMAT
#define WM_NOTIFYFORMAT 0x55
#endif
#ifndef WM_CONTEXTMENU
#define WM_CONTEXTMENU 0x7B
#endif
#ifndef WM_NCXBUTTONDOWN
#define WM_NCXBUTTONDOWN 0xAB
#endif
#ifndef WM_NCXBUTTONUP
#define WM_NCXBUTTONUP 0xAC
#endif
#ifndef WM_NCXBUTTONDBLCLK
#define WM_NCXBUTTONDBLCLK 0xAD
#endif
#ifndef WM_MENURBUTTONUP
#define WM_MENURBUTTONUP 0x122
#endif
#ifndef WM_MENUDRAG
#define WM_MENUDRAG 0x123
#endif
#ifndef WM_MENUGETOBJECT
#define WM_MENUGETOBJECT 0x124
#endif
#ifndef WM_UNINITMENUPOPUP
#define WM_UNINITMENUPOPUP 0x125
#endif
#ifndef WM_MENUCOMMAND
#define WM_MENUCOMMAND 0x126
#endif
#ifndef WM_XBUTTONDOWN
#define WM_XBUTTONDOWN 0x20B
#endif
#ifndef WM_XBUTTONUP
#define WM_XBUTTONUP 0x20C
#endif
#ifndef WM_XBUTTONDBLCLK
#define WM_XBUTTONDBLCLK 0x20D
#endif
#ifndef WM_NEXTMENU
#define WM_NEXTMENU 0x213
#endif
#ifndef WM_SIZING
#define WM_SIZING 0x214
#endif
#ifndef WM_MOVING
#define WM_MOVING 0x216
#endif
#ifndef WM_ENTERSIZEMOVE
#define WM_ENTERSIZEMOVE 0x231
#endif
#ifndef WM_EXITSIZEMOVE
#define WM_EXITSIZEMOVE 0x232
#endif
#ifndef WM_NCMOUSEHOVER
#define WM_NCMOUSEHOVER 0x2A0
#endif
#ifndef WM_MOUSEHOVER
#define WM_MOUSEHOVER 0x2A1
#endif
#ifndef WM_NCMOUSELEAVE
#define WM_NCMOUSELEAVE 0x2A2
#endif
#ifndef WM_MOUSELEAVE
#define WM_MOUSELEAVE 0x2A3
#endif
#ifndef WM_PRINT
#define WM_PRINT 0x317
#endif
#ifndef WM_PRINTCLIENT
#define WM_PRINTCLIENT 0x318
#endif
#ifndef WM_HANDHELDFIRST
#define WM_HANDHELDFIRST 0x358
#endif
#ifndef WM_HANDHELDLAST
#define WM_HANDHELDLAST 0x35F
#endif
#ifndef WM_AFXFIRST
#define WM_AFXFIRST 0x360
#endif
#ifndef WM_AFXLAST
#define WM_AFXLAST 0x37F
#endif
#ifndef XBUTTON1
#define XBUTTON1 0x1
#endif
#ifndef XBUTTON2
#define XBUTTON2 0x2
#endif
#ifndef TME_HOVER
#define TME_HOVER 0x1
#endif
#ifndef TME_LEAVE
#define TME_LEAVE 0x2
#endif
#ifndef TME_NONCLIENT
#define TME_NONCLIENT 0x10
#endif
#ifndef TME_QUERY
#define TME_QUERY 0x40000000
#endif
#ifndef TME_CANCEL
#define TME_CANCEL 0x80000000
#endif
#ifndef FLASHW_STOP
#define FLASHW_STOP 0x0
#endif
#ifndef FLASHW_CAPTION
#define FLASHW_CAPTION 0x1
#endif
#ifndef FLASHW_TRAY
#define FLASHW_TRAY 0x2
#endif
#ifndef FLASHW_ALL
#define FLASHW_ALL 0x3
#endif
#ifndef FLASHW_TIMER
#define FLASHW_TIMER 0x4
#endif
#ifndef FLASHW_TIMERNOFG
#define FLASHW_TIMERNOFG 0xC
#endif
#ifndef GUI_INMOVESIZE
#define GUI_INMOVESIZE 0x2
#endif
#ifndef MIIM_STATE
#define MIIM_STATE 0x1
#endif
#ifndef MIIM_ID
#define MIIM_ID 0x2
#endif
#ifndef MIIM_SUBMENU
#define MIIM_SUBMENU 0x4
#endif
#ifndef MIIM_CHECKMARKS
#define MIIM_CHECKMARKS 0x8
#endif
#ifndef MIIM_TYPE
#define MIIM_TYPE 0x10
#endif
#ifndef MIIM_DATA
#define MIIM_DATA 0x20
#endif
#ifndef AW_HIDE
#define AW_HIDE 0x10000
#endif
#ifndef AW_BLEND
#define AW_BLEND 0x80000
#endif
#ifndef CB_GETTOPINDEX
#define CB_GETTOPINDEX 0x15B
#endif
#ifndef CB_SETTOPINDEX
#define CB_SETTOPINDEX 0x15C
#endif
#ifndef CB_GETHORIZONTALEXTENT
#define CB_GETHORIZONTALEXTENT 0x15D
#endif
#ifndef CB_SETHORIZONTALEXTENT
#define CB_SETHORIZONTALEXTENT 0x15E
#endif
#ifndef CB_GETDROPPEDWIDTH
#define CB_GETDROPPEDWIDTH 0x15F
#endif
#ifndef CB_SETDROPPEDWIDTH
#define CB_SETDROPPEDWIDTH 0x160
#endif
#ifndef CB_INITSTORAGE
#define CB_INITSTORAGE 0x161
#endif
#ifndef LB_INITSTORAGE
#define LB_INITSTORAGE 0x1A8
#endif
#ifndef LB_ITEMFROMPOINT
#define LB_ITEMFROMPOINT 0x1A9
#endif
#ifndef EM_SETMARGINS
#define EM_SETMARGINS 0xD3
#endif
#ifndef EM_GETMARGINS
#define EM_GETMARGINS 0xD4
#endif
#ifndef EM_GETLIMITTEXT
#define EM_GETLIMITTEXT 0xD5
#endif
#ifndef EM_POSFROMCHAR
#define EM_POSFROMCHAR 0xD6
#endif
#ifndef EM_CHARFROMPOS
#define EM_CHARFROMPOS 0xD7
#endif
#ifndef EM_SETIMESTATUS
#define EM_SETIMESTATUS 0xD8
#endif
#ifndef EM_GETIMESTATUS
#define EM_GETIMESTATUS 0xD9
#endif
#ifndef SBM_SETSCROLLINFO
#define SBM_SETSCROLLINFO 0xE9
#endif
#ifndef SBM_GETSCROLLINFO
#define SBM_GETSCROLLINFO 0xEA
#endif
#ifndef ES_SYSTEM_REQUIRED
#define ES_SYSTEM_REQUIRED 0x1
#endif
#ifndef ES_DISPLAY_REQUIRED
#define ES_DISPLAY_REQUIRED 0x2
#endif
#ifndef ES_CONTINUOUS
#define ES_CONTINUOUS 0x80000000
#endif
#ifndef IMAGE_BITMAP
#define IMAGE_BITMAP 0x0
#endif
#ifndef IMAGE_ICON
#define IMAGE_ICON 0x1
#endif
#ifndef IMAGE_CURSOR
#define IMAGE_CURSOR 0x2
#endif
#ifndef LR_DEFAULTCOLOR
#define LR_DEFAULTCOLOR 0x0
#endif
#ifndef LR_LOADFROMFILE
#define LR_LOADFROMFILE 0x10
#endif
#ifndef LR_DEFAULTSIZE
#define LR_DEFAULTSIZE 0x40
#endif
#ifndef LR_SHARED
#define LR_SHARED 0x8000
#endif
#ifndef ISMEX_NOSEND
#define ISMEX_NOSEND 0x0
#endif
#ifndef ISMEX_SEND
#define ISMEX_SEND 0x1
#endif
#ifndef ISMEX_NOTIFY
#define ISMEX_NOTIFY 0x2
#endif
#ifndef ISMEX_CALLBACK
#define ISMEX_CALLBACK 0x4
#endif
#ifndef ISMEX_REPLIED
#define ISMEX_REPLIED 0x8
#endif
#ifndef LOAD_LIBRARY_SEARCH_SYSTEM32
#define LOAD_LIBRARY_SEARCH_SYSTEM32 0x800
#endif
#ifndef MWMO_WAITALL
#define MWMO_WAITALL 0x1
#endif
#ifndef MWMO_ALERTABLE
#define MWMO_ALERTABLE 0x2
#endif
#ifndef MWMO_INPUTAVAILABLE
#define MWMO_INPUTAVAILABLE 0x4
#endif
#ifndef PBT_APMSUSPEND
#define PBT_APMSUSPEND 0x4
#endif
#ifndef PBT_APMRESUMECRITICAL
#define PBT_APMRESUMECRITICAL 0x6
#endif
#ifndef PBT_APMRESUMESUSPEND
#define PBT_APMRESUMESUSPEND 0x7
#endif
#ifndef PBT_APMRESUMEAUTOMATIC
#define PBT_APMRESUMEAUTOMATIC 0x12
#endif
#ifndef POWER_PLATFORM_ROLE_V2
#define POWER_PLATFORM_ROLE_V2 0x2
#endif
#ifndef QS_ALLPOSTMESSAGE
#define QS_ALLPOSTMESSAGE 0x100
#endif
#ifndef SM_CXSMICON
#define SM_CXSMICON 0x31
#endif
#ifndef SM_CYSMICON
#define SM_CYSMICON 0x32
#endif
#ifndef SPI_GETSNAPTODEFBUTTON
#define SPI_GETSNAPTODEFBUTTON 0x5F
#endif
#ifndef SPI_GETFOREGROUNDFLASHCOUNT
#define SPI_GETFOREGROUNDFLASHCOUNT 0x2004
#endif
#ifndef SYSRGN
#define SYSRGN 0x4
#endif
#ifndef TPM_TOPALIGN
#define TPM_TOPALIGN 0x0
#endif
#ifndef TPM_NONOTIFY
#define TPM_NONOTIFY 0x80
#endif
#ifndef TPM_RETURNCMD
#define TPM_RETURNCMD 0x100
#endif
#ifndef TPM_VCENTERALIGN
#define TPM_VCENTERALIGN 0x10
#define TPM_BOTTOMALIGN 0x20
#define TPM_HORIZONTAL 0x0
#define TPM_VERTICAL 0x40
#endif
/* Notifications of buttons with BS_NOTIFY (Windows NT 3.51 and later). */
#ifndef BN_SETFOCUS
#define BN_PUSHED BN_HILITE
#define BN_UNPUSHED BN_UNHILITE
#define BN_DBLCLK BN_DOUBLECLICKED
#define BN_SETFOCUS 6
#define BN_KILLFOCUS 7
#endif
#ifndef MB_HELP
#define MB_HELP 0x4000L
#endif
/* The data of WM_HELP. */
#ifndef HELPINFO_WINDOW
#define HELPINFO_WINDOW 0x0001
#define HELPINFO_MENUITEM 0x0002
typedef struct tagHELPINFO {
    UINT cbSize;
    int iContextType;
    int iCtrlId;
    HANDLE hItemHandle;
    DWORD_PTR dwContextId;
    POINT MousePos;
} HELPINFO, *LPHELPINFO;
#endif
#ifndef IDC_HAND
#define IDC_HAND MAKEINTRESOURCE(32649)
#define IDC_HELP MAKEINTRESOURCE(32651)
#endif
#define GET_XBUTTON_WPARAM(wParam) (HIWORD(wParam))
#define TOUCH_COORD_TO_PIXEL(value) ((value) / 100)

typedef struct tagTRACKMOUSEEVENT {
    DWORD cbSize;
    DWORD dwFlags;
    HWND hwndTrack;
    DWORD dwHoverTime;
} TRACKMOUSEEVENT, *LPTRACKMOUSEEVENT;
typedef struct {
    UINT cbSize;
    HWND hwnd;
    DWORD dwFlags;
    UINT uCount;
    DWORD dwTimeout;
} FLASHWINFO, *PFLASHWINFO;
typedef struct tagGUITHREADINFO {
    DWORD cbSize;
    DWORD flags;
    HWND hwndActive;
    HWND hwndFocus;
    HWND hwndCapture;
    HWND hwndMenuOwner;
    HWND hwndMoveSize;
    HWND hwndCaret;
    RECT rcCaret;
} GUITHREADINFO, *PGUITHREADINFO, *LPGUITHREADINFO;
/* The form of Windows NT 3.51 and Windows 95, which later systems accept. */
typedef struct tagMENUITEMINFOA {
    UINT cbSize;
    UINT fMask;
    UINT fType;
    UINT fState;
    UINT wID;
    HMENU hSubMenu;
    HBITMAP hbmpChecked;
    HBITMAP hbmpUnchecked;
    DWORD dwItemData;
    LPSTR dwTypeData;
    UINT cch;
} MENUITEMINFOA, *LPMENUITEMINFOA;
typedef struct tagMENUITEMINFOW {
    UINT cbSize;
    UINT fMask;
    UINT fType;
    UINT fState;
    UINT wID;
    HMENU hSubMenu;
    HBITMAP hbmpChecked;
    HBITMAP hbmpUnchecked;
    DWORD dwItemData;
    LPWSTR dwTypeData;
    UINT cch;
} MENUITEMINFOW, *LPMENUITEMINFOW;
typedef const MENUITEMINFOA *LPCMENUITEMINFOA;
typedef const MENUITEMINFOW *LPCMENUITEMINFOW;
#ifdef UNICODE
typedef MENUITEMINFOW MENUITEMINFO, *LPMENUITEMINFO;
typedef LPCMENUITEMINFOW LPCMENUITEMINFO;
#define SetMenuItemInfo SetMenuItemInfoW
#define GetMenuItemInfo GetMenuItemInfoW
#define LoadImage LoadImageW
#else
typedef MENUITEMINFOA MENUITEMINFO, *LPMENUITEMINFO;
typedef LPCMENUITEMINFOA LPCMENUITEMINFO;
#define SetMenuItemInfo SetMenuItemInfoA
#define GetMenuItemInfo GetMenuItemInfoA
#define LoadImage LoadImageA
#endif
typedef struct tagGESTURENOTIFYSTRUCT {
    UINT cbSize;
    DWORD dwFlags;
    HWND hwndTarget;
    POINTS ptsLocation;
    DWORD dwInstanceID;
} GESTURENOTIFYSTRUCT, *PGESTURENOTIFYSTRUCT;
typedef enum tagAR_STATE {
    AR_ENABLED = 0x0,
    AR_DISABLED = 0x1,
    AR_SUPPRESSED = 0x2,
    AR_REMOTESESSION = 0x4,
    AR_MULTIMON = 0x8,
    AR_NOSENSOR = 0x10,
    AR_NOT_SUPPORTED = 0x20,
    AR_DOCKED = 0x40,
    AR_LAPTOP = 0x80
} AR_STATE, *PAR_STATE;
typedef DWORD EXECUTION_STATE;

#ifdef __cplusplus
extern "C" {
#endif
DWORD WINAPI MsgWaitForMultipleObjectsEx(DWORD count, const HANDLE *handles, DWORD milliseconds, DWORD wake,
                                         DWORD flags);
#ifdef __cplusplus
}
/* Functions, not macros: sources call them with the scope operator. */
inline BOOL WINAPI AnimateWindow(HWND, DWORD, DWORD) {
    SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
    return FALSE;
}
#endif

#ifdef OFN_READONLY
#include <nt31_winapi_commdlg.h>
#endif

/* Names of Windows 95 and later for metrics, buttons, message boxes, menus
   and the icon title settings. */
#ifndef SM_CXEDGE
#define SM_CXEDGE 45
#define SM_CYEDGE 46
#define SM_CXFIXEDFRAME SM_CXDLGFRAME
#define SM_CYFIXEDFRAME SM_CYDLGFRAME
#endif
#ifndef BST_FOCUS
#define BST_PUSHED 4
#define BST_FOCUS 8
#endif
#ifndef MB_TOPMOST
#define MB_TOPMOST 0x00040000L
#endif
#ifndef MB_DEFBUTTON4
#define MB_DEFBUTTON4 0x00000300L
#endif
#ifndef MNC_CLOSE
#define MNC_IGNORE 0
#define MNC_CLOSE 1
#define MNC_EXECUTE 2
#define MNC_SELECT 3
#endif
#ifndef SPI_GETICONMETRICS
#define SPI_GETICONMETRICS 45
#define SPI_SETICONMETRICS 46
typedef struct tagICONMETRICSA {
    UINT cbSize;
    int iHorzSpacing;
    int iVertSpacing;
    int iTitleWrap;
    LOGFONTA lfFont;
} ICONMETRICSA, *PICONMETRICSA, *LPICONMETRICSA;
typedef struct tagICONMETRICSW {
    UINT cbSize;
    int iHorzSpacing;
    int iVertSpacing;
    int iTitleWrap;
    LOGFONTW lfFont;
} ICONMETRICSW, *PICONMETRICSW, *LPICONMETRICSW;
#ifdef UNICODE
typedef ICONMETRICSW ICONMETRICS, *PICONMETRICS, *LPICONMETRICS;
#else
typedef ICONMETRICSA ICONMETRICS, *PICONMETRICS, *LPICONMETRICS;
#endif
#endif
#ifndef LWA_ALPHA
#define LWA_COLORKEY 0x00000001
#define LWA_ALPHA 0x00000002
#endif

/* The character set of a font and its code page. */
#ifndef TCI_SRCCHARSET
#define TCI_SRCCHARSET 1
#define TCI_SRCCODEPAGE 2
#define TCI_SRCFONTSIG 3
typedef struct tagCHARSETINFO {
    UINT ciCharset;
    UINT ciACP;
    FONTSIGNATURE fs;
} CHARSETINFO, *PCHARSETINFO, *LPCHARSETINFO;
#endif
#ifdef __cplusplus
extern "C" {
#endif
int WINAPI nt31_get_text_charset(HDC dc);
BOOL WINAPI nt31_translate_charset_info(DWORD *source, LPCHARSETINFO information, DWORD flags);
HICON WINAPI nt31_create_icon_from_resource_ex(PBYTE bits, DWORD size, BOOL icon, DWORD version, int width,
                                               int height, UINT flags);
#ifdef __cplusplus
}
#endif
#ifndef LoadCursorFromFile
#ifdef UNICODE
#define LoadCursorFromFile LoadCursorFromFileW
#else
#define LoadCursorFromFile LoadCursorFromFileA
#endif
#endif

/* Raw input (Windows XP): Windows NT 3.x has none; the functions fail
   (api/user.txt). */
#ifndef RIM_TYPEMOUSE
DECLARE_HANDLE(HRAWINPUT);
#define WM_INPUT_DEVICE_CHANGE 0x00FE
#define WM_INPUT 0x00FF
#define QS_RAWINPUT 0x0400
#define RIM_INPUT 0
#define RIM_INPUTSINK 1
#define GET_RAWINPUT_CODE_WPARAM(wParam) ((wParam)&0xff)
#define RIM_TYPEMOUSE 0
#define RIM_TYPEKEYBOARD 1
#define RIM_TYPEHID 2
typedef struct tagRAWINPUTHEADER {
    DWORD dwType;
    DWORD dwSize;
    HANDLE hDevice;
    WPARAM wParam;
} RAWINPUTHEADER, *PRAWINPUTHEADER, *LPRAWINPUTHEADER;
typedef struct tagRAWMOUSE {
    USHORT usFlags;
    union {
        ULONG ulButtons;
        struct {
            USHORT usButtonFlags;
            USHORT usButtonData;
        };
    };
    ULONG ulRawButtons;
    LONG lLastX;
    LONG lLastY;
    ULONG ulExtraInformation;
} RAWMOUSE, *PRAWMOUSE, *LPRAWMOUSE;
#define RI_MOUSE_LEFT_BUTTON_DOWN 0x0001
#define RI_MOUSE_LEFT_BUTTON_UP 0x0002
#define RI_MOUSE_RIGHT_BUTTON_DOWN 0x0004
#define RI_MOUSE_RIGHT_BUTTON_UP 0x0008
#define RI_MOUSE_MIDDLE_BUTTON_DOWN 0x0010
#define RI_MOUSE_MIDDLE_BUTTON_UP 0x0020
#define RI_MOUSE_BUTTON_1_DOWN RI_MOUSE_LEFT_BUTTON_DOWN
#define RI_MOUSE_BUTTON_1_UP RI_MOUSE_LEFT_BUTTON_UP
#define RI_MOUSE_BUTTON_2_DOWN RI_MOUSE_RIGHT_BUTTON_DOWN
#define RI_MOUSE_BUTTON_2_UP RI_MOUSE_RIGHT_BUTTON_UP
#define RI_MOUSE_BUTTON_3_DOWN RI_MOUSE_MIDDLE_BUTTON_DOWN
#define RI_MOUSE_BUTTON_3_UP RI_MOUSE_MIDDLE_BUTTON_UP
#define RI_MOUSE_BUTTON_4_DOWN 0x0040
#define RI_MOUSE_BUTTON_4_UP 0x0080
#define RI_MOUSE_BUTTON_5_DOWN 0x0100
#define RI_MOUSE_BUTTON_5_UP 0x0200
#define RI_MOUSE_WHEEL 0x0400
#define RI_MOUSE_HWHEEL 0x0800
#define MOUSE_MOVE_RELATIVE 0
#define MOUSE_MOVE_ABSOLUTE 1
#define MOUSE_VIRTUAL_DESKTOP 0x02
#define MOUSE_ATTRIBUTES_CHANGED 0x04
#define MOUSE_MOVE_NOCOALESCE 0x08
typedef struct tagRAWKEYBOARD {
    USHORT MakeCode;
    USHORT Flags;
    USHORT Reserved;
    USHORT VKey;
    UINT Message;
    ULONG ExtraInformation;
} RAWKEYBOARD, *PRAWKEYBOARD, *LPRAWKEYBOARD;
#define KEYBOARD_OVERRUN_MAKE_CODE 0xFF
#define RI_KEY_MAKE 0
#define RI_KEY_BREAK 1
#define RI_KEY_E0 2
#define RI_KEY_E1 4
typedef struct tagRAWHID {
    DWORD dwSizeHid;
    DWORD dwCount;
    BYTE bRawData[1];
} RAWHID, *PRAWHID, *LPRAWHID;
typedef struct tagRAWINPUT {
    RAWINPUTHEADER header;
    union {
        RAWMOUSE mouse;
        RAWKEYBOARD keyboard;
        RAWHID hid;
    } data;
} RAWINPUT, *PRAWINPUT, *LPRAWINPUT;
#define RAWINPUT_ALIGN(x) (((x) + sizeof(DWORD) - 1) & ~(sizeof(DWORD) - 1))
#define NEXTRAWINPUTBLOCK(ptr) ((PRAWINPUT)RAWINPUT_ALIGN((ULONG_PTR)((PBYTE)(ptr) + (ptr)->header.dwSize)))
#define RID_INPUT 0x10000003
#define RID_HEADER 0x10000005
#define RIDI_PREPARSEDDATA 0x20000005
#define RIDI_DEVICENAME 0x20000007
#define RIDI_DEVICEINFO 0x2000000b
typedef struct tagRID_DEVICE_INFO_MOUSE {
    DWORD dwId;
    DWORD dwNumberOfButtons;
    DWORD dwSampleRate;
    BOOL fHasHorizontalWheel;
} RID_DEVICE_INFO_MOUSE, *PRID_DEVICE_INFO_MOUSE;
typedef struct tagRID_DEVICE_INFO_KEYBOARD {
    DWORD dwType;
    DWORD dwSubType;
    DWORD dwKeyboardMode;
    DWORD dwNumberOfFunctionKeys;
    DWORD dwNumberOfIndicators;
    DWORD dwNumberOfKeysTotal;
} RID_DEVICE_INFO_KEYBOARD, *PRID_DEVICE_INFO_KEYBOARD;
typedef struct tagRID_DEVICE_INFO_HID {
    DWORD dwVendorId;
    DWORD dwProductId;
    DWORD dwVersionNumber;
    USHORT usUsagePage;
    USHORT usUsage;
} RID_DEVICE_INFO_HID, *PRID_DEVICE_INFO_HID;
typedef struct tagRID_DEVICE_INFO {
    DWORD cbSize;
    DWORD dwType;
    union {
        RID_DEVICE_INFO_MOUSE mouse;
        RID_DEVICE_INFO_KEYBOARD keyboard;
        RID_DEVICE_INFO_HID hid;
    };
} RID_DEVICE_INFO, *PRID_DEVICE_INFO, *LPRID_DEVICE_INFO;
#define RIDEV_REMOVE 0x00000001
#define RIDEV_EXCLUDE 0x00000010
#define RIDEV_PAGEONLY 0x00000020
#define RIDEV_NOLEGACY 0x00000030
#define RIDEV_INPUTSINK 0x00000100
#define RIDEV_CAPTUREMOUSE 0x00000200
#define RIDEV_NOHOTKEYS 0x00000200
#define RIDEV_APPKEYS 0x00000400
#define RIDEV_EXINPUTSINK 0x00001000
#define RIDEV_DEVNOTIFY 0x00002000
typedef struct tagRAWINPUTDEVICE {
    USHORT usUsagePage;
    USHORT usUsage;
    DWORD dwFlags;
    HWND hwndTarget;
} RAWINPUTDEVICE, *PRAWINPUTDEVICE, *LPRAWINPUTDEVICE;
typedef const RAWINPUTDEVICE *PCRAWINPUTDEVICE;
typedef struct tagRAWINPUTDEVICELIST {
    HANDLE hDevice;
    DWORD dwType;
} RAWINPUTDEVICELIST, *PRAWINPUTDEVICELIST;
#endif

/* Low-level hooks (Windows NT 4.0 SP3): Windows NT 3.x does not call them;
   SetWindowsHookEx fails for these kinds. */
#ifndef WH_KEYBOARD_LL
#define WH_KEYBOARD_LL 13
#define WH_MOUSE_LL 14
#define LLKHF_EXTENDED 0x00000001
#define LLKHF_INJECTED 0x00000010
#define LLKHF_ALTDOWN 0x00000020
#define LLKHF_UP 0x00000080
#define LLMHF_INJECTED 0x00000001
typedef struct tagKBDLLHOOKSTRUCT {
    DWORD vkCode;
    DWORD scanCode;
    DWORD flags;
    DWORD time;
    ULONG_PTR dwExtraInfo;
} KBDLLHOOKSTRUCT, *LPKBDLLHOOKSTRUCT, *PKBDLLHOOKSTRUCT;
typedef struct tagMSLLHOOKSTRUCT {
    POINT pt;
    DWORD mouseData;
    DWORD flags;
    DWORD time;
    ULONG_PTR dwExtraInfo;
} MSLLHOOKSTRUCT, *LPMSLLHOOKSTRUCT, *PMSLLHOOKSTRUCT;
#endif

/* Display settings of Windows NT 3.51 and later. */
#ifndef DM_BITSPERPEL
#define DM_POSITION 0x00000020L
#define DM_DISPLAYORIENTATION 0x00000080L
#define DM_BITSPERPEL 0x00040000L
#define DM_PELSWIDTH 0x00080000L
#define DM_PELSHEIGHT 0x00100000L
#define DM_DISPLAYFLAGS 0x00200000L
#define DM_DISPLAYFREQUENCY 0x00400000L
#define DM_DISPLAYFIXEDOUTPUT 0x20000000L
#endif
#ifndef DMDO_DEFAULT
#define DMDO_DEFAULT 0
#define DMDO_90 1
#define DMDO_180 2
#define DMDO_270 3
#endif
#ifndef DISP_CHANGE_SUCCESSFUL
#define DISP_CHANGE_SUCCESSFUL 0
#define DISP_CHANGE_RESTART 1
#define DISP_CHANGE_FAILED (-1)
#define DISP_CHANGE_BADMODE (-2)
#define DISP_CHANGE_NOTUPDATED (-3)
#define DISP_CHANGE_BADFLAGS (-4)
#define DISP_CHANGE_BADPARAM (-5)
#define DISP_CHANGE_BADDUALVIEW (-6)
#endif
#ifndef CDS_UPDATEREGISTRY
#define CDS_UPDATEREGISTRY 0x00000001
#define CDS_TEST 0x00000002
#define CDS_FULLSCREEN 0x00000004
#define CDS_GLOBAL 0x00000008
#define CDS_SET_PRIMARY 0x00000010
#define CDS_NORESET 0x10000000
#define CDS_RESET 0x40000000
#endif

/* Names of later SDK versions for the standard icons and others. */
#ifndef IDI_WARNING
#define IDI_WARNING IDI_EXCLAMATION
#define IDI_ERROR IDI_HAND
#define IDI_INFORMATION IDI_ASTERISK
#endif
#ifndef DT_EDITCONTROL
#define DT_EDITCONTROL 0x00002000
#define DT_PATH_ELLIPSIS 0x00004000
#define DT_END_ELLIPSIS 0x00008000
#define DT_MODIFYSTRING 0x00010000
#define DT_RTLREADING 0x00020000
#define DT_WORD_ELLIPSIS 0x00040000
#endif
#ifndef SPI_GETMOUSESPEED
#define SPI_GETMOUSESPEED 112
#define SPI_SETMOUSESPEED 113
#endif
#ifndef SC_MONITORPOWER
#define SC_MONITORPOWER 0xF170
#endif
/* Power requests (Windows 98 and 2000): Windows NT 3.x has no power
   management that turns off the display or the system, so a request holds
   (api/user.txt). */
#ifndef ES_SYSTEM_REQUIRED
#define ES_SYSTEM_REQUIRED 0x00000001
#define ES_DISPLAY_REQUIRED 0x00000002
#define ES_USER_PRESENT 0x00000004
#define ES_AWAYMODE_REQUIRED 0x00000040
#define ES_CONTINUOUS 0x80000000
#endif

#include <nt31_winapi_shims_user.h>

#endif /* NOUSER, NOGDI */
#endif
