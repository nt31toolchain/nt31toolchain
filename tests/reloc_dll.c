/* DLL of the base relocation test (reloc.c): addresses in code (on MIPS:
   lui/addiu pairs and jal), in data (pointer tables) and through an import.
   CMakeLists.txt links it two times, as RELOC1.DLL and RELOC2.DLL. */
#include <windows.h>
#include <string.h>
#include <stdio.h>
#ifndef RELOC_DLL
#define RELOC_DLL "RELOC"
#endif

static const char *const names[] = { "zero", "one", "two", "three" };
static int counter = 40;
static char big[70000];              /* an object larger than 64 KB: addresses with a carry */
static int far_value = 1234567;

static int twice(int value) { return value * 2; }
static int add_three(int value) { return value + 3; }
static int (*const table[])(int) = { twice, add_three };
static int *const counter_address = &counter;

__declspec(noinline) static int local_call(int value) { return table[value & 1](value); }

__declspec(dllexport) int __cdecl reldll_check(int id, void *module)
{
    char text[64];
    int errors = 0;

    counter += 2;
    if (strcmp(names[2], "two") != 0 || strlen(names[3]) != 5) errors |= 1;
    if (*counter_address != 42 || counter_address != &counter) errors |= 2;
    if (local_call(4) != 8 || local_call(5) != 8) errors |= 4;
    big[69999] = (char)id; big[0] = 7;
    if (big[69999] != (char)id || &big[69999] - &big[0] != 69999 || far_value != 1234567) errors |= 8;
    sprintf(text, "%s-%d", names[1], id);
    if (strcmp(text, id == 1 ? "one-1" : "one-2") != 0) errors |= 16;
    if (GetModuleHandleA(id == 1 ? RELOC_DLL "1.DLL" : RELOC_DLL "2.DLL") != (HMODULE)module) errors |= 32;
    /* the code of this function is in the module */
    if ((char *)reldll_check < (char *)module || (char *)reldll_check > (char *)module + 0x200000) errors |= 64;
    return errors;
}

__declspec(dllexport) const char *__cdecl reldll_name(int index) { return names[index & 3]; }
__declspec(dllexport) int reldll_data = 77;

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID reserved)
{
    if (reason == DLL_PROCESS_ATTACH)
        counter = 40;
    return TRUE;
}
