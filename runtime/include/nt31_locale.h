#ifndef NT31_LOCALE_H
#define NT31_LOCALE_H
/* Locale-specific C runtime functions that libc++'s localization layer
   (<locale>, <iostream>, <regex>) expects from a Visual C++ 2005 or later
   C runtime. Included by nt31_runtime.h; implemented in
   nt31_locale.c on top of the SDK's setlocale().

   The SDK C runtime has one process-wide locale. A _locale_t here is the
   setlocale() name of a locale; each *_l function selects that locale,
   calls the plain function and restores the previous locale. That is
   correct because this runtime is single-threaded. */

#include <stdarg.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

struct tm;
typedef struct nt31_locale *_locale_t;

#define _ENABLE_PER_THREAD_LOCALE 0x1
#define _DISABLE_PER_THREAD_LOCALE 0x2
int _configthreadlocale(int type);
_locale_t _create_locale(int category, const char *locale);
void _free_locale(_locale_t locale);

int ___mb_cur_max_l_func(_locale_t locale);
const unsigned short *__pctype_func(void);

int _isdigit_l(int c, _locale_t locale);
int _isxdigit_l(int c, _locale_t locale);
int _islower_l(int c, _locale_t locale);
int _isupper_l(int c, _locale_t locale);
int _toupper_l(int c, _locale_t locale);
int _tolower_l(int c, _locale_t locale);
int _iswspace_l(wchar_t c, _locale_t locale);
int _iswprint_l(wchar_t c, _locale_t locale);
int _iswcntrl_l(wchar_t c, _locale_t locale);
int _iswupper_l(wchar_t c, _locale_t locale);
int _iswlower_l(wchar_t c, _locale_t locale);
int _iswalpha_l(wchar_t c, _locale_t locale);
int _iswdigit_l(wchar_t c, _locale_t locale);
int _iswpunct_l(wchar_t c, _locale_t locale);
int _iswxdigit_l(wchar_t c, _locale_t locale);
wchar_t _towupper_l(wchar_t c, _locale_t locale);
wchar_t _towlower_l(wchar_t c, _locale_t locale);

int _strcoll_l(const char *a, const char *b, _locale_t locale);
size_t _strxfrm_l(char *dst, const char *src, size_t n, _locale_t locale);
int _wcscoll_l(const wchar_t *a, const wchar_t *b, _locale_t locale);
size_t _wcsxfrm_l(wchar_t *dst, const wchar_t *src, size_t n, _locale_t locale);
size_t _strftime_l(char *buf, size_t n, const char *format, const struct tm *tm, _locale_t locale);

double _strtod_l(const char *s, char **end, _locale_t locale);
float _strtof_l(const char *s, char **end, _locale_t locale);
long double _strtold_l(const char *s, char **end, _locale_t locale);
long long _strtoi64_l(const char *s, char **end, int base, _locale_t locale);
unsigned long long _strtoui64_l(const char *s, char **end, int base, _locale_t locale);
int _sscanf_l(const char *s, const char *format, _locale_t locale, ...);
int _mbtowc_l(wchar_t *dst, const char *src, size_t n, _locale_t locale);

/* The printf entry point of the Universal C runtime, which libc++ calls for
   its locale-specific snprintf. Only the "standard snprintf behaviour"
   (return the needed length) is implemented; `options` is not used. */
#define _CRT_INTERNAL_LOCAL_PRINTF_OPTIONS 0
#define _CRT_INTERNAL_PRINTF_STANDARD_SNPRINTF_BEHAVIOR 2
int __stdio_common_vsprintf(unsigned long long options, char *buf, size_t n, const char *format, _locale_t locale,
                            va_list ap);

/* C95 conversion functions. The SDK C runtime has no shift states, so the
   mbstate_t argument is not used. */
size_t mbrlen(const char *s, size_t n, mbstate_t *ps);
int mbsinit(const mbstate_t *ps);
size_t mbsrtowcs(wchar_t *dst, const char **src, size_t len, mbstate_t *ps);
size_t wcrtomb(char *s, wchar_t wc, mbstate_t *ps);
wchar_t btowc(int c);
int wctob(wchar_t c);

#ifdef __cplusplus
}
#endif

#endif
