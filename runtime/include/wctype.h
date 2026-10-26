/* <wctype.h> of C95: the runtime of 1993 has the classification functions
   for wide characters in <ctype.h>. */
#ifndef NT31_WCTYPE_H
#define NT31_WCTYPE_H
#include <ctype.h>
#include <wchar.h>

#ifdef __cplusplus
extern "C" {
#endif
typedef int wctrans_t;
wctrans_t wctrans(const char *name);
wint_t towctrans(wint_t c, wctrans_t transformation);
/* The masks of iswctype; "blank" is the mask _BLANK of the runtime, which
   has only the space character. */
wctype_t wctype(const char *name);
int iswblank(wint_t c);
#ifdef __cplusplus
}
#endif
#endif
