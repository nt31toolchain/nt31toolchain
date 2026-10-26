#ifndef NT31_WINAPI_COMMCTRL_H
#define NT31_WINAPI_COMMCTRL_H
/* <commctrl.h> of later SDK versions: the common controls of Windows 95,
   which comctl32.dll of Windows NT 3.51 has. The header of the Windows
   NT 3.1 SDK with this name describes the controls of Windows NT 3.1; that
   DLL of Windows NT 3.51 does not have them, and this header does not use
   it. Not complete: toolbar, status bar, tooltips, up-down control,
   trackbar, header and tab control (nt31_winapi_controls.h), image lists,
   custom draw, list view (nt31_winapi_listview.h), the extended combo box
   and the rebar of later versions (nt31_winapi_coolbar.h), property sheets
   (prsht.h), tree view and progress bar. The functions are looked up at
   run time (api/comctl.txt): a program has no import of comctl32.dll. */
#include <windows.h>
#ifdef RC_INVOKED
/* For a resource script: the styles only. */
#define LVS_ICON 0x0000
#define LVS_REPORT 0x0001
#define LVS_SMALLICON 0x0002
#define LVS_LIST 0x0003
#define LVS_SINGLESEL 0x0004
#define LVS_SHOWSELALWAYS 0x0008
#define LVS_SORTASCENDING 0x0010
#define LVS_SORTDESCENDING 0x0020
#define LVS_SHAREIMAGELISTS 0x0040
#define LVS_NOLABELWRAP 0x0080
#define LVS_AUTOARRANGE 0x0100
#define LVS_EDITLABELS 0x0200
#define LVS_OWNERDATA 0x1000
#define LVS_NOSCROLL 0x2000
#define LVS_NOCOLUMNHEADER 0x4000
#define LVS_NOSORTHEADER 0x8000
#define TVS_HASBUTTONS 0x0001
#define TVS_HASLINES 0x0002
#define TVS_LINESATROOT 0x0004
#define TVS_DISABLEDRAGDROP 0x0010
#define TVS_SHOWSELALWAYS 0x0020
#define TVS_CHECKBOXES 0x0100
#define PBS_SMOOTH 0x01
#define UDS_WRAP 0x0001
#define UDS_SETBUDDYINT 0x0002
#define UDS_ALIGNRIGHT 0x0004
#define UDS_ALIGNLEFT 0x0008
#define UDS_AUTOBUDDY 0x0010
#define UDS_ARROWKEYS 0x0020
#define UDS_HORZ 0x0040
#define UDS_NOTHOUSANDS 0x0080
#define TBS_AUTOTICKS 0x0001
#define TBS_VERT 0x0002
#define TBS_HORZ 0x0000
#define TBS_TOP 0x0004
#define TBS_BOTTOM 0x0000
#define TBS_LEFT 0x0004
#define TBS_RIGHT 0x0000
#define TBS_BOTH 0x0008
#define TBS_NOTICKS 0x0010
#else

#ifndef NM_FIRST
#define NM_FIRST 0U
#define NM_CLICK (NM_FIRST - 2)
#define NM_DBLCLK (NM_FIRST - 3)
#define NM_RETURN (NM_FIRST - 4)
#define NM_RCLICK (NM_FIRST - 5)
#define NM_RDBLCLK (NM_FIRST - 6)
#define NM_SETFOCUS (NM_FIRST - 7)
#define NM_KILLFOCUS (NM_FIRST - 8)
#define NM_CUSTOMDRAW (NM_FIRST - 12)
#endif
#define CCM_FIRST 0x2000
#define CCM_SETBKCOLOR (CCM_FIRST + 1)

#include <nt31_winapi_controls.h>

struct _IMAGELIST;
typedef struct _IMAGELIST *HIMAGELIST;
#define ILC_MASK 0x0001
#define ILC_COLOR 0x0000
#define ILC_COLORDDB 0x00FE
#define ILC_COLOR4 0x0004
#define ILC_COLOR8 0x0008
#define ILC_COLOR16 0x0010
#define ILC_COLOR24 0x0018
#define ILC_COLOR32 0x0020
/* InitCommonControlsEx: Windows NT 3.51 registers all its classes with
   InitCommonControls. */
#ifndef ICC_WIN95_CLASSES
typedef struct tagINITCOMMONCONTROLSEX {
    DWORD dwSize;
    DWORD dwICC;
} INITCOMMONCONTROLSEX, *LPINITCOMMONCONTROLSEX;
#define ICC_LISTVIEW_CLASSES 0x00000001
#define ICC_TREEVIEW_CLASSES 0x00000002
#define ICC_BAR_CLASSES 0x00000004
#define ICC_TAB_CLASSES 0x00000008
#define ICC_UPDOWN_CLASS 0x00000010
#define ICC_PROGRESS_CLASS 0x00000020
#define ICC_HOTKEY_CLASS 0x00000040
#define ICC_ANIMATE_CLASS 0x00000080
#define ICC_WIN95_CLASSES 0x000000FF
#define ICC_DATE_CLASSES 0x00000100
#define ICC_USEREX_CLASSES 0x00000200
#define ICC_COOL_CLASSES 0x00000400
#define ICC_INTERNET_CLASSES 0x00000800
#define ICC_PAGESCROLLER_CLASS 0x00001000
#define ICC_NATIVEFNTCTL_CLASS 0x00002000
#define ICC_STANDARD_CLASSES 0x00004000
#define ICC_LINK_CLASS 0x00008000
#endif
#define ILC_PALETTE 0x0800
#define ILD_NORMAL 0x0000
#define ILD_TRANSPARENT 0x0001
#define ILD_BLEND25 0x0002
#define ILD_FOCUS ILD_BLEND25
#define ILD_BLEND50 0x0004
#define ILD_SELECTED ILD_BLEND50
#define ILD_BLEND ILD_BLEND50
#define ILD_MASK 0x0010
#define ILD_IMAGE 0x0020
#define ILD_OVERLAYMASK 0x0F00
#define INDEXTOOVERLAYMASK(index) ((index) << 8)
#define CLR_NONE 0xFFFFFFFFL
#define CLR_DEFAULT 0xFF000000L
#define CLR_HILIGHT CLR_DEFAULT
typedef struct _IMAGEINFO {
    HBITMAP hbmImage;
    HBITMAP hbmMask;
    int Unused1;
    int Unused2;
    RECT rcImage;
} IMAGEINFO, *LPIMAGEINFO;

/* Custom draw (comctl32.dll 4.70): the controls of Windows NT 3.51 do not
   send NM_CUSTOMDRAW. */
typedef struct tagNMCUSTOMDRAWINFO {
    NMHDR hdr;
    DWORD dwDrawStage;
    HDC hdc;
    RECT rc;
    DWORD_PTR dwItemSpec;
    UINT uItemState;
    LPARAM lItemlParam;
} NMCUSTOMDRAW, *LPNMCUSTOMDRAW;
#define CDDS_PREPAINT 0x00000001
#define CDDS_POSTPAINT 0x00000002
#define CDDS_PREERASE 0x00000003
#define CDDS_POSTERASE 0x00000004
#define CDDS_ITEM 0x00010000
#define CDDS_ITEMPREPAINT (CDDS_ITEM | CDDS_PREPAINT)
#define CDDS_ITEMPOSTPAINT (CDDS_ITEM | CDDS_POSTPAINT)
#define CDDS_ITEMPREERASE (CDDS_ITEM | CDDS_PREERASE)
#define CDDS_ITEMPOSTERASE (CDDS_ITEM | CDDS_POSTERASE)
#define CDDS_SUBITEM 0x00020000
#define CDRF_DODEFAULT 0x00000000
#define CDRF_NEWFONT 0x00000002
#define CDRF_SKIPDEFAULT 0x00000004
#define CDRF_NOTIFYPOSTPAINT 0x00000010
#define CDRF_NOTIFYITEMDRAW 0x00000020
#define CDRF_NOTIFYSUBITEMDRAW 0x00000020
#define CDRF_NOTIFYPOSTERASE 0x00000040
#define CDIS_SELECTED 0x0001
#define CDIS_GRAYED 0x0002
#define CDIS_DISABLED 0x0004
#define CDIS_CHECKED 0x0008
#define CDIS_FOCUS 0x0010
#define CDIS_DEFAULT 0x0020
#define CDIS_HOT 0x0040

#include <prsht.h>
#ifdef __cplusplus
extern "C" {
#endif
BOOL WINAPI nt31_init_common_controls_ex(const INITCOMMONCONTROLSEX *classes);
void WINAPI nt31_init_common_controls(void);
HWND WINAPI nt31_create_toolbar_ex(HWND parent, DWORD style, UINT id, int bitmaps, HINSTANCE bitmapInstance,
                                   UINT_PTR bitmapId, LPCTBBUTTON buttons, int count, int buttonWidth,
                                   int buttonHeight, int bitmapWidth, int bitmapHeight, UINT structSize);
#ifdef __cplusplus
}
#endif
#include <nt31_winapi_shims_comctl.h>
/* With the controls of comctl32.dll before 4.70, the layer adds to them
   (nt31_winapi_coolbar.h). */
#undef InitCommonControls
#define InitCommonControls nt31_init_common_controls
#undef CreateToolbarEx
#define CreateToolbarEx nt31_create_toolbar_ex
#define ImageList_AddIcon(list, icon) ImageList_ReplaceIcon(list, -1, icon)
#define ImageList_RemoveAll(list) ImageList_Remove(list, -1)
#define ImageList_ExtractIcon(instance, list, index) ImageList_GetIcon(list, index, 0)
#define ImageList_LoadBitmap(instance, bitmap, width, grow, mask) \
    ImageList_LoadImage(instance, bitmap, width, grow, mask, IMAGE_BITMAP, 0)

#include <nt31_winapi_coolbar.h>

#define PROGRESS_CLASSA "msctls_progress32"
#define PROGRESS_CLASSW L"msctls_progress32"
#define PBS_SMOOTH 0x01
#define PBM_SETRANGE (WM_USER + 1)
#define PBM_SETPOS (WM_USER + 2)
#define PBM_DELTAPOS (WM_USER + 3)
#define PBM_SETSTEP (WM_USER + 4)
#define PBM_STEPIT (WM_USER + 5)
#define PBM_SETRANGE32 (WM_USER + 6)
#define PBM_GETPOS (WM_USER + 8)
#define PBM_SETBARCOLOR (WM_USER + 9)
#define PBM_SETBKCOLOR CCM_SETBKCOLOR

#include <nt31_winapi_listview.h>

#define WC_TREEVIEWA "SysTreeView32"
#define WC_TREEVIEWW L"SysTreeView32"
struct _TREEITEM;
typedef struct _TREEITEM *HTREEITEM;
#define TVS_HASBUTTONS 0x0001
#define TVS_HASLINES 0x0002
#define TVS_LINESATROOT 0x0004
#define TVS_DISABLEDRAGDROP 0x0010
#define TVS_SHOWSELALWAYS 0x0020
#define TVS_CHECKBOXES 0x0100
#define TVS_FULLROWSELECT 0x1000
#define TVIF_TEXT 0x0001
#define TVIF_IMAGE 0x0002
#define TVIF_PARAM 0x0004
#define TVIF_STATE 0x0008
#define TVIF_HANDLE 0x0010
#define TVIF_SELECTEDIMAGE 0x0020
#define TVIF_CHILDREN 0x0040
#define TVIS_SELECTED 0x0002
#define TVIS_CUT 0x0004
#define TVIS_DROPHILITED 0x0008
#define TVIS_BOLD 0x0010
#define TVIS_EXPANDED 0x0020
#define TVIS_EXPANDEDONCE 0x0040
#define TVIS_OVERLAYMASK 0x0F00
#define TVIS_STATEIMAGEMASK 0xF000
#define INDEXTOSTATEIMAGEMASK(index) ((index) << 12)
#define TVI_ROOT ((HTREEITEM)(ULONG_PTR)0xFFFF0000)
#define TVI_FIRST ((HTREEITEM)(ULONG_PTR)0xFFFF0001)
#define TVI_LAST ((HTREEITEM)(ULONG_PTR)0xFFFF0002)
#define TVI_SORT ((HTREEITEM)(ULONG_PTR)0xFFFF0003)
#define TVE_COLLAPSE 0x0001
#define TVE_EXPAND 0x0002
#define TVE_TOGGLE 0x0003
#define TVGN_ROOT 0x0000
#define TVGN_NEXT 0x0001
#define TVGN_PREVIOUS 0x0002
#define TVGN_PARENT 0x0003
#define TVGN_CHILD 0x0004
#define TVGN_CARET 0x0009
#define TVSIL_NORMAL 0
#define TVSIL_STATE 2
#define TVHT_NOWHERE 0x0001
#define TVHT_ONITEMICON 0x0002
#define TVHT_ONITEMLABEL 0x0004
#define TVHT_ONITEMINDENT 0x0008
#define TVHT_ONITEMBUTTON 0x0010
#define TVHT_ONITEMRIGHT 0x0020
#define TVHT_ONITEMSTATEICON 0x0040
#define TVHT_ONITEM (TVHT_ONITEMICON | TVHT_ONITEMLABEL | TVHT_ONITEMSTATEICON)
#define TV_FIRST 0x1100
#define TVM_DELETEITEM (TV_FIRST + 1)
#define TVM_EXPAND (TV_FIRST + 2)
#define TVM_GETITEMRECT (TV_FIRST + 4)
#define TVM_GETCOUNT (TV_FIRST + 5)
#define TVM_SETIMAGELIST (TV_FIRST + 9)
#define TVM_GETNEXTITEM (TV_FIRST + 10)
#define TVM_SELECTITEM (TV_FIRST + 11)
#define TVM_HITTEST (TV_FIRST + 17)
#define TVM_ENSUREVISIBLE (TV_FIRST + 20)
#define TVM_SETITEMHEIGHT (TV_FIRST + 27)
#define TVM_GETITEMHEIGHT (TV_FIRST + 28)
#define TVM_SETBKCOLOR (TV_FIRST + 29)
#define TVM_SETTEXTCOLOR (TV_FIRST + 30)
#define TVM_INSERTITEMA (TV_FIRST + 0)
#define TVM_INSERTITEMW (TV_FIRST + 50)
#define TVM_GETITEMA (TV_FIRST + 12)
#define TVM_GETITEMW (TV_FIRST + 62)
#define TVM_SETITEMA (TV_FIRST + 13)
#define TVM_SETITEMW (TV_FIRST + 63)
#define TVN_FIRST (0U - 400U)
#define TVN_KEYDOWN (TVN_FIRST - 12)
#define TVN_SELCHANGINGA (TVN_FIRST - 1)
#define TVN_SELCHANGINGW (TVN_FIRST - 50)
#define TVN_SELCHANGEDA (TVN_FIRST - 2)
#define TVN_SELCHANGEDW (TVN_FIRST - 51)
#define TVN_GETDISPINFOA (TVN_FIRST - 3)
#define TVN_GETDISPINFOW (TVN_FIRST - 52)
#define TVN_ITEMEXPANDINGA (TVN_FIRST - 5)
#define TVN_ITEMEXPANDINGW (TVN_FIRST - 54)
#define TVN_ITEMEXPANDEDA (TVN_FIRST - 6)
#define TVN_ITEMEXPANDEDW (TVN_FIRST - 55)

typedef struct tagTVITEMA {
    UINT mask;
    HTREEITEM hItem;
    UINT state;
    UINT stateMask;
    LPSTR pszText;
    int cchTextMax;
    int iImage;
    int iSelectedImage;
    int cChildren;
    LPARAM lParam;
} TVITEMA, *LPTVITEMA, TV_ITEMA;
typedef struct tagTVITEMW {
    UINT mask;
    HTREEITEM hItem;
    UINT state;
    UINT stateMask;
    LPWSTR pszText;
    int cchTextMax;
    int iImage;
    int iSelectedImage;
    int cChildren;
    LPARAM lParam;
} TVITEMW, *LPTVITEMW, TV_ITEMW;
typedef struct tagTVINSERTSTRUCTA {
    HTREEITEM hParent;
    HTREEITEM hInsertAfter;
    TVITEMA item;
} TVINSERTSTRUCTA, *LPTVINSERTSTRUCTA, TV_INSERTSTRUCTA;
typedef struct tagTVINSERTSTRUCTW {
    HTREEITEM hParent;
    HTREEITEM hInsertAfter;
    TVITEMW item;
} TVINSERTSTRUCTW, *LPTVINSERTSTRUCTW, TV_INSERTSTRUCTW;
typedef struct tagNMTREEVIEWA {
    NMHDR hdr;
    UINT action;
    TVITEMA itemOld;
    TVITEMA itemNew;
    POINT ptDrag;
} NMTREEVIEWA, *LPNMTREEVIEWA, NM_TREEVIEWA;
typedef struct tagNMTREEVIEWW {
    NMHDR hdr;
    UINT action;
    TVITEMW itemOld;
    TVITEMW itemNew;
    POINT ptDrag;
} NMTREEVIEWW, *LPNMTREEVIEWW, NM_TREEVIEWW;
typedef struct tagTVHITTESTINFO {
    POINT pt;
    UINT flags;
    HTREEITEM hItem;
} TVHITTESTINFO, *LPTVHITTESTINFO, TV_HITTESTINFO;

#define TreeView_InsertItem(tree, insert) \
    ((HTREEITEM)SendMessage(tree, TVM_INSERTITEM, 0, (LPARAM)(LPTVINSERTSTRUCT)(insert)))
#define TreeView_DeleteItem(tree, item) ((BOOL)SendMessage(tree, TVM_DELETEITEM, 0, (LPARAM)(HTREEITEM)(item)))
#define TreeView_Expand(tree, item, code) \
    ((BOOL)SendMessage(tree, TVM_EXPAND, (WPARAM)(code), (LPARAM)(HTREEITEM)(item)))
#define TreeView_GetNextItem(tree, item, code) \
    ((HTREEITEM)SendMessage(tree, TVM_GETNEXTITEM, (WPARAM)(code), (LPARAM)(HTREEITEM)(item)))
#define TreeView_GetChild(tree, item) TreeView_GetNextItem(tree, item, TVGN_CHILD)
#define TreeView_GetNextSibling(tree, item) TreeView_GetNextItem(tree, item, TVGN_NEXT)
#define TreeView_GetParent(tree, item) TreeView_GetNextItem(tree, item, TVGN_PARENT)
#define TreeView_GetSelection(tree) TreeView_GetNextItem(tree, NULL, TVGN_CARET)
#define TreeView_GetRoot(tree) TreeView_GetNextItem(tree, NULL, TVGN_ROOT)
#define TreeView_SelectItem(tree, item) \
    ((BOOL)SendMessage(tree, TVM_SELECTITEM, (WPARAM)TVGN_CARET, (LPARAM)(HTREEITEM)(item)))
#define TreeView_GetItem(tree, item) ((BOOL)SendMessage(tree, TVM_GETITEM, 0, (LPARAM)(TVITEM *)(item)))
#define TreeView_SetItem(tree, item) ((BOOL)SendMessage(tree, TVM_SETITEM, 0, (LPARAM)(const TVITEM *)(item)))
#define TreeView_HitTest(tree, information) \
    ((HTREEITEM)SendMessage(tree, TVM_HITTEST, 0, (LPARAM)(LPTVHITTESTINFO)(information)))
#define TreeView_SetImageList(tree, list, kind) \
    ((HIMAGELIST)SendMessage(tree, TVM_SETIMAGELIST, (WPARAM)(kind), (LPARAM)(HIMAGELIST)(list)))
#define TreeView_SetItemHeight(tree, height) ((int)SendMessage(tree, TVM_SETITEMHEIGHT, (WPARAM)(height), 0))
#define TreeView_GetItemHeight(tree) ((int)SendMessage(tree, TVM_GETITEMHEIGHT, 0, 0))
#define TreeView_SetBkColor(tree, colour) ((COLORREF)SendMessage(tree, TVM_SETBKCOLOR, 0, (LPARAM)(colour)))
#define TreeView_SetTextColor(tree, colour) ((COLORREF)SendMessage(tree, TVM_SETTEXTCOLOR, 0, (LPARAM)(colour)))

#ifdef UNICODE
#define PROGRESS_CLASS PROGRESS_CLASSW
#define WC_TREEVIEW WC_TREEVIEWW
#define TVM_INSERTITEM TVM_INSERTITEMW
#define TVM_GETITEM TVM_GETITEMW
#define TVM_SETITEM TVM_SETITEMW
#define TVN_SELCHANGING TVN_SELCHANGINGW
#define TVN_SELCHANGED TVN_SELCHANGEDW
#define TVN_GETDISPINFO TVN_GETDISPINFOW
#define TVN_ITEMEXPANDING TVN_ITEMEXPANDINGW
#define TVN_ITEMEXPANDED TVN_ITEMEXPANDEDW
typedef TVITEMW TVITEM;
typedef TV_ITEMW TV_ITEM;
typedef TVINSERTSTRUCTW TVINSERTSTRUCT;
typedef TV_INSERTSTRUCTW TV_INSERTSTRUCT;
typedef LPTVINSERTSTRUCTW LPTVINSERTSTRUCT;
typedef NMTREEVIEWW NMTREEVIEW;
typedef NM_TREEVIEWW NM_TREEVIEW;
typedef LPNMTREEVIEWW LPNMTREEVIEW;
typedef LPTVITEMW LPTVITEM;
#else
#define PROGRESS_CLASS PROGRESS_CLASSA
#define WC_TREEVIEW WC_TREEVIEWA
#define TVM_INSERTITEM TVM_INSERTITEMA
#define TVM_GETITEM TVM_GETITEMA
#define TVM_SETITEM TVM_SETITEMA
#define TVN_SELCHANGING TVN_SELCHANGINGA
#define TVN_SELCHANGED TVN_SELCHANGEDA
#define TVN_GETDISPINFO TVN_GETDISPINFOA
#define TVN_ITEMEXPANDING TVN_ITEMEXPANDINGA
#define TVN_ITEMEXPANDED TVN_ITEMEXPANDEDA
typedef TVITEMA TVITEM;
typedef TV_ITEMA TV_ITEM;
typedef TVINSERTSTRUCTA TVINSERTSTRUCT;
typedef TV_INSERTSTRUCTA TV_INSERTSTRUCT;
typedef LPTVINSERTSTRUCTA LPTVINSERTSTRUCT;
typedef NMTREEVIEWA NMTREEVIEW;
typedef NM_TREEVIEWA NM_TREEVIEW;
typedef LPNMTREEVIEWA LPNMTREEVIEW;
typedef LPTVITEMA LPTVITEM;
#endif
#endif
#endif
