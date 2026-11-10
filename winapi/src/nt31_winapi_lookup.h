#ifndef NT31_WINAPI_LOOKUP_H
#define NT31_WINAPI_LOOKUP_H
/* The look-up of a function of the system for the generated functions
   (gen_shims.py), and its replacement for tests. Not a header of the
   installation. */
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif
/* The function `name` of `dll`, or NULL if the system does not have it.
   major: the function is used only from this major version of the system on
   (0: from each version). */
FARPROC nt31_winapi_lookup(const char *dll, const char *name, unsigned major);

/* For tests: `lookup` answers in place of the system (NULL: the system
   again). Each generated function looks its function up again after a call
   of this function. */
typedef FARPROC(WINAPI *nt31_winapi_lookup_function)(const char *dll, const char *name);
void nt31_winapi_set_lookup(nt31_winapi_lookup_function lookup);
extern unsigned nt31_winapi_lookup_generation;

/* The functions of a table (gen_shims.py), for nt31_winapi_GetProcAddress;
   the generated list nt31_winapi_export_tables has all tables. */
struct nt31_winapi_export {
    const char *dll;
    const char *name;
    FARPROC function;
};
extern const struct nt31_winapi_export *const nt31_winapi_export_tables[];
#ifdef __cplusplus
}
#endif
#endif
