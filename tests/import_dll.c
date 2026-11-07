/* DLL of the import test (import.c): exported functions and data. */
#include <windows.h>
#include <stdio.h>
__declspec(dllexport) int imp_value = 5;
__declspec(dllexport) const char *imp_text = "from dll";
__declspec(dllexport) int imp_add(int a, int b) { return a + b + imp_value; }
__declspec(dllexport) int imp_call(int (*f)(int), int x) { return f(x) + 1; }
/* Without dllimport, as a header can declare it: the address is the
   descriptor that the linker makes in this DLL, with the TOC of this DLL. */
unsigned int __cdecl strlen(const char *);
__declspec(dllexport) unsigned int (*imp_strlen_address(void))(const char *) { return strlen; }
/* The file functions of the C library in the DLL: with the static runtime,
   the start-up code for DLLs had a second copy of a function that they use. */
__declspec(dllexport) int imp_file_value(int value)
{
    FILE *file = fopen("impdll.tmp", "w");
    int result = -1;

    if (file == NULL)
        return -1;
    fprintf(file, "%d\n", value);
    fclose(file);
    file = fopen("impdll.tmp", "r");
    if (file != NULL) {
        if (fscanf(file, "%d", &result) != 1)
            result = -1;
        fclose(file);
    }
    remove("impdll.tmp");
    return result;
}
