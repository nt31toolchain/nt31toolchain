/* LoadLibraryEx with LOAD_WITH_ALTERED_SEARCH_PATH: a DLL in another
   directory finds the DLL that it needs in its own directory. Windows NT
   3.1 does not search there; the layer puts the directory in front of
   PATH during the call. */
#include <windows.h>
#include <wchar.h>

#include "nt31_munit.h"

static const WCHAR *const names[] = {L"DLLSRCHA.DLL", L"DLLSRCHB.DLL"};

static void path_of(WCHAR *path, const WCHAR *directory, const WCHAR *name)
{
    lstrcpyW(path, directory);
    lstrcatW(path, L"\\");
    lstrcatW(path, name);
}

static void move_all(const WCHAR *from, const WCHAR *to)
{
    WCHAR old_path[MAX_PATH], new_path[MAX_PATH];
    int i;

    for (i = 0; i < 2; ++i) {
        path_of(old_path, from, names[i]);
        path_of(new_path, to, names[i]);
        munit_assert_true(MoveFileW(old_path, new_path));
    }
}

TEST(altered_search_path)
{
    WCHAR program[MAX_PATH], sub[MAX_PATH], dll[MAX_PATH], path_before[2048], path_after[2048];
    HMODULE module;
    int value = -1;
    DWORD before, after;

    SetErrorMode(SEM_FAILCRITICALERRORS);
    GetModuleFileNameW(NULL, program, MAX_PATH);
    *wcsrchr(program, L'\\') = 0;
    path_of(sub, program, L"dllsrch");
    CreateDirectoryW(sub, NULL);
    move_all(program, sub);
    before = GetEnvironmentVariableW(L"PATH", path_before, 2048);

    path_of(dll, sub, names[0]);
    module = LoadLibraryExW(dll, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (module != NULL) {
        int (*a_value)(void) = (int (*)(void))GetProcAddress(module, "a_value");
        value = a_value != NULL ? a_value() : -2;
        FreeLibrary(module);
    }
    after = GetEnvironmentVariableW(L"PATH", path_after, 2048);
    move_all(sub, program);
    RemoveDirectoryW(sub);

    munit_assert_not_null(module);
    munit_assert_int(value, ==, 8);
    munit_assert_ulong(after, ==, before);
    munit_assert_true(before == 0 || lstrcmpW(path_before, path_after) == 0);
}

static MunitTest tests[] = {
    NT31_TEST_ENTRY(altered_search_path),
    NT31_TEST_END};

NT31_TEST_MAIN("/winapi_dll_search", tests)
