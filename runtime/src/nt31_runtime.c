#include "nt31_runtime.h"
#include <float.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <windows.h>

/* --- C95/C99 additions absent from the 1993 headers --- */

wchar_t *wmemchr(const wchar_t *s, wchar_t c, size_t n) {
    for (; n; --n, ++s)
        if (*s == c)
            return (wchar_t *)s;
    return NULL;
}

wchar_t *wmemcpy(wchar_t *to, const wchar_t *from, size_t count) {
    return (wchar_t *)memcpy(to, from, count * sizeof(wchar_t));
}

wchar_t *wmemmove(wchar_t *to, const wchar_t *from, size_t count) {
    return (wchar_t *)memmove(to, from, count * sizeof(wchar_t));
}

wchar_t *wmemset(wchar_t *to, wchar_t character, size_t count) {
    size_t i;
    for (i = 0; i < count; ++i)
        to[i] = character;
    return to;
}

int wmemcmp(const wchar_t *first, const wchar_t *second, size_t count) {
    for (; count; --count, ++first, ++second)
        if (*first != *second)
            return *first < *second ? -1 : 1;
    return 0;
}

/* Built on the SDK's own _fpclass(), its (pre-C99) floating-point
   classifier, rather than compiler builtins. */
int isnan(double x) { return (_fpclass(x) & (_FPCLASS_SNAN | _FPCLASS_QNAN)) != 0; }
int isinf(double x) { return (_fpclass(x) & (_FPCLASS_NINF | _FPCLASS_PINF)) != 0; }
int isfinite(double x) {
    return (_fpclass(x) & (_FPCLASS_SNAN | _FPCLASS_QNAN | _FPCLASS_NINF | _FPCLASS_PINF)) == 0;
}
int isblank(int c) { return c == ' ' || c == '\t'; }
float atan2f(float y, float x) { return (float)atan2(y, x); }

#if !defined(_M_IX86)
unsigned char _BitScanForward(unsigned long *index, unsigned long mask) {
    if (mask == 0)
        return 0;
    *index = (unsigned long)__builtin_ctzl(mask);
    return 1;
}

unsigned char _BitScanReverse(unsigned long *index, unsigned long mask) {
    if (mask == 0)
        return 0;
    *index = 31 - (unsigned long)__builtin_clzl(mask);
    return 1;
}
#endif

/* ERANGE also for a number that has a double value but no float value. */
static float __nt31_to_float(double value) {
    float result = (float)value;
    if ((isinf(result) && !isinf(value)) || (result == 0 && value != 0))
        errno = ERANGE;
    return result;
}

float strtof(const char *nptr, char **endptr) { return __nt31_to_float(strtod(nptr, endptr)); }
long double strtold(const char *nptr, char **endptr) { return (long double)strtod(nptr, endptr); }
float wcstof(const wchar_t *nptr, wchar_t **endptr) { return __nt31_to_float(wcstod(nptr, endptr)); }
long double wcstold(const wchar_t *nptr, wchar_t **endptr) { return (long double)wcstod(nptr, endptr); }

static int __nt31_digitval(int c, int base) {
    int v;
    if (c >= '0' && c <= '9') v = c - '0';
    else if (c >= 'a' && c <= 'z') v = c - 'a' + 10;
    else if (c >= 'A' && c <= 'Z') v = c - 'A' + 10;
    else return -1;
    return v < base ? v : -1;
}

/* The runtime of 1993 has no conversion of text to 64-bit integers. These
   are strtoull, strtoll and their wide forms as the C standard has them:
   white space, a sign, the prefix of the base, the digits; ERANGE and the
   limit of the type for a number that is too large; the end pointer at the
   start of the text if there is no number. One body for both character
   types. */
#define NT31_PARSE_INTEGER(name, char_type)                                                        \
    static unsigned long long name(const char_type *text, char_type **end, int base, int *negative, \
                                   int *overflow) {                                                 \
        const char_type *s = text, *digits;                                                         \
        unsigned long long value = 0;                                                               \
        int digit;                                                                                  \
        *negative = *overflow = 0;                                                                  \
        while (*s == ' ' || (*s >= '\t' && *s <= '\r'))                                             \
            ++s;                                                                                    \
        if (*s == '+' || *s == '-')                                                                 \
            *negative = *s++ == '-';                                                                \
        if ((base == 0 || base == 16) && s[0] == '0' && (s[1] == 'x' || s[1] == 'X') && s[2] < 128 && \
            __nt31_digitval((int)s[2], 16) >= 0) {                                                  \
            s += 2;                                                                                 \
            base = 16;                                                                              \
        } else if (base == 0) {                                                                     \
            base = s[0] == '0' ? 8 : 10;                                                            \
        }                                                                                           \
        digits = s;                                                                                 \
        if (base >= 2 && base <= 36) {                                                              \
            while (*s > 0 && *s < 128 && (digit = __nt31_digitval((int)*s, base)) >= 0) {           \
                if (value > (0xffffffffffffffffULL - (unsigned)digit) / (unsigned)base)             \
                    *overflow = 1;                                                                  \
                value = value * (unsigned)base + (unsigned)digit;                                   \
                ++s;                                                                                \
            }                                                                                       \
        }                                                                                           \
        if (end)                                                                                    \
            *end = (char_type *)(s == digits ? text : s);                                           \
        return value;                                                                               \
    }
NT31_PARSE_INTEGER(parse_integer, char)
NT31_PARSE_INTEGER(parse_wide_integer, wchar_t)

static unsigned long long unsigned_result(unsigned long long value, int negative, int overflow) {
    if (overflow) {
        errno = ERANGE;
        return 0xffffffffffffffffULL;
    }
    return negative ? 0ULL - value : value;
}

static long long signed_result(unsigned long long value, int negative, int overflow) {
    const unsigned long long limit = negative ? 0x8000000000000000ULL : 0x7fffffffffffffffULL;
    if (overflow || value > limit) {
        errno = ERANGE;
        value = limit;
    }
    return negative ? (long long)(0ULL - value) : (long long)value;
}

unsigned long long strtoull(const char *nptr, char **endptr, int base) {
    int negative, overflow;
    unsigned long long value = parse_integer(nptr, endptr, base, &negative, &overflow);
    return unsigned_result(value, negative, overflow);
}

long long strtoll(const char *nptr, char **endptr, int base) {
    int negative, overflow;
    unsigned long long value = parse_integer(nptr, endptr, base, &negative, &overflow);
    return signed_result(value, negative, overflow);
}

unsigned long long wcstoull(const wchar_t *nptr, wchar_t **endptr, int base) {
    int negative, overflow;
    unsigned long long value = parse_wide_integer(nptr, endptr, base, &negative, &overflow);
    return unsigned_result(value, negative, overflow);
}

long long wcstoll(const wchar_t *nptr, wchar_t **endptr, int base) {
    int negative, overflow;
    unsigned long long value = parse_wide_integer(nptr, endptr, base, &negative, &overflow);
    return signed_result(value, negative, overflow);
}

/* --- MSVC secure-CRT / restartable-conversion additions --- */

/* snprintf/vsnprintf: see nt31_printf.c. */

/* _aligned_malloc/_aligned_free are implemented in nt31_secure.c,
   on top of HeapAlloc rather than this file's malloc(): the SDK's malloc()
   routes through the CRT's own heap, which needs CRT startup
   initialization this toolchain deliberately never runs (see that file). */

/* Not truly restartable (mbstate_t is unused/opaque here); this SDK's
   multibyte support predates the restartable-conversion C95 additions.
   Adequate as a single-byte-locale stub. */
size_t mbrtowc(wchar_t *pwc, const char *s, size_t n, mbstate_t *ps) {
    wchar_t tmp;
    int used;
    (void)ps;
    if (!s)
        return 0;
    if (n == 0)
        return (size_t)-2;
    used = mbtowc(pwc ? pwc : &tmp, s, n);
    if (used < 0)
        return (size_t)-1;
    if (used == 0)
        return 0;
    return (size_t)used;
}

errno_t wcrtomb_s(size_t *retval, char *mbchar, size_t sizeInBytes, wchar_t wc, mbstate_t *ps) {
    int used;
    (void)ps;
    if (!mbchar || sizeInBytes < 1) {
        if (retval) *retval = 0;
        return 1;
    }
    used = wctomb(mbchar, wc);
    if (used < 0) {
        if (retval) *retval = 0;
        return 1;
    }
    if (retval) *retval = (size_t)used;
    return 0;
}

errno_t rand_s(unsigned int *value) {
    static volatile LONG state;
    LARGE_INTEGER counter;
    unsigned int x;
    if (!value)
        return 22; /* EINVAL */
    counter.LowPart = 0;
    counter.HighPart = 0;
    QueryPerformanceCounter(&counter);
    x = (unsigned int)__sync_add_and_fetch(&state, 0x9E3779B9);
    x ^= counter.LowPart ^ ((unsigned int)counter.HighPart << 16) ^ GetTickCount();
    x ^= GetCurrentProcessId() * 0x85EBCA6Bu ^ GetCurrentThreadId() * 0xC2B2AE35u;
    /* MurmurHash3 finalizer: spreads the few changing bits over the word. */
    x ^= x >> 16;
    x *= 0x85EBCA6Bu;
    x ^= x >> 13;
    x *= 0xC2B2AE35u;
    x ^= x >> 16;
    __sync_fetch_and_add(&state, (LONG)x);
    *value = x;
    return 0;
}

/* The compiler can replace calls with its byte-swap code; these are for
   the calls that it keeps. */
unsigned short _byteswap_ushort(unsigned short value) { return (unsigned short)((value << 8) | (value >> 8)); }
unsigned long _byteswap_ulong(unsigned long value) {
    return (value << 24) | ((value & 0xff00) << 8) | ((value >> 8) & 0xff00) | (value >> 24);
}
unsigned long long _byteswap_uint64(unsigned long long value) {
    return ((unsigned long long)_byteswap_ulong((unsigned long)value) << 32) |
           _byteswap_ulong((unsigned long)(value >> 32));
}

/* gmtime() and localtime() of the SDK C runtime use a buffer for each
   thread (libcmt.lib), so the copy is safe. */
errno_t gmtime_s(struct tm *result, const time_t *time) {
    struct tm *value = result && time ? gmtime(time) : NULL;
    if (!value)
        return 22; /* EINVAL */
    *result = *value;
    return 0;
}

/* _mkgmtime of later runtimes: mktime for a time in UTC. The fields can be
   out of their ranges (as for mktime); the result is -1 for a time before
   1970 or after 2038 (time_t of this runtime has 32 bits). */
time_t _mkgmtime(struct tm *time) {
    static const int before_month[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    long long year, month, days, seconds;
    time_t result;
    struct tm *normal;

    month = time->tm_mon % 12;
    year = time->tm_year + 1900LL + time->tm_mon / 12;
    if (month < 0) {
        month += 12;
        --year;
    }
    /* Days from 1970-01-01 to the first day of the year, then of the month. */
    days = 365 * (year - 1970) + (year - 1969) / 4 - (year - 1901) / 100 + (year - 1601) / 400;
    days += before_month[month] + time->tm_mday - 1;
    if (month > 1 && (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)))
        ++days;
    seconds = days * 86400 + time->tm_hour * 3600LL + time->tm_min * 60LL + time->tm_sec;
    if (seconds < 0 || seconds > 0x7FFFFFFF)
        return -1;
    result = (time_t)seconds;
    normal = gmtime(&result);
    if (normal == NULL)
        return -1;
    *time = *normal;
    return result;
}

errno_t localtime_s(struct tm *result, const time_t *time) {
    struct tm *value = result && time ? localtime(time) : NULL;
    if (!value)
        return 22; /* EINVAL */
    *result = *value;
    return 0;
}

errno_t strerror_s(char *buf, size_t size, int errnum) {
    const char *text = strerror(errnum);
    size_t length;
    if (!buf || size == 0)
        return 22; /* EINVAL */
    length = strlen(text);
    if (length >= size)
        length = size - 1;
    memcpy(buf, text, length);
    buf[length] = 0;
    return 0;
}

/* libc++ reads errno through _errno(). The multithread and the DLL C
   runtime (libcmt.lib, crtdll.lib) have that function. The single-thread
   libc.lib has only the variable; then the linker takes the fallback in
   nt31_errno.c. */
#if defined(_M_IX86)
#pragma comment(linker, "/alternatename:__errno=___nt31_errno_fallback")
#else
#pragma comment(linker, "/alternatename:_errno=__nt31_errno_fallback")
#endif

/* errno of the SDK headers (overlay): _errno of the runtime of 1993 sets the
   last error of the system (TlsGetValue in it clears it); the error code of
   GetLastError stays. */
int *__cdecl __nt31_errno(void) {
    DWORD error = GetLastError();
    int *result = _errno();
    SetLastError(error);
    return result;
}

/* --- Win32 APIs absent from this SDK, needed by libc++'s <chrono> --- */

/* Howard Hinnant's days-from-civil-date algorithm (proleptic Gregorian,
   days relative to 1970-01-01); used instead of any SDK date function
   since this SDK has none that convert a calendar date to a day count. */
static long long __nt31_days_from_civil(long long y, int m, int d) {
    y -= (m <= 2);
    long long era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned doy = (153 * (unsigned)(m + (m > 2 ? -3 : 9)) + 2) / 5 + (unsigned)d - 1;
    unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (long long)doe - 719468;
}

/* GetSystemTimeAsFileTime is newer than the SDK. */
NT31_CRT_WEAK VOID WINAPI GetSystemTimeAsFileTime(LPFILETIME lpFileTime) {
    SYSTEMTIME st;
    long long days, ticks;
    unsigned long long ticks100ns;

    GetSystemTime(&st);
    days = __nt31_days_from_civil(st.wYear, st.wMonth, st.wDay) + 134774; /* 1970 -> 1601 */
    ticks = days * 86400LL + st.wHour * 3600LL + st.wMinute * 60LL + st.wSecond;
    ticks100ns = (unsigned long long)ticks * 10000000ULL + (unsigned long long)st.wMilliseconds * 10000ULL;

    lpFileTime->dwLowDateTime = (DWORD)ticks100ns;
    lpFileTime->dwHighDateTime = (DWORD)(ticks100ns >> 32);
}

/* The start-up object of the C runtime refers to main, also in a program
   whose entry point is another function (with the static runtime the
   start-up code for main is in each program). This fallback is used if the
   program has no main; it is called only for a program with wmain:
   nt31_wmain.c sets the hook to the function that calls wmain. nt31_sdk.h
   has the same directive for the programs of the static runtime. */
#if defined(_M_IX86)
#pragma comment(linker, "/alternatename:_main=___nt31_main_fallback")
#else
#pragma comment(linker, "/alternatename:main=__nt31_main_fallback")
#endif
#ifdef _M_PPC
#pragma comment(linker, "/alternatename:..main=..__nt31_main_fallback")
#endif
int (*__nt31_main_hook)(void);
int __nt31_main_fallback(void) { return __nt31_main_hook != NULL ? __nt31_main_hook() : 0; }

long long llabs(long long value) { return value < 0 ? -value : value; }

int timespec_get(struct timespec *time, int base) {
    FILETIME now;
    unsigned long long units;
    if (base != TIME_UTC)
        return 0;
    GetSystemTimeAsFileTime(&now);
    /* From 1601-01-01 to 1970-01-01 in units of 100 ns. */
    units = (((unsigned long long)now.dwHighDateTime << 32) | now.dwLowDateTime) - 116444736000000000ULL;
    time->tv_sec = (long)(units / 10000000);
    time->tv_nsec = (long)(units % 10000000) * 100;
    return base;
}

lldiv_t lldiv(long long numerator, long long denominator) {
    lldiv_t result;
    result.quot = numerator / denominator;
    result.rem = numerator % denominator;
    return result;
}

long long atoll(const char *text) { return strtoll(text, NULL, 10); }

/* The payload goes into the low bits of the fraction; the high bits keep
   the quiet NaN of the target (MIPS has the encoding before IEEE
   754-2008). */
double nan(const char *payload) {
    union { double value; unsigned long long bits; } number;
    number.value = __builtin_nan("");
    if (payload != NULL && *payload != 0)
        number.bits |= strtoull(payload, NULL, 0) & 0x0003FFFFFFFFFFFFULL;
    return number.value;
}

float nanf(const char *payload) {
    union { float value; unsigned long bits; } number;
    number.value = __builtin_nanf("");
    if (payload != NULL && *payload != 0)
        number.bits |= (unsigned long)(strtoull(payload, NULL, 0) & 0x001FFFFFUL);
    return number.value;
}

long double nanl(const char *payload) { return nan(payload); }

void _Exit(int status) { _exit(status); }

/* at_quick_exit: at least 32 functions, as the C standard requires. */
static void (*quick_exit_functions[32])(void);
static volatile LONG quick_exit_count;

int at_quick_exit(void (*function)(void)) {
    LONG index = InterlockedIncrement((LONG *)&quick_exit_count) - 1;
    if (index >= 32) {
        InterlockedDecrement((LONG *)&quick_exit_count);
        return 1;
    }
    quick_exit_functions[index] = function;
    return 0;
}

void quick_exit(int status) {
    LONG index;
    for (index = quick_exit_count - 1; index >= 0; --index)
        quick_exit_functions[index]();
    _exit(status);
}
