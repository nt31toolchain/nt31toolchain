/* The fallbacks of the table functions (api/*.txt) that do work: each test
   replaces the look-up of the system function by one that finds nothing,
   so that the fallback runs on each system, also on one that has the
   function. check_coverage.py examines that each such function is here. */
#include <windows.h>
#include <winnetwk.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <ntsecapi.h>
#include <ole2.h>
#include <shlobj.h>
#include <usp10.h>
#include <uxtheme.h>
#include <wincrypt.h>
#include <iphlpapi.h>
#include <dbghelp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <nt31_winapi_lookup.h>

#include "nt31_munit.h"

static FARPROC WINAPI no_system_function(const char *dll, const char *name) { return NULL; }

/* Each test starts with this: no function of a later system is there. */
#define FALLBACKS_ONLY() nt31_winapi_set_lookup(no_system_function)

static HWND make_window(DWORD style)
{
    return CreateWindowExA(0, "EDIT", "window text", style, 10, 10, 300, 200, NULL, NULL, GetModuleHandleA(NULL),
                           NULL);
}

TEST(processors)
{
    DWORD process = 0, system = 0, adjustment = 0, increment = 0;
    BOOL disabled = FALSE, wow64 = TRUE;

    FALLBACKS_ONLY();
    munit_assert_true(nt31_GetProcessAffinityMask(GetCurrentProcess(), &process, &system));
    munit_assert_true(process == 1 && system == 1);
    /* One processor: a mask is correct if it has that processor. */
    munit_assert_true(nt31_SetProcessAffinityMask(GetCurrentProcess(), 1));
    munit_assert_true(nt31_SetProcessAffinityMask(GetCurrentProcess(), 3));
    munit_assert_false(nt31_SetProcessAffinityMask(GetCurrentProcess(), 2));
    munit_assert_true(nt31_GetSystemTimeAdjustment(&adjustment, &increment, &disabled));
    munit_assert_true(adjustment == 100000 && increment == 100000 && disabled == TRUE);
    munit_assert_true(nt31_IsWow64Process(GetCurrentProcess(), &wow64));
    munit_assert_true(wow64 == FALSE);
}

TEST(strings)
{
    char narrow[8];
    WCHAR wide[8], number[16];
    const char *text = "abc";

    FALLBACKS_ONLY();
    /* As lstrcpyn: at most size - 1 characters and a zero. */
    munit_assert_ptr_equal(nt31_lstrcpynA(narrow, "abcdefghij", 4), narrow);
    munit_assert_string_equal(narrow, "abc");
    munit_assert_ptr_equal(nt31_lstrcpynW(wide, L"xy", 8), wide);
    munit_assert_true(lstrcmpW(wide, L"xy") == 0);
    munit_assert_false(nt31_IsDBCSLeadByteEx(1252, 'a'));
    munit_assert_ptr_equal(nt31_CharNextExA(1252, text, 0), text + 1);
    munit_assert_ptr_equal(nt31_CharPrevExA(1252, text, text + 2, 0), text + 1);

    /* The number without a format; the result counts the zero. */
    munit_assert_int(nt31_GetNumberFormatW(LOCALE_USER_DEFAULT, 0, L"1234567", NULL, number, 16), ==, 8);
    munit_assert_true(lstrcmpW(number, L"1234567") == 0);
    munit_assert_int(nt31_GetNumberFormatW(LOCALE_USER_DEFAULT, 0, L"1234567", NULL, NULL, 0), ==, 8);
    munit_assert_int(nt31_GetNumberFormatW(LOCALE_USER_DEFAULT, 0, L"1234567", NULL, number, 4), ==, 0);
    munit_assert_int(GetLastError(), ==, ERROR_INSUFFICIENT_BUFFER);
}

TEST(files)
{
    WIN32_FIND_DATAW wide_data;
    WIN32_FIND_DATAA narrow_data;
    char short_narrow[MAX_PATH];
    WCHAR short_wide[MAX_PATH];
    DWORD written, high = 77;
    HANDLE search, file = CreateFileA("fallback.tmp", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);

    munit_assert_true(file != INVALID_HANDLE_VALUE);
    WriteFile(file, "12345", 5, &written, NULL);
    CloseHandle(file);
    FALLBACKS_ONLY();

    search = nt31_FindFirstFileExW(L"fallback.tmp", FindExInfoStandard, &wide_data, FindExSearchNameMatch, NULL, 0);
    munit_assert_true(search != INVALID_HANDLE_VALUE);
    munit_assert_true(wide_data.nFileSizeLow == 5);
    FindClose(search);
    search = nt31_FindFirstFileExA("fallback.tmp", FindExInfoStandard, &narrow_data, FindExSearchNameMatch, NULL, 0);
    munit_assert_true(search != INVALID_HANDLE_VALUE);
    FindClose(search);
    munit_assert_true(nt31_FindFirstFileExA("no such file.tmp", FindExInfoStandard, &narrow_data, FindExSearchNameMatch,
                                            NULL, 0) == INVALID_HANDLE_VALUE);

    /* Without the function of the system: the size of the data. */
    munit_assert_true(nt31_GetCompressedFileSizeW(L"fallback.tmp", &high) == 5 && high == 0);
    munit_assert_true(nt31_GetCompressedFileSizeW(L"no such file.tmp", &high) == 0xFFFFFFFF);

    munit_assert_true(nt31_GetShortPathNameA("fallback.tmp", short_narrow, MAX_PATH) > 0);
    munit_assert_true(GetFileAttributesA(short_narrow) != 0xFFFFFFFF);
    munit_assert_true(nt31_GetShortPathNameW(L"fallback.tmp", short_wide, MAX_PATH) > 0);
    munit_assert_true(GetFileAttributesW(short_wide) != 0xFFFFFFFF);
    DeleteFileA("fallback.tmp");
}

TEST(thread_language)
{
    LCID before = GetThreadLocale();
    LANGID english = MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US);

    FALLBACKS_ONLY();
    /* The thread locale selects the language of resources on Windows NT 3.x. */
    munit_assert_int(nt31_SetThreadUILanguage(english), ==, english);
    munit_assert_int(LANGIDFROMLCID(GetThreadLocale()), ==, english);
    SetThreadLocale(before);
}

static volatile LONG timer_calls;
static VOID CALLBACK count_timer(PVOID parameter, BOOLEAN fired) { InterlockedIncrement((LPLONG)parameter); }

TEST(timers)
{
    HANDLE once = NULL, periodic = NULL;
    LONG periodic_calls = 0;

    FALLBACKS_ONLY();
    munit_assert_true(nt31_CreateTimerQueueTimer(&once, NULL, count_timer, (PVOID)&timer_calls, 50, 0, WT_EXECUTEDEFAULT));
    munit_assert_true(nt31_CreateTimerQueueTimer(&periodic, NULL, count_timer, &periodic_calls, 20, 20, WT_EXECUTEDEFAULT));
    Sleep(500);
    munit_assert_int(timer_calls, ==, 1);
    munit_assert_int(periodic_calls, >=, 3);
    munit_assert_true(nt31_DeleteTimerQueueTimer(NULL, once, INVALID_HANDLE_VALUE));
    munit_assert_true(nt31_DeleteTimerQueueTimer(NULL, periodic, INVALID_HANDLE_VALUE));
    periodic_calls = 0;
    Sleep(100);
    munit_assert_int(periodic_calls, ==, 0);
    /* Only the default queue. */
    munit_assert_false(nt31_CreateTimerQueueTimer(&once, (HANDLE)1, count_timer, NULL, 1, 0, 0));
}

TEST(results_that_are_cleared)
{
    BOOL composition = TRUE;
    LSA_HANDLE policy = (LSA_HANDLE)1;
    PLSA_UNICODE_STRING rights = (PLSA_UNICODE_STRING)1;
    PVOID buffer = (PVOID)1;
    PLSA_REFERENCED_DOMAIN_LIST domains = (PLSA_REFERENCED_DOMAIN_LIST)1;
    PLSA_TRANSLATED_NAME names = (PLSA_TRANSLATED_NAME)1;
    ULONG count = 9;
    LPVOID object = (LPVOID)1;
    LPMALLOC allocator = (LPMALLOC)1;
    LPOLESTR text = (LPOLESTR)1;
    LPDATAOBJECT data = (LPDATAOBJECT)1;
    LPSTREAM stream = (LPSTREAM)1;
    LPITEMIDLIST list = (LPITEMIDLIST)1;
    SCRIPT_CACHE cache = (SCRIPT_CACHE)1;

    FALLBACKS_ONLY();
    munit_assert_true(nt31_DwmIsCompositionEnabled(&composition) == S_OK && composition == FALSE);

    munit_assert_true(nt31_LsaOpenPolicy(NULL, NULL, 0, &policy) == STATUS_NOT_IMPLEMENTED && policy == NULL);
    munit_assert_true(nt31_LsaEnumerateAccountRights(NULL, NULL, &rights, &count) == STATUS_NOT_IMPLEMENTED);
    munit_assert_true(rights == NULL && count == 0);
    count = 9;
    munit_assert_true(nt31_LsaEnumerateAccountsWithUserRight(NULL, NULL, &buffer, &count) == STATUS_NOT_IMPLEMENTED);
    munit_assert_true(buffer == NULL && count == 0);
    munit_assert_true(nt31_LsaLookupSids(NULL, 0, NULL, &domains, &names) == STATUS_NOT_IMPLEMENTED);
    munit_assert_true(domains == NULL && names == NULL);

    munit_assert_true(nt31_CoCreateInstance(&IID_IUnknown, NULL, CLSCTX_ALL, &IID_IUnknown, &object) ==
                      REGDB_E_CLASSNOTREG);
    munit_assert_null(object);
    object = (LPVOID)1;
    munit_assert_true(nt31_CoGetClassObject(&IID_IUnknown, CLSCTX_ALL, NULL, &IID_IUnknown, &object) ==
                      REGDB_E_CLASSNOTREG);
    munit_assert_null(object);
    munit_assert_true(nt31_CoGetMalloc(1, &allocator) == E_NOTIMPL && allocator == NULL);
    munit_assert_true(nt31_StringFromCLSID(&IID_IUnknown, &text) == E_NOTIMPL && text == NULL);
    munit_assert_true(nt31_OleGetClipboard(&data) == E_NOTIMPL && data == NULL);
    munit_assert_true(nt31_CreateStreamOnHGlobal(NULL, TRUE, &stream) == E_NOTIMPL && stream == NULL);
    allocator = (LPMALLOC)1;
    munit_assert_true(nt31_SHGetMalloc(&allocator) == E_NOTIMPL && allocator == NULL);
    munit_assert_true(nt31_SHGetSpecialFolderLocation(NULL, 0, &list) == E_NOTIMPL && list == NULL);
    munit_assert_true(nt31_ScriptFreeCache(&cache) == S_OK && cache == NULL);
}

TEST(automation_strings)
{
    BSTR text, bytes;
    VARIANTARG value, copy;
    SYSTEMTIME time;

    FALLBACKS_ONLY();
    text = nt31_SysAllocString(L"hello");
    munit_assert_not_null(text);
    munit_assert_true(nt31_SysStringLen(text) == 5 && nt31_SysStringByteLen(text) == 10);
    munit_assert_true(lstrcmpW(text, L"hello") == 0 && text[5] == 0);
    munit_assert_null(nt31_SysAllocString(NULL));
    munit_assert_true(nt31_SysStringLen(NULL) == 0);
    munit_assert_true(nt31_SysReAllocStringLen(&text, L"other text", 5));
    munit_assert_true(nt31_SysStringLen(text) == 5 && lstrcmpW(text, L"other") == 0);
    nt31_SysFreeString(text);
    nt31_SysFreeString(NULL);

    text = nt31_SysAllocStringLen(L"abcdef", 3);
    munit_assert_true(nt31_SysStringLen(text) == 3 && text[2] == L'c' && text[3] == 0);
    nt31_SysFreeString(text);
    /* Without a source text: room for the characters, filled with zeros. */
    text = nt31_SysAllocStringLen(NULL, 4);
    munit_assert_true(nt31_SysStringLen(text) == 4 && text[0] == 0 && text[3] == 0);
    nt31_SysFreeString(text);
    bytes = nt31_SysAllocStringByteLen("abc", 3);
    munit_assert_true(nt31_SysStringByteLen(bytes) == 3 && memcmp(bytes, "abc", 3) == 0);
    nt31_SysFreeString(bytes);

    memset(&value, 0xff, sizeof(value));
    nt31_VariantInit(&value);
    munit_assert_int(value.vt, ==, VT_EMPTY);
    value.vt = VT_BSTR;
    value.bstrVal = nt31_SysAllocString(L"in a variant");
    nt31_VariantInit(&copy);
    munit_assert_true(nt31_VariantCopy(&copy, &value) == S_OK);
    munit_assert_true(copy.vt == VT_BSTR && copy.bstrVal != value.bstrVal);
    munit_assert_true(lstrcmpW(copy.bstrVal, L"in a variant") == 0);
    munit_assert_true(nt31_VariantClear(&value) == S_OK && value.vt == VT_EMPTY);
    munit_assert_true(nt31_VariantClear(&copy) == S_OK);
    value.vt = VT_I4;
    value.lVal = 42;
    munit_assert_true(nt31_VariantCopy(&copy, &value) == S_OK && copy.vt == VT_I4 && copy.lVal == 42);
    /* An array needs the system: not cleared and not copied here. */
    value.vt = VT_ARRAY | VT_I4;
    munit_assert_true(nt31_VariantClear(&value) == DISP_E_BADVARTYPE);
    munit_assert_true(nt31_VariantCopy(&copy, &value) == DISP_E_BADVARTYPE);

    /* 34177.5 is 1993-07-27 12:00. */
    munit_assert_true(nt31_VariantTimeToSystemTime(34177.5, &time));
    munit_assert_true(time.wYear == 1993 && time.wMonth == 7 && time.wDay == 27 && time.wHour == 12 &&
                      time.wMinute == 0);
    munit_assert_false(nt31_VariantTimeToSystemTime(-1.0, &time));
}

static int CALLBACK count_family(const LOGFONTW *font, const TEXTMETRICW *metrics, DWORD type, LPARAM data)
{
    ++*(int *)data;
    return 1;
}

TEST(fonts)
{
    HDC dc = CreateCompatibleDC(NULL);
    HFONT font = CreateFontA(-16, 0, 0, 0, FW_NORMAL, 0, 0, 0, ANSI_CHARSET, OUT_TT_ONLY_PRECIS, 0, 0, 0, "Arial");
    HGDIOBJ previous = SelectObject(dc, font);
    LOGFONTW all;
    WORD glyphs[4] = {0, 0, 0, 0}, placed[4];
    GCP_RESULTSW results;
    SIZE size = {0, 0};
    int widths[2] = {0, 0}, families = 0;

    FALLBACKS_ONLY();
    munit_assert_true(nt31_GetGlyphIndicesW(dc, L"AB\xFFFE", 3, glyphs, GGI_MARK_NONEXISTING_GLYPHS) == 3);
    munit_assert_true(glyphs[0] != 0 && glyphs[0] != 0xFFFF && glyphs[1] != glyphs[0]);
    munit_assert_true(glyphs[2] == 0xFFFF);

    memset(&results, 0, sizeof(results));
    results.lStructSize = sizeof(results);
    results.lpGlyphs = placed;
    results.nGlyphs = 4;
    munit_assert_true(nt31_GetCharacterPlacementW(dc, L"AB", 2, 0, &results, 0) != 0);
    munit_assert_true(results.nGlyphs == 2 && placed[0] == glyphs[0] && placed[1] == glyphs[1]);

    munit_assert_true(nt31_GetTextExtentPointI(dc, glyphs, 2, &size));
    munit_assert_true(size.cx > 0 && size.cy > 0);
    munit_assert_true(nt31_GetCharWidthI(dc, 0, 2, glyphs, widths));
    munit_assert_true(widths[0] > 0 && widths[1] > 0);

    memset(&all, 0, sizeof(all));
    all.lfCharSet = DEFAULT_CHARSET;
    nt31_EnumFontFamiliesExW(dc, &all, (FONTENUMPROCW)count_family, (LPARAM)&families, 0);
    munit_assert_int(families, >, 0);

    SelectObject(dc, previous);
    DeleteObject(font);
    DeleteDC(dc);
}

static HHOOK message_box_hook;

/* Ends a message box as soon as it is active: the test has no user. */
static LRESULT CALLBACK close_message_box(int code, WPARAM wParam, LPARAM lParam)
{
    if (code == HCBT_ACTIVATE)
        PostMessageA((HWND)wParam, WM_COMMAND, IDCANCEL, 0);
    return CallNextHookEx(message_box_hook, code, wParam, lParam);
}

TEST(windows)
{
    HWND window = make_window(WS_OVERLAPPEDWINDOW);
    RECT client = {0, 0, 0, 0}, real;
    WCHAR text[32];
    FLASHWINFO flash;
    MSGBOXPARAMSA narrow_box;
    MSGBOXPARAMSW wide_box;
    BYTE keys[256];
    WCHAR typed[4];
    HDC dc = CreateCompatibleDC(NULL);
    HBITMAP bitmap = CreateCompatibleBitmap(dc, 64, 64);
    HGDIOBJ previous = SelectObject(dc, bitmap);

    munit_assert_not_null(window);
    FALLBACKS_ONLY();
    nt31_GetEffectiveClientRect(window, &client, NULL);
    GetClientRect(window, &real);
    munit_assert_true(EqualRect(&client, &real) && client.right > 0);
    munit_assert_int(nt31_InternalGetWindowText(window, text, 32), ==, 11);
    munit_assert_true(lstrcmpW(text, L"window text") == 0);

    flash.cbSize = sizeof(flash);
    flash.hwnd = window;
    flash.dwFlags = FLASHW_ALL;
    flash.uCount = 1;
    flash.dwTimeout = 0;
    nt31_FlashWindowEx(&flash);
    munit_assert_true(nt31_InSendMessageEx(NULL) == ISMEX_NOSEND);
    munit_assert_true(nt31_GetThemeSysColor(NULL, COLOR_WINDOW) == GetSysColor(COLOR_WINDOW));

    memset(keys, 0, sizeof(keys));
    munit_assert_int(nt31_ToUnicodeEx('A', 0, keys, typed, 4, 0, NULL), ==, ToUnicode('A', 0, keys, typed, 4, 0));
    munit_assert_true(nt31_MapVirtualKeyExA(VK_RETURN, 0, NULL) == MapVirtualKeyA(VK_RETURN, 0));
    munit_assert_true(nt31_MapVirtualKeyExW(VK_RETURN, 0, NULL) == MapVirtualKeyW(VK_RETURN, 0));

    munit_assert_true(nt31_DrawIconEx(dc, 0, 0, LoadIconA(NULL, (LPCSTR)IDI_APPLICATION), 32, 32, 0, NULL, DI_NORMAL));
    /* No menu: the system function that the fallback uses rejects the call. */
    munit_assert_false(nt31_TrackPopupMenuEx(NULL, 0, 0, 0, window, NULL));

    message_box_hook = SetWindowsHookExA(WH_CBT, close_message_box, NULL, GetCurrentThreadId());
    munit_assert_not_null(message_box_hook);
    memset(&narrow_box, 0, sizeof(narrow_box));
    narrow_box.cbSize = sizeof(narrow_box);
    narrow_box.lpszText = "text";
    narrow_box.lpszCaption = "caption";
    narrow_box.dwStyle = MB_OKCANCEL | MB_USERICON;
    munit_assert_int(nt31_MessageBoxIndirectA(&narrow_box), ==, IDCANCEL);
    memset(&wide_box, 0, sizeof(wide_box));
    wide_box.cbSize = sizeof(wide_box);
    wide_box.lpszText = L"text";
    wide_box.lpszCaption = L"caption";
    wide_box.dwStyle = MB_OKCANCEL;
    munit_assert_int(nt31_MessageBoxIndirectW(&wide_box), ==, IDCANCEL);
    UnhookWindowsHookEx(message_box_hook);

    SelectObject(dc, previous);
    DeleteObject(bitmap);
    DeleteDC(dc);
    DestroyWindow(window);
}

TEST(scroll_bars)
{
    HWND window = make_window(WS_OVERLAPPEDWINDOW | WS_VSCROLL);
    SCROLLINFO information;

    munit_assert_not_null(window);
    FALLBACKS_ONLY();
    memset(&information, 0, sizeof(information));
    information.cbSize = sizeof(information);
    information.fMask = SIF_RANGE | SIF_POS | SIF_PAGE;
    information.nMin = 0;
    information.nMax = 200;
    information.nPage = 20;
    information.nPos = 30;
    munit_assert_int(nt31_SetScrollInfo(window, SB_VERT, &information, FALSE), ==, 30);
    munit_assert_int(GetScrollPos(window, SB_VERT), ==, 30);
    memset(&information, 0, sizeof(information));
    information.cbSize = sizeof(information);
    information.fMask = SIF_RANGE | SIF_POS | SIF_PAGE;
    munit_assert_true(nt31_GetScrollInfo(window, SB_VERT, &information));
    /* The page size is not kept without the function of the system. */
    munit_assert_true(information.nMax == 200 && information.nPos == 30 && information.nPage == 0);
    DestroyWindow(window);
}

TEST(menu_items)
{
    HMENU bar = CreateMenu(), popup = CreatePopupMenu();
    MENUITEMINFOW wide;
    MENUITEMINFOA narrow;
    WCHAR text[32];
    char narrow_text[32];
    HWND window;
    RECT rectangle = {-1, -1, -1, -1};

    FALLBACKS_ONLY();
    memset(&wide, 0, sizeof(wide));
    wide.cbSize = sizeof(wide);
    wide.fMask = MIIM_TYPE | MIIM_ID | MIIM_STATE;
    wide.fType = MFT_STRING;
    wide.wID = 100;
    wide.fState = MFS_CHECKED;
    wide.dwTypeData = L"&First";
    munit_assert_true(nt31_InsertMenuItemW(popup, 0, TRUE, &wide));
    memset(&narrow, 0, sizeof(narrow));
    narrow.cbSize = sizeof(narrow);
    narrow.fMask = MIIM_TYPE | MIIM_ID;
    narrow.fType = MFT_STRING;
    narrow.wID = 101;
    narrow.dwTypeData = "Second";
    munit_assert_true(nt31_InsertMenuItemA(popup, 1, TRUE, &narrow));
    wide.fMask = MIIM_TYPE;
    wide.fType = MFT_SEPARATOR;
    munit_assert_true(nt31_InsertMenuItemW(popup, 1, TRUE, &wide));
    wide.fMask = MIIM_TYPE | MIIM_SUBMENU;
    wide.fType = MFT_STRING;
    wide.hSubMenu = popup;
    wide.dwTypeData = L"&Menu";
    munit_assert_true(nt31_InsertMenuItemW(bar, 0, TRUE, &wide));

    munit_assert_int(GetMenuItemCount(popup), ==, 3);
    munit_assert_true(GetMenuItemID(popup, 0) == 100 && GetMenuItemID(popup, 2) == 101);
    munit_assert_true(GetMenuState(popup, 0, MF_BYPOSITION) & MF_CHECKED);
    munit_assert_true(GetMenuState(popup, 1, MF_BYPOSITION) & MF_SEPARATOR);
    munit_assert_ptr_equal(GetSubMenu(bar, 0), popup);

    memset(&wide, 0, sizeof(wide));
    wide.cbSize = sizeof(wide);
    wide.fMask = MIIM_TYPE | MIIM_ID | MIIM_STATE | MIIM_SUBMENU;
    wide.dwTypeData = text;
    wide.cch = 32;
    munit_assert_true(nt31_GetMenuItemInfoW(popup, 0, TRUE, &wide));
    munit_assert_true(wide.wID == 100 && (wide.fState & MFS_CHECKED) && wide.hSubMenu == NULL);
    munit_assert_true(lstrcmpW(text, L"&First") == 0 && wide.cch == 6);
    memset(&narrow, 0, sizeof(narrow));
    narrow.cbSize = sizeof(narrow);
    narrow.fMask = MIIM_TYPE | MIIM_ID;
    narrow.dwTypeData = narrow_text;
    narrow.cch = 32;
    munit_assert_true(nt31_GetMenuItemInfoA(popup, 101, FALSE, &narrow));
    munit_assert_true(narrow.wID == 101 && strcmp(narrow_text, "Second") == 0);
    wide.fMask = MIIM_SUBMENU | MIIM_TYPE;
    wide.dwTypeData = NULL;
    wide.cch = 0;
    munit_assert_true(nt31_GetMenuItemInfoW(bar, 0, TRUE, &wide));
    munit_assert_true(wide.hSubMenu == popup && wide.cch == 5);
    munit_assert_false(nt31_GetMenuItemInfoW(popup, 9, TRUE, &wide));

    memset(&wide, 0, sizeof(wide));
    wide.cbSize = sizeof(wide);
    wide.fMask = MIIM_STATE | MIIM_TYPE;
    wide.fState = MFS_GRAYED;
    wide.fType = MFT_STRING;
    wide.dwTypeData = L"Renamed";
    munit_assert_true(nt31_SetMenuItemInfoW(popup, 0, TRUE, &wide));
    munit_assert_true(GetMenuState(popup, 0, MF_BYPOSITION) & MF_GRAYED);
    munit_assert_false(GetMenuState(popup, 0, MF_BYPOSITION) & MF_CHECKED);
    GetMenuStringW(popup, 0, text, 32, MF_BYPOSITION);
    munit_assert_true(lstrcmpW(text, L"Renamed") == 0 && GetMenuItemID(popup, 0) == 100);
    memset(&narrow, 0, sizeof(narrow));
    narrow.cbSize = sizeof(narrow);
    narrow.fMask = MIIM_STATE;
    narrow.fState = MFS_CHECKED;
    munit_assert_true(nt31_SetMenuItemInfoA(popup, 101, FALSE, &narrow));
    munit_assert_true(GetMenuState(popup, 101, MF_BYCOMMAND) & MF_CHECKED);

    /* One item of the group has the mark. */
    munit_assert_true(nt31_CheckMenuRadioItem(popup, 100, 101, 100, MF_BYCOMMAND));
    munit_assert_true(GetMenuState(popup, 100, MF_BYCOMMAND) & MF_CHECKED);
    munit_assert_false(GetMenuState(popup, 101, MF_BYCOMMAND) & MF_CHECKED);
    munit_assert_false(nt31_CheckMenuRadioItem(popup, 100, 101, 105, MF_BYCOMMAND));

    window = CreateWindowExA(0, "EDIT", "", WS_OVERLAPPEDWINDOW, 10, 10, 300, 200, NULL, bar, GetModuleHandleA(NULL),
                             NULL);
    munit_assert_not_null(window);
    munit_assert_true(nt31_GetMenuItemRect(window, bar, 0, &rectangle));
    munit_assert_int(rectangle.bottom - rectangle.top + 1, ==, GetSystemMetrics(SM_CYMENU));
    munit_assert_false(nt31_GetMenuItemRect(window, bar, 5, &rectangle));
    DestroyWindow(window);
}

static void bitmap_size(HANDLE bitmap, LONG width, LONG height)
{
    BITMAP size;

    munit_assert_not_null(bitmap);
    munit_assert_true(GetObjectA(bitmap, sizeof size, &size) != 0);
    munit_assert_long(size.bmWidth, ==, width);
    munit_assert_long(size.bmHeight, ==, height);
    DeleteObject(bitmap);
}

TEST(images)
{
    /* A bitmap file of 4 x 2 pixels with 24 bits each: 14 bytes of file
       header, 40 of bitmap information, 2 rows of 12 bytes. */
    static const BYTE file_data[14 + 40 + 24] = {
        'B', 'M', sizeof file_data, 0, 0, 0, 0, 0, 0, 0, 54, 0, 0, 0,
        40, 0, 0, 0, 4, 0, 0, 0, 2, 0, 0, 0, 1, 0, 24, 0};
    HANDLE file = CreateFileA("image.bmp", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    DWORD written;

    munit_assert_true(file != INVALID_HANDLE_VALUE);
    WriteFile(file, file_data, sizeof file_data, &written, NULL);
    CloseHandle(file);
    FALLBACKS_ONLY();
    bitmap_size(nt31_LoadImageW(NULL, L"image.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE), 4, 2);
    bitmap_size(nt31_LoadImageA(NULL, "image.bmp", IMAGE_BITMAP, 8, 6, LR_LOADFROMFILE), 8, 6);
    SetLastError(0);
    munit_assert_null(nt31_LoadImageA(NULL, "image.bmp", IMAGE_ICON, 0, 0, LR_LOADFROMFILE));
    munit_assert_ulong(GetLastError(), ==, ERROR_CALL_NOT_IMPLEMENTED);
    munit_assert_null(nt31_LoadImageW(NULL, L"no file.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE));
    DeleteFileA("image.bmp");

    /* Resources of the system. */
    bitmap_size(nt31_LoadImageA(NULL, MAKEINTRESOURCEA(32754 /* OBM_DNARROW */), IMAGE_BITMAP, 20, 10, 0), 20, 10);
    munit_assert_not_null(nt31_LoadImageW(NULL, (LPCWSTR)IDI_APPLICATION, IMAGE_ICON, 0, 0, LR_SHARED));
    munit_assert_not_null(nt31_LoadImageA(NULL, (LPCSTR)IDC_ARROW, IMAGE_CURSOR, 0, 0, LR_SHARED));
    nt31_winapi_set_lookup(NULL);
}

static void check_arguments(LPCWSTR line, int expected, const LPCWSTR *arguments)
{
    int count = -1, i;
    LPWSTR *argv = nt31_CommandLineToArgvW(line, &count);

    munit_assert_not_null(argv);
    munit_assert_int(count, ==, expected);
    for (i = 0; i < expected; ++i)
        munit_assert_true(lstrcmpW(argv[i], arguments[i]) == 0);
    munit_assert_null(argv[expected]);
    munit_assert_null(LocalFree(argv));
}

TEST(command_line)
{
    static const LPCWSTR simple[] = {L"prog.exe", L"a", L"b"};
    static const LPCWSTR quoted[] = {L"C:\\Program Files\\x.exe", L"a b", L"c\\d e", L"f\"g", L"h\\i"};
    static const LPCWSTR doubled[] = {L"x\\\"y", L"", L"a\"b"};
    int count = -1;
    LPWSTR *argv;

    FALLBACKS_ONLY();
    check_arguments(L"prog.exe  a\tb ", 3, simple);
    check_arguments(L"\"C:\\Program Files\\x.exe\" \"a b\" c\\\\\"d e\" f\\\"g h\\i", 5, quoted);
    /* The program name takes no escapes; two quotes in a quoted part give one
       quote and end the quoted part. */
    check_arguments(L"x\\\"y \"\" \"a\"\"b\"", 3, doubled);

    argv = nt31_CommandLineToArgvW(L"", &count);
    munit_assert_not_null(argv);
    munit_assert_int(count, ==, 1);
    munit_assert_true(lstrlenW(argv[0]) > 0);
    LocalFree(argv);
    munit_assert_null(nt31_CommandLineToArgvW(L"a b", NULL));
    munit_assert_ulong(GetLastError(), ==, ERROR_INVALID_PARAMETER);
}

TEST(network_names)
{
    WCHAR buffer[32];
    DWORD length = 32;

    FALLBACKS_ONLY();
    munit_assert_ulong(nt31_WNetFormatNetworkNameW(L"provider", L"\\\\server\\share", buffer, &length, 0, 40), ==,
                       NO_ERROR);
    munit_assert_true(lstrcmpW(buffer, L"\\\\server\\share") == 0);
    length = 4;
    munit_assert_ulong(nt31_WNetFormatNetworkNameW(L"provider", L"\\\\server\\share", buffer, &length, 0, 40), ==,
                       ERROR_MORE_DATA);
    munit_assert_ulong(length, ==, 15);
}

/* Without the system functions and without comctl32.dll of Windows NT 3.1
   (CreateStatusWindow, DrawStatusText): no status bar, and no drawing. */
TEST(status_bar)
{
    HDC dc = GetDC(NULL);
    RECT area = {0, 0, 10, 10};

    FALLBACKS_ONLY();
    SetLastError(0);
    munit_assert_null(nt31_CreateStatusWindowW(WS_CHILD, L"text", NULL, 1));
    munit_assert_ulong(GetLastError(), ==, ERROR_CALL_NOT_IMPLEMENTED);
    munit_assert_null(nt31_CreateStatusWindowA(WS_CHILD, "text", NULL, 1));
    nt31_DrawStatusTextW(dc, &area, L"text", 0);
    nt31_DrawStatusTextA(dc, &area, "text", 0);
    ReleaseDC(NULL, dc);
}

/* FindWindowEx of the layer: the children in Z order (that is, in the order
   of creation), class and title without case, a class atom, and top-level
   windows. */
TEST(find_window)
{
    HINSTANCE instance = GetModuleHandleA(NULL);
    HWND parent, first, second, button;

    FALLBACKS_ONLY();
    parent = CreateWindowExA(0, "STATIC", "nt31 find_window test", WS_POPUP, 0, 0, 100, 100, NULL, NULL, instance,
                             NULL);
    munit_assert_not_null(parent);
    first = CreateWindowExA(0, "STATIC", "one", WS_CHILD, 0, 0, 10, 10, parent, NULL, instance, NULL);
    second = CreateWindowExA(0, "STATIC", "two", WS_CHILD, 0, 10, 10, 10, parent, NULL, instance, NULL);
    button = CreateWindowExA(0, "BUTTON", "two", WS_CHILD, 0, 20, 10, 10, parent, NULL, instance, NULL);
    munit_assert_ptr_equal(nt31_FindWindowExW(parent, NULL, L"Static", NULL), first);
    munit_assert_ptr_equal(nt31_FindWindowExW(parent, first, L"Static", NULL), second);
    munit_assert_null(nt31_FindWindowExW(parent, second, L"Static", NULL));
    munit_assert_ptr_equal(nt31_FindWindowExW(parent, NULL, NULL, L"TWO"), second);
    munit_assert_ptr_equal(nt31_FindWindowExA(parent, NULL, "button", "two"), button);
    munit_assert_ptr_equal(nt31_FindWindowExA(parent, NULL, (LPCSTR)(ULONG_PTR)GetClassWord(button, GCW_ATOM), NULL),
                           button);
    munit_assert_null(nt31_FindWindowExA(parent, NULL, "STATIC", "three"));
    munit_assert_ptr_equal(nt31_FindWindowExA(NULL, NULL, "Static", "nt31 find_window test"), parent);
    DestroyWindow(parent);
}

/* A file of the temporary directory: its name in the buffer. */
static void temporary_file(WCHAR *path, const WCHAR *name, const char *text)
{
    HANDLE file;
    DWORD written;

    GetTempPathW(MAX_PATH, path);
    lstrcatW(path, name);
    if (text == NULL)
        return;
    file = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    munit_assert_ptr_not_equal(file, INVALID_HANDLE_VALUE);
    WriteFile(file, text, lstrlenA(text), &written, NULL);
    CloseHandle(file);
}

static DWORD file_size(const WCHAR *path)
{
    WIN32_FIND_DATAW found;
    HANDLE search = FindFirstFileW(path, &found);

    if (search == INVALID_HANDLE_VALUE)
        return (DWORD)-1;
    FindClose(search);
    return found.nFileSizeLow;
}

/* CopyFile2, CopyFileEx and MoveFileWithProgress without progress
   reports: CopyFile and MoveFileEx. */
TEST(file_copies)
{
    WCHAR from[MAX_PATH], to[MAX_PATH], moved[MAX_PATH];
    char from_a[MAX_PATH], to_a[MAX_PATH], moved_a[MAX_PATH];
    COPYFILE2_EXTENDED_PARAMETERS parameters;

    FALLBACKS_ONLY();
    temporary_file(from, L"nt31fb_a.txt", "12345");
    temporary_file(to, L"nt31fb_b.txt", "1");
    temporary_file(moved, L"nt31fb_c.txt", NULL);
    WideCharToMultiByte(CP_ACP, 0, from, -1, from_a, MAX_PATH, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, to, -1, to_a, MAX_PATH, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, moved, -1, moved_a, MAX_PATH, NULL, NULL);
    DeleteFileW(moved);

    memset(&parameters, 0, sizeof(parameters));
    parameters.dwSize = sizeof(parameters);
    parameters.dwCopyFlags = COPY_FILE_FAIL_IF_EXISTS;
    munit_assert_ulong(nt31_CopyFile2(from, to, &parameters), ==, HRESULT_FROM_WIN32(ERROR_FILE_EXISTS));
    munit_assert_ulong(file_size(to), ==, 1);
    munit_assert_ulong(nt31_CopyFile2(from, to, NULL), ==, S_OK);
    munit_assert_ulong(file_size(to), ==, 5);

    DeleteFileW(to);
    munit_assert_true(nt31_CopyFileExW(from, to, NULL, NULL, NULL, 0));
    munit_assert_false(nt31_CopyFileExW(from, to, NULL, NULL, NULL, COPY_FILE_FAIL_IF_EXISTS));
    munit_assert_false(nt31_CopyFileExA(from_a, to_a, NULL, NULL, NULL, COPY_FILE_FAIL_IF_EXISTS));
    munit_assert_true(nt31_CopyFileExA(from_a, to_a, NULL, NULL, NULL, 0));

    munit_assert_true(nt31_MoveFileWithProgressW(to, moved, NULL, NULL, 0));
    munit_assert_ulong(file_size(to), ==, (DWORD)-1);
    munit_assert_false(nt31_MoveFileWithProgressA(from_a, moved_a, NULL, NULL, 0));
    munit_assert_true(nt31_MoveFileWithProgressA(from_a, moved_a, NULL, NULL, MOVEFILE_REPLACE_EXISTING));
    munit_assert_ulong(file_size(moved), ==, 5);
    munit_assert_ulong(file_size(from), ==, (DWORD)-1);
    DeleteFileW(moved);
}

/* GetComputerNameEx: each name kind gives the computer name, the domain
   kinds an empty text; the size rules of the later function. */
TEST(computer_names)
{
    WCHAR name[MAX_COMPUTERNAME_LENGTH + 1], buffer[64];
    char buffer_a[64];
    DWORD length = MAX_COMPUTERNAME_LENGTH + 1, size;

    FALLBACKS_ONLY();
    munit_assert_true(GetComputerNameW(name, &length));
    size = 64;
    munit_assert_true(nt31_GetComputerNameExW(ComputerNameNetBIOS, buffer, &size));
    munit_assert_ulong(size, ==, length);
    munit_assert_true(lstrcmpW(buffer, name) == 0);
    size = 1;
    munit_assert_false(nt31_GetComputerNameExW(ComputerNamePhysicalNetBIOS, buffer, &size));
    munit_assert_ulong(GetLastError(), ==, ERROR_MORE_DATA);
    munit_assert_ulong(size, ==, length + 1);
    size = 64;
    munit_assert_true(nt31_GetComputerNameExW(ComputerNameDnsDomain, buffer, &size));
    munit_assert_ulong(size, ==, 0);
    munit_assert_int(buffer[0], ==, 0);
    size = 64;
    munit_assert_true(nt31_GetComputerNameExA(ComputerNameDnsHostname, buffer_a, &size));
    munit_assert_ulong(size, ==, length);
    munit_assert_false(nt31_GetComputerNameExW(ComputerNameMax, buffer, &size));
    munit_assert_ulong(GetLastError(), ==, ERROR_INVALID_PARAMETER);
}

/* Locale and language functions of later systems. */
TEST(locale_functions)
{
    char name[64], system_name[64];
    WCHAR upper[8], iso[8];
    LANGID language;

    FALLBACKS_ONLY();
    munit_assert_int(nt31_GetLocaleInfoA(LOCALE_USER_DEFAULT, LOCALE_SENGLANGUAGE, name, sizeof(name)), >, 1);
    GetLocaleInfoA(LOCALE_USER_DEFAULT, LOCALE_SENGLANGUAGE, system_name, sizeof(system_name));
    munit_assert_string_equal(name, system_name);
    munit_assert_int(nt31_GetLocaleInfoW(0x0407, LOCALE_SISO639LANGNAME, iso, 8), ==, 3);
    munit_assert_true(lstrcmpW(iso, L"de") == 0);
    munit_assert_int(nt31_GetLocaleInfoW(0x040A, LOCALE_SISO3166CTRYNAME, iso, 8), ==, 3);
    munit_assert_true(lstrcmpW(iso, L"ES") == 0);
    munit_assert_int(nt31_GetLocaleInfoA(0x0409, LOCALE_SISO3166CTRYNAME, name, sizeof(name)), ==, 3);
    munit_assert_string_equal(name, "US");

    language = nt31_GetSystemDefaultUILanguage();
    munit_assert_int(PRIMARYLANGID(language), !=, 0);
    munit_assert_int(nt31_GetUserDefaultUILanguage(), ==, language);

    munit_assert_int(nt31_LCMapStringEx(NULL, LCMAP_UPPERCASE, L"abc", -1, upper, 8, NULL, NULL, 0), ==, 4);
    munit_assert_true(lstrcmpW(upper, L"ABC") == 0);
    munit_assert_int(nt31_LCMapStringEx(NULL, LCMAP_LOWERCASE, L"ABC", -1, NULL, 0, NULL, NULL, 0), ==, 4);
    munit_assert_int(nt31_LCMapStringEx(NULL, LCMAP_UPPERCASE, L"abc", -1, upper, 2, NULL, NULL, 0), ==, 0);
    munit_assert_int(nt31_CompareStringEx(NULL, NORM_IGNORECASE | NORM_IGNOREKANATYPE, L"abc", -1, L"ABC", -1, NULL,
                                          NULL, 0), ==, CSTR_EQUAL);
    munit_assert_int(nt31_CompareStringEx(NULL, 0, L"abc", 3, L"abd", 3, NULL, NULL, 0), ==, CSTR_LESS_THAN);
    munit_assert_ulong(GetLastError(), ==, ERROR_INSUFFICIENT_BUFFER);

    munit_assert_int(nt31_CompareStringOrdinal(L"abc", -1, L"ABC", -1, TRUE), ==, CSTR_EQUAL);
    munit_assert_int(nt31_CompareStringOrdinal(L"abc", -1, L"ABC", -1, FALSE), ==, CSTR_GREATER_THAN);
    munit_assert_int(nt31_CompareStringOrdinal(L"ab", 2, L"abc", 3, FALSE), ==, CSTR_LESS_THAN);
}

/* Process, environment and module functions of later systems. */
TEST(process_functions)
{
    SYSTEM_INFO information;
    SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX processors[34];
    DWORD length = 0;
    USHORT groupCount = 0, groups[1];
    GROUP_AFFINITY affinity, previous;
    CONTEXT context;
    FILETIME before, precise;
    HMODULE module;
    LPWCH block, entry;
    BOOL found = FALSE;
    UINT mode;

    FALLBACKS_ONLY();
    GetSystemInfo(&information);
    munit_assert_ulong(nt31_GetActiveProcessorCount(0xFFFF), ==, information.dwNumberOfProcessors);
    munit_assert_false(nt31_GetLogicalProcessorInformationEx(RelationAll, NULL, &length));
    munit_assert_ulong(GetLastError(), ==, ERROR_INSUFFICIENT_BUFFER);
    munit_assert_ulong(length, ==, (information.dwNumberOfProcessors + 2) * sizeof(processors[0]));
    munit_assert_true(nt31_GetLogicalProcessorInformationEx(RelationGroup, processors, &length));
    munit_assert_int(processors[0].Relationship, ==, RelationGroup);
    munit_assert_uint(processors[0].Group.GroupInfo[0].ActiveProcessorCount, ==, information.dwNumberOfProcessors);
    munit_assert_false(nt31_GetProcessGroupAffinity(GetCurrentProcess(), &groupCount, NULL));
    munit_assert_uint(groupCount, ==, 1);
    munit_assert_true(nt31_GetProcessGroupAffinity(GetCurrentProcess(), &groupCount, groups));
    munit_assert_uint(groups[0], ==, 0);
    munit_assert_true(nt31_GetThreadGroupAffinity(GetCurrentThread(), &affinity));
    munit_assert_uint(affinity.Group, ==, 0);
    munit_assert_true(affinity.Mask != 0);
    munit_assert_true(nt31_SetThreadGroupAffinity(GetCurrentThread(), &affinity, &previous));
    munit_assert_true(previous.Mask == affinity.Mask);
    affinity.Group = 1;
    munit_assert_false(nt31_SetThreadGroupAffinity(GetCurrentThread(), &affinity, NULL));
    munit_assert_ulong(GetLastError(), ==, ERROR_INVALID_PARAMETER);
    munit_assert_size(nt31_GetLargePageMinimum(), ==, 0);
    memset(&context, 0xFF, sizeof(context));
    nt31_RtlCaptureContext(&context);
    munit_assert_ulong(context.ContextFlags, ==, 0);

    mode = SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX);
    munit_assert_uint(nt31_GetErrorMode(), ==, SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX);
    SetErrorMode(mode);

    GetSystemTimeAsFileTime(&before);
    nt31_GetSystemTimePreciseAsFileTime(&precise);
    munit_assert_true(CompareFileTime(&precise, &before) >= 0);

    SetEnvironmentVariableA("NT31_FALLBACK_TEST", "yes");
    block = nt31_GetEnvironmentStringsW();
    munit_assert_not_null(block);
    for (entry = block; *entry != 0; entry += lstrlenW(entry) + 1)
        if (lstrcmpW(entry, L"NT31_FALLBACK_TEST=yes") == 0)
            found = TRUE;
    munit_assert_true(found);
    munit_assert_true(nt31_FreeEnvironmentStringsW(block));
    SetEnvironmentVariableA("NT31_FALLBACK_TEST", NULL);

    munit_assert_true(
        nt31_GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, L"kernel32.dll", &module));
    munit_assert_ptr_equal(module, GetModuleHandleW(L"kernel32.dll"));
    munit_assert_true(nt31_GetModuleHandleExW(
        GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        (LPCWSTR)(void *)temporary_file, &module));
    munit_assert_ptr_equal(module, GetModuleHandleW(NULL));
    munit_assert_true(nt31_GetModuleHandleExA(0, "kernel32.dll", &module));
    munit_assert_ptr_equal(module, GetModuleHandleA("kernel32.dll"));
    FreeLibrary(module);
    munit_assert_false(nt31_GetModuleHandleExA(0, "nt31_no_such_module.dll", &module));
    munit_assert_null(module);
    munit_assert_false(nt31_GetModuleHandleExA(0, "kernel32.dll", NULL));
    munit_assert_ulong(GetLastError(), ==, ERROR_INVALID_PARAMETER);
}

/* RegDeleteKeyEx without registry views: RegDeleteKey. */
TEST(registry_key_deletion)
{
    HKEY key;

    FALLBACKS_ONLY();
    munit_assert_long(RegCreateKeyW(HKEY_CURRENT_USER, L"Software\\nt31_fallback_test", &key), ==, ERROR_SUCCESS);
    RegCloseKey(key);
    munit_assert_long(nt31_RegDeleteKeyExW(HKEY_CURRENT_USER, L"Software\\nt31_fallback_test", 0, 0), ==,
                      ERROR_SUCCESS);
    munit_assert_long(RegOpenKeyW(HKEY_CURRENT_USER, L"Software\\nt31_fallback_test", &key), !=, ERROR_SUCCESS);
}

/* The COM and automation functions without OLE 2: no objects, the out
   pointers are NULL; CoInitializeEx takes only the apartment model. */
TEST(com_functions)
{
    IUnknown *object = (IUnknown *)(ULONG_PTR)1;
    LPOLESTR text = (LPOLESTR)(ULONG_PTR)1;
    VARIANT from, to;

    FALLBACKS_ONLY();
    munit_assert_ulong(nt31_CoInitializeEx(NULL, COINIT_MULTITHREADED), ==, E_NOTIMPL);
    munit_assert_ulong(nt31_CoInitializeEx(NULL, COINIT_APARTMENTTHREADED), ==, nt31_CoInitialize(NULL));
    munit_assert_ulong(nt31_ProgIDFromCLSID(&IID_IUnknown, &text), ==, E_NOTIMPL);
    munit_assert_null(text);
    munit_assert_ulong(nt31_GetRunningObjectTable(0, (LPRUNNINGOBJECTTABLE *)&object), ==, E_NOTIMPL);
    munit_assert_null(object);
    object = (IUnknown *)(ULONG_PTR)1;
    munit_assert_ulong(nt31_CreateBindCtx(0, (LPBC *)&object), ==, E_NOTIMPL);
    munit_assert_null(object);
    object = (IUnknown *)(ULONG_PTR)1;
    munit_assert_ulong(nt31_CreateFileMoniker(L"C:\\", (LPMONIKER *)&object), ==, E_NOTIMPL);
    munit_assert_null(object);
    object = (IUnknown *)(ULONG_PTR)1;
    munit_assert_ulong(nt31_CreateItemMoniker(L"!", L"item", (LPMONIKER *)&object), ==, E_NOTIMPL);
    munit_assert_null(object);
    object = (IUnknown *)(ULONG_PTR)1;
    munit_assert_ulong(nt31_CreateErrorInfo((ICreateErrorInfo **)&object), ==, E_NOTIMPL);
    munit_assert_null(object);
    object = (IUnknown *)(ULONG_PTR)1;
    munit_assert_ulong(nt31_GetErrorInfo(0, (IErrorInfo **)&object), ==, S_FALSE);
    munit_assert_null(object);
    object = (IUnknown *)(ULONG_PTR)1;
    munit_assert_ulong(nt31_SHGetDesktopFolder((IShellFolder **)&object), ==, E_NOTIMPL);
    munit_assert_null(object);

    memset(&from, 0, sizeof(from));
    memset(&to, 0, sizeof(to));
    from.vt = VT_I4;
    from.lVal = 42;
    munit_assert_ulong(nt31_VariantChangeType(&to, &from, 0, VT_BSTR), ==, DISP_E_TYPEMISMATCH);
    munit_assert_ulong(nt31_VariantChangeType(&to, &from, 0, VT_I4), ==, S_OK);
    munit_assert_int(to.vt, ==, VT_I4);
    munit_assert_long(to.lVal, ==, 42);
}

/* CertGetNameString without crypt32.dll: an empty name (the result counts
   the end of the text). */
TEST(certificate_name)
{
    char name[8] = "x";

    FALLBACKS_ONLY();
    munit_assert_ulong(nt31_CertGetNameStringA(NULL, CERT_NAME_SIMPLE_DISPLAY_TYPE, 0, NULL, name, sizeof(name)), ==,
                       1);
    munit_assert_int(name[0], ==, 0);
}

/* InitCommonControlsEx of the layer: the classes of the layer. */
TEST(common_controls)
{
    INITCOMMONCONTROLSEX classes = {sizeof(classes), ICC_WIN95_CLASSES | ICC_USEREX_CLASSES};
    WNDCLASSW information;

    FALLBACKS_ONLY();
    munit_assert_true(nt31_InitCommonControlsEx(&classes));
    munit_assert_true(GetClassInfoW(GetModuleHandleW(NULL), L"ComboBoxEx32", &information));
}

/* Display functions of later systems for one screen. */
TEST(display_settings)
{
    DEVMODEW mode;
    DEVMODEA mode_a;

    FALLBACKS_ONLY();
    memset(&mode, 0, sizeof(mode));
    mode.dmSize = sizeof(mode);
    munit_assert_true(nt31_EnumDisplaySettingsW(NULL, ENUM_CURRENT_SETTINGS, &mode));
    munit_assert_ulong(mode.dmPelsWidth, ==, GetSystemMetrics(SM_CXSCREEN));
    munit_assert_ulong(mode.dmPelsHeight, ==, GetSystemMetrics(SM_CYSCREEN));
    memset(&mode_a, 0, sizeof(mode_a));
    mode_a.dmSize = sizeof(mode_a);
    munit_assert_true(nt31_EnumDisplaySettingsA(NULL, ENUM_REGISTRY_SETTINGS, &mode_a));
    munit_assert_ulong(mode_a.dmPelsWidth, ==, GetSystemMetrics(SM_CXSCREEN));
    munit_assert_false(nt31_EnumDisplaySettingsA(NULL, 0, &mode_a));
    munit_assert_long(nt31_ChangeDisplaySettingsExW(L"\\\\.\\DISPLAY2", NULL, NULL, 0, NULL), ==,
                      DISP_CHANGE_BADPARAM);
    munit_assert_long(nt31_ChangeDisplaySettingsExA("\\\\.\\DISPLAY2", NULL, NULL, 0, NULL), ==,
                      DISP_CHANGE_BADPARAM);
}

/* Character sets of fonts, icons from resource data, and child windows
   with the functions of Windows NT 3.x. */
TEST(gdi_functions)
{
    static const struct {
        BITMAPINFOHEADER header;
        RGBQUAD colours[2];
        BYTE colour_bits[16 * 4], mask_bits[16 * 4];
    } icon = {{sizeof(BITMAPINFOHEADER), 16, 32, 1, 1, BI_RGB, 0, 0, 0, 2, 0}, {{0, 0, 0, 0}, {255, 255, 255, 0}}};
    HDC screen = GetDC(NULL);
    TEXTMETRICW metrics;
    CHARSETINFO information;
    HICON handle;
    HWND parent, child;
    POINT point = {15, 15};

    FALLBACKS_ONLY();
    GetTextMetricsW(screen, &metrics);
    munit_assert_int(nt31_GetTextCharset(screen), ==, metrics.tmCharSet);
    ReleaseDC(NULL, screen);

    munit_assert_true(nt31_TranslateCharsetInfo((DWORD *)(ULONG_PTR)RUSSIAN_CHARSET, &information, TCI_SRCCHARSET));
    munit_assert_uint(information.ciACP, ==, 1251);
    munit_assert_true(nt31_TranslateCharsetInfo((DWORD *)(ULONG_PTR)1253, &information, TCI_SRCCODEPAGE));
    munit_assert_uint(information.ciCharset, ==, GREEK_CHARSET);
    munit_assert_false(nt31_TranslateCharsetInfo((DWORD *)(ULONG_PTR)42, &information, TCI_SRCCODEPAGE));

    handle = nt31_CreateIconFromResourceEx((PBYTE)&icon, sizeof(icon), TRUE, 0x00030000, 16, 16, 0);
    munit_assert_not_null(handle);
    DestroyIcon(handle);

    parent = CreateWindowExA(0, "STATIC", "parent", WS_POPUP, 0, 0, 100, 100, NULL, NULL, GetModuleHandleA(NULL), NULL);
    child = CreateWindowExA(0, "STATIC", "child", WS_CHILD | WS_VISIBLE, 10, 10, 20, 20, parent, NULL,
                            GetModuleHandleA(NULL), NULL);
    munit_assert_ptr_equal(nt31_ChildWindowFromPointEx(parent, point, CWP_ALL), child);
    DestroyWindow(parent);
}

/* The folder dialog of the layer: the callback selects a directory and
   presses OK; the list gives the path. */
static int CALLBACK select_and_close(HWND dialog, UINT message, LPARAM parameter, LPARAM data)
{
    if (message == BFFM_INITIALIZED) {
        SendMessageW(dialog, BFFM_SETSELECTIONW, TRUE, data);
        PostMessageW(dialog, WM_COMMAND, IDOK, 0);
    }
    return 0;
}

static int CALLBACK select_and_close_a(HWND dialog, UINT message, LPARAM parameter, LPARAM data)
{
    if (message == BFFM_INITIALIZED) {
        SendMessageA(dialog, BFFM_SETSELECTIONA, TRUE, data);
        PostMessageA(dialog, WM_COMMAND, IDOK, 0);
    }
    return 0;
}

TEST(folder_dialog)
{
    WCHAR directory[MAX_PATH], path[MAX_PATH], display_name[MAX_PATH];
    char directory_a[MAX_PATH], path_a[MAX_PATH], display_name_a[MAX_PATH];
    BROWSEINFOW information;
    BROWSEINFOA information_a;
    LPITEMIDLIST list;

    FALLBACKS_ONLY();
    temporary_file(directory, L"nt31brws", NULL);
    CreateDirectoryW(directory, NULL);

    memset(&information, 0, sizeof(information));
    information.pszDisplayName = display_name;
    information.lpszTitle = L"Folder";
    information.lpfn = select_and_close;
    information.lParam = (LPARAM)directory;
    list = nt31_SHBrowseForFolderW(&information);
    munit_assert_not_null(list);
    munit_assert_true(nt31_SHGetPathFromIDListW(list, path));
    munit_assert_true(lstrcmpiW(path, directory) == 0);
    munit_assert_true(lstrcmpiW(display_name, L"nt31brws") == 0);

    WideCharToMultiByte(CP_ACP, 0, directory, -1, directory_a, MAX_PATH, NULL, NULL);
    memset(&information_a, 0, sizeof(information_a));
    information_a.pszDisplayName = display_name_a;
    information_a.lpszTitle = "Folder";
    information_a.lpfn = select_and_close_a;
    information_a.lParam = (LPARAM)directory_a;
    list = nt31_SHBrowseForFolderA(&information_a);
    munit_assert_not_null(list);
    munit_assert_true(nt31_SHGetPathFromIDListA(list, path_a));
    munit_assert_true(lstrcmpiA(path_a, directory_a) == 0);
    munit_assert_true(lstrcmpiA(display_name_a, "nt31brws") == 0);
    RemoveDirectoryW(directory);
}

/* The processes of the test job_objects: with NT31_JOB_ROLE=child the
   program starts itself as the grandchild, writes the identifier of the
   grandchild into the file NT31_JOB_FILE, and waits; the grandchild waits. */
static BOOL start_self(PROCESS_INFORMATION *process)
{
    STARTUPINFOA startup;
    char path[MAX_PATH];

    memset(&startup, 0, sizeof(startup));
    startup.cb = sizeof(startup);
    GetModuleFileNameA(NULL, path, MAX_PATH);
    return CreateProcessA(path, NULL, NULL, NULL, FALSE, 0, NULL, NULL, &startup, process);
}

static void __attribute__((constructor)) job_test_role(void)
{
    char role[16], file[MAX_PATH], text[16];
    PROCESS_INFORMATION grandchild;
    HANDLE output;
    DWORD written;

    if (GetEnvironmentVariableA("NT31_JOB_ROLE", role, sizeof(role)) == 0)
        return;
    if (lstrcmpA(role, "child") == 0 && GetEnvironmentVariableA("NT31_JOB_FILE", file, MAX_PATH) != 0) {
        SetEnvironmentVariableA("NT31_JOB_ROLE", "grandchild");
        if (start_self(&grandchild)) {
            output = CreateFileA(file, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
            wsprintfA(text, "%lu", grandchild.dwProcessId);
            WriteFile(output, text, lstrlenA(text), &written, NULL);
            CloseHandle(output);
        }
    }
    Sleep(60000);
    ExitProcess(1);
}

/* Jobs of the layer: TerminateJobObject ends the assigned process and the
   process that it started (Windows NT 3.1 does not record the parent of a
   process: there only the assigned process); limits that the layer cannot
   keep fail. */
TEST(job_objects)
{
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits;
    PROCESS_INFORMATION child;
    HANDLE job, grandchild = NULL, input;
    WCHAR file[MAX_PATH];
    char file_a[MAX_PATH], text[16];
    DWORD code, got = 0;
    int i;

    FALLBACKS_ONLY();
    temporary_file(file, L"nt31job.txt", NULL);
    DeleteFileW(file);
    WideCharToMultiByte(CP_ACP, 0, file, -1, file_a, MAX_PATH, NULL, NULL);
    SetEnvironmentVariableA("NT31_JOB_FILE", file_a);
    SetEnvironmentVariableA("NT31_JOB_ROLE", "child");
    munit_assert_true(start_self(&child));
    SetEnvironmentVariableA("NT31_JOB_ROLE", NULL);
    for (i = 0; i < 300 && grandchild == NULL; i++) {
        Sleep(100);
        input = CreateFileW(file, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (input != INVALID_HANDLE_VALUE) {
            ReadFile(input, text, sizeof(text) - 1, &got, NULL);
            CloseHandle(input);
            text[got] = 0;
            if (got > 0)
                grandchild = OpenProcess(SYNCHRONIZE | PROCESS_TERMINATE, FALSE, strtoul(text, NULL, 10));
        }
    }
    munit_assert_not_null(grandchild);

    job = nt31_CreateJobObjectW(NULL, NULL);
    munit_assert_not_null(job);
    memset(&limits, 0, sizeof(limits));
    limits.BasicLimitInformation.LimitFlags = 0x00000008; /* JOB_OBJECT_LIMIT_ACTIVE_PROCESS */
    munit_assert_false(nt31_SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits)));
    munit_assert_ulong(GetLastError(), ==, ERROR_NOT_SUPPORTED);
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE | JOB_OBJECT_LIMIT_BREAKAWAY_OK;
    munit_assert_true(nt31_SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits)));
    memset(&limits, 0xff, sizeof(limits));
    munit_assert_true(nt31_QueryInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits),
                                                     &code));
    munit_assert_ulong(code, ==, sizeof(limits));
    munit_assert_ulong(limits.BasicLimitInformation.LimitFlags, ==,
                       JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE | JOB_OBJECT_LIMIT_BREAKAWAY_OK);
    munit_assert_ulong(limits.BasicLimitInformation.ActiveProcessLimit, ==, 0);
    {
        /* This process in a job that ends its processes at an unhandled
           exception: no error box. */
        HANDLE own = nt31_CreateJobObjectW(NULL, NULL);
        UINT mode = SetErrorMode(0);
        SetErrorMode(mode & ~SEM_NOGPFAULTERRORBOX);
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_DIE_ON_UNHANDLED_EXCEPTION;
        munit_assert_true(nt31_SetInformationJobObject(own, JobObjectExtendedLimitInformation, &limits, sizeof(limits)));
        munit_assert_true(nt31_AssignProcessToJobObject(own, GetCurrentProcess()));
        munit_assert_true((SetErrorMode(mode) & SEM_NOGPFAULTERRORBOX) != 0);
        CloseHandle(own);
    }
    munit_assert_true(nt31_AssignProcessToJobObject(job, child.hProcess));
    munit_assert_true(nt31_TerminateJobObject(job, 7));
    munit_assert_ulong(WaitForSingleObject(child.hProcess, 10000), ==, WAIT_OBJECT_0);
    GetExitCodeProcess(child.hProcess, &code);
    munit_assert_ulong(code, ==, 7);
    if ((GetVersion() & 0xFFFF) == 0x0A03) {
        munit_assert_ulong(WaitForSingleObject(grandchild, 0), ==, WAIT_TIMEOUT);
        TerminateProcess(grandchild, 1);
    } else {
        munit_assert_ulong(WaitForSingleObject(grandchild, 10000), ==, WAIT_OBJECT_0);
    }
    CloseHandle(grandchild);
    CloseHandle(child.hProcess);
    CloseHandle(child.hThread);
    CloseHandle(job);
    DeleteFileW(file);

    job = nt31_CreateJobObjectA(NULL, NULL);
    munit_assert_not_null(job);
    munit_assert_false(nt31_TerminateJobObject(NULL, 1));
    munit_assert_ulong(GetLastError(), ==, ERROR_INVALID_HANDLE);
    CloseHandle(job);
}

static HANDLE iocp_pipe(HANDLE port, ULONG_PTR key, unsigned number, OVERLAPPED *io, HANDLE *client)
{
    WCHAR name[64];
    HANDLE server;

    wsprintfW(name, L"\\\\.\\pipe\\nt31-iocp-%lu-%u", GetCurrentProcessId(), number);
    server = CreateNamedPipeW(name, PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED, PIPE_TYPE_BYTE | PIPE_WAIT, 1, 64, 64,
                              0, NULL);
    munit_assert_true(server != INVALID_HANDLE_VALUE);
    munit_assert_ptr_equal(nt31_CreateIoCompletionPort(server, port, key, 1), port);
    memset(io, 0, sizeof(*io));
    munit_assert_false(ConnectNamedPipe(server, io));
    munit_assert_ulong(GetLastError(), ==, ERROR_IO_PENDING);
    *client = CreateFileW(name, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    munit_assert_true(*client != INVALID_HANDLE_VALUE);
    return server;
}

/* The overlapped operations of a pipe as in Ninja: the connection, a read,
   and the end of the pipe. Windows NT 3.x needs the count of ReadFile also
   for an overlapped operation. */
static void iocp_pipe_operations(HANDLE port)
{
    OVERLAPPED io, *overlapped;
    ULONG_PTR key;
    DWORD bytes;
    HANDLE server, client, event;
    char buffer[8];

    server = iocp_pipe(port, 7, 0, &io, &client);
    munit_assert_true(nt31_GetQueuedCompletionStatus(port, &bytes, &key, &overlapped, 5000));
    munit_assert_ulong(key, ==, 7);
    munit_assert_ptr_equal(overlapped, &io);
    munit_assert_null(io.hEvent);
    /* As in Ninja: the result of the ended operation, with a wait. */
    munit_assert_true(GetOverlappedResult(server, &io, &bytes, TRUE));

    munit_assert_false(ReadFile(server, buffer, sizeof(buffer), &bytes, &io));
    munit_assert_ulong(GetLastError(), ==, ERROR_IO_PENDING);
    munit_assert_true(WriteFile(client, "abc", 3, &bytes, NULL));
    munit_assert_true(nt31_GetQueuedCompletionStatus(port, &bytes, &key, &overlapped, 5000));
    munit_assert_ulong(bytes, ==, 3);
    munit_assert_memory_equal(3, buffer, "abc");

    /* The low bit of the event: no packet, the event only. */
    event = CreateEventW(NULL, TRUE, FALSE, NULL);
    io.hEvent = (HANDLE)((ULONG_PTR)event | 1);
    munit_assert_false(ReadFile(server, buffer, sizeof(buffer), &bytes, &io));
    munit_assert_ulong(GetLastError(), ==, ERROR_IO_PENDING);
    munit_assert_true(WriteFile(client, "d", 1, &bytes, NULL));
    munit_assert_ulong(WaitForSingleObject(event, 5000), ==, WAIT_OBJECT_0);
    munit_assert_false(nt31_GetQueuedCompletionStatus(port, &bytes, &key, &overlapped, 100));
    munit_assert_ulong(GetLastError(), ==, WAIT_TIMEOUT);
    io.hEvent = NULL;
    CloseHandle(event);

    /* The event of the program: the packet and the event. */
    event = CreateEventW(NULL, TRUE, FALSE, NULL);
    io.hEvent = event;
    munit_assert_false(ReadFile(server, buffer, sizeof(buffer), &bytes, &io));
    munit_assert_ulong(GetLastError(), ==, ERROR_IO_PENDING);
    munit_assert_true(WriteFile(client, "f", 1, &bytes, NULL));
    munit_assert_true(nt31_GetQueuedCompletionStatus(port, &bytes, &key, &overlapped, 5000));
    munit_assert_ulong(bytes, ==, 1);
    munit_assert_ptr_equal(io.hEvent, event);
    munit_assert_ulong(WaitForSingleObject(event, 0), ==, WAIT_OBJECT_0);
    io.hEvent = NULL;
    CloseHandle(event);

    munit_assert_false(ReadFile(server, buffer, sizeof(buffer), &bytes, &io));
    munit_assert_ulong(GetLastError(), ==, ERROR_IO_PENDING);
    CloseHandle(client);
    munit_assert_false(nt31_GetQueuedCompletionStatus(port, &bytes, &key, &overlapped, 5000));
    munit_assert_ptr_equal(overlapped, &io);
    munit_assert_ulong(GetLastError(), ==, ERROR_BROKEN_PIPE);
    CloseHandle(server);
}

/* Completion ports of the layer: queues of packets in their order, a wait
   with a time limit, and the operations of a pipe. */
TEST(completion_ports)
{
    OVERLAPPED first, second, io, *overlapped;
    OVERLAPPED_ENTRY entries[2];
    ULONG_PTR key;
    ULONG removed;
    DWORD bytes;
    HANDLE port, server, client;
    char buffer[8];

    FALLBACKS_ONLY();
    port = nt31_CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 1);
    munit_assert_not_null(port);
    munit_assert_true(nt31_PostQueuedCompletionStatus(port, 1, 10, &first));
    munit_assert_true(nt31_PostQueuedCompletionStatus(port, 2, 20, &second));
    munit_assert_true(nt31_GetQueuedCompletionStatus(port, &bytes, &key, &overlapped, 1000));
    munit_assert_ulong(bytes, ==, 1);
    munit_assert_ulong(key, ==, 10);
    munit_assert_ptr_equal(overlapped, &first);
    munit_assert_true(nt31_GetQueuedCompletionStatus(port, &bytes, &key, &overlapped, 1000));
    munit_assert_ulong(key, ==, 20);
    munit_assert_ptr_equal(overlapped, &second);
    munit_assert_false(nt31_GetQueuedCompletionStatus(port, &bytes, &key, &overlapped, 10));
    munit_assert_ulong(GetLastError(), ==, WAIT_TIMEOUT);
    munit_assert_null(overlapped);
    munit_assert_false(nt31_GetQueuedCompletionStatus(NULL, &bytes, &key, &overlapped, 0));
    munit_assert_ulong(GetLastError(), ==, ERROR_INVALID_HANDLE);

    /* The Ex form takes the packets that are there, up to its count. */
    munit_assert_true(nt31_PostQueuedCompletionStatus(port, 1, 10, &first));
    munit_assert_true(nt31_PostQueuedCompletionStatus(port, 2, 20, &second));
    munit_assert_true(nt31_PostQueuedCompletionStatus(port, 3, 30, &io));
    munit_assert_true(nt31_GetQueuedCompletionStatusEx(port, entries, 2, &removed, 1000, FALSE));
    munit_assert_ulong(removed, ==, 2);
    munit_assert_ulong(entries[0].lpCompletionKey, ==, 10);
    munit_assert_ptr_equal(entries[1].lpOverlapped, &second);
    munit_assert_ulong(entries[1].dwNumberOfBytesTransferred, ==, 2);
    munit_assert_true(nt31_GetQueuedCompletionStatusEx(port, entries, 2, &removed, 1000, FALSE));
    munit_assert_ulong(removed, ==, 1);
    munit_assert_ulong(entries[0].lpCompletionKey, ==, 30);
    munit_assert_false(nt31_GetQueuedCompletionStatusEx(port, entries, 2, &removed, 10, FALSE));
    munit_assert_ulong(GetLastError(), ==, WAIT_TIMEOUT);
    munit_assert_ulong(removed, ==, 0);
    iocp_pipe_operations(port);

    /* The layer's ReadFile takes NULL for the count, as later systems. */
    server = iocp_pipe(port, 8, 99, &io, &client);
    munit_assert_true(nt31_GetQueuedCompletionStatus(port, &bytes, &key, &overlapped, 5000));
    munit_assert_false(ReadFile(server, buffer, sizeof(buffer), NULL, &io));
    munit_assert_ulong(GetLastError(), ==, ERROR_IO_PENDING);
    munit_assert_true(WriteFile(client, "e", 1, &bytes, NULL));
    munit_assert_true(nt31_GetQueuedCompletionStatus(port, &bytes, &key, &overlapped, 5000));
    munit_assert_ulong(key, ==, 8);
    munit_assert_ulong(bytes, ==, 1);
    CloseHandle(client);
    CloseHandle(server);
    CloseHandle(port);
    nt31_winapi_set_lookup(NULL);
}

static VOID CALLBACK note_wait(PVOID done, BOOLEAN timedOut)
{
    SetEvent((HANDLE)done);
    if (timedOut)
        SetLastError(ERROR_TIMEOUT);
}

static DWORD WINAPI work_item(LPVOID done)
{
    SetEvent((HANDLE)done);
    return 0;
}

TEST(waits_and_work_items)
{
    HANDLE object = CreateEventA(NULL, FALSE, FALSE, NULL), done = CreateEventA(NULL, FALSE, FALSE, NULL), wait;
    LONG value = 1, same = 1, other = 0;
    CPINFOEXW info;
    WCHAR name[MAX_PATH];
    DWORD length;

    FALLBACKS_ONLY();
    /* A registered wait calls its callback when the object is signalled,
       and after the time-out. */
    munit_assert_true(nt31_RegisterWaitForSingleObject(&wait, object, note_wait, done, INFINITE, WT_EXECUTEONLYONCE));
    munit_assert_ulong(WaitForSingleObject(done, 200), ==, WAIT_TIMEOUT);
    SetEvent(object);
    munit_assert_ulong(WaitForSingleObject(done, 5000), ==, WAIT_OBJECT_0);
    munit_assert_true(nt31_UnregisterWaitEx(wait, INVALID_HANDLE_VALUE));
    munit_assert_true(nt31_RegisterWaitForSingleObject(&wait, object, note_wait, done, 50, 0));
    munit_assert_ulong(WaitForSingleObject(done, 5000), ==, WAIT_OBJECT_0);
    munit_assert_true(nt31_UnregisterWait(wait));

    munit_assert_true(nt31_QueueUserWorkItem(work_item, done, 0));
    munit_assert_ulong(WaitForSingleObject(done, 5000), ==, WAIT_OBJECT_0);

    munit_assert_false(nt31_WaitOnAddress(&value, &same, sizeof(value), 30));
    munit_assert_ulong(GetLastError(), ==, ERROR_TIMEOUT);
    munit_assert_true(nt31_WaitOnAddress(&value, &other, sizeof(value), INFINITE));

    munit_assert_true(nt31_GetCPInfoExW(CP_ACP, 0, &info));
    munit_assert_uint(info.CodePage, ==, GetACP());
    munit_assert_uint(info.MaxCharSize, >=, 1);
    munit_assert_false(nt31_GetCPInfoExW(CP_ACP, 1, &info));

    length = nt31_GetModuleBaseNameW(GetCurrentProcess(), NULL, name, MAX_PATH);
    munit_assert_ulong(length, >, 4);
    munit_assert_true(lstrcmpiW(name + length - 4, L".exe") == 0);
    munit_assert_ulong(nt31_SymSetOptions(SYMOPT_UNDNAME), ==, SYMOPT_UNDNAME);

    CloseHandle(object);
    CloseHandle(done);
    nt31_winapi_set_lookup(NULL);
}

/* More operations than one wait takes: the data of the last pipe arrives. */
TEST(completion_ports_with_many_pipes)
{
    enum { PIPES = 70 };
    static OVERLAPPED io[PIPES];
    static HANDLE servers[PIPES], clients[PIPES];
    OVERLAPPED *overlapped;
    ULONG_PTR key;
    DWORD bytes;
    HANDLE port;
    char buffers[PIPES][4];
    unsigned i;

    FALLBACKS_ONLY();
    port = nt31_CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 1);
    munit_assert_not_null(port);
    for (i = 0; i < PIPES; ++i)
        servers[i] = iocp_pipe(port, i, i + 1, &io[i], &clients[i]);
    for (i = 0; i < PIPES; ++i)
        munit_assert_true(nt31_GetQueuedCompletionStatus(port, &bytes, &key, &overlapped, 5000));
    for (i = 0; i < PIPES; ++i) {
        munit_assert_false(ReadFile(servers[i], buffers[i], sizeof(buffers[i]), &bytes, &io[i]));
        munit_assert_ulong(GetLastError(), ==, ERROR_IO_PENDING);
    }
    munit_assert_true(WriteFile(clients[PIPES - 1], "z", 1, &bytes, NULL));
    munit_assert_true(nt31_GetQueuedCompletionStatus(port, &bytes, &key, &overlapped, 5000));
    munit_assert_ulong(key, ==, PIPES - 1);
    munit_assert_ulong(bytes, ==, 1);
    munit_assert_ptr_equal(overlapped, &io[PIPES - 1]);
    for (i = 0; i < PIPES; ++i) {
        CloseHandle(clients[i]);
        CloseHandle(servers[i]);
    }
    CloseHandle(port);
    nt31_winapi_set_lookup(NULL);
}

/* With a system that has completion ports (Windows NT 3.5 and later), the
   port is the one of the system: a port of the layer is a semaphore. */
TEST(completion_ports_of_the_system)
{
    HANDLE port;

    if (!GetProcAddress(GetModuleHandleA("kernel32.dll"), "CreateIoCompletionPort"))
        return;
    port = nt31_CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 1);
    munit_assert_not_null(port);
    munit_assert_false(ReleaseSemaphore(port, 1, NULL));
    iocp_pipe_operations(port);
    CloseHandle(port);
}

/* RegisterClassEx and GetClassInfoEx with the functions of Windows NT 3.1:
   a window of the class can be made; the small icon is lost. */
TEST(window_classes)
{
    WNDCLASSEXW wide;
    WNDCLASSEXA narrow;
    HINSTANCE instance = GetModuleHandleW(NULL);
    HWND window;

    FALLBACKS_ONLY();
    memset(&wide, 0, sizeof(wide));
    wide.cbSize = sizeof(wide);
    wide.lpfnWndProc = DefWindowProcW;
    wide.hInstance = instance;
    wide.hIconSm = LoadIconW(NULL, (LPCWSTR)IDI_APPLICATION);
    wide.lpszClassName = L"nt31_class_ex_w";
    munit_assert_int(nt31_RegisterClassExW(&wide), !=, 0);
    window = CreateWindowW(L"nt31_class_ex_w", L"", WS_POPUP, 0, 0, 10, 10, NULL, NULL, instance, NULL);
    munit_assert_not_null(window);
    DestroyWindow(window);
    memset(&wide, 0xFF, sizeof(wide));
    munit_assert_true(nt31_GetClassInfoExW(instance, L"nt31_class_ex_w", &wide));
    munit_assert_ptr_equal(wide.hInstance, instance);
    munit_assert_null(wide.hIconSm);
    UnregisterClassW(L"nt31_class_ex_w", instance);

    memset(&narrow, 0, sizeof(narrow));
    narrow.cbSize = sizeof(narrow) - 4;
    narrow.lpfnWndProc = DefWindowProcA;
    narrow.hInstance = instance;
    narrow.lpszClassName = "nt31_class_ex_a";
    munit_assert_int(nt31_RegisterClassExA(&narrow), ==, 0);
    munit_assert_ulong(GetLastError(), ==, ERROR_INVALID_PARAMETER);
    narrow.cbSize = sizeof(narrow);
    munit_assert_int(nt31_RegisterClassExA(&narrow), !=, 0);
    munit_assert_true(nt31_GetClassInfoExA(instance, "nt31_class_ex_a", &narrow));
    munit_assert_false(nt31_GetClassInfoExA(instance, "nt31_no_such_class", &narrow));
    UnregisterClassA("nt31_class_ex_a", instance);
}

/* The keyboard layout of the thread. */
TEST(key_translation)
{
    BYTE state[256];
    WORD character = 0;
    WCHAR typed[4] = {0};

    FALLBACKS_ONLY();
    memset(state, 0, sizeof(state));
    munit_assert_int(nt31_ToAsciiEx('A', MapVirtualKeyA('A', 0), state, &character, 0, NULL), ==, 1);
    munit_assert_int(character, ==, 'a');
    /* With the system: the ToUnicodeEx export of Windows NT 3.51 does not work. */
    nt31_winapi_set_lookup(NULL);
    munit_assert_int(nt31_ToUnicodeEx('A', MapVirtualKeyA('A', 0), state, typed, 4, 0, GetKeyboardLayout(0)), ==, 1);
    munit_assert_int(typed[0], ==, L'a');
}

/* SignalObjectAndWait: an event, a mutex or a semaphore as the signal. */
TEST(signal_and_wait)
{
    HANDLE event = CreateEventA(NULL, FALSE, FALSE, NULL), done = CreateEventA(NULL, TRUE, TRUE, NULL);
    HANDLE mutex = CreateMutexA(NULL, TRUE, NULL), semaphore = CreateSemaphoreA(NULL, 0, 1, NULL);

    FALLBACKS_ONLY();
    munit_assert_ulong(nt31_SignalObjectAndWait(event, done, 1000, FALSE), ==, WAIT_OBJECT_0);
    munit_assert_ulong(WaitForSingleObject(event, 0), ==, WAIT_OBJECT_0);
    munit_assert_ulong(nt31_SignalObjectAndWait(mutex, done, 1000, FALSE), ==, WAIT_OBJECT_0);
    munit_assert_ulong(nt31_SignalObjectAndWait(semaphore, done, 1000, FALSE), ==, WAIT_OBJECT_0);
    munit_assert_ulong(WaitForSingleObject(semaphore, 0), ==, WAIT_OBJECT_0);
    munit_assert_ulong(nt31_SignalObjectAndWait(event, event, 10, FALSE), ==, WAIT_OBJECT_0);
    CloseHandle(event);
    CloseHandle(done);
    CloseHandle(mutex);
    CloseHandle(semaphore);
}

/* A provider context for random numbers only. */
TEST(cryptographic_provider)
{
    HCRYPTPROV provider = 0;
    BYTE bytes[16], zero[16];

    FALLBACKS_ONLY();
    munit_assert_true(nt31_CryptAcquireContextA(&provider, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT));
    munit_assert_true(provider != 0);
    munit_assert_true(nt31_CryptAcquireContextW(&provider, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT));
    memset(bytes, 0, sizeof(bytes));
    memset(zero, 0, sizeof(zero));
    munit_assert_true(nt31_CryptGenRandom(provider, sizeof(bytes), bytes));
    munit_assert_true(memcmp(bytes, zero, sizeof(bytes)) != 0);
    munit_assert_true(nt31_CryptReleaseContext(provider, 0));
}

/* Base64 of crypt32.dll: one line without line ends; other formats and
   flags fail. */
TEST(base64_text)
{
    static const BYTE binary[] = {0x00, 0x01, 0xFE, 0xFF, 'n', 't', '3'};
    BYTE decoded[16];
    char text[32];
    DWORD size = 0, skipped = 99, used = 0;

    FALLBACKS_ONLY();
    munit_assert_true(nt31_CryptBinaryToStringA(binary, sizeof(binary), CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, NULL,
                                               &size));
    munit_assert_ulong(size, ==, 13);
    size = 12;
    munit_assert_false(nt31_CryptBinaryToStringA(binary, sizeof(binary), CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, text,
                                                &size));
    munit_assert_ulong(GetLastError(), ==, ERROR_MORE_DATA);
    size = sizeof(text);
    munit_assert_true(nt31_CryptBinaryToStringA(binary, sizeof(binary), CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, text,
                                               &size));
    munit_assert_ulong(size, ==, 12);
    munit_assert_string_equal(text, "AAH+/250Mw==");
    munit_assert_false(nt31_CryptBinaryToStringA(binary, sizeof(binary), CRYPT_STRING_BASE64, text, &size));
    munit_assert_ulong(GetLastError(), ==, ERROR_INVALID_PARAMETER);
    munit_assert_false(nt31_CryptBinaryToStringA(binary, sizeof(binary), CRYPT_STRING_HEX | CRYPT_STRING_NOCRLF, text,
                                                &size));
    munit_assert_ulong(GetLastError(), ==, ERROR_INVALID_PARAMETER);

    size = 0;
    munit_assert_true(nt31_CryptStringToBinaryA(text, 0, CRYPT_STRING_BASE64 | CRYPT_STRING_STRICT, NULL, &size, &skipped,
                                               &used));
    munit_assert_ulong(size, ==, sizeof(binary));
    size = sizeof(decoded);
    munit_assert_true(nt31_CryptStringToBinaryA(text, 0, CRYPT_STRING_BASE64 | CRYPT_STRING_STRICT, decoded, &size,
                                               &skipped, &used));
    munit_assert_ulong(size, ==, sizeof(binary));
    munit_assert_memory_equal(sizeof(binary), decoded, binary);
    munit_assert_true(skipped == 0 && used == CRYPT_STRING_BASE64);
    size = 3;
    munit_assert_false(nt31_CryptStringToBinaryA(text, 0, CRYPT_STRING_BASE64, decoded, &size, NULL, NULL));
    munit_assert_ulong(GetLastError(), ==, ERROR_MORE_DATA);
    size = sizeof(decoded);
    munit_assert_true(nt31_CryptStringToBinaryA("AAH+\r\n/250 Mw==", 0, CRYPT_STRING_BASE64, decoded, &size, NULL, NULL));
    munit_assert_ulong(size, ==, sizeof(binary));
    size = sizeof(decoded);
    munit_assert_false(nt31_CryptStringToBinaryA("AAH+\r\n/250", 0, CRYPT_STRING_BASE64 | CRYPT_STRING_STRICT, decoded,
                                                &size, NULL, NULL));
    munit_assert_ulong(GetLastError(), ==, ERROR_INVALID_DATA);
    size = sizeof(decoded);
    munit_assert_true(nt31_CryptStringToBinaryA("AAH+/2??", 4, CRYPT_STRING_BASE64, decoded, &size, NULL, NULL));
    munit_assert_ulong(size, ==, 3);
    munit_assert_false(nt31_CryptStringToBinaryA(text, 0, CRYPT_STRING_HEX, decoded, &size, NULL, NULL));
    munit_assert_ulong(GetLastError(), ==, ERROR_INVALID_PARAMETER);
    nt31_winapi_set_lookup(NULL);
}

/* SHGetFolderPath of Windows 2000 gives the folders of the layer; a token
   and the default path are not there. No known folders, no shell items and
   no interface table. */
TEST(folders_and_interfaces)
{
    static const GUID none;
    WCHAR wide[MAX_PATH] = L"", special[MAX_PATH] = L"";
    char narrow[MAX_PATH] = "";
    PWSTR known = (PWSTR)(ULONG_PTR)1;
    void *item = (void *)(ULONG_PTR)1;
    PMIB_IF_TABLE2 table = (PMIB_IF_TABLE2)(ULONG_PTR)1;

    FALLBACKS_ONLY();
    munit_assert_true(nt31_SHGetFolderPathW(NULL, CSIDL_SYSTEM, NULL, 0, wide) == S_OK);
    munit_assert_true(SHGetSpecialFolderPathW(NULL, special, CSIDL_SYSTEM, FALSE));
    munit_assert_true(lstrcmpiW(wide, special) == 0 && wide[0] != 0);
    munit_assert_true(nt31_SHGetFolderPathA(NULL, CSIDL_WINDOWS | CSIDL_FLAG_CREATE, NULL, 0, narrow) == S_OK);
    munit_assert_true(GetFileAttributesA(narrow) != 0xFFFFFFFF);
    munit_assert_true(nt31_SHGetFolderPathW(NULL, CSIDL_SYSTEM, (HANDLE)(ULONG_PTR)4, 0, wide) == E_INVALIDARG);
    munit_assert_true(nt31_SHGetFolderPathW(NULL, CSIDL_SYSTEM, NULL, 1, wide) == E_INVALIDARG);
    munit_assert_true(nt31_SHGetFolderPathW(NULL, 0x00F0, NULL, 0, wide) == E_FAIL);
    munit_assert_true(nt31_SHGetKnownFolderPath(&none, 0, NULL, &known) == E_NOTIMPL);
    munit_assert_null(known);
    munit_assert_true(nt31_SHCreateItemFromIDList(NULL, &none, &item) == E_NOTIMPL);
    munit_assert_null(item);

    munit_assert_ulong(nt31_GetIfTable2Ex(MibIfTableRaw, &table), ==, ERROR_NOT_SUPPORTED);
    munit_assert_null(table);
    nt31_winapi_set_lookup(NULL);
}

/* Locale names of Windows Vista from the table of the layer: names and
   identifiers in both directions, neutral names, the defaults, and the
   information of a named locale. */
TEST(locale_names)
{
    WCHAR name[LOCALE_NAME_MAX_LENGTH], text[64];

    FALLBACKS_ONLY();
    munit_assert_ulong(nt31_LocaleNameToLCID(L"de-DE", 0), ==, 0x0407);
    munit_assert_ulong(nt31_LocaleNameToLCID(L"EN-us", 0), ==, 0x0409);
    munit_assert_ulong(nt31_LocaleNameToLCID(L"sr-Latn-CS", 0), ==, 0x081A);
    munit_assert_ulong(nt31_LocaleNameToLCID(L"", 0), ==, 0x007F);
    munit_assert_ulong(nt31_LocaleNameToLCID(L"de", 0), ==, 0);
    munit_assert_ulong(GetLastError(), ==, ERROR_INVALID_PARAMETER);
    munit_assert_ulong(nt31_LocaleNameToLCID(L"de", LOCALE_ALLOW_NEUTRAL_NAMES), ==, 0x0007);
    munit_assert_ulong(nt31_LocaleNameToLCID(L"xx-YY", 0), ==, 0);
    munit_assert_ulong(nt31_LocaleNameToLCID(L"de-DE", 1), ==, 0);
    munit_assert_ulong(GetLastError(), ==, ERROR_INVALID_FLAGS);
    munit_assert_ulong(nt31_LocaleNameToLCID(LOCALE_NAME_USER_DEFAULT, 0), ==, GetUserDefaultLCID());

    munit_assert_int(nt31_LCIDToLocaleName(0x0C0A, name, LOCALE_NAME_MAX_LENGTH, 0), ==, 6);
    munit_assert_true(lstrcmpW(name, L"es-ES") == 0);
    munit_assert_int(nt31_LCIDToLocaleName(0x0C0A, NULL, 0, 0), ==, 6);
    munit_assert_int(nt31_LCIDToLocaleName(0x0C0A, name, 3, 0), ==, 0);
    munit_assert_ulong(GetLastError(), ==, ERROR_INSUFFICIENT_BUFFER);
    munit_assert_int(nt31_LCIDToLocaleName(0x0007, name, LOCALE_NAME_MAX_LENGTH, LOCALE_ALLOW_NEUTRAL_NAMES), ==, 3);
    munit_assert_true(lstrcmpW(name, L"de") == 0);
    munit_assert_int(nt31_LCIDToLocaleName(0x0007, name, LOCALE_NAME_MAX_LENGTH, 0), ==, 0);
    munit_assert_int(nt31_LCIDToLocaleName(0x7C7C, name, LOCALE_NAME_MAX_LENGTH, 0), ==, 0);
    munit_assert_int(nt31_LCIDToLocaleName(0x007F, name, LOCALE_NAME_MAX_LENGTH, 0), ==, 1);
    munit_assert_true(name[0] == 0);

    munit_assert_int(nt31_GetLocaleInfoEx(L"fr-FR", LOCALE_SNAME, name, LOCALE_NAME_MAX_LENGTH), ==, 6);
    munit_assert_true(lstrcmpW(name, L"fr-FR") == 0);
    munit_assert_int(nt31_GetLocaleInfoEx(L"fr-FR", LOCALE_SENGLANGUAGE, text, 64), >, 0);
    munit_assert_true(lstrcmpW(text, L"French") == 0);
    munit_assert_int(nt31_GetLocaleInfoEx(L"xx", LOCALE_SENGLANGUAGE, text, 64), ==, 0);
    munit_assert_ulong(GetLastError(), ==, ERROR_INVALID_PARAMETER);
    /* A custom locale of Windows Vista and later (LOCALE_CUSTOM_*) has no
       LCID of its own, and so no name in the table of the fallback. */
    if ((GetUserDefaultLCID() & 0xFFFF) != 0x0C00 && (GetUserDefaultLCID() & 0xFFFF) != 0x1000 &&
        (GetUserDefaultLCID() & 0xFFFF) != 0x2000) {
        munit_assert_int(nt31_GetUserDefaultLocaleName(name, LOCALE_NAME_MAX_LENGTH), >, 1);
        munit_assert_ulong(nt31_LocaleNameToLCID(name, 0), ==, GetUserDefaultLCID());
    }
    munit_assert_int(nt31_GetSystemDefaultLocaleName(name, LOCALE_NAME_MAX_LENGTH), >, 1);
    nt31_winapi_set_lookup(NULL);
}

/* GetConsoleScreenBufferInfoEx from the information of Windows NT 3.1. */
TEST(console_information)
{
    CONSOLE_SCREEN_BUFFER_INFOEX extended;
    CONSOLE_SCREEN_BUFFER_INFO plain;
    HANDLE console;

    FALLBACKS_ONLY();
    console = CreateFileA("CONOUT$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                          OPEN_EXISTING, 0, NULL);
    memset(&extended, 0, sizeof(extended));
    munit_assert_false(nt31_GetConsoleScreenBufferInfoEx(console, &extended));
    munit_assert_ulong(GetLastError(), ==, ERROR_INVALID_PARAMETER);
    extended.cbSize = sizeof(extended);
    if (console == INVALID_HANDLE_VALUE || !GetConsoleScreenBufferInfo(console, &plain)) {
        /* A process without a console: the function fails as the plain one. */
        munit_assert_false(nt31_GetConsoleScreenBufferInfoEx(console, &extended));
    } else {
        munit_assert_true(nt31_GetConsoleScreenBufferInfoEx(console, &extended));
        munit_assert_int(extended.dwSize.X, ==, plain.dwSize.X);
        munit_assert_int(extended.dwSize.Y, ==, plain.dwSize.Y);
        munit_assert_int(extended.wAttributes, ==, plain.wAttributes);
        munit_assert_int(extended.srWindow.Right, ==, plain.srWindow.Right);
        munit_assert_int(extended.dwMaximumWindowSize.X, ==, plain.dwMaximumWindowSize.X);
        munit_assert_ulong(extended.ColorTable[0], ==, 0x000000);
        munit_assert_ulong(extended.ColorTable[4], ==, 0x000080);
        munit_assert_ulong(extended.ColorTable[15], ==, 0xFFFFFF);
    }
    if (console != INVALID_HANDLE_VALUE)
        CloseHandle(console);
    nt31_winapi_set_lookup(NULL);
}

/* The child of the test logon_functions ends with this exit code. */
#define LOGON_CHILD_EXIT_CODE 33

static void __attribute__((constructor)) logon_test_role(void)
{
    char role[16];

    if (GetEnvironmentVariableA("NT31_LOGON_ROLE", role, sizeof(role)) != 0)
        ExitProcess(LOGON_CHILD_EXIT_CODE);
}

/* The system without LogonUser and CreateProcessAsUser, as Windows NT 3.1:
   the functions of ntdll.dll and user32.dll that the fallbacks use are
   there. */
static FARPROC WINAPI no_logon_functions(const char *dll, const char *name)
{
    HMODULE module;

    if (lstrcmpiA(dll, "advapi32.dll") == 0)
        return NULL;
    module = GetModuleHandleA(dll);
    return module != NULL ? GetProcAddress(module, name) : NULL;
}

static DWORD run_logon_child(BOOL created, PROCESS_INFORMATION *process)
{
    DWORD code = 0;

    if (!created)
        return 0;
    munit_assert_ulong(WaitForSingleObject(process->hProcess, 60000), ==, WAIT_OBJECT_0);
    munit_assert_true(GetExitCodeProcess(process->hProcess, &code));
    CloseHandle(process->hThread);
    CloseHandle(process->hProcess);
    return code;
}

/* CreateProcessAsUser with the token of this process needs no privilege.
   A copy of the token counts as the token of another user: a caller without
   "Replace a process level token" cannot assign it. LogonUser: a caller
   without "Act as part of the operating system" gets no token. */
TEST(logon_functions)
{
    static SECURITY_QUALITY_OF_SERVICE quality = {sizeof(quality), SecurityImpersonation, 0, FALSE};
    STARTUPINFOA startup;
    STARTUPINFOW startup_w;
    PROCESS_INFORMATION process;
    HANDLE token, copy, logon = (HANDLE)0x1234;
    char path[MAX_PATH];
    WCHAR path_w[MAX_PATH];
    BOOL created, wine = GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version") != NULL;
    /* The fallback speaks the LSA protocol of Windows NT 3.x; later
       versions have another one, and other error codes. */
    BOOL nt3 = LOBYTE(LOWORD(GetVersion())) == 3;

    nt31_winapi_set_lookup(no_logon_functions);
    memset(&startup, 0, sizeof(startup));
    startup.cb = sizeof(startup);
    memset(&startup_w, 0, sizeof(startup_w));
    startup_w.cb = sizeof(startup_w);
    GetModuleFileNameA(NULL, path, MAX_PATH);
    GetModuleFileNameW(NULL, path_w, MAX_PATH);
    SetEnvironmentVariableA("NT31_LOGON_ROLE", "child");
    munit_assert_true(OpenProcessToken(GetCurrentProcess(), TOKEN_ALL_ACCESS, &token));

    created = nt31_CreateProcessAsUserA(token, path, NULL, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &process);
    munit_assert_true(created);
    munit_assert_ulong(run_logon_child(created, &process), ==, LOGON_CHILD_EXIT_CODE);
    created = nt31_CreateProcessAsUserW(token, path_w, NULL, NULL, NULL, FALSE, 0, NULL, NULL, &startup_w, &process);
    munit_assert_true(created);
    munit_assert_ulong(run_logon_child(created, &process), ==, LOGON_CHILD_EXIT_CODE);

    if (!wine) {
        munit_assert_true(DuplicateToken(token, SecurityImpersonation, &copy));
        SetLastError(0);
        created = nt31_CreateProcessAsUserA(copy, path, NULL, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &process);
        if (created)
            munit_assert_ulong(run_logon_child(created, &process), ==, LOGON_CHILD_EXIT_CODE);
        else
            munit_assert_true(GetLastError() == ERROR_PRIVILEGE_NOT_HELD || GetLastError() == ERROR_ACCESS_DENIED);
        CloseHandle(copy);
    }
    CloseHandle(token);
    SetEnvironmentVariableA("NT31_LOGON_ROLE", NULL);

    SetLastError(0);
    munit_assert_false(nt31_LogonUserA("nt31-no-such-user", NULL, "wrong", LOGON32_LOGON_INTERACTIVE,
                                       LOGON32_PROVIDER_DEFAULT, &logon));
    if (!wine && nt3)
        munit_assert_true(GetLastError() == ERROR_PRIVILEGE_NOT_HELD || GetLastError() == ERROR_LOGON_FAILURE);
    munit_assert_false(nt31_LogonUserW(L"nt31-no-such-user", NULL, L"wrong", LOGON32_LOGON_INTERACTIVE,
                                       LOGON32_PROVIDER_DEFAULT, &logon));
    munit_assert_ptr_equal(logon, (HANDLE)0x1234);
    SetLastError(0);
    munit_assert_false(nt31_LogonUserA("nt31-no-such-user", NULL, "wrong", LOGON32_LOGON_NETWORK,
                                       LOGON32_PROVIDER_DEFAULT, &logon));
    munit_assert_ulong(GetLastError(), ==, ERROR_NOT_SUPPORTED);
    nt31_winapi_set_lookup(NULL);
}

static MunitTest tests[] = {
    NT31_TEST_ENTRY(processors),
    NT31_TEST_ENTRY(strings),
    NT31_TEST_ENTRY(files),
    NT31_TEST_ENTRY(thread_language),
    NT31_TEST_ENTRY(timers),
    NT31_TEST_ENTRY(results_that_are_cleared),
    NT31_TEST_ENTRY(automation_strings),
    NT31_TEST_ENTRY(fonts),
    NT31_TEST_ENTRY(windows),
    NT31_TEST_ENTRY(scroll_bars),
    NT31_TEST_ENTRY(menu_items),
    NT31_TEST_ENTRY(images),
    NT31_TEST_ENTRY(command_line),
    NT31_TEST_ENTRY(network_names),
    NT31_TEST_ENTRY(status_bar),
    NT31_TEST_ENTRY(find_window),
    NT31_TEST_ENTRY(file_copies),
    NT31_TEST_ENTRY(computer_names),
    NT31_TEST_ENTRY(locale_functions),
    NT31_TEST_ENTRY(process_functions),
    NT31_TEST_ENTRY(registry_key_deletion),
    NT31_TEST_ENTRY(com_functions),
    NT31_TEST_ENTRY(certificate_name),
    NT31_TEST_ENTRY(common_controls),
    NT31_TEST_ENTRY(display_settings),
    NT31_TEST_ENTRY(gdi_functions),
    NT31_TEST_ENTRY(folder_dialog),
    NT31_TEST_ENTRY(job_objects),
    NT31_TEST_ENTRY(logon_functions),
    NT31_TEST_ENTRY(base64_text),
    NT31_TEST_ENTRY(console_information),
    NT31_TEST_ENTRY(folders_and_interfaces),
    NT31_TEST_ENTRY(locale_names),
    NT31_TEST_ENTRY(completion_ports),
    NT31_TEST_ENTRY(completion_ports_with_many_pipes),
    NT31_TEST_ENTRY(completion_ports_of_the_system),
    NT31_TEST_ENTRY(waits_and_work_items),
    NT31_TEST_ENTRY(window_classes),
    NT31_TEST_ENTRY(cryptographic_provider),
    NT31_TEST_ENTRY(key_translation),
    NT31_TEST_ENTRY(signal_and_wait),
    NT31_TEST_END};

NT31_TEST_MAIN("/winapi_fallbacks", tests)
