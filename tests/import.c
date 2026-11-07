/* Functions and data of a DLL through its import library (import_dll.c):
   __declspec(dllimport) data, calls, the address of an imported
   function in a data initializer, a call through the address of a CRT
   function that the DLL took, and the file functions of the C library in
   the DLL. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
__declspec(dllimport) extern int imp_value;
__declspec(dllimport) extern const char *imp_text;
__declspec(dllimport) int imp_add(int a, int b);
__declspec(dllimport) int imp_call(int (*f)(int), int x);
__declspec(dllimport) size_t (*imp_strlen_address(void))(const char *);
__declspec(dllimport) int imp_file_value(int value);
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
    /* A CRT function through an address that the DLL took: the program must
       keep its own TOC for the calls after it. */
    if (imp_strlen_address()("four") != 4) errors |= 32;
    if (strlen(imp_text) != 8) errors |= 64;
    if (imp_file_value(123) != 123) errors |= 128;
    printf("import test: errors %d\n", errors);
    return errors == 0 ? 42 : 1;
}
