/* Locale-specific C runtime functions for libc++; see nt31_locale.h. */

#include "nt31_runtime.h"

#include <windows.h>

#include <ctype.h>
#include <errno.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <uchar.h>
#include <wchar.h>
#include <wctype.h>

/* localeconv with the wide fields of later runtimes; see <locale.h>. */
#if defined(_M_IX86)
#define NT31_CRT_NAME(name) __asm__("_" name)
#else
#define NT31_CRT_NAME(name) __asm__(name)
#endif
struct nt31_crt_lconv {
    char *strings[10];
    char numbers[8];
};
struct nt31_crt_lconv *__cdecl nt31_crt_localeconv(void) NT31_CRT_NAME("localeconv");
#undef NT31_CRT_NAME

/* The narrow fields that later runtimes also have as wide strings, by
   their index in struct nt31_crt_lconv. */
static const int wide_fields[8] = {0, 1, 3, 4, 5, 6, 8, 9};

struct lconv *__cdecl __nt31_localeconv(void) {
    static struct lconv result;
    static wchar_t wide[8][16];
    struct nt31_crt_lconv *crt = nt31_crt_localeconv();
    wchar_t **targets = &result._W_decimal_point;
    int i;

    memcpy(&result, crt, sizeof(*crt));
    for (i = 0; i < 8; i++) {
        const char *text = crt->strings[wide_fields[i]];
        if (text == NULL || MultiByteToWideChar(CP_ACP, 0, text, -1, wide[i], 16) == 0)
            wide[i][0] = 0;
        targets[i] = wide[i];
    }
    return &result;
}

struct nt31_locale {
    char *name; /* result of setlocale(LC_ALL, NULL) with this locale active */
};

static char *duplicate(const char *s) {
    size_t n = strlen(s) + 1;
    char *copy = (char *)HeapAlloc(GetProcessHeap(), 0, n);
    if (copy)
        memcpy(copy, s, n);
    return copy;
}

/* Makes `locale` the process locale. Returns the name of the previous
   locale, or NULL if no change was necessary. */
static char *enter_locale(_locale_t locale) {
    const char *current;
    char *previous;
    if (!locale || !locale->name)
        return NULL;
    current = setlocale(LC_ALL, NULL);
    if (!current || strcmp(current, locale->name) == 0)
        return NULL;
    previous = duplicate(current);
    if (previous)
        setlocale(LC_ALL, locale->name);
    return previous;
}

static void leave_locale(char *previous) {
    if (previous) {
        setlocale(LC_ALL, previous);
        HeapFree(GetProcessHeap(), 0, previous);
    }
}

#define IN_LOCALE(locale, type, expr) \
    do { \
        char *previous_ = enter_locale(locale); \
        type result_ = (expr); \
        leave_locale(previous_); \
        return result_; \
    } while (0)

/* There is one locale for the whole process; nothing to configure. */
int _configthreadlocale(int type) {
    (void)type;
    return _DISABLE_PER_THREAD_LOCALE;
}

_locale_t _create_locale(int category, const char *name) {
    _locale_t locale;
    const char *current = setlocale(LC_ALL, NULL);
    char *previous = current ? duplicate(current) : NULL;
    const char *selected;
    if (!previous || !setlocale(category, name)) {
        if (previous)
            HeapFree(GetProcessHeap(), 0, previous);
        return NULL;
    }
    selected = setlocale(LC_ALL, NULL);
    locale = (_locale_t)HeapAlloc(GetProcessHeap(), 0, sizeof(*locale));
    if (locale) {
        locale->name = duplicate(selected ? selected : "C");
        if (!locale->name) {
            HeapFree(GetProcessHeap(), 0, locale);
            locale = NULL;
        }
    }
    leave_locale(previous);
    return locale;
}

void _free_locale(_locale_t locale) {
    if (locale) {
        HeapFree(GetProcessHeap(), 0, locale->name);
        HeapFree(GetProcessHeap(), 0, locale);
    }
}

int ___mb_cur_max_l_func(_locale_t locale) { IN_LOCALE(locale, int, MB_CUR_MAX); }

const unsigned short *__pctype_func(void) { return _pctype; }

int _isdigit_l(int c, _locale_t locale) { IN_LOCALE(locale, int, isdigit(c)); }
int _isxdigit_l(int c, _locale_t locale) { IN_LOCALE(locale, int, isxdigit(c)); }
int _islower_l(int c, _locale_t locale) { IN_LOCALE(locale, int, islower(c)); }
int _isupper_l(int c, _locale_t locale) { IN_LOCALE(locale, int, isupper(c)); }
/* The SDK's toupper()/tolower() also change characters that are not
   letters of the other case in some locales; check first. */
int _toupper_l(int c, _locale_t locale) { IN_LOCALE(locale, int, islower(c) ? toupper(c) : c); }
int _tolower_l(int c, _locale_t locale) { IN_LOCALE(locale, int, isupper(c) ? tolower(c) : c); }

int _iswspace_l(wchar_t c, _locale_t locale) { IN_LOCALE(locale, int, iswspace(c)); }
int _iswprint_l(wchar_t c, _locale_t locale) { IN_LOCALE(locale, int, iswprint(c)); }
int _iswcntrl_l(wchar_t c, _locale_t locale) { IN_LOCALE(locale, int, iswcntrl(c)); }
int _iswupper_l(wchar_t c, _locale_t locale) { IN_LOCALE(locale, int, iswupper(c)); }
int _iswlower_l(wchar_t c, _locale_t locale) { IN_LOCALE(locale, int, iswlower(c)); }
int _iswalpha_l(wchar_t c, _locale_t locale) { IN_LOCALE(locale, int, iswalpha(c)); }
int _iswdigit_l(wchar_t c, _locale_t locale) { IN_LOCALE(locale, int, iswdigit(c)); }
int _iswpunct_l(wchar_t c, _locale_t locale) { IN_LOCALE(locale, int, iswpunct(c)); }
int _iswxdigit_l(wchar_t c, _locale_t locale) { IN_LOCALE(locale, int, iswxdigit(c)); }
int _iswctype_l(wchar_t c, wchar_t type, _locale_t locale) { IN_LOCALE(locale, int, iswctype(c, type)); }
wchar_t _towupper_l(wchar_t c, _locale_t locale) { IN_LOCALE(locale, wchar_t, towupper(c)); }
wchar_t _towlower_l(wchar_t c, _locale_t locale) { IN_LOCALE(locale, wchar_t, towlower(c)); }

int _strcoll_l(const char *a, const char *b, _locale_t locale) { IN_LOCALE(locale, int, strcoll(a, b)); }
size_t _strxfrm_l(char *dst, const char *src, size_t n, _locale_t locale) {
    IN_LOCALE(locale, size_t, strxfrm(dst, src, n));
}
int _wcscoll_l(const wchar_t *a, const wchar_t *b, _locale_t locale) { IN_LOCALE(locale, int, wcscoll(a, b)); }
size_t _wcsxfrm_l(wchar_t *dst, const wchar_t *src, size_t n, _locale_t locale) {
    IN_LOCALE(locale, size_t, wcsxfrm(dst, src, n));
}
size_t _strftime_l(char *buf, size_t n, const char *format, const struct tm *tm, _locale_t locale) {
    IN_LOCALE(locale, size_t, strftime(buf, n, format, tm));
}

double _strtod_l(const char *s, char **end, _locale_t locale) { IN_LOCALE(locale, double, strtod(s, end)); }
float _strtof_l(const char *s, char **end, _locale_t locale) { IN_LOCALE(locale, float, strtof(s, end)); }
long double _strtold_l(const char *s, char **end, _locale_t locale) {
    IN_LOCALE(locale, long double, strtold(s, end));
}
long long _strtoi64_l(const char *s, char **end, int base, _locale_t locale) {
    IN_LOCALE(locale, long long, strtoll(s, end, base));
}
unsigned long long _strtoui64_l(const char *s, char **end, int base, _locale_t locale) {
    IN_LOCALE(locale, unsigned long long, strtoull(s, end, base));
}
int _mbtowc_l(wchar_t *dst, const char *src, size_t n, _locale_t locale) {
    IN_LOCALE(locale, int, mbtowc(dst, src, n));
}

/* The SDK C runtime has no vsscanf. Every scanf argument is a pointer, so
   a fixed number of pointers is passed on; sscanf uses as many as the
   format needs. %p alone (libc++ reads pointers so) also takes the prefix
   "0x", as the later runtimes do. */
int _sscanf_l(const char *s, const char *format, _locale_t locale, ...) {
    void *arg[8];
    va_list ap;
    int i;
    char *end;
    va_start(ap, locale);
    for (i = 0; i < 8; ++i)
        arg[i] = va_arg(ap, void *);
    va_end(ap);
    if (strcmp(format, "%p") == 0) {
        unsigned long value = strtoul(s, &end, 16);
        if (end == s)
            return *s == 0 ? EOF : 0;
        *(void **)arg[0] = (void *)value;
        return 1;
    }
    IN_LOCALE(locale, int, sscanf(s, format, arg[0], arg[1], arg[2], arg[3], arg[4], arg[5], arg[6], arg[7]));
}

int __stdio_common_vsprintf(unsigned long long options, char *buf, size_t n, const char *format, _locale_t locale,
                            va_list ap) {
    (void)options;
    IN_LOCALE(locale, int, vsnprintf(buf, n, format, ap));
}

size_t mbrlen(const char *s, size_t n, mbstate_t *ps) { return mbrtowc(NULL, s, n, ps); }

/* The conversions keep no state between calls. */
int mbsinit(const mbstate_t *ps) { (void)ps; return 1; }

size_t mbsrtowcs(wchar_t *dst, const char **src, size_t len, mbstate_t *ps) {
    const char *s = *src;
    size_t count = 0;
    while (!dst || count < len) {
        wchar_t wc;
        size_t used = mbrtowc(&wc, s, MB_CUR_MAX, ps);
        if (used == (size_t)-1 || used == (size_t)-2) {
            if (dst)
                *src = s;
            return (size_t)-1;
        }
        if (dst)
            dst[count] = wc;
        if (wc == 0) {
            if (dst)
                *src = NULL;
            return count;
        }
        s += used;
        ++count;
    }
    *src = s;
    return count;
}

size_t wcrtomb(char *s, wchar_t wc, mbstate_t *ps) {
    char buf[8];
    int used;
    (void)ps;
    used = wctomb(s ? s : buf, s ? wc : 0);
    return used < 0 ? (size_t)-1 : (size_t)used;
}

wchar_t btowc(int c) {
    char ch = (char)c;
    wchar_t wc;
    if (c == EOF || mbtowc(&wc, &ch, 1) != 1)
        return WEOF;
    return wc;
}

int wctob(wchar_t c) {
    char buf[8];
    return wctomb(buf, c) == 1 ? (unsigned char)buf[0] : EOF;
}

size_t wcsrtombs(char *dst, const wchar_t **src, size_t len, mbstate_t *ps) {
    const wchar_t *s = *src;
    size_t count = 0;
    char buf[8];
    (void)ps;
    for (;; ++s) {
        int used = wctomb(buf, *s);
        if (used < 0) {
            if (dst)
                *src = s;
            errno = EILSEQ;
            return (size_t)-1;
        }
        if (*s == 0) {
            if (dst) {
                if (count < len)
                    dst[count] = 0;
                *src = NULL;
            }
            return count;
        }
        if (dst) {
            if (count + used > len)
                break;
            memcpy(dst + count, buf, used);
        }
        count += used;
    }
    *src = s;
    return count;
}

wctrans_t wctrans(const char *name) {
    if (strcmp(name, "tolower") == 0)
        return 1;
    if (strcmp(name, "toupper") == 0)
        return 2;
    return 0;
}

wint_t towctrans(wint_t c, wctrans_t transformation) {
    return transformation == 1 ? towlower(c) : transformation == 2 ? towupper(c) : c;
}

wctype_t wctype(const char *name) {
    static const struct {
        const char *name;
        wctype_t mask;
    } classes[] = {
        {"alnum", _ALPHA | _DIGIT}, {"alpha", _ALPHA},  {"blank", _BLANK}, {"cntrl", _CONTROL},
        {"digit", _DIGIT},          {"graph", _PUNCT | _ALPHA | _DIGIT},   {"lower", _LOWER},
        {"print", _BLANK | _PUNCT | _ALPHA | _DIGIT},  {"punct", _PUNCT},  {"space", _SPACE},
        {"upper", _UPPER},          {"xdigit", _HEX},
    };
    size_t i;
    for (i = 0; i < sizeof(classes) / sizeof(classes[0]); ++i)
        if (strcmp(name, classes[i].name) == 0)
            return classes[i].mask;
    return 0;
}

int iswblank(wint_t c) { return c == L' ' || c == L'\t'; }

/* No character of the code pages of the system is outside the Basic
   Multilingual Plane. */
size_t mbrtoc16(char16_t *pc16, const char *s, size_t n, mbstate_t *ps) {
    wchar_t wc;
    size_t used = mbrtowc(&wc, s, n, ps);
    if (pc16 && used <= n)
        *pc16 = wc;
    return used;
}

size_t c16rtomb(char *s, char16_t c16, mbstate_t *ps) {
    if (c16 >= 0xD800 && c16 <= 0xDFFF) {
        errno = EILSEQ;
        return (size_t)-1;
    }
    return wcrtomb(s, c16, ps);
}

size_t mbrtoc32(char32_t *pc32, const char *s, size_t n, mbstate_t *ps) {
    wchar_t wc;
    size_t used = mbrtowc(&wc, s, n, ps);
    if (pc32 && used <= n)
        *pc32 = wc;
    return used;
}

size_t c32rtomb(char *s, char32_t c32, mbstate_t *ps) {
    if (c32 > 0xFFFF || (c32 >= 0xD800 && c32 <= 0xDFFF)) {
        errno = EILSEQ;
        return (size_t)-1;
    }
    return wcrtomb(s, (wchar_t)c32, ps);
}

/* The v forms of scanf on the scanf functions of the runtime, which have
   no v forms: the arguments of scanf are pointers, so 16 pointers from the
   list are passed on, and scanf uses as many as the format has. A format
   with more conversions, or with a length modifier of C99 that the runtime
   does not know, goes to the reader of nt31_scanf.c. */
#define NT31_SCAN_ARGUMENTS 16

#if defined(_M_IX86)
#define NT31_CRT_NAME(name) __asm__("_" name)
#else
#define NT31_CRT_NAME(name) __asm__(name)
#endif
int __cdecl nt31_crt_sscanf(const char *text, const char *format, ...) NT31_CRT_NAME("sscanf");
int __cdecl nt31_crt_fscanf(FILE *file, const char *format, ...) NT31_CRT_NAME("fscanf");
int __nt31_vsscanf(const char *text, const char *format, va_list arguments, int *handled);
int __nt31_vfscanf(FILE *file, const char *format, va_list arguments, int *handled);

static int scan_arguments(const void *format, int wide, va_list arguments, void **pointers) {
    int count = 0, i;
    const unsigned char *narrow = (const unsigned char *)format;
    const wchar_t *wfmt = (const wchar_t *)format;
    for (i = 0;; ++i) {
        unsigned c = wide ? wfmt[i] : narrow[i];
        unsigned next;
        if (c == 0)
            break;
        if (c != '%')
            continue;
        next = wide ? wfmt[i + 1] : narrow[i + 1];
        if (next == '%' || next == '*') {
            ++i;
            continue;
        }
        if (next != 0)
            ++count;
    }
    if (count > NT31_SCAN_ARGUMENTS) {
        errno = EINVAL;
        return -1;
    }
    for (i = 0; i < count; ++i)
        pointers[i] = va_arg(arguments, void *);
    for (; i < NT31_SCAN_ARGUMENTS; ++i)
        pointers[i] = NULL;
    return 0;
}

#define NT31_SCAN_LIST(p)                                                                                    \
    p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7], p[8], p[9], p[10], p[11], p[12], p[13], p[14], p[15]

int vsscanf(const char *text, const char *format, va_list arguments) {
    void *p[NT31_SCAN_ARGUMENTS];
    int handled, result = __nt31_vsscanf(text, format, arguments, &handled);
    if (handled)
        return result;
    if (scan_arguments(format, 0, arguments, p) < 0)
        return EOF;
    return nt31_crt_sscanf(text, format, NT31_SCAN_LIST(p));
}

int vfscanf(FILE *file, const char *format, va_list arguments) {
    void *p[NT31_SCAN_ARGUMENTS];
    int handled, result = __nt31_vfscanf(file, format, arguments, &handled);
    if (handled)
        return result;
    if (scan_arguments(format, 0, arguments, p) < 0)
        return EOF;
    return nt31_crt_fscanf(file, format, NT31_SCAN_LIST(p));
}

int vscanf(const char *format, va_list arguments) { return vfscanf(stdin, format, arguments); }

int vswscanf(const wchar_t *text, const wchar_t *format, va_list arguments) {
    void *p[NT31_SCAN_ARGUMENTS];
    if (scan_arguments(format, 1, arguments, p) < 0)
        return EOF;
    return swscanf(text, format, NT31_SCAN_LIST(p));
}

int vfwscanf(FILE *file, const wchar_t *format, va_list arguments) {
    void *p[NT31_SCAN_ARGUMENTS];
    if (scan_arguments(format, 1, arguments, p) < 0)
        return EOF;
    return fwscanf(file, format, NT31_SCAN_LIST(p));
}

int vwscanf(const wchar_t *format, va_list arguments) { return vfwscanf(stdin, format, arguments); }
