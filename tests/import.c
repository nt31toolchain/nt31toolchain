/* Functions and data of a DLL through its import library (import_dll.c):
   __declspec(dllimport) data, calls, and the address of an imported
   function in a data initializer. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
__declspec(dllimport) extern int imp_value;
__declspec(dllimport) extern const char *imp_text;
__declspec(dllimport) int imp_add(int a, int b);
__declspec(dllimport) int imp_call(int (*f)(int), int x);
static int twice(int x) { return 2 * x; }
static int (*pointer)(int, int) = imp_add;       /* address of an imported function in data */
int main(void) {
    int errors = 0;
    if (imp_add(1, 2) != 8) errors |= 1;
    imp_value = 10;
    if (imp_add(1, 2) != 13 || imp_value != 10) errors |= 2;
    if (strcmp(imp_text, "from dll") != 0) errors |= 4;
    if (imp_call(twice, 20) != 41) errors |= 8;
    if (pointer(2, 2) != 14) errors |= 16;
    printf("import test: errors %d\n", errors);
    return errors == 0 ? 42 : 1;
}
