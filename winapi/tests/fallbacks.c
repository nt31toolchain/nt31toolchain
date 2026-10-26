/* The fallbacks of the table functions (api/*.txt) that do work: each test
   replaces the look-up of the system function by one that finds nothing,
   so that the fallback runs on each system, also on one that has the
   function. check_coverage.py examines that each such function is here. */
#include <windows.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <ntsecapi.h>
#include <ole2.h>
#include <shlobj.h>
#include <usp10.h>
#include <uxtheme.h>
#include <stdio.h>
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

TEST(completion_port)
{
    DWORD bytes = 0;
    ULONG_PTR key = 0;
    OVERLAPPED block, *overlapped = &block;

    FALLBACKS_ONLY();
    SetLastError(0);
    munit_assert_false(nt31_GetQueuedCompletionStatus(NULL, &bytes, &key, &overlapped, 0));
    munit_assert_null(overlapped);
    munit_assert_int(GetLastError(), ==, ERROR_CALL_NOT_IMPLEMENTED);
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
    HANDLE search, file = CreateFileA("fallbacks.tmp", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);

    munit_assert_true(file != INVALID_HANDLE_VALUE);
    WriteFile(file, "12345", 5, &written, NULL);
    CloseHandle(file);
    FALLBACKS_ONLY();

    search = nt31_FindFirstFileExW(L"fallbacks.tmp", FindExInfoStandard, &wide_data, FindExSearchNameMatch, NULL, 0);
    munit_assert_true(search != INVALID_HANDLE_VALUE);
    munit_assert_true(wide_data.nFileSizeLow == 5);
    FindClose(search);
    search = nt31_FindFirstFileExA("fallbacks.tmp", FindExInfoStandard, &narrow_data, FindExSearchNameMatch, NULL, 0);
    munit_assert_true(search != INVALID_HANDLE_VALUE);
    FindClose(search);
    munit_assert_true(nt31_FindFirstFileExA("no such file.tmp", FindExInfoStandard, &narrow_data, FindExSearchNameMatch,
                                            NULL, 0) == INVALID_HANDLE_VALUE);

    /* Without the function of the system: the size of the data. */
    munit_assert_true(nt31_GetCompressedFileSizeW(L"fallbacks.tmp", &high) == 5 && high == 0);
    munit_assert_true(nt31_GetCompressedFileSizeW(L"no such file.tmp", &high) == 0xFFFFFFFF);

    munit_assert_true(nt31_GetShortPathNameA("fallbacks.tmp", short_narrow, MAX_PATH) > 0);
    munit_assert_true(GetFileAttributesA(short_narrow) != 0xFFFFFFFF);
    munit_assert_true(nt31_GetShortPathNameW(L"fallbacks.tmp", short_wide, MAX_PATH) > 0);
    munit_assert_true(GetFileAttributesW(short_wide) != 0xFFFFFFFF);
    DeleteFileA("fallbacks.tmp");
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

static MunitTest tests[] = {
    NT31_TEST_ENTRY(processors),
    NT31_TEST_ENTRY(completion_port),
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
    NT31_TEST_END};

NT31_TEST_MAIN("/winapi_fallbacks", tests)
