/* DLL of the test dll_search.c: it needs dll_search_b.c. */
__declspec(dllimport) int b_value(void);
__declspec(dllexport) int a_value(void) { return b_value() + 1; }
