/* Settings for the OpenLibm sources (third_party/openlibm) as a part of the
   runtime of the NT 3.1 SDK toolchain; the build puts this file in front
   of each of them (runtime/CMakeLists.txt). */
#ifndef NT31_OPENLIBM_CONFIG_H
#define NT31_OPENLIBM_CONFIG_H

#define __BSD_VISIBLE 1
#define __inline
/* No export declarations: the functions are in static libraries. */
#define OPENLIBM_DEFS_H_
#define OLM_DLLEXPORT

/* The second name of a function (the long double name of a double
   function, for example) as an alias; OpenLibm has no form of these macros
   for this object format. */
#define NT31_OPENLIBM_NAME(sym) #sym
#define openlibm_weak_reference(sym, alias) \
    extern __typeof(alias) alias __attribute__((__alias__(NT31_OPENLIBM_NAME(sym))))
#define openlibm_strong_reference(sym, alias) \
    extern __typeof(alias) alias __attribute__((__alias__(NT31_OPENLIBM_NAME(sym))))

/* fabs of the C runtime for MIPS keeps the sign of -0; the sources are
   compiled without builtins (-fno-builtin), so they get this one. */
static __attribute__((unused)) double nt31_openlibm_fabs(double x) { return __builtin_fabs(x); }
static __attribute__((unused)) float nt31_openlibm_fabsf(float x) { return __builtin_fabsf(x); }
static __attribute__((unused)) long double nt31_openlibm_fabsl(long double x) { return __builtin_fabsl(x); }
#define fabs nt31_openlibm_fabs
#define fabsf nt31_openlibm_fabsf
#define fabsl nt31_openlibm_fabsl

#if defined(__alpha__)
/* OpenLibm has no Alpha files. long double is a little-endian double, as on
   MIPS. The floating-point environment functions are the <fenv.h> of the
   runtime (nt31_math.c), whose fesetenv clears all exception flags. */
#include "mips_fpmath.h"
#define OPENLIBM_USE_HOST_FENV_H
#else
/* The <fenv.h> functions of the runtime are in nt31_math.c; the ones of
   OpenLibm get other names (nt31_openlibm_glue.c uses them). */
#define feclearexcept __olm_feclearexcept
#define fegetexceptflag __olm_fegetexceptflag
#define fesetexceptflag __olm_fesetexceptflag
#define feraiseexcept __olm_feraiseexcept
#define fetestexcept __olm_fetestexcept
#define fegetround __olm_fegetround
#define fesetround __olm_fesetround
#define fegetenv __olm_fegetenv
#define feholdexcept __olm_feholdexcept
#define fesetenv __olm_fesetenv
#define feupdateenv __olm_feupdateenv
#define feenableexcept __olm_feenableexcept
#define fedisableexcept __olm_fedisableexcept
#define fegetexcept __olm_fegetexcept
#endif
#endif
