/* The functions of the Windows API layer with own code (src/): path and
   string functions, the registry, drives, the screen, the bounds-checked
   string functions of strsafe.h, identifiers, random numbers, the
   look-up of functions by name and dialogs from extended templates. */
#include <winsock2.h>
#include <windows.h>
#include <aclapi.h>
#include <bcrypt.h>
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
DLGTEMPLATE *WINAPI nt31_plain_dialog_template(const void *extended);
size_t lean_windows_guid_size(void);
int lean_windows_socket_error(void);
size_t lean_windows_packed_size(void);
int windows_in_extern_c_sizes(void);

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

TEST(path_specifications)
{
    munit_assert_true(PathMatchSpecW(L"file.txt", L"*.txt"));
    munit_assert_true(PathMatchSpecW(L"FILE.TXT", L"f?le.t*"));
    munit_assert_false(PathMatchSpecW(L"file.txt", L"*.doc"));
    munit_assert_false(PathMatchSpecW(L"file.txt", L"file"));
    munit_assert_true(PathMatchSpecW(L"file.txt", L"*.doc; *.txt"));
    munit_assert_true(PathMatchSpecW(L"file.txt", L"*"));
    munit_assert_true(PathMatchSpecW(L"a\\b\\file", L"a*file"));
    munit_assert_false(PathMatchSpecW(L"file.txt", L""));
    munit_assert_false(PathMatchSpecW(L"file.txt", L"?"));
    munit_assert_true(PathMatchSpecW(L"", L"*"));
    munit_assert_true(PathMatchSpecA("Name.C", "*.h;*.c"));
    munit_assert_false(PathMatchSpecA("Name.C", "*.h;*.cpp"));
    munit_assert_false(PathMatchSpecA(NULL, "*"));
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
    HANDLE file = CreateFileW(L"funcs.tmp", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);

    munit_assert_true(file != INVALID_HANDLE_VALUE);
    WriteFile(file, "x", 1, &written, NULL);
    CloseHandle(file);
    munit_assert_true(PathFileExistsW(L"funcs.tmp"));
    munit_assert_false(PathFileExistsW(L"no such file.tmp"));
    munit_assert_false(PathIsDirectoryW(L"funcs.tmp"));
    GetCurrentDirectoryW(MAX_PATH, directory);
    munit_assert_true(PathIsDirectoryW(directory));
    DeleteFileW(L"funcs.tmp");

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
    /* SM_REMOTESESSION: beyond the table of Windows NT 3.1. */
    munit_assert_int(GetSystemMetrics(0x1000), ==, 0);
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

/* The Ex forms give the end of the text and the rest of the target; the
   layer has no flags. */
TEST(strsafe_functions_with_rest)
{
    char narrow[8], *end = NULL;
    WCHAR wide[8], *wide_end = NULL;
    size_t rest = 0;

    munit_assert_true(StringCbPrintfExA(narrow, sizeof(narrow), &end, &rest, 0, "%d;", 12) == S_OK);
    munit_assert_string_equal(narrow, "12;");
    munit_assert_true(end == narrow + 3 && rest == 5);
    munit_assert_true(StringCbPrintfExA(end, rest, &end, &rest, 0, "%s", "ab") == S_OK);
    munit_assert_string_equal(narrow, "12;ab");
    munit_assert_true(end == narrow + 5 && rest == 3);
    munit_assert_true(StringCbPrintfExA(end, rest, &end, &rest, 0, "%s", "longer") == STRSAFE_E_INSUFFICIENT_BUFFER);
    munit_assert_string_equal(narrow, "12;ablo");
    munit_assert_true(end == narrow + 7 && rest == 1);
    munit_assert_true(StringCbPrintfExW(wide, sizeof(wide), &wide_end, &rest, 0, L"%d", 345) == S_OK);
    munit_assert_true(same(wide, L"345") && wide_end == wide + 3 && rest == 5 * sizeof(WCHAR));
    munit_assert_true(StringCchPrintfExW(wide, 8, NULL, NULL, 0, L"%s", L"x") == S_OK && same(wide, L"x"));
    munit_assert_true(StringCbPrintfExA(narrow, sizeof(narrow), &end, &rest, 0x100, "x") == STRSAFE_E_INVALID_PARAMETER);
    munit_assert_true(StringCbPrintfExA(narrow, 0, &end, &rest, 0, "x") == STRSAFE_E_INVALID_PARAMETER);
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

/* Checks for defects of the code; the randomness of the seed is not tested. */
TEST(random_numbers)
{
    static unsigned char large[65536];
    unsigned char first[32], second[32];
    unsigned long ones = 0, seen[256];
    BCRYPT_ALG_HANDLE algorithm;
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
    munit_assert_true(BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_RNG_ALGORITHM, NULL, 0) == 0);
    munit_assert_true(BCryptGenRandom(algorithm, first, sizeof(first), 0) == 0);
    munit_assert_true(BCryptCloseAlgorithmProvider(algorithm, 0) == 0);
    munit_assert_true(BCryptOpenAlgorithmProvider(&algorithm, L"SHA256", NULL, 0) != 0);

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

/* The child of the test standard_handles_of_a_child writes to its
   standard output and ends. */
static void __attribute__((constructor)) standard_handle_child(void)
{
    char role[8];
    DWORD written = 0;

    if (GetEnvironmentVariableA("NT31_STDOUT_ROLE", role, sizeof(role)) == 0)
        return;
    ExitProcess(WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), "child", 5, &written, NULL) && written == 5 ? 0 : 1);
}

/* A process that inherits no handles has the standard handles of its
   parent, also when they are not console handles (Windows NT 3.x gives
   only the handle values: the layer makes the copies). */
TEST(standard_handles_of_a_child)
{
    STARTUPINFOA startup;
    PROCESS_INFORMATION process;
    HANDLE reader, writer, saved = GetStdHandle(STD_OUTPUT_HANDLE);
    char path[MAX_PATH], text[8] = "";
    DWORD got = 0, code = 99;
    BOOL created;

    munit_assert_true(CreatePipe(&reader, &writer, NULL, 0));
    memset(&startup, 0, sizeof(startup));
    startup.cb = sizeof(startup);
    GetModuleFileNameA(NULL, path, MAX_PATH);
    SetEnvironmentVariableA("NT31_STDOUT_ROLE", "child");
    SetStdHandle(STD_OUTPUT_HANDLE, writer);
    created = CreateProcessA(path, NULL, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &process);
    SetStdHandle(STD_OUTPUT_HANDLE, saved);
    SetEnvironmentVariableA("NT31_STDOUT_ROLE", NULL);
    CloseHandle(writer);
    munit_assert_true(created);
    munit_assert_ulong(WaitForSingleObject(process.hProcess, 60000), ==, WAIT_OBJECT_0);
    munit_assert_true(GetExitCodeProcess(process.hProcess, &code));
    munit_assert_ulong(code, ==, 0);
    munit_assert_true(ReadFile(reader, text, 5, &got, NULL));
    munit_assert_ulong(got, ==, 5);
    munit_assert_string_equal(text, "child");
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    CloseHandle(reader);
}

TEST(procedure_addresses)
{
    HMODULE user = GetModuleHandleA("user32.dll");

    /* A function of a table: that of the layer; others: that of the system. */
    munit_assert_ptr_equal(nt31_winapi_GetProcAddress(user, "LoadImageW"), (FARPROC)nt31_LoadImageW);
    munit_assert_ptr_equal(nt31_winapi_GetProcAddress(user, "GetDC"), GetProcAddress(user, "GetDC"));
    munit_assert_null(nt31_winapi_GetProcAddress(user, "NoSuchFunction"));
    munit_assert_null(nt31_winapi_GetProcAddress(GetModuleHandleA("kernel32.dll"), "LoadImageW"));
    /* A function with a fallback that does work, for a caller by name. */
    munit_assert_ptr_equal(nt31_winapi_GetProcAddress(LoadLibraryA("shell32.dll"), "SHGetFolderPathW"),
                           (FARPROC)nt31_SHGetFolderPathW);
    /* Functions with own code that programs look up by name: those of the
       system where it has them. */
    {
        HMODULE advapi = LoadLibraryA("advapi32.dll"), wsock = LoadLibraryA("wsock32.dll");
        FARPROC system = GetProcAddress(advapi, "SystemFunction036");
        munit_assert_ptr_equal(nt31_winapi_GetProcAddress(advapi, "SystemFunction036"),
                               system ? system : (FARPROC)nt31_RtlGenRandom);
        system = GetProcAddress(advapi, "SetEntriesInAclA");
        munit_assert_ptr_equal(nt31_winapi_GetProcAddress(advapi, "SetEntriesInAclA"),
                               system ? system : (FARPROC)SetEntriesInAclA);
        system = GetProcAddress(wsock, "WSAEventSelect");
        munit_assert_ptr_equal(nt31_winapi_GetProcAddress(wsock, "WSAEventSelect"),
                               system ? system : (FARPROC)WSAEventSelect);
    }
}

/* DIALOGEX: caption "ex", font "Helv" 8 point, a button "OK" (IDOK) and a
   static text "text" (100). */
static const union {
    DWORD alignment;
    WORD words[64];
} extended_dialog = {.words = {
    1, 0xFFFF, 0, 0, 0, 0, 0x00C0, 0x80C0, 2, 10, 10, 120, 60, 0, 0, 'e', 'x', 0, 8, 400, 0x0100, 'H', 'e', 'l',
    'v', 0,
    0, 0, 0, 0, 0x0000, 0x5001, 5, 5, 40, 14, IDOK, 0, 0xFFFF, 0x0080, 'O', 'K', 0, 0,
    0, 0, 0, 0, 0x0000, 0x5000, 5, 25, 100, 10, 100, 0, 0xFFFF, 0x0082, 't', 'e', 'x', 't', 0, 0}};

static BOOL CALLBACK dialog_procedure(HWND dialog, UINT message, WPARAM w, LPARAM l)
{
    if (message == WM_INITDIALOG && l == 42)
        EndDialog(dialog, 42);
    return message == WM_INITDIALOG;
}

static void check_dialog(HWND dialog)
{
    WCHAR text[16];

    munit_assert_not_null(dialog);
    GetWindowTextW(dialog, text, 16);
    munit_assert_true(same(text, L"ex"));
    GetDlgItemTextW(dialog, IDOK, text, 16);
    munit_assert_true(same(text, L"OK"));
    GetDlgItemTextW(dialog, 100, text, 16);
    munit_assert_true(same(text, L"text"));
    DestroyWindow(dialog);
}

/* Windows NT 3.1 creates dialogs only from DIALOG templates: each system
   gets the dialog of an extended template. */
TEST(extended_dialogs)
{
    HINSTANCE instance = GetModuleHandleW(NULL);
    HWND desktop_test = CreateWindowW(L"STATIC", NULL, WS_POPUP, 0, 0, 10, 10, NULL, NULL, NULL, NULL);
    DLGTEMPLATE *plain;

    if (desktop_test == NULL)
        return; /* no desktop, as with Wine without a display */
    DestroyWindow(desktop_test);

    plain = nt31_plain_dialog_template(&extended_dialog);
    munit_assert_not_null(plain);
    munit_assert_ulong(plain->style, ==, 0x80C000C0);
    munit_assert_ulong(plain->dwExtendedStyle, ==, 0);
    munit_assert_int(plain->cdit, ==, 2);
    munit_assert_int(plain->cx, ==, 120);
    munit_assert_int(plain->cy, ==, 60);
    check_dialog(CreateDialogIndirectParamW(instance, plain, NULL, dialog_procedure, 0));
    HeapFree(GetProcessHeap(), 0, plain);

    check_dialog(CreateDialogIndirectParamW(instance, (LPCDLGTEMPLATEW)&extended_dialog, NULL, dialog_procedure, 0));
    check_dialog(CreateDialogIndirectParamA(instance, (LPCDLGTEMPLATEA)&extended_dialog, NULL, dialog_procedure, 0));
    munit_assert_int(DialogBoxIndirectParamW(instance, (LPCDLGTEMPLATEW)&extended_dialog, NULL, dialog_procedure, 42),
                     ==, 42);
    munit_assert_int(DialogBoxIndirectParamA(instance, (LPCDLGTEMPLATEA)&extended_dialog, NULL, dialog_procedure, 42),
                     ==, 42);
    munit_assert_int(DialogBoxParamW(instance, L"NOSUCHDIALOG", NULL, dialog_procedure, 42), ==, -1);
    munit_assert_null(CreateDialogParamA(instance, "NOSUCHDIALOG", NULL, dialog_procedure, 0));
}

/* Windows NT 3.x fails for the flags of later versions (ERROR_INVALID_FLAGS)
   before it examines the menu: with the flags that the layer passes on, a
   call without a menu fails for the menu. No menu opens. */
TEST(popup_menu_flags)
{
    HWND window = CreateWindowW(L"STATIC", NULL, WS_POPUP, 0, 0, 10, 10, NULL, NULL, NULL, NULL);

    if (window == NULL)
        return; /* no desktop, as with Wine without a display */
    SetLastError(0);
    munit_assert_int(TrackPopupMenu(NULL, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON, 0, 0, 0, window, NULL), ==,
                     0);
    munit_assert_ulong(GetLastError(), ==, ERROR_INVALID_MENU_HANDLE);
    DestroyWindow(window);
}

#ifdef _M_IX86
/* Windows NT 3.x and 4.0 refuse SSE instructions; the test of the layer
   catches the exception. Wine permits them on each version. */
TEST(sse_probe)
{
    BOOL keeps = nt31_SystemKeepsSSE();
    BOOL wine = GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version") != NULL;

    munit_assert_int(nt31_SystemKeepsSSE(), ==, keeps);
    if (!wine && LOBYTE(LOWORD(GetVersion())) < 5)
        munit_assert_false(keeps);
}
#endif

/* A message that is in the queue already ends the wait with
   MWMO_INPUTAVAILABLE, also with the wake bits of later versions, which
   GetQueueStatus of Windows NT 3.x refuses. */
TEST(wait_for_queued_message)
{
    HWND window = CreateWindowW(L"STATIC", NULL, WS_POPUP, 0, 0, 10, 10, NULL, NULL, NULL, NULL);
    MSG message;

    if (window == NULL)
        return; /* no desktop, as with Wine without a display */
    PostMessageW(window, WM_USER + 1, 0, 0);
    munit_assert_true(PeekMessageW(&message, NULL, WM_USER + 1, WM_USER + 1, PM_NOREMOVE));
    munit_assert_ulong(MsgWaitForMultipleObjectsEx(0, NULL, 0, QS_ALLINPUT | 0x400, MWMO_INPUTAVAILABLE), ==,
                       WAIT_OBJECT_0);
    while (PeekMessageW(&message, NULL, 0, 0, PM_REMOVE))
        ;
    DestroyWindow(window);
}

/* A child window with a sunken edge of later versions gets the frame of
   Windows NT 3.x there; later systems draw the edge. */
TEST(sunken_edges)
{
    HWND parent = CreateWindowExA(0, "STATIC", NULL, WS_POPUP, 0, 0, 100, 100, NULL, NULL, NULL, NULL);
    HWND child;
    BOOL old_system = LOBYTE(LOWORD(GetVersion())) < 4;

    if (parent == NULL)
        return; /* no desktop, as with Wine without a display */
    /* A static control keeps WS_BORDER in its style (an edit control
       draws the frame itself and removes the bit). */
    child = CreateWindowExA(WS_EX_CLIENTEDGE, "STATIC", "", WS_CHILD, 0, 0, 50, 20, parent, NULL, NULL, NULL);
    munit_assert_not_null(child);
    munit_assert_int(!!(GetWindowLongA(child, GWL_STYLE) & WS_BORDER), ==, old_system);
    DestroyWindow(parent);
}

/* The brush of a system colour, also where the system has no
   GetSysColorBrush (Windows NT 3.x). */
TEST(system_colour_brush)
{
    HDC screen = GetDC(NULL), memory;
    HBITMAP bitmap, previous;
    RECT rect = {0, 0, 4, 4};

    if (screen == NULL)
        return; /* no desktop */
    memory = CreateCompatibleDC(screen);
    bitmap = CreateCompatibleBitmap(screen, 4, 4);
    ReleaseDC(NULL, screen);
    previous = (HBITMAP)SelectObject(memory, bitmap);
    FillRect(memory, &rect, (HBRUSH)GetStockObject(BLACK_BRUSH));
    munit_assert_int(FillRect(memory, &rect, GetSysColorBrush(COLOR_WINDOW)), !=, 0);
    munit_assert_int(GetPixel(memory, 2, 2), ==, GetNearestColor(memory, GetSysColor(COLOR_WINDOW)));
    SelectObject(memory, previous);
    DeleteObject(bitmap);
    DeleteDC(memory);
}

/* SHCreateDirectory makes the missing directories above the directory. */
TEST(directories_with_parents)
{
    WCHAR base[MAX_PATH], path[MAX_PATH];

    GetTempPathW(MAX_PATH, base);
    lstrcatW(base, L"nt31shd");
    lstrcpyW(path, base);
    lstrcatW(path, L"\\a\\b");
    munit_assert_int(SHCreateDirectory(NULL, path), ==, ERROR_SUCCESS);
    munit_assert_true(GetFileAttributesW(path) != 0xFFFFFFFF);
    munit_assert_int(SHCreateDirectory(NULL, path), ==, ERROR_ALREADY_EXISTS);
    RemoveDirectoryW(path);
    path[lstrlenW(path) - 2] = 0;
    RemoveDirectoryW(path);
    RemoveDirectoryW(base);
}

/* RegQueryInfoKey with NULL for the results that are not needed. */
TEST(registry_key_information)
{
    HKEY key;
    DWORD max_name = 0, max_data = 0, values = 0;

    munit_assert_long(RegOpenKeyExW(HKEY_CURRENT_USER, L"Software", 0, KEY_READ, &key), ==, ERROR_SUCCESS);
    munit_assert_long(RegQueryInfoKeyW(key, NULL, NULL, NULL, NULL, NULL, NULL, &values, &max_name, &max_data, NULL,
                                       NULL), ==, ERROR_SUCCESS);
    munit_assert_long(RegQueryInfoKeyA(key, NULL, NULL, NULL, &values, NULL, NULL, NULL, NULL, NULL, NULL, NULL), ==,
                      ERROR_SUCCESS);
    RegCloseKey(key);
}

TEST(lean_windows_header)
{
    munit_assert_size(lean_windows_guid_size(), ==, 16);
    munit_assert_int(lean_windows_socket_error(), ==, 10035);
    munit_assert_size(lean_windows_packed_size(), ==, 5);
    munit_assert_true(windows_in_extern_c_sizes());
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
    NT31_TEST_ENTRY(path_specifications),
    NT31_TEST_ENTRY(strsafe_functions),
    NT31_TEST_ENTRY(strsafe_functions_with_rest),
    NT31_TEST_ENTRY(random_numbers),
    NT31_TEST_ENTRY(procedure_addresses),
    NT31_TEST_ENTRY(standard_handles_of_a_child),
    NT31_TEST_ENTRY(extended_dialogs),
    NT31_TEST_ENTRY(popup_menu_flags),
    NT31_TEST_ENTRY(wait_for_queued_message),
    NT31_TEST_ENTRY(lean_windows_header),
    NT31_TEST_ENTRY(registry_key_information),
    NT31_TEST_ENTRY(directories_with_parents),
    NT31_TEST_ENTRY(sunken_edges),
    NT31_TEST_ENTRY(system_colour_brush),
#ifdef _M_IX86
    NT31_TEST_ENTRY(sse_probe),
#endif
    NT31_TEST_END};

NT31_TEST_MAIN("/winapi_functions", tests)
