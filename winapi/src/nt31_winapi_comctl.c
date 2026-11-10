/* ComboBoxEx32 and the toolbar of comctl32.dll 4.70 for an older
   comctl32.dll: the combo box has no images, and the toolbar procedure
   turns image lists, text pointers and Unicode messages into those of the
   toolbar of Windows 95. */
#include <windows.h>
#include <commctrl.h>
#include <string.h>

#include "nt31_winapi_lookup.h"

#define CLASS_NAME L"ComboBoxEx32"
#define INDENT_SPACES 2

struct comboex {
    HWND combo;
    HWND edit;
    WNDPROC edit_procedure;
    HIMAGELIST images;
    DWORD extended_style;
    int drop_height;
    int closed_height;
    BOOL edit_changed;
    BOOL unicode;
    BOOL raised;
};

/* The data of a list item: CB_SETITEMDATA of the inner combo box points
   to it. */
struct item {
    LPARAM lParam;
    int indent;
};

static struct comboex *data_of(HWND window) { return (struct comboex *)GetWindowLongW(window, 0); }

static struct item *item_of(struct comboex *box, int index) {
    LRESULT data = SendMessageW(box->combo, CB_GETITEMDATA, index, 0);
    return data == CB_ERR ? NULL : (struct item *)data;
}

static void free_item(struct comboex *box, int index) {
    struct item *item = item_of(box, index);
    if (item != NULL)
        HeapFree(GetProcessHeap(), 0, item);
}

static void free_items(struct comboex *box) {
    int count = (int)SendMessageW(box->combo, CB_GETCOUNT, 0, 0);
    int index;
    for (index = 0; index < count; index++)
        free_item(box, index);
}

static LRESULT insert(struct comboex *box, int index, LPCWSTR text, int indent, LPARAM lParam) {
    struct item *item = (struct item *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(struct item));
    WCHAR shown[CBEMAXSTRLEN];
    int spaces = indent * INDENT_SPACES, length = 0;
    LRESULT result;
    if (item == NULL)
        return CB_ERRSPACE;
    item->lParam = lParam;
    item->indent = indent;
    while (length < spaces && length < CBEMAXSTRLEN - 1)
        shown[length++] = L' ';
    if (text != NULL && text != LPSTR_TEXTCALLBACKW)
        lstrcpynW(shown + length, text, CBEMAXSTRLEN - length);
    else
        shown[length] = 0;
    result = SendMessageW(box->combo, CB_INSERTSTRING, index, (LPARAM)shown);
    if (result < 0)
        HeapFree(GetProcessHeap(), 0, item);
    else
        SendMessageW(box->combo, CB_SETITEMDATA, result, (LPARAM)item);
    return result;
}

static LRESULT insert_item(struct comboex *box, const COMBOBOXEXITEMW *item) {
    return insert(box, (int)item->iItem, (item->mask & CBEIF_TEXT) ? item->pszText : NULL,
                  (item->mask & CBEIF_INDENT) ? item->iIndent : 0, (item->mask & CBEIF_LPARAM) ? item->lParam : 0);
}

static BOOL get_item(struct comboex *box, COMBOBOXEXITEMW *item) {
    struct item *data;
    if (item->iItem < 0) {
        if (item->mask & CBEIF_TEXT)
            GetWindowTextW(box->combo, item->pszText, item->cchTextMax);
        return TRUE;
    }
    data = item_of(box, (int)item->iItem);
    if (data == NULL)
        return FALSE;
    if (item->mask & CBEIF_TEXT) {
        WCHAR shown[CBEMAXSTRLEN + 1];
        int skip = data->indent * INDENT_SPACES;
        if (SendMessageW(box->combo, CB_GETLBTEXTLEN, item->iItem, 0) > CBEMAXSTRLEN)
            return FALSE;
        SendMessageW(box->combo, CB_GETLBTEXT, item->iItem, (LPARAM)shown);
        if (skip > lstrlenW(shown))
            skip = lstrlenW(shown);
        lstrcpynW(item->pszText, shown + skip, item->cchTextMax);
    }
    if (item->mask & CBEIF_INDENT)
        item->iIndent = data->indent;
    if (item->mask & CBEIF_LPARAM)
        item->lParam = data->lParam;
    if (item->mask & CBEIF_IMAGE)
        item->iImage = 0;
    if (item->mask & CBEIF_SELECTEDIMAGE)
        item->iSelectedImage = 0;
    if (item->mask & CBEIF_OVERLAY)
        item->iOverlay = 0;
    return TRUE;
}

static BOOL set_item(struct comboex *box, const COMBOBOXEXITEMW *item) {
    struct item *data;
    COMBOBOXEXITEMW merged;
    WCHAR text[CBEMAXSTRLEN];
    int selection;
    if (item->iItem < 0) {
        if (item->mask & CBEIF_TEXT)
            SetWindowTextW(box->combo, item->pszText != LPSTR_TEXTCALLBACKW ? item->pszText : L"");
        return TRUE;
    }
    data = item_of(box, (int)item->iItem);
    if (data == NULL)
        return FALSE;
    merged.mask = CBEIF_TEXT | CBEIF_INDENT | CBEIF_LPARAM;
    merged.iItem = item->iItem;
    merged.pszText = text;
    merged.cchTextMax = CBEMAXSTRLEN;
    if (!get_item(box, &merged))
        return FALSE;
    if (item->mask & CBEIF_TEXT)
        merged.pszText = item->pszText;
    if (item->mask & CBEIF_INDENT)
        merged.iIndent = item->iIndent;
    if (item->mask & CBEIF_LPARAM)
        merged.lParam = item->lParam;
    selection = (int)SendMessageW(box->combo, CB_GETCURSEL, 0, 0);
    free_item(box, (int)item->iItem);
    SendMessageW(box->combo, CB_DELETESTRING, item->iItem, 0);
    if (insert_item(box, &merged) < 0)
        return FALSE;
    if (selection == item->iItem)
        SendMessageW(box->combo, CB_SETCURSEL, selection, 0);
    return TRUE;
}

/* COMBOBOXEXITEMA in COMBOBOXEXITEMW, with the text in `text`. */
static void widen(const COMBOBOXEXITEMA *in, COMBOBOXEXITEMW *out, WCHAR *text) {
    out->mask = in->mask;
    out->iItem = in->iItem;
    out->iImage = in->iImage;
    out->iSelectedImage = in->iSelectedImage;
    out->iOverlay = in->iOverlay;
    out->iIndent = in->iIndent;
    out->lParam = in->lParam;
    out->cchTextMax = CBEMAXSTRLEN;
    out->pszText = text;
    text[0] = 0;
    if ((in->mask & CBEIF_TEXT) && in->pszText != NULL && in->pszText != LPSTR_TEXTCALLBACKA)
        MultiByteToWideChar(CP_ACP, 0, in->pszText, -1, text, CBEMAXSTRLEN);
}

static BOOL get_item_a(struct comboex *box, COMBOBOXEXITEMA *item) {
    COMBOBOXEXITEMW wide;
    WCHAR text[CBEMAXSTRLEN];
    widen(item, &wide, text);
    if (!get_item(box, &wide))
        return FALSE;
    if ((item->mask & CBEIF_TEXT) && item->cchTextMax > 0) {
        if (!WideCharToMultiByte(CP_ACP, 0, text, -1, item->pszText, item->cchTextMax, NULL, NULL))
            item->pszText[item->cchTextMax - 1] = 0;
    }
    item->iIndent = wide.iIndent;
    item->lParam = wide.lParam;
    item->iImage = wide.iImage;
    item->iSelectedImage = wide.iSelectedImage;
    item->iOverlay = wide.iOverlay;
    return TRUE;
}

static LRESULT notify(HWND window, NMHDR *header, UINT code) {
    header->hwndFrom = window;
    header->idFrom = GetDlgCtrlID(window);
    header->code = code;
    return SendMessageW(GetParent(window), WM_NOTIFY, header->idFrom, (LPARAM)header);
}

/* CBEN_ENDEDIT for the reason `why`; TRUE: the parent refused the end. */
static BOOL end_edit(HWND window, struct comboex *box, int why) {
    BOOL refused;
    int selection = (int)SendMessageW(box->combo, CB_GETCURSEL, 0, 0);
    if (box->unicode) {
        NMCBEENDEDITW information;
        information.fChanged = box->edit_changed;
        information.iNewSelection = selection;
        information.iWhy = why;
        GetWindowTextW(box->combo, information.szText, CBEMAXSTRLEN);
        refused = notify(window, &information.hdr, CBEN_ENDEDITW) != 0;
    } else {
        NMCBEENDEDITA information;
        information.fChanged = box->edit_changed;
        information.iNewSelection = selection;
        information.iWhy = why;
        GetWindowTextA(box->combo, information.szText, CBEMAXSTRLEN);
        refused = notify(window, &information.hdr, CBEN_ENDEDITA) != 0;
    }
    box->edit_changed = FALSE;
    return refused;
}

static LRESULT CALLBACK edit_procedure(HWND edit, UINT message, WPARAM wParam, LPARAM lParam) {
    HWND window = GetParent(GetParent(edit));
    struct comboex *box = data_of(window);
    if (box == NULL)
        return DefWindowProcW(edit, message, wParam, lParam);
    switch (message) {
    case WM_KEYDOWN:
        if (wParam == VK_RETURN || wParam == VK_ESCAPE) {
            end_edit(window, box, wParam == VK_RETURN ? CBENF_RETURN : CBENF_ESCAPE);
            return 0;
        }
        break;
    case WM_CHAR:
        if (wParam == VK_RETURN || wParam == VK_ESCAPE)
            return 0;
        break;
    case WM_SETFOCUS: {
        NMHDR header;
        notify(window, &header, CBEN_BEGINEDIT);
        break;
    }
    case WM_KILLFOCUS:
        if (box->edit_changed)
            end_edit(window, box, CBENF_KILLFOCUS);
        break;
    }
    return CallWindowProcW(box->edit_procedure, edit, message, wParam, lParam);
}

static LRESULT CALLBACK comboex_procedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    struct comboex *box = data_of(window);
    if (message >= CB_GETEDITSEL && message < CB_MSGMAX && box != NULL) {
        switch (message) {
        case CB_ADDSTRING:
            return insert(box, -1, (LPCWSTR)lParam, 0, 0);
        case CB_INSERTSTRING:
            return insert(box, (int)wParam, (LPCWSTR)lParam, 0, 0);
        case CB_DELETESTRING:
            free_item(box, (int)wParam);
            return SendMessageW(box->combo, CB_DELETESTRING, wParam, 0);
        case CB_RESETCONTENT:
            free_items(box);
            return SendMessageW(box->combo, CB_RESETCONTENT, 0, 0);
        case CB_GETITEMDATA: {
            struct item *item = item_of(box, (int)wParam);
            return item == NULL ? CB_ERR : item->lParam;
        }
        case CB_SETITEMDATA: {
            struct item *item = item_of(box, (int)wParam);
            if (item == NULL)
                return CB_ERR;
            item->lParam = lParam;
            return TRUE;
        }
        }
        return SendMessageW(box->combo, message, wParam, lParam);
    }
    switch (message) {
    case WM_NCCREATE: {
        CREATESTRUCTW *create = (CREATESTRUCTW *)lParam;
        box = (struct comboex *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(struct comboex));
        if (box == NULL)
            return FALSE;
        box->drop_height = create->cy;
        box->unicode = IsWindowUnicode(create->hwndParent);
        SetWindowLongW(window, 0, (LONG)box);
        SetWindowLongW(window, GWL_STYLE, create->style & ~WS_BORDER);
        break;
    }
    case WM_CREATE: {
        CREATESTRUCTW *create = (CREATESTRUCTW *)lParam;
        DWORD kind = create->style & (CBS_SIMPLE | CBS_DROPDOWN | CBS_DROPDOWNLIST);
        RECT rectangle;
        box->combo = CreateWindowExW(0, L"COMBOBOX", NULL,
                                     WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_TABSTOP | (kind ? kind : CBS_DROPDOWN) |
                                         (create->style & (CBS_AUTOHSCROLL | CBS_NOINTEGRALHEIGHT | CBS_DISABLENOSCROLL)),
                                     0, 0, create->cx, box->drop_height, window, (HMENU)create->hMenu,
                                     create->hInstance, NULL);
        if (box->combo == NULL)
            return -1;
        SendMessageW(box->combo, WM_SETFONT,
                     (WPARAM)GetStockObject(LOBYTE(LOWORD(GetVersion())) >= 4 ? DEFAULT_GUI_FONT : SYSTEM_FONT), 0);
        GetWindowRect(box->combo, &rectangle);
        box->closed_height = rectangle.bottom - rectangle.top;
        box->edit = GetWindow(box->combo, GW_CHILD);
        if (box->edit != NULL)
            box->edit_procedure = (WNDPROC)SetWindowLongW(box->edit, GWL_WNDPROC, (LONG)edit_procedure);
        SetWindowPos(window, NULL, 0, 0, create->cx, box->closed_height, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;
    }
    case WM_WINDOWPOSCHANGING:
        if (box != NULL && box->closed_height != 0)
            ((WINDOWPOS *)lParam)->cy = box->closed_height;
        break;
    case WM_WINDOWPOSCHANGED:
        /* Above the siblings: a program puts the control on its toolbar,
           which later versions do with a rebar. */
        if (box != NULL && !box->raised) {
            box->raised = TRUE;
            SetWindowPos(window, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }
        break;
    case WM_SIZE:
        if (box != NULL && box->combo != NULL)
            MoveWindow(box->combo, 0, 0, LOWORD(lParam), box->drop_height, TRUE);
        return 0;
    case WM_COMMAND:
        if (box != NULL && (HWND)lParam == box->combo) {
            UINT code = HIWORD(wParam);
            if (code == CBN_EDITCHANGE)
                box->edit_changed = TRUE;
            else if (code == CBN_DROPDOWN && box->edit_changed)
                end_edit(window, box, CBENF_DROPDOWN);
            return SendMessageW(GetParent(window), WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(window), code),
                                (LPARAM)window);
        }
        break;
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
        return SendMessageW(GetParent(window), message, wParam, lParam);
    case WM_SETFOCUS:
        if (box != NULL && box->combo != NULL)
            SetFocus(box->combo);
        return 0;
    case WM_ENABLE:
        if (box != NULL && box->combo != NULL)
            EnableWindow(box->combo, (BOOL)wParam);
        return 0;
    case WM_SETFONT:
    case WM_GETFONT:
    case WM_SETTEXT:
    case WM_GETTEXT:
    case WM_GETTEXTLENGTH:
        if (box != NULL && box->combo != NULL)
            return SendMessageW(box->combo, message, wParam, lParam);
        break;
    case CBEM_INSERTITEMW:
        return box ? insert_item(box, (const COMBOBOXEXITEMW *)lParam) : -1;
    case CBEM_INSERTITEMA: {
        COMBOBOXEXITEMW wide;
        WCHAR text[CBEMAXSTRLEN];
        if (box == NULL)
            return -1;
        widen((const COMBOBOXEXITEMA *)lParam, &wide, text);
        return insert_item(box, &wide);
    }
    case CBEM_SETITEMW:
        return box ? set_item(box, (const COMBOBOXEXITEMW *)lParam) : FALSE;
    case CBEM_SETITEMA: {
        COMBOBOXEXITEMW wide;
        WCHAR text[CBEMAXSTRLEN];
        if (box == NULL)
            return FALSE;
        widen((const COMBOBOXEXITEMA *)lParam, &wide, text);
        return set_item(box, &wide);
    }
    case CBEM_GETITEMW:
        return box ? get_item(box, (COMBOBOXEXITEMW *)lParam) : FALSE;
    case CBEM_GETITEMA:
        return box ? get_item_a(box, (COMBOBOXEXITEMA *)lParam) : FALSE;
    case CBEM_GETEDITCONTROL:
        return box ? (LRESULT)box->edit : 0;
    case CBEM_GETCOMBOCONTROL:
        return box ? (LRESULT)box->combo : 0;
    case CBEM_SETIMAGELIST: {
        HIMAGELIST old = box ? box->images : NULL;
        if (box != NULL)
            box->images = (HIMAGELIST)lParam;
        return (LRESULT)old;
    }
    case CBEM_GETIMAGELIST:
        return box ? (LRESULT)box->images : 0;
    case CBEM_SETEXSTYLE:
    case CBEM_SETEXTENDEDSTYLE: {
        DWORD old = box ? box->extended_style : 0;
        DWORD mask = (message == CBEM_SETEXTENDEDSTYLE && wParam != 0) ? (DWORD)wParam : 0xffffffff;
        if (box != NULL)
            box->extended_style = (old & ~mask) | ((DWORD)lParam & mask);
        return old;
    }
    case CBEM_GETEXTENDEDSTYLE:
        return box ? box->extended_style : 0;
    case CBEM_HASEDITCHANGED:
        return box ? box->edit_changed : FALSE;
    case CCM_SETUNICODEFORMAT: {
        BOOL old = box ? box->unicode : FALSE;
        if (box != NULL)
            box->unicode = (BOOL)wParam;
        return old;
    }
    case CCM_GETUNICODEFORMAT:
        return box ? box->unicode : FALSE;
    case WM_DESTROY:
        if (box != NULL && box->combo != NULL)
            free_items(box);
        return 0;
    case WM_NCDESTROY:
        if (box != NULL) {
            SetWindowLongW(window, 0, 0);
            HeapFree(GetProcessHeap(), 0, box);
        }
        break;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

/* Registers ComboBoxEx32 if the system does not have the class. */
static void register_comboex(void) {
    WNDCLASSW information;
    if (GetClassInfoW(NULL, CLASS_NAME, &information) || GetClassInfoW(GetModuleHandleW(NULL), CLASS_NAME, &information))
        return;
    ZeroMemory(&information, sizeof(information));
    information.style = CS_GLOBALCLASS | CS_DBLCLKS;
    information.lpfnWndProc = comboex_procedure;
    information.cbWndExtra = sizeof(struct comboex *);
    information.hInstance = GetModuleHandleW(NULL);
    information.hCursor = LoadCursor(NULL, IDC_ARROW);
    information.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    information.lpszClassName = CLASS_NAME;
    RegisterClassW(&information);
}

/* --- Toolbar --- */

#define TOOLBAR_PROPERTY L"nt31_winapi_toolbar"

struct toolbar {
    WNDPROC procedure;
    HIMAGELIST images;
    int *bitmap_of_image;
    int image_slots;
    HBITMAP *bitmaps;
    int bitmap_count;
    DWORD extended_style;
    BOOL nt31; /* the toolbar of comctl32.dll of Windows NT 3.1 */
};

static WNDPROC toolbar_class_procedure;

static struct toolbar *toolbar_of(HWND window) { return (struct toolbar *)GetPropW(window, TOOLBAR_PROPERTY); }

static struct toolbar *attach_toolbar(HWND window, WNDPROC procedure) {
    struct toolbar *bar = (struct toolbar *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(struct toolbar));
    if (bar == NULL)
        return NULL;
    bar->procedure = procedure;
    SetPropW(window, TOOLBAR_PROPERTY, (HANDLE)bar);
    return bar;
}

static void forget_images(struct toolbar *bar) {
    if (bar->bitmap_of_image != NULL)
        HeapFree(GetProcessHeap(), 0, bar->bitmap_of_image);
    bar->bitmap_of_image = NULL;
    bar->image_slots = 0;
}

static void detach_toolbar(HWND window, struct toolbar *bar) {
    int index;
    RemovePropW(window, TOOLBAR_PROPERTY);
    forget_images(bar);
    for (index = 0; index < bar->bitmap_count; index++)
        DeleteObject(bar->bitmaps[index]);
    if (bar->bitmaps != NULL)
        HeapFree(GetProcessHeap(), 0, bar->bitmaps);
    HeapFree(GetProcessHeap(), 0, bar);
}

/* The toolbar of Windows NT 3.1: buttons without data and text index, and
   other numbers for the messages from TB_BUTTONCOUNT on. */
typedef struct {
    int iBitmap;
    int idCommand;
    BYTE fsState;
    BYTE fsStyle;
    BYTE reserved[2];
    int idsHelp;
} NT31_TBBUTTON;

#define NT31_TB_BUTTONCOUNT (WM_USER + 25)
#define NT31_TB_COMMANDTOINDEX (WM_USER + 26)
#define NT31_TB_GETBUTTONRECT (WM_USER + 27)
#define NT31_TB_SAVERESTORE (WM_USER + 28)
#define NT31_TB_CUSTOMIZE (WM_USER + 29)

static NT31_TBBUTTON *nt31_buttons(const TBBUTTON *buttons, int count, UINT size) {
    NT31_TBBUTTON *result = (NT31_TBBUTTON *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY,
                                                       (count > 0 ? count : 1) * sizeof(NT31_TBBUTTON));
    int index;
    if (result == NULL)
        return NULL;
    for (index = 0; index < count; index++) {
        const TBBUTTON *button = (const TBBUTTON *)((const BYTE *)buttons + index * size);
        result[index].iBitmap = button->iBitmap;
        result[index].idCommand = button->idCommand;
        result[index].fsState = button->fsState;
        result[index].fsStyle = button->fsStyle;
    }
    return result;
}

static LRESULT send_nt31(HWND window, struct toolbar *bar, UINT message, WPARAM wParam, LPARAM lParam) {
    WNDPROC old = bar->procedure;
    switch (message) {
    case TB_ADDBUTTONSA:
    case TB_ADDBUTTONSW:
    case TB_INSERTBUTTONA:
    case TB_INSERTBUTTONW: {
        BOOL add = message == TB_ADDBUTTONSA || message == TB_ADDBUTTONSW;
        NT31_TBBUTTON *buttons = nt31_buttons((const TBBUTTON *)lParam, add ? (int)wParam : 1, sizeof(TBBUTTON));
        LRESULT result;
        if (buttons == NULL)
            return FALSE;
        result = CallWindowProcW(old, window, add ? TB_ADDBUTTONSA : TB_INSERTBUTTONA, wParam, (LPARAM)buttons);
        HeapFree(GetProcessHeap(), 0, buttons);
        return result;
    }
    case TB_GETBUTTON: {
        NT31_TBBUTTON button;
        TBBUTTON *result = (TBBUTTON *)lParam;
        if (result == NULL || !CallWindowProcW(old, window, TB_GETBUTTON, wParam, (LPARAM)&button))
            return FALSE;
        memset(result, 0, sizeof(*result));
        result->iBitmap = button.iBitmap;
        result->idCommand = button.idCommand;
        result->fsState = button.fsState;
        result->fsStyle = button.fsStyle;
        return TRUE;
    }
    case TB_ADDBITMAP: {
        /* lParam is hInst and the ID in the words of one value: only a
           bitmap handle that fits into the high word is possible. */
        const TBADDBITMAP *add = (const TBADDBITMAP *)lParam;
        if (add == NULL || add->hInst != NULL || add->nID > 0xFFFF)
            return -1;
        return CallWindowProcW(old, window, TB_ADDBITMAP, wParam, MAKELONG(0, add->nID));
    }
    case TB_BUTTONCOUNT:
        return CallWindowProcW(old, window, NT31_TB_BUTTONCOUNT, wParam, lParam);
    case TB_COMMANDTOINDEX:
        return CallWindowProcW(old, window, NT31_TB_COMMANDTOINDEX, wParam, lParam);
    case TB_GETITEMRECT:
        return CallWindowProcW(old, window, NT31_TB_GETBUTTONRECT, wParam, lParam);
    case TB_SAVERESTOREA:
        return CallWindowProcW(old, window, NT31_TB_SAVERESTORE, wParam, lParam);
    case TB_CUSTOMIZE:
        return CallWindowProcW(old, window, NT31_TB_CUSTOMIZE, wParam, lParam);
    case TB_AUTOSIZE:
        return CallWindowProcW(old, window, WM_SIZE, 0, 0);
    case TB_BUTTONSTRUCTSIZE:
        return 0;
    }
    /* Later messages: the numbers from TB_BUTTONCOUNT on have other
       meanings for this toolbar, or none. */
    if (message >= TB_BUTTONCOUNT && message < WM_USER + 0x100)
        return 0;
    return CallWindowProcW(old, window, message, wParam, lParam);
}

static LRESULT send_old(HWND window, struct toolbar *bar, UINT message, WPARAM wParam, LPARAM lParam) {
    if (bar->nt31)
        return send_nt31(window, bar, message, wParam, lParam);
    return CallWindowProcW(bar->procedure, window, message, wParam, lParam);
}

static void *grow(void *block, int count, int size) {
    return block == NULL ? HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, count * size)
                         : HeapReAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, block, count * size);
}

/* The bitmap index of the toolbar for an image of the image list: the image
   on the colour of the buttons, added as a bitmap of its own. */
static int bitmap_for_image(HWND window, struct toolbar *bar, int image) {
    int width, height, slots, result;
    HDC screen, dc;
    HBITMAP bitmap, *bitmaps;
    HGDIOBJ old;
    HBRUSH face;
    RECT area;
    TBADDBITMAP add;
    if (image < 0 || image >= ImageList_GetImageCount(bar->images) ||
        !ImageList_GetIconSize(bar->images, &width, &height))
        return image;
    if (image >= bar->image_slots) {
        int *map;
        slots = image + 8;
        map = (int *)grow(bar->bitmap_of_image, slots, sizeof(int));
        if (map == NULL)
            return image;
        for (result = bar->image_slots; result < slots; result++)
            map[result] = -1;
        bar->bitmap_of_image = map;
        bar->image_slots = slots;
    }
    if (bar->bitmap_of_image[image] >= 0)
        return bar->bitmap_of_image[image];
    bitmaps = (HBITMAP *)grow(bar->bitmaps, bar->bitmap_count + 1, sizeof(HBITMAP));
    if (bitmaps == NULL)
        return image;
    bar->bitmaps = bitmaps;
    screen = GetDC(NULL);
    dc = CreateCompatibleDC(screen);
    bitmap = CreateCompatibleBitmap(screen, width, height);
    ReleaseDC(NULL, screen);
    old = SelectObject(dc, bitmap);
    SetRect(&area, 0, 0, width, height);
    face = CreateSolidBrush(GetSysColor(COLOR_BTNFACE));
    FillRect(dc, &area, face);
    DeleteObject(face);
    ImageList_Draw(bar->images, image, dc, 0, 0, ILD_TRANSPARENT);
    SelectObject(dc, old);
    DeleteDC(dc);
    add.hInst = NULL;
    add.nID = (UINT_PTR)bitmap;
    result = (int)send_old(window, bar, TB_ADDBITMAP, 1, (LPARAM)&add);
    if (result < 0) {
        DeleteObject(bitmap);
        return image;
    }
    bar->bitmaps[bar->bitmap_count++] = bitmap;
    bar->bitmap_of_image[image] = result;
    return result;
}

/* A text pointer of a button as the index of a string of the toolbar. */
static INT_PTR string_index(HWND window, struct toolbar *bar, INT_PTR text, BOOL wide) {
    INT_PTR result;
    int length;
    if ((text >> 16) == 0)
        return text;
    if (wide) {
        WCHAR *copy;
        length = lstrlenW((LPCWSTR)text);
        copy = (WCHAR *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (length + 2) * sizeof(WCHAR));
        if (copy == NULL)
            return 0;
        lstrcpyW(copy, (LPCWSTR)text);
        result = send_old(window, bar, TB_ADDSTRINGW, 0, (LPARAM)copy);
        HeapFree(GetProcessHeap(), 0, copy);
    } else {
        char *copy;
        length = lstrlenA((LPCSTR)text);
        copy = (char *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, length + 2);
        if (copy == NULL)
            return 0;
        lstrcpyA(copy, (LPCSTR)text);
        result = send_old(window, bar, TB_ADDSTRINGA, 0, (LPARAM)copy);
        HeapFree(GetProcessHeap(), 0, copy);
    }
    return result < 0 ? 0 : result;
}

static LRESULT add_buttons(HWND window, struct toolbar *bar, UINT message, WPARAM wParam, LPARAM lParam) {
    BOOL insert = message == TB_INSERTBUTTONA || message == TB_INSERTBUTTONW;
    BOOL wide = message == TB_ADDBUTTONSW || message == TB_INSERTBUTTONW;
    int count = insert ? 1 : (int)wParam, index;
    const TBBUTTON *buttons = (const TBBUTTON *)lParam;
    TBBUTTON *copy;
    LRESULT result;
    if (buttons == NULL || count <= 0)
        return send_old(window, bar, insert ? TB_INSERTBUTTONA : TB_ADDBUTTONSA, wParam, lParam);
    copy = (TBBUTTON *)HeapAlloc(GetProcessHeap(), 0, count * sizeof(TBBUTTON));
    if (copy == NULL)
        return FALSE;
    CopyMemory(copy, buttons, count * sizeof(TBBUTTON));
    for (index = 0; index < count; index++) {
        if (copy[index].fsStyle & TBSTYLE_SEP)
            continue;
        if (bar->images != NULL)
            copy[index].iBitmap = bitmap_for_image(window, bar, copy[index].iBitmap);
        copy[index].iString = string_index(window, bar, copy[index].iString, wide);
    }
    result = send_old(window, bar, insert ? TB_INSERTBUTTONA : TB_ADDBUTTONSA, wParam, (LPARAM)copy);
    HeapFree(GetProcessHeap(), 0, copy);
    return result;
}

static LRESULT toolbar_message(HWND window, struct toolbar *bar, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case TB_ADDBUTTONSA:
    case TB_ADDBUTTONSW:
    case TB_INSERTBUTTONA:
    case TB_INSERTBUTTONW:
        return add_buttons(window, bar, message, wParam, lParam);
    case TB_SETIMAGELIST: {
        HIMAGELIST old = bar->images;
        int width, height;
        bar->images = (HIMAGELIST)lParam;
        forget_images(bar);
        if (bar->images != NULL && ImageList_GetIconSize(bar->images, &width, &height))
            send_old(window, bar, TB_SETBITMAPSIZE, 0, MAKELONG(width, height));
        return (LRESULT)old;
    }
    case TB_GETIMAGELIST:
        return (LRESULT)bar->images;
    case TB_GETMAXSIZE: {
        SIZE *size = (SIZE *)lParam;
        int count = (int)send_old(window, bar, TB_BUTTONCOUNT, 0, 0), index;
        RECT item;
        if (size == NULL)
            return FALSE;
        size->cx = size->cy = 0;
        for (index = 0; index < count; index++)
            if (send_old(window, bar, TB_GETITEMRECT, index, (LPARAM)&item)) {
                if (item.right > size->cx)
                    size->cx = item.right;
                if (item.bottom > size->cy)
                    size->cy = item.bottom;
            }
        return TRUE;
    }
    case TB_GETBUTTONSIZE: {
        int count = (int)send_old(window, bar, TB_BUTTONCOUNT, 0, 0), index;
        RECT item;
        TBBUTTON button;
        for (index = 0; index < count; index++)
            if (send_old(window, bar, TB_GETBUTTON, index, (LPARAM)&button) && !(button.fsStyle & TBSTYLE_SEP) &&
                send_old(window, bar, TB_GETITEMRECT, index, (LPARAM)&item))
                return MAKELONG(item.right - item.left, item.bottom - item.top);
        return MAKELONG(24, 22);
    }
    case TB_GETRECT: {
        int index = (int)send_old(window, bar, TB_COMMANDTOINDEX, wParam, 0);
        return index < 0 ? FALSE : send_old(window, bar, TB_GETITEMRECT, index, lParam);
    }
    case TB_HITTEST: {
        POINT *point = (POINT *)lParam;
        int count = (int)send_old(window, bar, TB_BUTTONCOUNT, 0, 0), index;
        RECT item;
        for (index = 0; index < count; index++)
            if (send_old(window, bar, TB_GETITEMRECT, index, (LPARAM)&item) && PtInRect(&item, *point))
                return index;
        return -1;
    }
    case TB_SETSTYLE:
        SetWindowLongW(window, GWL_STYLE, (LONG)lParam);
        return 0;
    case TB_GETSTYLE:
        return GetWindowLongW(window, GWL_STYLE);
    case TB_SETEXTENDEDSTYLE: {
        DWORD old = bar->extended_style;
        bar->extended_style = wParam ? (old & ~(DWORD)wParam) | ((DWORD)lParam & (DWORD)wParam) : (DWORD)lParam;
        return old;
    }
    case TB_GETEXTENDEDSTYLE:
        return bar->extended_style;
    case TB_GETHOTITEM:
        return -1;
    case TB_SETHOTIMAGELIST:
    case TB_SETDISABLEDIMAGELIST:
    case TB_GETHOTIMAGELIST:
    case TB_GETDISABLEDIMAGELIST:
    case TB_LOADIMAGES:
    case TB_SETBUTTONWIDTH:
    case TB_SETMAXTEXTROWS:
    case TB_SETDRAWTEXTFLAGS:
    case TB_SETHOTITEM:
    case CCM_SETUNICODEFORMAT:
    case CCM_GETUNICODEFORMAT:
        return 0;
    }
    return send_old(window, bar, message, wParam, lParam);
}

static LRESULT CALLBACK toolbar_procedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    struct toolbar *bar = toolbar_of(window);
    LRESULT result;
    if (bar == NULL) {
        if (message != WM_NCCREATE || toolbar_class_procedure == NULL)
            return CallWindowProcW(toolbar_class_procedure, window, message, wParam, lParam);
        bar = attach_toolbar(window, toolbar_class_procedure);
        if (bar == NULL)
            return FALSE;
    }
    if (message == WM_NCDESTROY) {
        result = send_old(window, bar, message, wParam, lParam);
        detach_toolbar(window, bar);
        return result;
    }
    return toolbar_message(window, bar, message, wParam, lParam);
}

/* The toolbars that the program creates with CreateWindowEx: a class of the
   program with the name of the class of comctl32.dll, which Windows finds
   first. */
static void register_toolbar(void) {
    WNDCLASSW information;
    HMODULE library = GetModuleHandleW(L"comctl32.dll");
    if (toolbar_class_procedure != NULL || library == NULL ||
        !GetClassInfoW(library, TOOLBARCLASSNAMEW, &information))
        return;
    toolbar_class_procedure = information.lpfnWndProc;
    information.style &= ~CS_GLOBALCLASS;
    information.lpfnWndProc = toolbar_procedure;
    information.hInstance = GetModuleHandleW(NULL);
    information.lpszClassName = TOOLBARCLASSNAMEW;
    if (!RegisterClassW(&information))
        toolbar_class_procedure = NULL;
}

/* TRUE: comctl32.dll has no controls of version 4.70. */
static BOOL old_controls(void) { return nt31_winapi_lookup("comctl32.dll", "InitCommonControlsEx", 0) == NULL; }

void WINAPI nt31_init_common_controls(void) {
    nt31_InitCommonControls();
    if (old_controls()) {
        register_toolbar();
        register_comboex();
    }
}

BOOL WINAPI nt31_init_common_controls_ex(const INITCOMMONCONTROLSEX *classes) {
    nt31_InitCommonControls();
    register_toolbar();
    register_comboex();
    return TRUE;
}

/* CreateToolbar of comctl32.dll of Windows NT 3.1, which has no
   CreateToolbarEx: a toolbar whose messages go through send_nt31. */
static HWND create_nt31_toolbar(HWND parent, DWORD style, UINT id, int bitmaps, HINSTANCE bitmapInstance,
                                UINT_PTR bitmapId, LPCTBBUTTON buttons, int count, UINT structSize) {
    typedef HWND(WINAPI * create_toolbar)(HWND, DWORD, WORD, int, HINSTANCE, WORD, NT31_TBBUTTON *, int);
    create_toolbar create = (create_toolbar)nt31_winapi_lookup("comctl32.dll", "CreateToolbar", 0);
    NT31_TBBUTTON *converted;
    struct toolbar *bar;
    HWND window;
    if (create == NULL)
        return NULL;
    converted = nt31_buttons(buttons, count, structSize >= sizeof(NT31_TBBUTTON) ? structSize : sizeof(TBBUTTON));
    if (converted == NULL)
        return NULL;
    window = create(parent, style, (WORD)id, bitmaps, bitmapInstance, (WORD)bitmapId, converted, count);
    HeapFree(GetProcessHeap(), 0, converted);
    if (window == NULL)
        return NULL;
    bar = attach_toolbar(window, (WNDPROC)GetWindowLongW(window, GWL_WNDPROC));
    if (bar != NULL) {
        bar->nt31 = TRUE;
        SetWindowLongW(window, GWL_WNDPROC, (LONG)toolbar_procedure);
    }
    return window;
}

HWND WINAPI nt31_create_toolbar_ex(HWND parent, DWORD style, UINT id, int bitmaps, HINSTANCE bitmapInstance,
                                   UINT_PTR bitmapId, LPCTBBUTTON buttons, int count, int buttonWidth,
                                   int buttonHeight, int bitmapWidth, int bitmapHeight, UINT structSize) {
    HWND window = nt31_CreateToolbarEx(parent, style, id, bitmaps, bitmapInstance, bitmapId, buttons, count,
                                       buttonWidth, buttonHeight, bitmapWidth, bitmapHeight, structSize);
    if (window == NULL && nt31_winapi_lookup("comctl32.dll", "CreateToolbarEx", 0) == NULL)
        return create_nt31_toolbar(parent, style, id, bitmaps, bitmapInstance, bitmapId, buttons, count,
                                   structSize);
    if (window != NULL && toolbar_of(window) == NULL && old_controls()) {
        WNDPROC procedure = (WNDPROC)GetWindowLongW(window, GWL_WNDPROC);
        if (attach_toolbar(window, procedure) != NULL) {
            if (toolbar_class_procedure == NULL)
                toolbar_class_procedure = procedure;
            SetWindowLongW(window, GWL_WNDPROC, (LONG)toolbar_procedure);
        }
    }
    return window;
}

/* --- Status bar of Windows NT 3.1 ---
   comctl32.dll of Windows NT 3.1 has CreateStatusWindow and DrawStatusText
   with ANSI text only, and a status bar without the Unicode messages. */

#define STATUS_PROPERTY L"nt31_winapi_status"

static char *ansi_text(LPCWSTR text) {
    int size = text != NULL ? WideCharToMultiByte(CP_ACP, 0, text, -1, NULL, 0, NULL, NULL) : 0;
    char *result = size > 0 ? (char *)HeapAlloc(GetProcessHeap(), 0, size) : NULL;
    if (result != NULL)
        WideCharToMultiByte(CP_ACP, 0, text, -1, result, size, NULL, NULL);
    return result;
}

static LRESULT CALLBACK status_procedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    WNDPROC old = (WNDPROC)GetPropW(window, STATUS_PROPERTY);
    switch (message) {
    case SB_SETTEXTW: {
        char *text = ansi_text((LPCWSTR)lParam);
        LRESULT result = CallWindowProcW(old, window, SB_SETTEXTA, wParam, (LPARAM)(text != NULL ? text : ""));
        if (text != NULL)
            HeapFree(GetProcessHeap(), 0, text);
        return result;
    }
    case SB_GETTEXTLENGTHW:
        return CallWindowProcW(old, window, SB_GETTEXTLENGTHA, wParam, lParam);
    case SB_GETTEXTW: {
        LRESULT length = CallWindowProcW(old, window, SB_GETTEXTLENGTHA, wParam, 0);
        char *text = (char *)HeapAlloc(GetProcessHeap(), 0, LOWORD(length) + 1);
        LRESULT result;
        if (text == NULL)
            return 0;
        result = CallWindowProcW(old, window, SB_GETTEXTA, wParam, (LPARAM)text);
        text[LOWORD(result)] = 0;
        MultiByteToWideChar(CP_ACP, 0, text, -1, (LPWSTR)lParam, LOWORD(result) + 1);
        HeapFree(GetProcessHeap(), 0, text);
        return result;
    }
    case WM_NCDESTROY:
        RemovePropW(window, STATUS_PROPERTY);
        SetWindowLongW(window, GWL_WNDPROC, (LONG)old);
        break;
    }
    return CallWindowProcW(old, window, message, wParam, lParam);
}

HWND WINAPI nt31_create_status_window(LONG style, const void *text, HWND parent, UINT id, BOOL wide) {
    typedef HWND(WINAPI * create_status)(LONG, LPSTR, HWND, WORD);
    create_status create = (create_status)nt31_winapi_lookup("comctl32.dll", "CreateStatusWindow", 0);
    char *ansi = wide ? ansi_text((LPCWSTR)text) : NULL;
    HWND window;
    if (create == NULL) {
        SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
        return NULL;
    }
    window = create(style, wide ? (ansi != NULL ? ansi : (LPSTR) "") : (LPSTR)text, parent, (WORD)id);
    if (ansi != NULL)
        HeapFree(GetProcessHeap(), 0, ansi);
    if (window != NULL) {
        SetPropW(window, STATUS_PROPERTY, (HANDLE)GetWindowLongW(window, GWL_WNDPROC));
        SetWindowLongW(window, GWL_WNDPROC, (LONG)status_procedure);
    }
    return window;
}

void WINAPI nt31_draw_status_text(HDC dc, LPRECT rectangle, const void *text, UINT flags, BOOL wide) {
    typedef void(WINAPI * draw_status)(HDC, LPRECT, LPSTR, UINT);
    draw_status draw = (draw_status)nt31_winapi_lookup("comctl32.dll", "DrawStatusText", 0);
    char *ansi = wide ? ansi_text((LPCWSTR)text) : NULL;
    if (draw != NULL)
        draw(dc, rectangle, wide ? (ansi != NULL ? ansi : (LPSTR) "") : (LPSTR)text, flags);
    if (ansi != NULL)
        HeapFree(GetProcessHeap(), 0, ansi);
}
