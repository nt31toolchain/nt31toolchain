/* Resources from llvm-windres (resource.rc): a string table and the
   version information of the program. */
#include <stdio.h>
#include <string.h>
#include <windows.h>

int main(void)
{
    char text[64], path[MAX_PATH];
    DWORD handle = 0, size;
    int ok;

    ok = LoadStringA(GetModuleHandleA(NULL), 7, text, sizeof(text)) > 0 && strcmp(text, "resource text") == 0;
    GetModuleFileNameA(NULL, path, sizeof(path));
    size = GetFileVersionInfoSizeA(path, &handle);
    ok = ok && size > 0;
    printf("resource: %s\n", ok ? "PASS" : "FAIL");
    return ok ? 42 : 1;
}
