/* Resources in two languages (resource_languages.rc): the lookup with the
   neutral language, LoadString and LoadMenu find them, also on Windows NT
   3.1 (nt31_resource_languages.c). */
#include <stdio.h>
#include <string.h>
#include <windows.h>

int main(void)
{
    HMODULE self = GetModuleHandleW(NULL);
    WCHAR text[32];
    HMENU menu;
    int length;

    SetErrorMode(SEM_FAILCRITICALERRORS);
    if (FindResourceW(self, MAKEINTRESOURCEW(124 / 16 + 1), (LPCWSTR)RT_STRING) == NULL) {
        printf("FAIL: FindResourceW, error %lu\n", GetLastError());
        return 1;
    }
    length = LoadStringW(self, 124, text, 32);
    if (length == 0 || (lstrcmpW(text, L"English") != 0 && lstrcmpW(text, L"Deutsch") != 0)) {
        printf("FAIL: LoadStringW %d, error %lu\n", length, GetLastError());
        return 2;
    }
    menu = LoadMenuW(self, MAKEINTRESOURCEW(1));
    if (menu == NULL || GetMenuItemCount(menu) != 1) {
        printf("FAIL: LoadMenuW, error %lu\n", GetLastError());
        return 3;
    }
    DestroyMenu(menu);
    printf("resource languages: %ls\n", text);
    return 42;
}
