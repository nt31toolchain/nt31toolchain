/* DLL of the import test (import.c): exported functions and data. */
#include <windows.h>
__declspec(dllexport) int imp_value = 5;
__declspec(dllexport) const char *imp_text = "from dll";
__declspec(dllexport) int imp_add(int a, int b) { return a + b + imp_value; }
__declspec(dllexport) int imp_call(int (*f)(int), int x) { return f(x) + 1; }
