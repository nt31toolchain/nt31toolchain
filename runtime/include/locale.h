/* <locale.h> with the wide fields of struct lconv of later runtimes
   (_W_decimal_point, ...). The runtime of 1993 has the narrow fields only;
   localeconv of the run-time library (nt31_locale.c) returns a copy of
   its structure with the wide forms behind them. The narrow part has the
   layout of the runtime of 1993. */
#ifndef NT31_RUNTIME_LOCALE_H
#define NT31_RUNTIME_LOCALE_H
#include <stddef.h>

#ifndef _LCONV_DEFINED
#define _LCONV_DEFINED
struct lconv {
    char *decimal_point;
    char *thousands_sep;
    char *grouping;
    char *int_curr_symbol;
    char *currency_symbol;
    char *mon_decimal_point;
    char *mon_thousands_sep;
    char *mon_grouping;
    char *positive_sign;
    char *negative_sign;
    char int_frac_digits;
    char frac_digits;
    char p_cs_precedes;
    char p_sep_by_space;
    char n_cs_precedes;
    char n_sep_by_space;
    char p_sign_posn;
    char n_sign_posn;
    wchar_t *_W_decimal_point;
    wchar_t *_W_thousands_sep;
    wchar_t *_W_int_curr_symbol;
    wchar_t *_W_currency_symbol;
    wchar_t *_W_mon_decimal_point;
    wchar_t *_W_mon_thousands_sep;
    wchar_t *_W_positive_sign;
    wchar_t *_W_negative_sign;
};
#endif

#ifdef __cplusplus
extern "C" {
#endif
#if defined(_M_IX86)
struct lconv *__cdecl localeconv(void) __asm__("___nt31_localeconv");
#else
struct lconv *__cdecl localeconv(void) __asm__("__nt31_localeconv");
#endif
#ifdef __cplusplus
}
#endif

#include_next <locale.h>
#endif
