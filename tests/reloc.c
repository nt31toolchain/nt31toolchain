/* Loads two DLLs with the same preferred base address (reloc_dll.c): the
   system must move one of them, which needs correct base relocations and
   export tables. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#ifndef RELOC_DLL
#define RELOC_DLL "RELOC"   /* RELOC1.DLL and RELOC2.DLL */
#endif
typedef int (__cdecl *check_fn)(int, void *);
typedef const char *(__cdecl *name_fn)(int);
static LONG WINAPI report(EXCEPTION_POINTERS *e)
{
    printf("exception %08lx at %p\n", e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress);
    fflush(stdout);
    ExitProcess(3);
    return EXCEPTION_EXECUTE_HANDLER;
}

int main(void)
{
    HMODULE one, two;
    int pass = 0, fail = 0, i;
    HMODULE modules[2];
    SetUnhandledExceptionFilter(report);
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    one = LoadLibraryA(RELOC_DLL "1.DLL");
    two = LoadLibraryA(RELOC_DLL "2.DLL");
    modules[0] = one; modules[1] = two;
    printf("modules at %p and %p\n", (void *)one, (void *)two);
    if (one == NULL || two == NULL) { printf("load failed, error %lu\n", GetLastError()); return 1; }
    if (one != two) pass++; else fail++;
    for (i = 0; i < 2; i++) {
        check_fn check = (check_fn)GetProcAddress(modules[i], "reldll_check");
        name_fn name = (name_fn)GetProcAddress(modules[i], "reldll_name");
        int *data = (int *)GetProcAddress(modules[i], "reldll_data");
        int errors = check ? check(i + 1, modules[i]) : -1;
        printf("module %d: errors %d\n", i + 1, errors);
        if (errors == 0) pass++; else fail++;
        if (name && strcmp(name(3), "three") == 0) pass++; else fail++;
        if (data && *data == 77) pass++; else fail++;
    }
    printf("relocation test: pass %d fail %d\n", pass, fail);
    return fail == 0 && pass == 7 ? 42 : 1;
}
