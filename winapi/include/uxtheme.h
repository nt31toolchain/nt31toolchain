#ifndef NT31_WINAPI_UXTHEME_H
#define NT31_WINAPI_UXTHEME_H
/* Header of later SDK versions: visual styles (uxtheme.dll, Windows XP).
   Windows NT 3.x has no visual styles: OpenThemeData gives NULL and the
   callers draw the classic controls. */
#include <windows.h>

typedef HANDLE HTHEME;
typedef struct _MARGINS {
    int cxLeftWidth;
    int cxRightWidth;
    int cyTopHeight;
    int cyBottomHeight;
} MARGINS, *PMARGINS;
typedef enum THEMESIZE { TS_MIN, TS_TRUE, TS_DRAW } THEMESIZE;
typedef enum PROPERTYORIGIN { PO_STATE, PO_PART, PO_CLASS, PO_GLOBAL, PO_NOTFOUND } PROPERTYORIGIN;
typedef struct _DTBGOPTS {
    DWORD dwSize;
    DWORD dwFlags;
    RECT rcClip;
} DTBGOPTS, *PDTBGOPTS;
#define DTBG_CLIPRECT 0x00000001
#define DTBG_DRAWSOLID 0x00000002
#define DTBG_OMITBORDER 0x00000004
#define DTBG_OMITCONTENT 0x00000008
#define DTBG_COMPUTINGREGION 0x00000010
#define DTBG_MIRRORDC 0x00000020
#define DTBG_NOMIRROR 0x00000040
#define STAP_ALLOW_NONCLIENT 0x00000001
#define STAP_ALLOW_CONTROLS 0x00000002
#define STAP_ALLOW_WEBCONTENT 0x00000004
#define ETDT_DISABLE 0x00000001
#define ETDT_ENABLE 0x00000002
#define ETDT_USETABTEXTURE 0x00000004
#define ETDT_ENABLETAB (ETDT_ENABLE | ETDT_USETABTEXTURE)
#define MAX_THEMECOLOR 64
#define MAX_THEMESIZE 64

#include <nt31_winapi_shims_uxtheme.h>
#endif
