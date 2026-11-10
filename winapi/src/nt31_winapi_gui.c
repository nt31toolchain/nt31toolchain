/* Window functions of later systems for ported programs, on the functions
   of Windows NT 3.x; see include/nt31_winapi_user.h. */
#include <windows.h>
#include "nt31_winapi_lookup.h"

/* The system has one monitor. */
#define THE_MONITOR ((HMONITOR)1)

HMONITOR WINAPI MonitorFromWindow(HWND window, DWORD flags) { return THE_MONITOR; }

HMONITOR WINAPI MonitorFromPoint(POINT point, DWORD flags) {
    if (flags == MONITOR_DEFAULTTONULL &&
        (point.x < 0 || point.y < 0 || point.x >= GetSystemMetrics(SM_CXSCREEN) ||
         point.y >= GetSystemMetrics(SM_CYSCREEN)))
        return NULL;
    return THE_MONITOR;
}

HMONITOR WINAPI MonitorFromRect(LPCRECT rect, DWORD flags) {
    if (flags == MONITOR_DEFAULTTONULL &&
        (rect->right <= 0 || rect->bottom <= 0 || rect->left >= GetSystemMetrics(SM_CXSCREEN) ||
         rect->top >= GetSystemMetrics(SM_CYSCREEN)))
        return NULL;
    return THE_MONITOR;
}

BOOL WINAPI GetMonitorInfoW(HMONITOR monitor, LPMONITORINFO information) {
    if (monitor != THE_MONITOR || information->cbSize < sizeof(MONITORINFO)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    SetRect(&information->rcMonitor, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN));
    information->rcWork = information->rcMonitor;
    information->dwFlags = MONITORINFOF_PRIMARY;
    if (information->cbSize >= sizeof(MONITORINFOEXW))
        lstrcpyW(((LPMONITORINFOEXW)information)->szDevice, L"DISPLAY");
    return TRUE;
}

BOOL WINAPI GetMonitorInfoA(HMONITOR monitor, LPMONITORINFO information) {
    if (monitor != THE_MONITOR || information->cbSize < sizeof(MONITORINFO)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    SetRect(&information->rcMonitor, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN));
    information->rcWork = information->rcMonitor;
    information->dwFlags = MONITORINFOF_PRIMARY;
    if (information->cbSize >= sizeof(MONITORINFOEXA))
        lstrcpyA(((LPMONITORINFOEXA)information)->szDevice, "DISPLAY");
    return TRUE;
}

/* EnumDisplaySettings before Windows NT 4.0: the current mode (and the
   one of the registry) from the screen, the other modes from the system
   without a device name. The DEVMODEA and DEVMODEW members after the
   names have the same layout. */
BOOL WINAPI nt31_enum_display_settings(DWORD mode, LPVOID information, BOOL wide) {
    typedef BOOL(WINAPI * enum_settings)(LPCVOID device, DWORD mode, LPVOID information);
    enum_settings function;
    DEVMODEW *wide_mode = (DEVMODEW *)information;
    DEVMODEA *narrow_mode = (DEVMODEA *)information;
    DWORD *fields = wide ? &wide_mode->dmFields : &narrow_mode->dmFields;
    HDC screen;
    if (mode != ENUM_CURRENT_SETTINGS && mode != ENUM_REGISTRY_SETTINGS) {
        function = (enum_settings)nt31_winapi_lookup("user32.dll", wide ? "EnumDisplaySettingsW" : "EnumDisplaySettingsA", 0);
        return function != NULL && function(NULL, mode, information);
    }
    screen = GetDC(NULL);
    if (screen == NULL)
        return FALSE;
    if (wide) {
        lstrcpyW(wide_mode->dmDeviceName, L"DISPLAY");
        wide_mode->dmBitsPerPel = GetDeviceCaps(screen, BITSPIXEL) * GetDeviceCaps(screen, PLANES);
        wide_mode->dmPelsWidth = GetDeviceCaps(screen, HORZRES);
        wide_mode->dmPelsHeight = GetDeviceCaps(screen, VERTRES);
        wide_mode->dmDisplayFlags = 0;
        wide_mode->dmDisplayFrequency = 0;
        wide_mode->dmDisplayOrientation = DMDO_DEFAULT;
        wide_mode->dmPosition.x = wide_mode->dmPosition.y = 0;
    } else {
        lstrcpyA((LPSTR)narrow_mode->dmDeviceName, "DISPLAY");
        narrow_mode->dmBitsPerPel = GetDeviceCaps(screen, BITSPIXEL) * GetDeviceCaps(screen, PLANES);
        narrow_mode->dmPelsWidth = GetDeviceCaps(screen, HORZRES);
        narrow_mode->dmPelsHeight = GetDeviceCaps(screen, VERTRES);
        narrow_mode->dmDisplayFlags = 0;
        narrow_mode->dmDisplayFrequency = 0;
        narrow_mode->dmDisplayOrientation = DMDO_DEFAULT;
        narrow_mode->dmPosition.x = narrow_mode->dmPosition.y = 0;
    }
    *fields = DM_BITSPERPEL | DM_PELSWIDTH | DM_PELSHEIGHT | DM_DISPLAYFLAGS | DM_POSITION | DM_DISPLAYORIENTATION;
    ReleaseDC(NULL, screen);
    return TRUE;
}

BOOL WINAPI EnumDisplayMonitors(HDC dc, LPCRECT clip, MONITORENUMPROC procedure, LPARAM data) {
    RECT screen;
    SetRect(&screen, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN));
    return procedure(THE_MONITOR, dc, &screen, data);
}

HWND WINAPI GetAncestor(HWND window, UINT kind) {
    HWND parent;
    if (!IsWindow(window))
        return NULL;
    switch (kind) {
    case GA_PARENT:
        if (GetWindowLong(window, GWL_STYLE) & WS_CHILD)
            return GetParent(window);
        return window == GetDesktopWindow() ? NULL : GetDesktopWindow();
    case GA_ROOT:
        while ((GetWindowLong(window, GWL_STYLE) & WS_CHILD) && (parent = GetParent(window)) != NULL)
            window = parent;
        return window;
    case GA_ROOTOWNER:
        while ((parent = GetParent(window)) != NULL)
            window = parent;
        return window;
    }
    return NULL;
}

#undef GetSysColor
#undef GetSysColorBrush

/* Windows NT 3.x has the system colours to COLOR_BTNHIGHLIGHT (20). */
static int has_new_colors(void) { return LOBYTE(LOWORD(GetVersion())) >= 4; }

DWORD WINAPI nt31_GetSysColor(int index) {
    if (index <= COLOR_BTNHIGHLIGHT || has_new_colors())
        return GetSysColor(index);
    switch (index) {
    case COLOR_3DLIGHT:
        return GetSysColor(COLOR_BTNFACE);
    case COLOR_INFOBK:
        return RGB(255, 255, 225);
    case COLOR_HOTLIGHT:
        return RGB(0, 0, 255);
    case COLOR_GRADIENTACTIVECAPTION:
        return GetSysColor(COLOR_ACTIVECAPTION);
    case COLOR_GRADIENTINACTIVECAPTION:
        return GetSysColor(COLOR_INACTIVECAPTION);
    case COLOR_MENUHILIGHT:
        return GetSysColor(COLOR_HIGHLIGHT);
    case COLOR_MENUBAR:
        return GetSysColor(COLOR_MENU);
    }
    /* COLOR_3DDKSHADOW, COLOR_INFOTEXT */
    return RGB(0, 0, 0);
}

/* The brush of the system when it has one; otherwise a brush that this
   function keeps (the caller must not delete a system colour brush). */
HBRUSH WINAPI nt31_GetSysColorBrush(int index) {
    typedef HBRUSH(WINAPI *function_type)(int);
    static function_type function;
    static unsigned generation;
    static HBRUSH brushes[32];
    static DWORD colors[32];
    DWORD color;
    if (generation != nt31_winapi_lookup_generation) {
        function = (function_type)nt31_winapi_lookup("user32.dll", "GetSysColorBrush", 0);
        generation = nt31_winapi_lookup_generation;
    }
    if (function != NULL && (index <= COLOR_BTNHIGHLIGHT || has_new_colors()))
        return function(index);
    if (index < 0 || index >= 32)
        return NULL;
    color = nt31_GetSysColor(index);
    if (brushes[index] == NULL || colors[index] != color) {
        brushes[index] = CreateSolidBrush(color);
        colors[index] = color;
    }
    return brushes[index];
}

/* Windows NT 4.0 has this function. With MWMO_INPUTAVAILABLE the wait
   also ends for input that is in the queue already. GetQueueStatus of
   Windows NT 3.x fails for the bits of later versions (QS_RAWINPUT, ...):
   they are removed, and QS_ALLPOSTMESSAGE becomes QS_POSTMESSAGE. */
DWORD WINAPI MsgWaitForMultipleObjectsEx(DWORD count, const HANDLE *handles, DWORD milliseconds, DWORD wake,
                                         DWORD flags) {
    typedef DWORD(WINAPI *function_type)(DWORD, const HANDLE *, DWORD, DWORD, DWORD);
    static function_type function;
    static unsigned generation;
    if (generation != nt31_winapi_lookup_generation) {
        function = (function_type)nt31_winapi_lookup("user32.dll", "MsgWaitForMultipleObjectsEx", 0);
        generation = nt31_winapi_lookup_generation;
    }
    if (function != NULL)
        return function(count, handles, milliseconds, wake, flags);
    if (wake & QS_ALLPOSTMESSAGE)
        wake |= QS_POSTMESSAGE;
    wake &= QS_KEY | QS_MOUSEMOVE | QS_MOUSEBUTTON | QS_POSTMESSAGE | QS_TIMER | QS_PAINT | QS_SENDMESSAGE | QS_HOTKEY;
    if ((flags & MWMO_INPUTAVAILABLE) && HIWORD(GetQueueStatus(wake)) != 0)
        return WAIT_OBJECT_0 + count;
    return MsgWaitForMultipleObjects(count, (LPHANDLE)handles, (flags & MWMO_WAITALL) != 0, milliseconds, wake);
}

/* EnumFontFamiliesEx on EnumFontFamilies: all families for an empty face
   name, the fonts of one family for a face name. The callback gets the
   long structures; the script name and the font signature are empty. */
struct font_enumeration {
    FONTENUMPROCW procedure;
    LPARAM data;
    BYTE charset;
};

static int CALLBACK font_enumeration_step(const LOGFONTW *font, const TEXTMETRICW *metrics, DWORD type,
                                          LPARAM parameter) {
    struct font_enumeration *enumeration = (struct font_enumeration *)parameter;
    ENUMLOGFONTEXW long_font;
    NEWTEXTMETRICEXW long_metrics;
    typedef int(CALLBACK *long_procedure)(const ENUMLOGFONTEXW *, const NEWTEXTMETRICEXW *, DWORD, LPARAM);

    if (enumeration->charset != DEFAULT_CHARSET && font->lfCharSet != enumeration->charset)
        return 1;
    memset(&long_font, 0, sizeof(long_font));
    memset(&long_metrics, 0, sizeof(long_metrics));
    if (type & TRUETYPE_FONTTYPE) {
        const ENUMLOGFONTW *full = (const ENUMLOGFONTW *)font;
        long_font.elfLogFont = full->elfLogFont;
        memcpy(long_font.elfFullName, full->elfFullName, sizeof(full->elfFullName));
        memcpy(long_font.elfStyle, full->elfStyle, sizeof(full->elfStyle));
        memcpy(&long_metrics.ntmTm, metrics, sizeof(NEWTEXTMETRICW));
    } else {
        long_font.elfLogFont = *font;
        memcpy(long_font.elfFullName, font->lfFaceName, sizeof(font->lfFaceName));
        memcpy(&long_metrics.ntmTm, metrics, sizeof(TEXTMETRICW));
    }
    return ((long_procedure)enumeration->procedure)(&long_font, &long_metrics, type, enumeration->data);
}

int WINAPI nt31_enum_font_families_ex(HDC dc, LPLOGFONTW font, FONTENUMPROCW procedure, LPARAM data) {
    struct font_enumeration enumeration;
    enumeration.procedure = procedure;
    enumeration.data = data;
    enumeration.charset = font->lfCharSet;
    return EnumFontFamiliesW(dc, font->lfFaceName[0] != 0 ? font->lfFaceName : NULL,
                             (FONTENUMPROCW)font_enumeration_step, (LPARAM)&enumeration);
}

/* The character set of the font of a device context. */
int WINAPI nt31_get_text_charset(HDC dc) {
    TEXTMETRICW metrics;

    return GetTextMetricsW(dc, &metrics) ? metrics.tmCharSet : DEFAULT_CHARSET;
}

/* TranslateCharsetInfo for the character sets and code pages of the fonts
   of Windows NT 3.x; the bit of the code page in fs.fsCsb[0] is the index
   of the entry. */
static const struct {
    UINT charset;
    UINT codePage;
} charset_table[] = {
    {ANSI_CHARSET, 1252},    {EASTEUROPE_CHARSET, 1250}, {RUSSIAN_CHARSET, 1251}, {GREEK_CHARSET, 1253},
    {TURKISH_CHARSET, 1254}, {HEBREW_CHARSET, 1255},     {ARABIC_CHARSET, 1256},  {BALTIC_CHARSET, 1257},
};

BOOL WINAPI nt31_translate_charset_info(DWORD *source, LPCHARSETINFO information, DWORD flags) {
    unsigned i;

    for (i = 0; i < sizeof(charset_table) / sizeof(charset_table[0]); ++i) {
        BOOL match;

        if (flags == TCI_SRCCHARSET)
            match = (UINT)(UINT_PTR)source == charset_table[i].charset;
        else if (flags == TCI_SRCCODEPAGE)
            match = (UINT)(UINT_PTR)source == charset_table[i].codePage;
        else if (flags == TCI_SRCFONTSIG)
            match = source != NULL && (source[0] & (1u << i)) != 0;
        else
            break;
        if (match) {
            memset(information, 0, sizeof(*information));
            information->ciCharset = charset_table[i].charset;
            information->ciACP = charset_table[i].codePage;
            information->fs.fsCsb[0] = 1u << i;
            return TRUE;
        }
    }
    SetLastError(ERROR_INVALID_PARAMETER);
    return FALSE;
}

/* Without the size selection of the later function: the system makes the
   icon in its standard size. */
HICON WINAPI nt31_create_icon_from_resource_ex(PBYTE bits, DWORD size, BOOL icon, DWORD version, int width,
                                               int height, UINT flags) {
    (void)width;
    (void)height;
    (void)flags;
    return CreateIconFromResource(bits, size, icon, version);
}

/* The metrics of the virtual screen and the number of monitors, which
   Windows NT 3.x does not know: one screen. GetSystemMetrics of Windows NT
   3.1 does not check the index: it reads only its 44 metrics. */
#define METRICS_OF_NT31 44
#undef GetSystemMetrics
int WINAPI nt31_GetSystemMetrics(int index) {
    int value = 0;
    if ((index >= 0 && index < METRICS_OF_NT31) || (GetVersion() & 0xFFFF) != 0x0A03)
        value = GetSystemMetrics(index);
    if (value != 0)
        return value;
    switch (index) {
    case SM_CXVIRTUALSCREEN:
        return GetSystemMetrics(SM_CXSCREEN);
    case SM_CYVIRTUALSCREEN:
        return GetSystemMetrics(SM_CYSCREEN);
    case SM_CMONITORS:
        return 1;
    /* The 3-D edges that DrawEdge of Windows NT 3.51 draws. */
    case SM_CXEDGE:
    case SM_CYEDGE:
        return 2;
    default:
        return 0;
    }
}

/* SetScrollInfo and GetScrollInfo on the scroll bar functions of Windows NT
   3.1, for a system without them. */
int WINAPI nt31_set_scroll_info(HWND window, int bar, LPCSCROLLINFO information, BOOL redraw) {
    if (information->fMask & SIF_RANGE)
        SetScrollRange(window, bar, information->nMin, information->nMax, FALSE);
    if (information->fMask & SIF_POS)
        SetScrollPos(window, bar, information->nPos, FALSE);
    if (redraw)
        SetScrollPos(window, bar, GetScrollPos(window, bar), TRUE);
    return GetScrollPos(window, bar);
}

BOOL WINAPI nt31_get_scroll_info(HWND window, int bar, LPSCROLLINFO information) {
    if (information->fMask & SIF_RANGE)
        GetScrollRange(window, bar, &information->nMin, &information->nMax);
    if (information->fMask & SIF_PAGE)
        information->nPage = 0;
    if (information->fMask & (SIF_POS | SIF_TRACKPOS))
        information->nPos = information->nTrackPos = GetScrollPos(window, bar);
    return TRUE;
}

/* InsertMenuItem on InsertMenu. The two structures differ only in the
   character type of the text. */
BOOL WINAPI nt31_insert_menu_item(HMENU menu, UINT item, BOOL by_position, LPCMENUITEMINFOW information, BOOL wide) {
    UINT flags = by_position ? MF_BYPOSITION : MF_BYCOMMAND;
    UINT_PTR id = (information->fMask & MIIM_ID) ? information->wID : 0;
    UINT type = (information->fMask & MIIM_TYPE) ? information->fType : MFT_STRING;

    if ((information->fMask & MIIM_SUBMENU) && information->hSubMenu != NULL) {
        flags |= MF_POPUP;
        id = (UINT_PTR)information->hSubMenu;
    }
    if (information->fMask & MIIM_STATE) {
        if (information->fState & MFS_GRAYED)
            flags |= MF_GRAYED;
        if (information->fState & MFS_CHECKED)
            flags |= MF_CHECKED;
    }
    if (type & MFT_SEPARATOR)
        return InsertMenuA(menu, item, flags | MF_SEPARATOR, id, NULL);
    if (type & MFT_BITMAP)
        return InsertMenuA(menu, item, flags | MF_BITMAP, id, (LPCSTR)information->dwTypeData);
    if (type & MFT_OWNERDRAW)
        return InsertMenuA(menu, item, flags | MF_OWNERDRAW, id, (LPCSTR)information->dwItemData);
    if (type & MFT_MENUBARBREAK)
        flags |= MF_MENUBARBREAK;
    if (type & MFT_MENUBREAK)
        flags |= MF_MENUBREAK;
    if (wide)
        return InsertMenuW(menu, item, flags | MF_STRING, id, information->dwTypeData);
    return InsertMenuA(menu, item, flags | MF_STRING, id, (LPCSTR)information->dwTypeData);
}

/* The type, state, identifier, submenu and text of a menu item. */
BOOL WINAPI nt31_get_menu_item_info(HMENU menu, UINT item, BOOL by_position, LPMENUITEMINFOW information, BOOL wide) {
    UINT flag = by_position ? MF_BYPOSITION : MF_BYCOMMAND;
    UINT state = GetMenuState(menu, item, flag);
    HMENU submenu = NULL;

    if (state == 0xFFFFFFFF) {
        SetLastError(ERROR_MENU_ITEM_NOT_FOUND);
        return FALSE;
    }
    if (state & MF_POPUP) {
        /* For a popup the low byte is the state and the high byte the number
           of its items. */
        state &= 0xFF;
        if (by_position)
            submenu = GetSubMenu(menu, (int)item);
    }
    if (information->fMask & MIIM_STATE)
        information->fState = state & (MF_GRAYED | MF_DISABLED | MF_CHECKED | MF_HILITE);
    if (information->fMask & MIIM_ID)
        information->wID = by_position ? GetMenuItemID(menu, (int)item) : item;
    if (information->fMask & MIIM_SUBMENU)
        information->hSubMenu = submenu;
    if (information->fMask & MIIM_CHECKMARKS)
        information->hbmpChecked = information->hbmpUnchecked = NULL;
    if (information->fMask & MIIM_DATA)
        information->dwItemData = 0;
    if (information->fMask & MIIM_TYPE) {
        information->fType = state & (MF_SEPARATOR | MF_BITMAP | MF_OWNERDRAW | MF_MENUBARBREAK | MF_MENUBREAK);
        if (information->fType & (MF_SEPARATOR | MF_BITMAP | MF_OWNERDRAW)) {
            information->cch = 0;
        } else if (information->dwTypeData == NULL || information->cch == 0) {
            /* Only the length: Windows NT 3.x gives no length without a
               buffer. */
            WCHAR text[512];
            information->cch = wide ? (UINT)GetMenuStringW(menu, item, text, 512, flag)
                                    : (UINT)GetMenuStringA(menu, item, (LPSTR)text, sizeof(text), flag);
        } else {
            information->cch = wide ? (UINT)GetMenuStringW(menu, item, information->dwTypeData, (int)information->cch, flag)
                                    : (UINT)GetMenuStringA(menu, item, (LPSTR)information->dwTypeData,
                                                           (int)information->cch, flag);
        }
    }
    return TRUE;
}

/* The state and the text of a menu item; other parts cannot change with
   the functions of Windows NT 3.1 and stay as they are. */
BOOL WINAPI nt31_set_menu_item_info(HMENU menu, UINT item, BOOL by_position, LPCMENUITEMINFOW information,
                                    BOOL wide) {
    UINT flag = by_position ? MF_BYPOSITION : MF_BYCOMMAND;
    UINT state = GetMenuState(menu, item, flag);

    if (state == 0xFFFFFFFF) {
        SetLastError(ERROR_MENU_ITEM_NOT_FOUND);
        return FALSE;
    }
    if ((information->fMask & MIIM_TYPE) && !(information->fType & (MFT_SEPARATOR | MFT_BITMAP | MFT_OWNERDRAW)) &&
        information->dwTypeData != NULL) {
        UINT_PTR id = (state & MF_POPUP) && by_position ? (UINT_PTR)GetSubMenu(menu, (int)item)
                                                        : (by_position ? GetMenuItemID(menu, (int)item) : item);
        UINT keep = (state & MF_POPUP) ? MF_POPUP | (state & 0xFF & (MF_GRAYED | MF_DISABLED | MF_CHECKED))
                                       : state & (MF_GRAYED | MF_DISABLED | MF_CHECKED);
        BOOL changed = wide ? ModifyMenuW(menu, item, flag | MF_STRING | keep, id, information->dwTypeData)
                            : ModifyMenuA(menu, item, flag | MF_STRING | keep, id, (LPCSTR)information->dwTypeData);
        if (!changed)
            return FALSE;
    }
    if (information->fMask & MIIM_STATE) {
        EnableMenuItem(menu, item, flag | ((information->fState & MFS_GRAYED) ? MF_GRAYED : MF_ENABLED));
        CheckMenuItem(menu, item, flag | ((information->fState & MFS_CHECKED) ? MF_CHECKED : MF_UNCHECKED));
    }
    return TRUE;
}

/* The place of an item of the menu bar is not known without the function
   of the system: the rectangle has the height of one menu bar row at the
   top of the window, and no width. */
BOOL WINAPI nt31_get_menu_item_rect(HWND window, HMENU menu, UINT item, LPRECT rectangle) {
    RECT frame;
    if (window == NULL || GetMenu(window) != menu || item >= (UINT)GetMenuItemCount(menu) ||
        !GetWindowRect(window, &frame)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    rectangle->left = rectangle->right = frame.left + GetSystemMetrics(SM_CXFRAME);
    rectangle->top = frame.top + GetSystemMetrics(SM_CYFRAME) + GetSystemMetrics(SM_CYCAPTION);
    rectangle->bottom = rectangle->top + GetSystemMetrics(SM_CYMENU) - 1;
    return TRUE;
}

/* One item of a group gets the check mark (the system has no radio mark). */
BOOL WINAPI nt31_check_menu_radio_item(HMENU menu, UINT first, UINT last, UINT check, UINT flags) {
    UINT item;
    if (check < first || check > last) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    for (item = first; item <= last; ++item)
        CheckMenuItem(menu, item, (flags & MF_BYPOSITION) | (item == check ? MF_CHECKED : MF_UNCHECKED));
    return TRUE;
}

#undef SystemParametersInfoA
#undef SystemParametersInfoW

static BOOL old_system(void) { return LOBYTE(LOWORD(GetVersion())) < 4; }

/* The metrics of Windows NT 3.x in NONCLIENTMETRICS: all fonts are the
   System font. */
static BOOL nonclient_metrics(PVOID data, BOOL wide) {
    LOGFONTW font_w;
    LOGFONTA font_a;
    if (wide) {
        NONCLIENTMETRICSW *metrics = (NONCLIENTMETRICSW *)data;
        if (metrics->cbSize < sizeof(NONCLIENTMETRICSW) || !GetObjectW(GetStockObject(SYSTEM_FONT), sizeof(font_w), &font_w))
            return FALSE;
        metrics->iBorderWidth = GetSystemMetrics(SM_CXFRAME);
        metrics->iScrollWidth = GetSystemMetrics(SM_CXVSCROLL);
        metrics->iScrollHeight = GetSystemMetrics(SM_CYHSCROLL);
        metrics->iCaptionWidth = metrics->iSmCaptionWidth = metrics->iMenuWidth = GetSystemMetrics(SM_CXSIZE);
        metrics->iCaptionHeight = metrics->iSmCaptionHeight = GetSystemMetrics(SM_CYSIZE);
        metrics->iMenuHeight = GetSystemMetrics(SM_CYMENU);
        metrics->lfCaptionFont = metrics->lfSmCaptionFont = metrics->lfMenuFont = metrics->lfStatusFont =
            metrics->lfMessageFont = font_w;
    } else {
        NONCLIENTMETRICSA *metrics = (NONCLIENTMETRICSA *)data;
        if (metrics->cbSize < sizeof(NONCLIENTMETRICSA) || !GetObjectA(GetStockObject(SYSTEM_FONT), sizeof(font_a), &font_a))
            return FALSE;
        metrics->iBorderWidth = GetSystemMetrics(SM_CXFRAME);
        metrics->iScrollWidth = GetSystemMetrics(SM_CXVSCROLL);
        metrics->iScrollHeight = GetSystemMetrics(SM_CYHSCROLL);
        metrics->iCaptionWidth = metrics->iSmCaptionWidth = metrics->iMenuWidth = GetSystemMetrics(SM_CXSIZE);
        metrics->iCaptionHeight = metrics->iSmCaptionHeight = GetSystemMetrics(SM_CYSIZE);
        metrics->iMenuHeight = GetSystemMetrics(SM_CYMENU);
        metrics->lfCaptionFont = metrics->lfSmCaptionFont = metrics->lfMenuFont = metrics->lfStatusFont =
            metrics->lfMessageFont = font_a;
    }
    return TRUE;
}

static BOOL system_parameters(UINT action, UINT parameter, PVOID data, UINT flags, BOOL wide) {
    if (old_system() && data != NULL) {
        switch (action) {
        case SPI_GETNONCLIENTMETRICS:
            if (nonclient_metrics(data, wide))
                return TRUE;
            SetLastError(ERROR_INVALID_PARAMETER);
            return FALSE;
        case SPI_GETWORKAREA:
            SetRect((RECT *)data, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN));
            return TRUE;
        case SPI_GETWHEELSCROLLLINES:
            *(UINT *)data = 3;
            return TRUE;
        }
    }
    return wide ? SystemParametersInfoW(action, parameter, data, flags)
                : SystemParametersInfoA(action, parameter, data, flags);
}

BOOL WINAPI nt31_SystemParametersInfoA(UINT action, UINT parameter, PVOID data, UINT flags) {
    return system_parameters(action, parameter, data, flags, FALSE);
}

BOOL WINAPI nt31_SystemParametersInfoW(UINT action, UINT parameter, PVOID data, UINT flags) {
    return system_parameters(action, parameter, data, flags, TRUE);
}

static BOOL window_class_is(HWND window, const void *name, BOOL wide) {
    WCHAR buffer[256];

    if (name == NULL)
        return TRUE;
    if (((ULONG_PTR)name >> 16) == 0)
        return GetClassWord(window, GCW_ATOM) == (WORD)(ULONG_PTR)name;
    if (wide)
        return GetClassNameW(window, buffer, 256) != 0 && lstrcmpiW(buffer, name) == 0;
    return GetClassNameA(window, (LPSTR)buffer, sizeof(buffer)) != 0 && lstrcmpiA((LPSTR)buffer, name) == 0;
}

static BOOL window_text_is(HWND window, const void *title, BOOL wide) {
    int length;
    void *text;
    BOOL same;

    if (title == NULL)
        return TRUE;
    length = wide ? lstrlenW(title) : lstrlenA(title);
    if ((wide ? GetWindowTextLengthW(window) : GetWindowTextLengthA(window)) != length)
        return FALSE;
    text = HeapAlloc(GetProcessHeap(), 0, (length + 1) * sizeof(WCHAR));
    if (text == NULL)
        return FALSE;
    if (wide)
        same = GetWindowTextW(window, text, length + 1) == length && lstrcmpiW(text, title) == 0;
    else
        same = GetWindowTextA(window, text, length + 1) == length && lstrcmpiA(text, title) == 0;
    HeapFree(GetProcessHeap(), 0, text);
    return same;
}

/* FindWindowEx: the first child of parent (without parent: the first
   top-level window) after the window after, in Z order, with the class and
   the title (both without case). */
static HWND find_window(HWND parent, HWND after, const void *class_name, const void *title, BOOL wide) {
    HWND window;

    if (after != NULL)
        window = GetWindow(after, GW_HWNDNEXT);
    else
        window = GetWindow(parent != NULL ? parent : GetDesktopWindow(), GW_CHILD);
    for (; window != NULL; window = GetWindow(window, GW_HWNDNEXT))
        if (window_class_is(window, class_name, wide) && window_text_is(window, title, wide))
            return window;
    return NULL;
}

HWND WINAPI nt31_find_window_ex_a(HWND parent, HWND after, LPCSTR class_name, LPCSTR title) {
    return find_window(parent, after, class_name, title, FALSE);
}

HWND WINAPI nt31_find_window_ex_w(HWND parent, HWND after, LPCWSTR class_name, LPCWSTR title) {
    return find_window(parent, after, class_name, title, TRUE);
}

/* Windows NT 3.x knows only the flags of the button and the horizontal
   alignment, and fails for others (ERROR_INVALID_FLAGS). For
   TPM_RETURNCMD the command that the menu posts to the window is the
   result; the notifications of the menu go to the window also with
   TPM_NONOTIFY. */
#undef CreateWindowExA
#undef CreateWindowExW
/* Windows NT 3.x does not know the sunken edges of later versions
   (WS_EX_CLIENTEDGE, WS_EX_STATICEDGE): a child window with one gets the
   frame of Windows NT 3.x (WS_BORDER), so that an edit box or a list is
   visible as one. */
static DWORD old_edge(DWORD ex_style, DWORD style)
{
    if (old_system() && (style & WS_CHILD) && (ex_style & (WS_EX_CLIENTEDGE | WS_EX_STATICEDGE)))
        style |= WS_BORDER;
    return style;
}

HWND WINAPI nt31_CreateWindowExA(DWORD ex_style, LPCSTR class_name, LPCSTR name, DWORD style, int x, int y,
                                 int width, int height, HWND parent, HMENU menu, HINSTANCE instance, LPVOID parameter)
{
    return CreateWindowExA(ex_style, class_name, name, old_edge(ex_style, style), x, y, width, height, parent, menu,
                           instance, parameter);
}

HWND WINAPI nt31_CreateWindowExW(DWORD ex_style, LPCWSTR class_name, LPCWSTR name, DWORD style, int x, int y,
                                 int width, int height, HWND parent, HMENU menu, HINSTANCE instance, LPVOID parameter)
{
    return CreateWindowExW(ex_style, class_name, name, old_edge(ex_style, style), x, y, width, height, parent, menu,
                           instance, parameter);
}

#undef TrackPopupMenu
BOOL WINAPI nt31_TrackPopupMenu(HMENU menu, UINT flags, int x, int y, int reserved, HWND window, const RECT *rectangle)
{
    MSG message;

    if (LOBYTE(LOWORD(GetVersion())) >= 4)
        return TrackPopupMenu(menu, flags, x, y, reserved, window, rectangle);
    if (!TrackPopupMenu(menu, flags & (TPM_RIGHTBUTTON | TPM_CENTERALIGN | TPM_RIGHTALIGN), x, y, reserved, window,
                        rectangle))
        return FALSE;
    if (!(flags & TPM_RETURNCMD))
        return TRUE;
    if (PeekMessageA(&message, window, WM_COMMAND, WM_COMMAND, PM_NOREMOVE) && message.lParam == 0 &&
        HIWORD(message.wParam) == 0) {
        PeekMessageA(&message, window, WM_COMMAND, WM_COMMAND, PM_REMOVE);
        return LOWORD(message.wParam);
    }
    return 0;
}

/* RegisterClassEx and GetClassInfoEx on Windows NT 3.1, which has only the
   functions without the small icon. The A and W structures have the same
   layout; only the type of the strings differs. */
static ATOM register_class_ex(const WNDCLASSEXW *window_class, BOOL wide) {
    WNDCLASSW plain;

    if (window_class == NULL || window_class->cbSize != sizeof(WNDCLASSEXW)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return 0;
    }
    plain.style = window_class->style;
    plain.lpfnWndProc = window_class->lpfnWndProc;
    plain.cbClsExtra = window_class->cbClsExtra;
    plain.cbWndExtra = window_class->cbWndExtra;
    plain.hInstance = window_class->hInstance;
    plain.hIcon = window_class->hIcon;
    plain.hCursor = window_class->hCursor;
    plain.hbrBackground = window_class->hbrBackground;
    plain.lpszMenuName = window_class->lpszMenuName;
    plain.lpszClassName = window_class->lpszClassName;
    return wide ? RegisterClassW(&plain) : RegisterClassA((const WNDCLASSA *)&plain);
}

static BOOL get_class_info_ex(HINSTANCE instance, const void *name, WNDCLASSEXW *window_class, BOOL wide) {
    WNDCLASSW plain;

    if (!(wide ? GetClassInfoW(instance, (LPCWSTR)name, &plain)
               : GetClassInfoA(instance, (LPCSTR)name, (WNDCLASSA *)&plain)))
        return FALSE;
    window_class->style = plain.style;
    window_class->lpfnWndProc = plain.lpfnWndProc;
    window_class->cbClsExtra = plain.cbClsExtra;
    window_class->cbWndExtra = plain.cbWndExtra;
    window_class->hInstance = plain.hInstance;
    window_class->hIcon = plain.hIcon;
    window_class->hCursor = plain.hCursor;
    window_class->hbrBackground = plain.hbrBackground;
    window_class->lpszMenuName = plain.lpszMenuName;
    window_class->lpszClassName = plain.lpszClassName;
    window_class->hIconSm = NULL;
    return TRUE;
}

ATOM WINAPI nt31_register_class_ex_a(const WNDCLASSEXA *window_class) {
    return register_class_ex((const WNDCLASSEXW *)window_class, FALSE);
}

ATOM WINAPI nt31_register_class_ex_w(const WNDCLASSEXW *window_class) { return register_class_ex(window_class, TRUE); }

BOOL WINAPI nt31_get_class_info_ex_a(HINSTANCE instance, LPCSTR name, LPWNDCLASSEXA window_class) {
    return get_class_info_ex(instance, name, (WNDCLASSEXW *)window_class, FALSE);
}

BOOL WINAPI nt31_get_class_info_ex_w(HINSTANCE instance, LPCWSTR name, LPWNDCLASSEXW window_class) {
    return get_class_info_ex(instance, name, window_class, TRUE);
}
