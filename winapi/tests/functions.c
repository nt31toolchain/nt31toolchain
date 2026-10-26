/* The functions of the Windows API layer with own code (src/): path and
   string functions, the registry, drives, the screen, the bounds-checked
   string functions of strsafe.h, identifiers and random numbers. */
#include <windows.h>
#include <ole2.h>
#include <shlobj.h>
#include <commctrl.h>
#include <shlwapi.h>
#include <strsafe.h>
#include <stdio.h>
#include <string.h>

#include <nt31_winapi_lookup.h>

#include "nt31_munit.h"

void WINAPI nt31_random_own_generator(PVOID buffer, ULONG size);
void WINAPI nt31_random_hash(const void *data, ULONG size, unsigned char digest[32]);

static FARPROC WINAPI no_system_function(const char *dll, const char *name) { return NULL; }

static int same(const WCHAR *text, const WCHAR *expected) { return lstrcmpW(text, expected) == 0; }

TEST(path_parts)
{
    WCHAR path[MAX_PATH];

    munit_assert_true(same(PathFindFileNameW(L"C:\\dir\\file.txt"), L"file.txt"));
    munit_assert_true(same(PathFindFileNameW(L"file.txt"), L"file.txt"));
    munit_assert_true(same(PathFindExtensionW(L"C:\\dir.x\\file.tar.gz"), L".gz"));
    munit_assert_true(same(PathFindExtensionW(L"C:\\dir.x\\file"), L""));
    lstrcpyW(path, L"C:\\dir\\file.txt");
    munit_assert_true(PathRemoveFileSpecW(path) && same(path, L"C:\\dir"));
    lstrcpyW(path, L"C:\\dir\\sub\\file.txt");
    PathStripPathW(path);
    munit_assert_true(same(path, L"file.txt"));
    lstrcpyW(path, L"C:\\dir\\sub");
    munit_assert_true(PathStripToRootW(path) && same(path, L"C:\\"));
    munit_assert_int(PathGetDriveNumberW(L"c:\\x"), ==, 2);
    munit_assert_int(PathGetDriveNumberW(L"\\\\server\\share"), ==, -1);
}

TEST(path_kinds)
{
    munit_assert_true(PathIsRelativeW(L"dir\\file"));
    munit_assert_false(PathIsRelativeW(L"C:\\dir\\file"));
    munit_assert_false(PathIsRelativeW(L"\\\\server\\share\\file"));
    munit_assert_true(PathIsUNCW(L"\\\\server\\share"));
    munit_assert_false(PathIsUNCW(L"C:\\dir"));
    munit_assert_true(PathIsUNCServerShareW(L"\\\\server\\share"));
    munit_assert_false(PathIsUNCServerShareW(L"\\\\server\\share\\dir"));
}

TEST(path_changes)
{
    WCHAR path[MAX_PATH], prefix[MAX_PATH];

    munit_assert_not_null(PathCombineW(path, L"C:\\dir", L"file.txt"));
    munit_assert_true(same(path, L"C:\\dir\\file.txt"));
    /* A file part with a root replaces the directory. */
    munit_assert_not_null(PathCombineW(path, L"C:\\dir", L"D:\\other"));
    munit_assert_true(same(path, L"D:\\other"));
    lstrcpyW(path, L"C:\\dir\\");
    munit_assert_true(PathAppendW(path, L"sub\\file"));
    munit_assert_true(same(path, L"C:\\dir\\sub\\file"));
    munit_assert_true(PathCanonicalizeW(path, L"C:\\a\\.\\b\\..\\c"));
    munit_assert_true(same(path, L"C:\\a\\c"));
    munit_assert_int(PathCommonPrefixW(L"C:\\dir\\one\\x", L"C:\\dir\\two\\y", prefix), ==, 6);
    munit_assert_true(same(prefix, L"C:\\dir"));
    lstrcpyW(path, L"C:\\with space\\file");
    PathQuoteSpacesW(path);
    munit_assert_true(same(path, L"\"C:\\with space\\file\""));
    PathUnquoteSpacesW(path);
    munit_assert_true(same(path, L"C:\\with space\\file"));
}

TEST(files_and_drives)
{
    WCHAR directory[MAX_PATH], root[4] = L"A:\\";
    DWORD written;
    HANDLE file = CreateFileW(L"functions.tmp", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);

    munit_assert_true(file != INVALID_HANDLE_VALUE);
    WriteFile(file, "x", 1, &written, NULL);
    CloseHandle(file);
    munit_assert_true(PathFileExistsW(L"functions.tmp"));
    munit_assert_false(PathFileExistsW(L"no such file.tmp"));
    munit_assert_false(PathIsDirectoryW(L"functions.tmp"));
    GetCurrentDirectoryW(MAX_PATH, directory);
    munit_assert_true(PathIsDirectoryW(directory));
    DeleteFileW(L"functions.tmp");

    /* The drive of the current directory: the answers agree with the
       functions of the system that they use. */
    root[0] = directory[0];
    munit_assert_true(IsNetDrive(PathGetDriveNumberW(directory)) == (GetDriveTypeW(root) == DRIVE_REMOTE));
    munit_assert_false(IsLFNDriveW(L"no drive"));
    munit_assert_false(IsLFNDriveW(NULL));
}

TEST(strings)
{
    const WCHAR *text = L"one.two.three";

    munit_assert_ptr_equal(StrChrW(text, L'.'), text + 3);
    munit_assert_null(StrChrW(text, L'#'));
    munit_assert_ptr_equal(StrRChrW(text, NULL, L'.'), text + 7);
    /* The search ends ahead of `end`. */
    munit_assert_ptr_equal(StrRChrW(text, text + 7, L'.'), text + 3);
    munit_assert_ptr_equal(StrStrIW(text, L"TWO"), text + 4);
    munit_assert_null(StrStrIW(text, L"four"));
}

TEST(registry_values)
{
    static const WCHAR key_name[] = L"Software\\NT31 Toolchain Test";
    HKEY key;
    DWORD number = 0x12345678, type = 0, size, read_number = 0;
    WCHAR text[16];

    munit_assert_true(RegCreateKeyExW(HKEY_CURRENT_USER, key_name, 0, NULL, 0, KEY_ALL_ACCESS, NULL, &key, &size) ==
                      ERROR_SUCCESS);
    RegSetValueExW(key, L"Number", 0, REG_DWORD, (const BYTE *)&number, sizeof(number));
    /* A text that was stored without its zero. */
    RegSetValueExW(key, L"Text", 0, REG_SZ, (const BYTE *)L"abc", 3 * sizeof(WCHAR));
    RegCloseKey(key);

    size = sizeof(read_number);
    munit_assert_true(RegGetValueW(HKEY_CURRENT_USER, key_name, L"Number", RRF_RT_REG_DWORD, &type, &read_number,
                                   &size) == ERROR_SUCCESS);
    munit_assert_true(read_number == number && type == REG_DWORD && size == sizeof(DWORD));
    size = sizeof(text);
    munit_assert_true(RegGetValueW(HKEY_CURRENT_USER, key_name, L"Text", RRF_RT_REG_SZ, NULL, text, &size) ==
                      ERROR_SUCCESS);
    munit_assert_true(same(text, L"abc") && size == 4 * sizeof(WCHAR));
    /* The type does not fit the request. */
    size = sizeof(text);
    munit_assert_true(RegGetValueW(HKEY_CURRENT_USER, key_name, L"Number", RRF_RT_REG_SZ, NULL, text, &size) ==
                      ERROR_UNSUPPORTED_TYPE);
    size = sizeof(text);
    munit_assert_true(RegGetValueW(HKEY_CURRENT_USER, key_name, L"Number", RRF_RT_ANY, NULL, text, &size) ==
                      ERROR_SUCCESS);
    size = 2 * sizeof(WCHAR);
    munit_assert_true(RegGetValueW(HKEY_CURRENT_USER, key_name, L"Text", RRF_RT_REG_SZ, NULL, text, &size) ==
                      ERROR_MORE_DATA);
    size = sizeof(text);
    munit_assert_true(RegGetValueW(HKEY_CURRENT_USER, key_name, L"Absent", RRF_RT_ANY, NULL, text, &size) !=
                      ERROR_SUCCESS);

    munit_assert_true(SHDeleteKeyW(HKEY_CURRENT_USER, key_name) == ERROR_SUCCESS);
    munit_assert_true(RegOpenKeyExW(HKEY_CURRENT_USER, key_name, 0, KEY_READ, &key) != ERROR_SUCCESS);
}

TEST(screen)
{
    POINT origin = {0, 0}, outside = {-30000, -30000};
    HMONITOR monitor;
    MONITORINFO information;

    /* Without the functions of later systems: one screen. */
    nt31_winapi_set_lookup(no_system_function);
    monitor = MonitorFromPoint(origin, MONITOR_DEFAULTTONULL);
    munit_assert_not_null(monitor);
    munit_assert_null(MonitorFromPoint(outside, MONITOR_DEFAULTTONULL));
    munit_assert_ptr_equal(MonitorFromPoint(outside, MONITOR_DEFAULTTOPRIMARY), monitor);
    information.cbSize = sizeof(information);
    munit_assert_true(GetMonitorInfoW(monitor, &information));
    munit_assert_true(information.rcMonitor.right == GetSystemMetrics(SM_CXSCREEN) &&
                      information.rcMonitor.bottom == GetSystemMetrics(SM_CYSCREEN));
    munit_assert_true(information.dwFlags & MONITORINFOF_PRIMARY);
    nt31_winapi_set_lookup(NULL);

    munit_assert_int(GetSystemMetrics(SM_CXVIRTUALSCREEN), >=, GetSystemMetrics(SM_CXSCREEN));
    munit_assert_int(GetSystemMetrics(SM_CYVIRTUALSCREEN), >=, GetSystemMetrics(SM_CYSCREEN));
    munit_assert_int(GetSystemMetrics(SM_CMONITORS), >=, 1);
}

TEST(strsafe_functions)
{
    char narrow[8];
    WCHAR wide[8];
    size_t length = 0;

    munit_assert_true(StringCchCopyA(narrow, 8, "seven77") == S_OK);
    munit_assert_string_equal(narrow, "seven77");
    /* A text that has no room is cut, with a zero at the end. */
    munit_assert_true(StringCchCopyA(narrow, 8, "eight888") == STRSAFE_E_INSUFFICIENT_BUFFER);
    munit_assert_string_equal(narrow, "eight88");
    munit_assert_true(StringCchCopyNW(wide, 8, L"abcdef", 3) == S_OK && same(wide, L"abc"));
    munit_assert_true(StringCchCatW(wide, 8, L"de") == S_OK && same(wide, L"abcde"));
    munit_assert_true(StringCchCatW(wide, 8, L"fghi") == STRSAFE_E_INSUFFICIENT_BUFFER && same(wide, L"abcdefg"));
    munit_assert_true(StringCchLengthW(wide, 8, &length) == S_OK && length == 7);
    munit_assert_true(StringCchLengthA("no end", 3, &length) == STRSAFE_E_INVALID_PARAMETER);
    munit_assert_true(StringCchPrintfA(narrow, 8, "%d-%s", 12, "ab") == S_OK);
    munit_assert_string_equal(narrow, "12-ab");
    munit_assert_true(StringCchPrintfA(narrow, 8, "%s", "longer than that") == STRSAFE_E_INSUFFICIENT_BUFFER);
    munit_assert_string_equal(narrow, "longer ");
    munit_assert_true(StringCchPrintfW(wide, 8, L"%d", 1234) == S_OK && same(wide, L"1234"));
    munit_assert_true(StringCbCopyW(wide, sizeof(wide), L"bytes") == S_OK && same(wide, L"bytes"));
    munit_assert_true(StringCbLengthW(wide, sizeof(wide), &length) == S_OK && length == 5 * sizeof(WCHAR));
    munit_assert_true(StringCchCopyA(narrow, 0, "x") == STRSAFE_E_INVALID_PARAMETER);
}

static int hash_is(const char *text, const char *expected)
{
    unsigned char digest[32];
    char printed[65];
    int i;

    nt31_random_hash(text, (ULONG)strlen(text), digest);
    for (i = 0; i < 32; ++i)
        sprintf(printed + 2 * i, "%02x", digest[i]);
    return strcmp(printed, expected) == 0;
}

/* These checks find defects of the code; they do not measure the quality
   of the seed. */
TEST(random_numbers)
{
    static unsigned char large[65536];
    unsigned char first[32], second[32];
    unsigned long ones = 0, seen[256];
    GUID guid;
    DWORD i;

    munit_assert_true(hash_is("", "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
    munit_assert_true(hash_is("abc", "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
    munit_assert_true(hash_is("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
                              "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"));

    nt31_random_own_generator(first, sizeof(first));
    nt31_random_own_generator(second, sizeof(second));
    munit_assert_true(memcmp(first, second, sizeof(first)) != 0);
    nt31_random_own_generator(large, sizeof(large));
    memset(seen, 0, sizeof(seen));
    for (i = 0; i < sizeof(large); ++i) {
        unsigned char value = large[i];
        ++seen[value];
        for (; value; value >>= 1)
            ones += value & 1;
    }
    /* 524288 bits: the standard deviation of the count is 362. */
    munit_assert_true(ones > 262144 - 2000 && ones < 262144 + 2000);
    for (i = 0; i < 256; ++i)
        munit_assert_true(seen[i] != 0);
    munit_assert_true(RtlGenRandom(first, sizeof(first)));

    /* Without the function of the system: an identifier of version 4. */
    nt31_winapi_set_lookup(no_system_function);
    memset(&guid, 0, sizeof(guid));
    munit_assert_true(CoCreateGuid(&guid) == S_OK);
    munit_assert_true((guid.Data3 & 0xF000) == 0x4000 && (guid.Data4[0] & 0xC0) == 0x80);
    nt31_winapi_set_lookup(NULL);
}

/* VerifyVersionInfo with the version of the system that runs the test. */
static BOOL version_is(DWORD major, DWORD minor, BYTE condition)
{
    OSVERSIONINFOEXW wanted;
    ULONGLONG mask = 0;

    memset(&wanted, 0, sizeof(wanted));
    wanted.dwOSVersionInfoSize = sizeof(wanted);
    wanted.dwMajorVersion = major;
    wanted.dwMinorVersion = minor;
    mask = VerSetConditionMask(mask, VER_MAJORVERSION, condition);
    mask = VerSetConditionMask(mask, VER_MINORVERSION, condition);
    return VerifyVersionInfoW(&wanted, VER_MAJORVERSION | VER_MINORVERSION, mask);
}

TEST(version_conditions)
{
    OSVERSIONINFOW system;
    OSVERSIONINFOEXW wanted;
    ULONGLONG mask = 0;
    DWORD major, minor;

    munit_assert_true(VerSetConditionMask(0, VER_MAJORVERSION, VER_GREATER_EQUAL) == (3ULL << 3));
    munit_assert_true(VerSetConditionMask(7, VER_MINORVERSION | VER_BUILDNUMBER, VER_LESS) == (4ULL | (4ULL << 6)));

    system.dwOSVersionInfoSize = sizeof(system);
    munit_assert_true(GetVersionExW(&system));
    major = system.dwMajorVersion;
    minor = system.dwMinorVersion;

    munit_assert_true(version_is(major, minor, VER_EQUAL));
    munit_assert_true(version_is(major, minor, VER_GREATER_EQUAL));
    munit_assert_true(version_is(major, minor, VER_LESS_EQUAL));
    munit_assert_false(version_is(major, minor, VER_GREATER));
    munit_assert_false(version_is(major, minor, VER_LESS));
    /* A lower major version with a higher minor version is lower. */
    munit_assert_true(version_is(major - 1, minor + 50, VER_GREATER));
    munit_assert_false(version_is(major - 1, minor + 50, VER_EQUAL));
    munit_assert_true(version_is(major + 1, 0, VER_LESS));
    munit_assert_false(version_is(major + 1, 0, VER_GREATER_EQUAL));
    munit_assert_true(version_is(major, minor + 1, VER_LESS));
    munit_assert_false(version_is(major, minor + 1, VER_GREATER_EQUAL));

    /* The build number and the platform are conditions of their own. */
    memset(&wanted, 0, sizeof(wanted));
    wanted.dwOSVersionInfoSize = sizeof(wanted);
    wanted.dwBuildNumber = system.dwBuildNumber;
    wanted.dwPlatformId = system.dwPlatformId;
    mask = VerSetConditionMask(0, VER_BUILDNUMBER, VER_EQUAL);
    mask = VerSetConditionMask(mask, VER_PLATFORMID, VER_EQUAL);
    munit_assert_true(VerifyVersionInfoW(&wanted, VER_BUILDNUMBER | VER_PLATFORMID, mask));
    wanted.dwBuildNumber = system.dwBuildNumber + 1;
    munit_assert_false(VerifyVersionInfoW(&wanted, VER_BUILDNUMBER | VER_PLATFORMID, mask));
    munit_assert_ulong(GetLastError(), ==, ERROR_OLD_WIN_VERSION);
}

/* Each Windows version: a missing variable gives ERROR_ENVVAR_NOT_FOUND
   (Windows NT 3.x itself does not set it); an object name with a
   namespace works. */
TEST(environment_and_object_names)
{
    WCHAR wide[8];
    char narrow[8];
    HANDLE first, second;

    SetLastError(NO_ERROR);
    munit_assert_ulong(GetEnvironmentVariableW(L"NT31_NO_SUCH_VARIABLE", wide, 8), ==, 0);
    munit_assert_ulong(GetLastError(), ==, ERROR_ENVVAR_NOT_FOUND);
    SetLastError(NO_ERROR);
    munit_assert_ulong(GetEnvironmentVariableA("NT31_NO_SUCH_VARIABLE", narrow, 8), ==, 0);
    munit_assert_ulong(GetLastError(), ==, ERROR_ENVVAR_NOT_FOUND);
    munit_assert_true(SetEnvironmentVariableW(L"NT31_TEST_VARIABLE", L"abc"));
    munit_assert_ulong(GetEnvironmentVariableW(L"NT31_TEST_VARIABLE", wide, 8), ==, 3);

    first = CreateMutexW(NULL, FALSE, L"Local\\nt31_winapi_test");
    munit_assert_not_null(first);
    second = OpenMutexW(SYNCHRONIZE, FALSE, L"Local\\nt31_winapi_test");
    munit_assert_not_null(second);
    CloseHandle(second);
    CloseHandle(first);
}

TEST(extended_combo_box)
{
    INITCOMMONCONTROLSEX classes = {sizeof(classes), ICC_USEREX_CLASSES};
    COMBOBOXEXITEMW item;
    WCHAR text[32];
    HWND parent, box;

    /* Without InitCommonControlsEx of the system: the class of the layer,
       if the system has none of its own. */
    nt31_winapi_set_lookup(no_system_function);
    munit_assert_true(InitCommonControlsEx(&classes));
    nt31_winapi_set_lookup(NULL);
    parent = CreateWindowW(L"STATIC", NULL, WS_POPUP, 0, 0, 200, 100, NULL, NULL, NULL, NULL);
    if (parent == NULL)
        return; /* no desktop, as with Wine without a display */
    box = CreateWindowExW(0, WC_COMBOBOXEXW, NULL, WS_CHILD | CBS_DROPDOWN, 0, 0, 150, 200, parent, (HMENU)7,
                          NULL, NULL);
    munit_assert_not_null(box);
    munit_assert_not_null((HWND)SendMessageW(box, CBEM_GETEDITCONTROL, 0, 0));

    ZeroMemory(&item, sizeof(item));
    item.mask = CBEIF_TEXT | CBEIF_INDENT | CBEIF_LPARAM;
    item.iItem = -1;
    item.pszText = L"C:\\";
    item.lParam = 11;
    munit_assert_int((int)SendMessageW(box, CBEM_INSERTITEMW, 0, (LPARAM)&item), ==, 0);
    item.pszText = L"WINNT";
    item.iIndent = 1;
    item.lParam = 22;
    munit_assert_int((int)SendMessageW(box, CBEM_INSERTITEMW, 0, (LPARAM)&item), ==, 1);
    munit_assert_int((int)SendMessageW(box, CB_GETCOUNT, 0, 0), ==, 2);

    ZeroMemory(&item, sizeof(item));
    item.mask = CBEIF_TEXT | CBEIF_INDENT | CBEIF_LPARAM;
    item.iItem = 1;
    item.pszText = text;
    item.cchTextMax = 32;
    munit_assert_true(SendMessageW(box, CBEM_GETITEMW, 0, (LPARAM)&item));
    munit_assert_true(lstrcmpW(text, L"WINNT") == 0);
    munit_assert_int(item.iIndent, ==, 1);
    munit_assert_int((int)item.lParam, ==, 22);
    munit_assert_int((int)SendMessageW(box, CB_GETITEMDATA, 0, 0), ==, 11);

    SetWindowTextW(box, L"D:\\data");
    GetWindowTextW(box, text, 32);
    munit_assert_true(lstrcmpW(text, L"D:\\data") == 0);
    munit_assert_int((int)SendMessageW(box, CBEM_DELETEITEM, 0, 0), ==, 1);
    DestroyWindow(parent);
}

static MunitTest tests[] = {
    NT31_TEST_ENTRY(extended_combo_box),
    NT31_TEST_ENTRY(environment_and_object_names),
    NT31_TEST_ENTRY(path_parts),
    NT31_TEST_ENTRY(version_conditions),
    NT31_TEST_ENTRY(path_kinds),
    NT31_TEST_ENTRY(path_changes),
    NT31_TEST_ENTRY(files_and_drives),
    NT31_TEST_ENTRY(strings),
    NT31_TEST_ENTRY(registry_values),
    NT31_TEST_ENTRY(screen),
    NT31_TEST_ENTRY(strsafe_functions),
    NT31_TEST_ENTRY(random_numbers),
    NT31_TEST_END};

NT31_TEST_MAIN("/winapi_functions", tests)
