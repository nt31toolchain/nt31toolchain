/* What the OpenLibm functions of the run-time library use for themselves
   (see CMakeLists.txt).

   The floating-point environment functions: nt31_openlibm_config.h gives them
   names with the prefix __olm_. They are not the <fenv.h> of this
   toolchain, which is in nt31_math.c.

   i386: OpenLibm reads and writes the SSE control register if the
   processor has SSE. Windows NT 3.x does not enable SSE: such an
   instruction is an illegal instruction there, on each processor. The
   test result is fixed to "no SSE". */
#include <openlibm_fenv.h>

#if defined(__i386__) || defined(_M_IX86)
#undef __HAS_SSE
#define __HAS_SSE() 0
/* The definitions of fenv.c get other names; the ones below replace them. */
#define __has_sse __nt31_openlibm_unused_has_sse
#define __test_sse __nt31_openlibm_unused_test_sse
#include "fenv.c"
#undef __has_sse
#undef __test_sse

enum __sse_support __has_sse = __SSE_NO;
int __test_sse(void) { return 0; }
#else
#include "fenv.c"
#endif

/* The file of OpenLibm with this function also defines isnan, which the
   run-time library has on the function of the C runtime. */
int __isnanf(float value) { return value != value; }
