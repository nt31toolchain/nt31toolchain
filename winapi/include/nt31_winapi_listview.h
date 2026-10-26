#ifndef NT31_WINAPI_LISTVIEW_H
#define NT31_WINAPI_LISTVIEW_H
/* The list view of comctl32.dll (Windows 95 and Windows NT 3.51), with the
   additions of later versions that programs send. The control of Windows
   NT 3.51 ignores the messages, styles and structure members that it does
   not know: LVS_OWNERDATA, the extended styles, the column order, the
   check boxes. Included by commctrl.h. */

#define WC_LISTVIEWA "SysListView32"
#define WC_LISTVIEWW L"SysListView32"

#define LVS_ICON 0x0000
#define LVS_REPORT 0x0001
#define LVS_SMALLICON 0x0002
#define LVS_LIST 0x0003
#define LVS_TYPEMASK 0x0003
#define LVS_SINGLESEL 0x0004
#define LVS_SHOWSELALWAYS 0x0008
#define LVS_SORTASCENDING 0x0010
#define LVS_SORTDESCENDING 0x0020
#define LVS_SHAREIMAGELISTS 0x0040
#define LVS_NOLABELWRAP 0x0080
#define LVS_AUTOARRANGE 0x0100
#define LVS_EDITLABELS 0x0200
#define LVS_OWNERDRAWFIXED 0x0400
#define LVS_ALIGNTOP 0x0000
#define LVS_ALIGNLEFT 0x0800
#define LVS_ALIGNMASK 0x0c00
#define LVS_OWNERDATA 0x1000
#define LVS_NOSCROLL 0x2000
#define LVS_NOCOLUMNHEADER 0x4000
#define LVS_NOSORTHEADER 0x8000

#define LVS_EX_GRIDLINES 0x00000001
#define LVS_EX_SUBITEMIMAGES 0x00000002
#define LVS_EX_CHECKBOXES 0x00000004
#define LVS_EX_TRACKSELECT 0x00000008
#define LVS_EX_HEADERDRAGDROP 0x00000010
#define LVS_EX_FULLROWSELECT 0x00000020
#define LVS_EX_ONECLICKACTIVATE 0x00000040
#define LVS_EX_TWOCLICKACTIVATE 0x00000080
#define LVS_EX_FLATSB 0x00000100
#define LVS_EX_REGIONAL 0x00000200
#define LVS_EX_INFOTIP 0x00000400
#define LVS_EX_UNDERLINEHOT 0x00000800
#define LVS_EX_UNDERLINECOLD 0x00001000
#define LVS_EX_MULTIWORKAREAS 0x00002000
#define LVS_EX_LABELTIP 0x00004000
#define LVS_EX_BORDERSELECT 0x00008000
#define LVS_EX_DOUBLEBUFFER 0x00010000

#define LVSIL_NORMAL 0
#define LVSIL_SMALL 1
#define LVSIL_STATE 2

#define LVIF_TEXT 0x0001
#define LVIF_IMAGE 0x0002
#define LVIF_PARAM 0x0004
#define LVIF_STATE 0x0008
#define LVIF_INDENT 0x0010
#define LVIF_NORECOMPUTE 0x0800
#define LVIF_DI_SETITEM 0x1000

#define LVIS_FOCUSED 0x0001
#define LVIS_SELECTED 0x0002
#define LVIS_CUT 0x0004
#define LVIS_DROPHILITED 0x0008
#define LVIS_OVERLAYMASK 0x0f00
#define LVIS_STATEIMAGEMASK 0xf000
#ifndef INDEXTOSTATEIMAGEMASK
#define INDEXTOSTATEIMAGEMASK(index) ((index) << 12)
#endif
#define I_IMAGECALLBACK (-1)

#define LVNI_ALL 0x0000
#define LVNI_FOCUSED 0x0001
#define LVNI_SELECTED 0x0002
#define LVNI_CUT 0x0004
#define LVNI_DROPHILITED 0x0008
#define LVNI_ABOVE 0x0100
#define LVNI_BELOW 0x0200
#define LVNI_TOLEFT 0x0400
#define LVNI_TORIGHT 0x0800

#define LVFI_PARAM 0x0001
#define LVFI_STRING 0x0002
#define LVFI_PARTIAL 0x0008
#define LVFI_WRAP 0x0020
#define LVFI_NEARESTXY 0x0040

#define LVIR_BOUNDS 0
#define LVIR_ICON 1
#define LVIR_LABEL 2
#define LVIR_SELECTBOUNDS 3

#define LVHT_NOWHERE 0x0001
#define LVHT_ONITEMICON 0x0002
#define LVHT_ONITEMLABEL 0x0004
#define LVHT_ONITEMSTATEICON 0x0008
#define LVHT_ONITEM (LVHT_ONITEMICON | LVHT_ONITEMLABEL | LVHT_ONITEMSTATEICON)
#define LVHT_ABOVE 0x0008
#define LVHT_BELOW 0x0010
#define LVHT_TORIGHT 0x0020
#define LVHT_TOLEFT 0x0040

#define LVA_DEFAULT 0x0000
#define LVA_ALIGNLEFT 0x0001
#define LVA_ALIGNTOP 0x0002
#define LVA_SNAPTOGRID 0x0005

#define LVCF_FMT 0x0001
#define LVCF_WIDTH 0x0002
#define LVCF_TEXT 0x0004
#define LVCF_SUBITEM 0x0008
#define LVCF_IMAGE 0x0010
#define LVCF_ORDER 0x0020
#define LVCFMT_LEFT 0x0000
#define LVCFMT_RIGHT 0x0001
#define LVCFMT_CENTER 0x0002
#define LVCFMT_JUSTIFYMASK 0x0003
#define LVCFMT_IMAGE 0x0800
#define LVCFMT_BITMAP_ON_RIGHT 0x1000
#define LVCFMT_COL_HAS_IMAGES 0x8000
#define LVSCW_AUTOSIZE (-1)
#define LVSCW_AUTOSIZE_USEHEADER (-2)

#define LVSICF_NOINVALIDATEALL 0x00000001
#define LVSICF_NOSCROLL 0x00000002

#define LVM_FIRST 0x1000
#define LVM_GETBKCOLOR (LVM_FIRST + 0)
#define LVM_SETBKCOLOR (LVM_FIRST + 1)
#define LVM_GETIMAGELIST (LVM_FIRST + 2)
#define LVM_SETIMAGELIST (LVM_FIRST + 3)
#define LVM_GETITEMCOUNT (LVM_FIRST + 4)
#define LVM_GETITEMA (LVM_FIRST + 5)
#define LVM_SETITEMA (LVM_FIRST + 6)
#define LVM_INSERTITEMA (LVM_FIRST + 7)
#define LVM_DELETEITEM (LVM_FIRST + 8)
#define LVM_DELETEALLITEMS (LVM_FIRST + 9)
#define LVM_GETCALLBACKMASK (LVM_FIRST + 10)
#define LVM_SETCALLBACKMASK (LVM_FIRST + 11)
#define LVM_GETNEXTITEM (LVM_FIRST + 12)
#define LVM_FINDITEMA (LVM_FIRST + 13)
#define LVM_GETITEMRECT (LVM_FIRST + 14)
#define LVM_SETITEMPOSITION (LVM_FIRST + 15)
#define LVM_GETITEMPOSITION (LVM_FIRST + 16)
#define LVM_GETSTRINGWIDTHA (LVM_FIRST + 17)
#define LVM_HITTEST (LVM_FIRST + 18)
#define LVM_ENSUREVISIBLE (LVM_FIRST + 19)
#define LVM_SCROLL (LVM_FIRST + 20)
#define LVM_REDRAWITEMS (LVM_FIRST + 21)
#define LVM_ARRANGE (LVM_FIRST + 22)
#define LVM_EDITLABELA (LVM_FIRST + 23)
#define LVM_GETEDITCONTROL (LVM_FIRST + 24)
#define LVM_GETCOLUMNA (LVM_FIRST + 25)
#define LVM_SETCOLUMNA (LVM_FIRST + 26)
#define LVM_INSERTCOLUMNA (LVM_FIRST + 27)
#define LVM_DELETECOLUMN (LVM_FIRST + 28)
#define LVM_GETCOLUMNWIDTH (LVM_FIRST + 29)
#define LVM_SETCOLUMNWIDTH (LVM_FIRST + 30)
#define LVM_GETHEADER (LVM_FIRST + 31)
#define LVM_CREATEDRAGIMAGE (LVM_FIRST + 33)
#define LVM_GETVIEWRECT (LVM_FIRST + 34)
#define LVM_GETTEXTCOLOR (LVM_FIRST + 35)
#define LVM_SETTEXTCOLOR (LVM_FIRST + 36)
#define LVM_GETTEXTBKCOLOR (LVM_FIRST + 37)
#define LVM_SETTEXTBKCOLOR (LVM_FIRST + 38)
#define LVM_GETTOPINDEX (LVM_FIRST + 39)
#define LVM_GETCOUNTPERPAGE (LVM_FIRST + 40)
#define LVM_GETORIGIN (LVM_FIRST + 41)
#define LVM_UPDATE (LVM_FIRST + 42)
#define LVM_SETITEMSTATE (LVM_FIRST + 43)
#define LVM_GETITEMSTATE (LVM_FIRST + 44)
#define LVM_GETITEMTEXTA (LVM_FIRST + 45)
#define LVM_SETITEMTEXTA (LVM_FIRST + 46)
#define LVM_SETITEMCOUNT (LVM_FIRST + 47)
#define LVM_SORTITEMS (LVM_FIRST + 48)
#define LVM_SETITEMPOSITION32 (LVM_FIRST + 49)
#define LVM_GETSELECTEDCOUNT (LVM_FIRST + 50)
#define LVM_GETITEMSPACING (LVM_FIRST + 51)
#define LVM_GETISEARCHSTRINGA (LVM_FIRST + 52)
#define LVM_SETICONSPACING (LVM_FIRST + 53)
#define LVM_SETEXTENDEDLISTVIEWSTYLE (LVM_FIRST + 54)
#define LVM_GETEXTENDEDLISTVIEWSTYLE (LVM_FIRST + 55)
#define LVM_GETSUBITEMRECT (LVM_FIRST + 56)
#define LVM_SUBITEMHITTEST (LVM_FIRST + 57)
#define LVM_SETCOLUMNORDERARRAY (LVM_FIRST + 58)
#define LVM_GETCOLUMNORDERARRAY (LVM_FIRST + 59)
#define LVM_SETHOTITEM (LVM_FIRST + 60)
#define LVM_GETHOTITEM (LVM_FIRST + 61)
#define LVM_GETSELECTIONMARK (LVM_FIRST + 66)
#define LVM_SETSELECTIONMARK (LVM_FIRST + 67)
#define LVM_GETITEMW (LVM_FIRST + 75)
#define LVM_SETITEMW (LVM_FIRST + 76)
#define LVM_INSERTITEMW (LVM_FIRST + 77)
#define LVM_FINDITEMW (LVM_FIRST + 83)
#define LVM_GETSTRINGWIDTHW (LVM_FIRST + 87)
#define LVM_GETCOLUMNW (LVM_FIRST + 95)
#define LVM_SETCOLUMNW (LVM_FIRST + 96)
#define LVM_INSERTCOLUMNW (LVM_FIRST + 97)
#define LVM_GETITEMTEXTW (LVM_FIRST + 115)
#define LVM_SETITEMTEXTW (LVM_FIRST + 116)
#define LVM_GETISEARCHSTRINGW (LVM_FIRST + 117)
#define LVM_EDITLABELW (LVM_FIRST + 118)
#define LVM_SETUNICODEFORMAT CCM_SETUNICODEFORMAT
#define LVM_GETUNICODEFORMAT CCM_GETUNICODEFORMAT

#define LVN_ITEMCHANGING (LVN_FIRST - 0)
#define LVN_ITEMCHANGED (LVN_FIRST - 1)
#define LVN_INSERTITEM (LVN_FIRST - 2)
#define LVN_DELETEITEM (LVN_FIRST - 3)
#define LVN_DELETEALLITEMS (LVN_FIRST - 4)
#define LVN_BEGINLABELEDITA (LVN_FIRST - 5)
#define LVN_ENDLABELEDITA (LVN_FIRST - 6)
#define LVN_COLUMNCLICK (LVN_FIRST - 8)
#define LVN_BEGINDRAG (LVN_FIRST - 9)
#define LVN_BEGINRDRAG (LVN_FIRST - 11)
#define LVN_ODCACHEHINT (LVN_FIRST - 13)
#define LVN_ITEMACTIVATE (LVN_FIRST - 14)
#define LVN_ODSTATECHANGED (LVN_FIRST - 15)
#define LVN_HOTTRACK (LVN_FIRST - 21)
#define LVN_GETDISPINFOA (LVN_FIRST - 50)
#define LVN_SETDISPINFOA (LVN_FIRST - 51)
#define LVN_ODFINDITEMA (LVN_FIRST - 52)
#define LVN_KEYDOWN (LVN_FIRST - 55)
#define LVN_MARQUEEBEGIN (LVN_FIRST - 56)
#define LVN_GETINFOTIPA (LVN_FIRST - 57)
#define LVN_GETINFOTIPW (LVN_FIRST - 58)
#define LVN_BEGINLABELEDITW (LVN_FIRST - 75)
#define LVN_ENDLABELEDITW (LVN_FIRST - 76)
#define LVN_GETDISPINFOW (LVN_FIRST - 77)
#define LVN_SETDISPINFOW (LVN_FIRST - 78)
#define LVN_ODFINDITEMW (LVN_FIRST - 79)

#define LVKF_ALT 0x0001
#define LVKF_CONTROL 0x0002
#define LVKF_SHIFT 0x0004

typedef struct tagLVITEMA {
    UINT mask;
    int iItem;
    int iSubItem;
    UINT state;
    UINT stateMask;
    LPSTR pszText;
    int cchTextMax;
    int iImage;
    LPARAM lParam;
    int iIndent;
} LVITEMA, *LPLVITEMA, LV_ITEMA;
typedef struct tagLVITEMW {
    UINT mask;
    int iItem;
    int iSubItem;
    UINT state;
    UINT stateMask;
    LPWSTR pszText;
    int cchTextMax;
    int iImage;
    LPARAM lParam;
    int iIndent;
} LVITEMW, *LPLVITEMW, LV_ITEMW;
typedef struct tagLVCOLUMNA {
    UINT mask;
    int fmt;
    int cx;
    LPSTR pszText;
    int cchTextMax;
    int iSubItem;
    int iImage;
    int iOrder;
} LVCOLUMNA, *LPLVCOLUMNA, LV_COLUMNA;
typedef struct tagLVCOLUMNW {
    UINT mask;
    int fmt;
    int cx;
    LPWSTR pszText;
    int cchTextMax;
    int iSubItem;
    int iImage;
    int iOrder;
} LVCOLUMNW, *LPLVCOLUMNW, LV_COLUMNW;
typedef struct tagLVFINDINFOA {
    UINT flags;
    LPCSTR psz;
    LPARAM lParam;
    POINT pt;
    UINT vkDirection;
} LVFINDINFOA, *LPFINDINFOA, LV_FINDINFOA;
typedef struct tagLVFINDINFOW {
    UINT flags;
    LPCWSTR psz;
    LPARAM lParam;
    POINT pt;
    UINT vkDirection;
} LVFINDINFOW, *LPFINDINFOW, LV_FINDINFOW;
typedef struct tagLVHITTESTINFO {
    POINT pt;
    UINT flags;
    int iItem;
    int iSubItem;
} LVHITTESTINFO, *LPLVHITTESTINFO, LV_HITTESTINFO;
typedef int(CALLBACK *PFNLVCOMPARE)(LPARAM item1, LPARAM item2, LPARAM data);

typedef struct tagNMLISTVIEW {
    NMHDR hdr;
    int iItem;
    int iSubItem;
    UINT uNewState;
    UINT uOldState;
    UINT uChanged;
    POINT ptAction;
    LPARAM lParam;
} NMLISTVIEW, *LPNMLISTVIEW, NM_LISTVIEW, *LPNM_LISTVIEW;
typedef struct tagNMITEMACTIVATE {
    NMHDR hdr;
    int iItem;
    int iSubItem;
    UINT uNewState;
    UINT uOldState;
    UINT uChanged;
    POINT ptAction;
    LPARAM lParam;
    UINT uKeyFlags;
} NMITEMACTIVATE, *LPNMITEMACTIVATE;
typedef struct tagLVDISPINFOA {
    NMHDR hdr;
    LVITEMA item;
} NMLVDISPINFOA, *LPNMLVDISPINFOA, LV_DISPINFOA;
typedef struct tagLVDISPINFOW {
    NMHDR hdr;
    LVITEMW item;
} NMLVDISPINFOW, *LPNMLVDISPINFOW, LV_DISPINFOW;
#pragma pack(push, 1)
typedef struct tagLVKEYDOWN {
    NMHDR hdr;
    WORD wVKey;
    UINT flags;
} NMLVKEYDOWN, *LPNMLVKEYDOWN, LV_KEYDOWN;
#pragma pack(pop)
typedef struct tagNMLVCACHEHINT {
    NMHDR hdr;
    int iFrom;
    int iTo;
} NMLVCACHEHINT, *LPNMLVCACHEHINT;
typedef struct tagNMLVODSTATECHANGE {
    NMHDR hdr;
    int iFrom;
    int iTo;
    UINT uNewState;
    UINT uOldState;
} NMLVODSTATECHANGE, *LPNMLVODSTATECHANGE;
typedef struct tagNMLVCUSTOMDRAW {
    NMCUSTOMDRAW nmcd;
    COLORREF clrText;
    COLORREF clrTextBk;
    int iSubItem;
} NMLVCUSTOMDRAW, *LPNMLVCUSTOMDRAW;

#define NT31_LISTVIEW_SEND(list, message, wparam, lparam) SendMessage((list), (message), (WPARAM)(wparam), (LPARAM)(lparam))
#define ListView_GetBkColor(list) ((COLORREF)NT31_LISTVIEW_SEND(list, LVM_GETBKCOLOR, 0, 0))
#define ListView_SetBkColor(list, colour) ((BOOL)NT31_LISTVIEW_SEND(list, LVM_SETBKCOLOR, 0, (COLORREF)(colour)))
#define ListView_GetTextColor(list) ((COLORREF)NT31_LISTVIEW_SEND(list, LVM_GETTEXTCOLOR, 0, 0))
#define ListView_SetTextColor(list, colour) ((BOOL)NT31_LISTVIEW_SEND(list, LVM_SETTEXTCOLOR, 0, (COLORREF)(colour)))
#define ListView_GetTextBkColor(list) ((COLORREF)NT31_LISTVIEW_SEND(list, LVM_GETTEXTBKCOLOR, 0, 0))
#define ListView_SetTextBkColor(list, colour) ((BOOL)NT31_LISTVIEW_SEND(list, LVM_SETTEXTBKCOLOR, 0, (COLORREF)(colour)))
#define ListView_GetImageList(list, kind) ((HIMAGELIST)NT31_LISTVIEW_SEND(list, LVM_GETIMAGELIST, (int)(kind), 0))
#define ListView_SetImageList(list, images, kind) \
    ((HIMAGELIST)NT31_LISTVIEW_SEND(list, LVM_SETIMAGELIST, (int)(kind), (HIMAGELIST)(images)))
#define ListView_GetItemCount(list) ((int)NT31_LISTVIEW_SEND(list, LVM_GETITEMCOUNT, 0, 0))
#define ListView_GetItem(list, item) ((BOOL)NT31_LISTVIEW_SEND(list, LVM_GETITEM, 0, (LV_ITEM *)(item)))
#define ListView_SetItem(list, item) ((BOOL)NT31_LISTVIEW_SEND(list, LVM_SETITEM, 0, (const LV_ITEM *)(item)))
#define ListView_InsertItem(list, item) ((int)NT31_LISTVIEW_SEND(list, LVM_INSERTITEM, 0, (const LV_ITEM *)(item)))
#define ListView_DeleteItem(list, index) ((BOOL)NT31_LISTVIEW_SEND(list, LVM_DELETEITEM, (int)(index), 0))
#define ListView_DeleteAllItems(list) ((BOOL)NT31_LISTVIEW_SEND(list, LVM_DELETEALLITEMS, 0, 0))
#define ListView_GetCallbackMask(list) ((UINT)NT31_LISTVIEW_SEND(list, LVM_GETCALLBACKMASK, 0, 0))
#define ListView_SetCallbackMask(list, mask) ((BOOL)NT31_LISTVIEW_SEND(list, LVM_SETCALLBACKMASK, (UINT)(mask), 0))
#define ListView_GetNextItem(list, index, flags) \
    ((int)NT31_LISTVIEW_SEND(list, LVM_GETNEXTITEM, (int)(index), MAKELPARAM((flags), 0)))
#define ListView_FindItem(list, start, information) \
    ((int)NT31_LISTVIEW_SEND(list, LVM_FINDITEM, (int)(start), (const LV_FINDINFO *)(information)))
#define ListView_GetItemRect(list, index, rectangle, code) \
    ((BOOL)NT31_LISTVIEW_SEND(list, LVM_GETITEMRECT, (int)(index), \
                              ((rectangle) ? (((RECT *)(rectangle))->left = (code), (LPARAM)(RECT *)(rectangle)) : 0)))
#define ListView_SetItemPosition(list, index, x, y) \
    ((BOOL)NT31_LISTVIEW_SEND(list, LVM_SETITEMPOSITION, (int)(index), MAKELPARAM((x), (y))))
#define ListView_GetItemPosition(list, index, point) \
    ((BOOL)NT31_LISTVIEW_SEND(list, LVM_GETITEMPOSITION, (int)(index), (POINT *)(point)))
#define ListView_GetStringWidth(list, text) ((int)NT31_LISTVIEW_SEND(list, LVM_GETSTRINGWIDTH, 0, (LPCTSTR)(text)))
#define ListView_HitTest(list, information) ((int)NT31_LISTVIEW_SEND(list, LVM_HITTEST, 0, (LV_HITTESTINFO *)(information)))
#define ListView_EnsureVisible(list, index, partial) \
    ((BOOL)NT31_LISTVIEW_SEND(list, LVM_ENSUREVISIBLE, (int)(index), MAKELPARAM((partial), 0)))
#define ListView_Scroll(list, dx, dy) ((BOOL)NT31_LISTVIEW_SEND(list, LVM_SCROLL, (int)(dx), (int)(dy)))
#define ListView_RedrawItems(list, first, last) \
    ((BOOL)NT31_LISTVIEW_SEND(list, LVM_REDRAWITEMS, (int)(first), (int)(last)))
#define ListView_Arrange(list, code) ((BOOL)NT31_LISTVIEW_SEND(list, LVM_ARRANGE, (UINT)(code), 0))
#define ListView_EditLabel(list, index) ((HWND)NT31_LISTVIEW_SEND(list, LVM_EDITLABEL, (int)(index), 0))
#define ListView_GetEditControl(list) ((HWND)NT31_LISTVIEW_SEND(list, LVM_GETEDITCONTROL, 0, 0))
#define ListView_GetColumn(list, index, column) \
    ((BOOL)NT31_LISTVIEW_SEND(list, LVM_GETCOLUMN, (int)(index), (LV_COLUMN *)(column)))
#define ListView_SetColumn(list, index, column) \
    ((BOOL)NT31_LISTVIEW_SEND(list, LVM_SETCOLUMN, (int)(index), (const LV_COLUMN *)(column)))
#define ListView_InsertColumn(list, index, column) \
    ((int)NT31_LISTVIEW_SEND(list, LVM_INSERTCOLUMN, (int)(index), (const LV_COLUMN *)(column)))
#define ListView_DeleteColumn(list, index) ((BOOL)NT31_LISTVIEW_SEND(list, LVM_DELETECOLUMN, (int)(index), 0))
#define ListView_GetColumnWidth(list, index) ((int)NT31_LISTVIEW_SEND(list, LVM_GETCOLUMNWIDTH, (int)(index), 0))
#define ListView_SetColumnWidth(list, index, width) \
    ((BOOL)NT31_LISTVIEW_SEND(list, LVM_SETCOLUMNWIDTH, (int)(index), MAKELPARAM((width), 0)))
#define ListView_GetHeader(list) ((HWND)NT31_LISTVIEW_SEND(list, LVM_GETHEADER, 0, 0))
#define ListView_CreateDragImage(list, index, point) \
    ((HIMAGELIST)NT31_LISTVIEW_SEND(list, LVM_CREATEDRAGIMAGE, (int)(index), (LPPOINT)(point)))
#define ListView_GetViewRect(list, rectangle) ((BOOL)NT31_LISTVIEW_SEND(list, LVM_GETVIEWRECT, 0, (RECT *)(rectangle)))
#define ListView_GetTopIndex(list) ((int)NT31_LISTVIEW_SEND(list, LVM_GETTOPINDEX, 0, 0))
#define ListView_GetCountPerPage(list) ((int)NT31_LISTVIEW_SEND(list, LVM_GETCOUNTPERPAGE, 0, 0))
#define ListView_GetOrigin(list, point) ((BOOL)NT31_LISTVIEW_SEND(list, LVM_GETORIGIN, 0, (POINT *)(point)))
#define ListView_Update(list, index) ((BOOL)NT31_LISTVIEW_SEND(list, LVM_UPDATE, (int)(index), 0))
#define ListView_SetItemState(list, index, data, mask)                     \
    {                                                                    \
        LV_ITEM nt31_item_;                                               \
        nt31_item_.stateMask = (mask);                                    \
        nt31_item_.state = (data);                                        \
        NT31_LISTVIEW_SEND(list, LVM_SETITEMSTATE, (int)(index), &nt31_item_); \
    }
#define ListView_SetCheckState(list, index, check) \
    ListView_SetItemState(list, index, INDEXTOSTATEIMAGEMASK((check) ? 2 : 1), LVIS_STATEIMAGEMASK)
#define ListView_GetItemState(list, index, mask) \
    ((UINT)NT31_LISTVIEW_SEND(list, LVM_GETITEMSTATE, (int)(index), (UINT)(mask)))
#define ListView_GetCheckState(list, index) \
    ((((UINT)NT31_LISTVIEW_SEND(list, LVM_GETITEMSTATE, (int)(index), LVIS_STATEIMAGEMASK)) >> 12) - 1)
#define ListView_GetItemText(list, index, sub_item, text, length)              \
    {                                                                        \
        LV_ITEM nt31_item_;                                                   \
        nt31_item_.iSubItem = (sub_item);                                     \
        nt31_item_.cchTextMax = (length);                                     \
        nt31_item_.pszText = (text);                                          \
        NT31_LISTVIEW_SEND(list, LVM_GETITEMTEXT, (int)(index), &nt31_item_); \
    }
#define ListView_SetItemText(list, index, sub_item, text)                      \
    {                                                                        \
        LV_ITEM nt31_item_;                                                   \
        nt31_item_.iSubItem = (sub_item);                                     \
        nt31_item_.pszText = (text);                                          \
        NT31_LISTVIEW_SEND(list, LVM_SETITEMTEXT, (int)(index), &nt31_item_); \
    }
#define ListView_SetItemCount(list, count) NT31_LISTVIEW_SEND(list, LVM_SETITEMCOUNT, (count), 0)
#define ListView_SetItemCountEx(list, count, flags) NT31_LISTVIEW_SEND(list, LVM_SETITEMCOUNT, (count), (flags))
#define ListView_SortItems(list, compare, data) \
    ((BOOL)NT31_LISTVIEW_SEND(list, LVM_SORTITEMS, (LPARAM)(data), (PFNLVCOMPARE)(compare)))
#define ListView_GetSelectedCount(list) ((UINT)NT31_LISTVIEW_SEND(list, LVM_GETSELECTEDCOUNT, 0, 0))
#define ListView_GetISearchString(list, text) ((BOOL)NT31_LISTVIEW_SEND(list, LVM_GETISEARCHSTRING, 0, (LPTSTR)(text)))
#define ListView_SetExtendedListViewStyle(list, style) \
    ((DWORD)NT31_LISTVIEW_SEND(list, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, (style)))
#define ListView_SetExtendedListViewStyleEx(list, mask, style) \
    ((DWORD)NT31_LISTVIEW_SEND(list, LVM_SETEXTENDEDLISTVIEWSTYLE, (mask), (style)))
#define ListView_GetExtendedListViewStyle(list) ((DWORD)NT31_LISTVIEW_SEND(list, LVM_GETEXTENDEDLISTVIEWSTYLE, 0, 0))
#define ListView_GetSubItemRect(list, index, sub_item, code, rectangle)                       \
    ((BOOL)NT31_LISTVIEW_SEND(list, LVM_GETSUBITEMRECT, (int)(index),                        \
                              ((rectangle) ? ((((RECT *)(rectangle))->top = (sub_item)),     \
                                              (((RECT *)(rectangle))->left = (code)),        \
                                              (LPARAM)(rectangle))                          \
                                           : 0)))
#define ListView_SubItemHitTest(list, information) \
    ((int)NT31_LISTVIEW_SEND(list, LVM_SUBITEMHITTEST, 0, (LPLVHITTESTINFO)(information)))
#define ListView_SetColumnOrderArray(list, count, order) \
    ((BOOL)NT31_LISTVIEW_SEND(list, LVM_SETCOLUMNORDERARRAY, (count), (LPINT)(order)))
#define ListView_GetColumnOrderArray(list, count, order) \
    ((BOOL)NT31_LISTVIEW_SEND(list, LVM_GETCOLUMNORDERARRAY, (count), (LPINT)(order)))
#define ListView_SetHotItem(list, index) ((int)NT31_LISTVIEW_SEND(list, LVM_SETHOTITEM, (int)(index), 0))
#define ListView_GetHotItem(list) ((int)NT31_LISTVIEW_SEND(list, LVM_GETHOTITEM, 0, 0))
#define ListView_GetSelectionMark(list) ((int)NT31_LISTVIEW_SEND(list, LVM_GETSELECTIONMARK, 0, 0))
#define ListView_SetSelectionMark(list, index) ((int)NT31_LISTVIEW_SEND(list, LVM_SETSELECTIONMARK, 0, (index)))
#define ListView_SetUnicodeFormat(list, unicode) \
    ((BOOL)NT31_LISTVIEW_SEND(list, LVM_SETUNICODEFORMAT, (BOOL)(unicode), 0))
#define ListView_GetUnicodeFormat(list) ((BOOL)NT31_LISTVIEW_SEND(list, LVM_GETUNICODEFORMAT, 0, 0))

#ifdef UNICODE
#define WC_LISTVIEW WC_LISTVIEWW
#define LVM_GETITEM LVM_GETITEMW
#define LVM_SETITEM LVM_SETITEMW
#define LVM_INSERTITEM LVM_INSERTITEMW
#define LVM_FINDITEM LVM_FINDITEMW
#define LVM_GETSTRINGWIDTH LVM_GETSTRINGWIDTHW
#define LVM_EDITLABEL LVM_EDITLABELW
#define LVM_GETCOLUMN LVM_GETCOLUMNW
#define LVM_SETCOLUMN LVM_SETCOLUMNW
#define LVM_INSERTCOLUMN LVM_INSERTCOLUMNW
#define LVM_GETITEMTEXT LVM_GETITEMTEXTW
#define LVM_SETITEMTEXT LVM_SETITEMTEXTW
#define LVM_GETISEARCHSTRING LVM_GETISEARCHSTRINGW
#define LVN_BEGINLABELEDIT LVN_BEGINLABELEDITW
#define LVN_ENDLABELEDIT LVN_ENDLABELEDITW
#define LVN_GETDISPINFO LVN_GETDISPINFOW
#define LVN_SETDISPINFO LVN_SETDISPINFOW
#define LVN_ODFINDITEM LVN_ODFINDITEMW
#define LVN_GETINFOTIP LVN_GETINFOTIPW
typedef LVITEMW LVITEM, *LPLVITEM, LV_ITEM;
typedef LVCOLUMNW LVCOLUMN, *LPLVCOLUMN, LV_COLUMN;
typedef LVFINDINFOW LVFINDINFO, *LPFINDINFO, LV_FINDINFO;
typedef NMLVDISPINFOW NMLVDISPINFO, *LPNMLVDISPINFO, LV_DISPINFO;
#else
#define WC_LISTVIEW WC_LISTVIEWA
#define LVM_GETITEM LVM_GETITEMA
#define LVM_SETITEM LVM_SETITEMA
#define LVM_INSERTITEM LVM_INSERTITEMA
#define LVM_FINDITEM LVM_FINDITEMA
#define LVM_GETSTRINGWIDTH LVM_GETSTRINGWIDTHA
#define LVM_EDITLABEL LVM_EDITLABELA
#define LVM_GETCOLUMN LVM_GETCOLUMNA
#define LVM_SETCOLUMN LVM_SETCOLUMNA
#define LVM_INSERTCOLUMN LVM_INSERTCOLUMNA
#define LVM_GETITEMTEXT LVM_GETITEMTEXTA
#define LVM_SETITEMTEXT LVM_SETITEMTEXTA
#define LVM_GETISEARCHSTRING LVM_GETISEARCHSTRINGA
#define LVN_BEGINLABELEDIT LVN_BEGINLABELEDITA
#define LVN_ENDLABELEDIT LVN_ENDLABELEDITA
#define LVN_GETDISPINFO LVN_GETDISPINFOA
#define LVN_SETDISPINFO LVN_SETDISPINFOA
#define LVN_ODFINDITEM LVN_ODFINDITEMA
#define LVN_GETINFOTIP LVN_GETINFOTIPA
typedef LVITEMA LVITEM, *LPLVITEM, LV_ITEM;
typedef LVCOLUMNA LVCOLUMN, *LPLVCOLUMN, LV_COLUMN;
typedef LVFINDINFOA LVFINDINFO, *LPFINDINFO, LV_FINDINFO;
typedef NMLVDISPINFOA NMLVDISPINFO, *LPNMLVDISPINFO, LV_DISPINFO;
#endif
#endif
