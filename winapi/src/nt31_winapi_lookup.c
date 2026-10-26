/* The look-up of a function of the system for the generated functions; see
   nt31_winapi_lookup.h. */
#include "nt31_winapi_lookup.h"

/* 0 is the start value of the generated functions: "not looked up". */
unsigned nt31_winapi_lookup_generation = 1;
static nt31_winapi_lookup_function replacement;

void nt31_winapi_set_lookup(nt31_winapi_lookup_function lookup) {
    replacement = lookup;
    if (++nt31_winapi_lookup_generation == 0)
        nt31_winapi_lookup_generation = 1;
}

FARPROC nt31_winapi_lookup(const char *dll, const char *name, unsigned major) {
    HMODULE module;
    if (replacement != NULL)
        return replacement(dll, name);
    if (LOBYTE(LOWORD(GetVersion())) < major)
        return NULL;
    module = GetModuleHandleA(dll);
    if (module == NULL)
        module = LoadLibraryA(dll);
    return module != NULL ? GetProcAddress(module, name) : NULL;
}
