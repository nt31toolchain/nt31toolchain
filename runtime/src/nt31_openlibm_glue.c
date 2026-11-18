/* What the OpenLibm functions of the runtime use: the floating-point
   environment (as __olm_*), and on i386 "no SSE", because Windows NT 3.x
   does not enable SSE. */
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
#elif !defined(__alpha__)
#include "fenv.c"
#endif

/* The file of OpenLibm with this function also defines isnan, which the
   run-time library has on the function of the C runtime. */
int __isnanf(float value) { return value != value; }
