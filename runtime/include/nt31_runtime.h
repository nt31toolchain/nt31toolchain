#ifndef NT31_RUNTIME_H
#define NT31_RUNTIME_H
/* The C95 and C99 parts that the runtime of 1993 does not have, and the
   helpers that clang calls. nt31_sdk.h includes it in each C and C++
   translation unit. The test file of CMake's check_function_exists
   declares the function itself, as for Visual C++: no declarations there. */
#if !defined(__ASSEMBLER__) && !defined(RC_INVOKED) && !defined(CHECK_FUNCTION_EXISTS)

#include <stdarg.h>
#include <stddef.h>

#ifndef _MBSTATE_T_DEFINED
#define _MBSTATE_T_DEFINED
typedef struct { unsigned char __opaque[8]; } mbstate_t;
#endif

#ifndef _TIMESPEC_DEFINED
#define _TIMESPEC_DEFINED
struct timespec {
    long tv_sec;
    long tv_nsec;
};
#endif
/* C11 timespec_get: the time of the system, in steps of 100 ns. */
#ifndef TIME_UTC
#define TIME_UTC 1
#endif
int timespec_get(struct timespec *time, int base);

/* On i386 the SDK's <stddef.h> is used (-I) and has no max_align_t. On
   MIPS clang's own <stddef.h> is used (-idirafter) and already has it. */
#if defined(__cplusplus) && !defined(__CLANG_MAX_ALIGN_T_DEFINED)
typedef long double max_align_t;
#endif

typedef int errno_t;

/* The C runtime headers of Microsoft declare these types in <stddef.h>
   and others; sources for that compiler use them without <stdint.h>. */
#ifndef _UINTPTR_T_DEFINED
#define _UINTPTR_T_DEFINED
typedef __UINTPTR_TYPE__ uintptr_t;
#endif
#ifndef _INTPTR_T_DEFINED
#define _INTPTR_T_DEFINED
typedef __INTPTR_TYPE__ intptr_t;
#endif

/* The SDK has no _WIN32_WINNT; libc++ would take an undefined one as a
   later version. */
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0310
#endif
#ifndef _WIN32_WINNT_WIN8
#define _WIN32_WINNT_WIN8 0x0602
#endif
#ifndef _WIN32_WINNT_WIN10
#define _WIN32_WINNT_WIN10 0x0A00
#endif

/* chrono.cpp uses WINAPI_FAMILY_PARTITION outside of its version test. */
#ifndef WINAPI_PARTITION_DESKTOP
#define WINAPI_PARTITION_DESKTOP 1
#endif
#ifndef WINAPI_FAMILY_PARTITION
#define WINAPI_FAMILY_PARTITION(x) (x)
#endif

/* The C runtime of Visual C++ gives this annotation of the code analysis
   with each of its headers (sal.h); it has no effect. */
#ifndef __analysis_assume
#define __analysis_assume(expression)
#endif

#define FP_NAN       0
#define FP_INFINITE  1
#define FP_ZERO      2
#define FP_SUBNORMAL 3
#define FP_NORMAL    4

#define NAN         (__builtin_nanf(""))
#define INFINITY    (__builtin_inff())
#define va_copy(dst, src) __builtin_va_copy(dst, src)

#ifdef __cplusplus
extern "C" {
#endif

/* C95/C99 additions absent from the 1993 <wchar.h>/<math.h>/<ctype.h>. */
wchar_t *wmemchr(const wchar_t *s, wchar_t c, size_t n);
wchar_t *wmemcpy(wchar_t *to, const wchar_t *from, size_t count);
wchar_t *wmemmove(wchar_t *to, const wchar_t *from, size_t count);
wchar_t *wmemset(wchar_t *to, wchar_t character, size_t count);
int wmemcmp(const wchar_t *first, const wchar_t *second, size_t count);
#ifndef __cplusplus
/* C++ has these functions as templates in <math.h>. */
int isnan(double x);
int isinf(double x);
int isfinite(double x);
#endif
int isblank(int c);
float atan2f(float y, float x);
long double atan2l(long double y, long double x);
/* atan2 and hypot of OpenLibm, with the special values of C99 (zeros,
   infinities); those of the runtime of 1993 give a NaN for them. The
   symbol of the runtime stays for programs without this header. */
#if defined(_M_IX86)
double __cdecl atan2(double y, double x) __asm__("___nt31_atan2");
double __cdecl hypot(double x, double y) __asm__("___nt31_hypot");
#else
double __cdecl atan2(double y, double x) __asm__("__nt31_atan2");
double __cdecl hypot(double x, double y) __asm__("__nt31_hypot");
#endif
/* pow of crtdll.dll on MIPS gives 0 for a result in the subnormal range;
   nt31_math.c corrects it. */
#if defined(_DLL) && !defined(_M_IX86)
double __cdecl pow(double x, double y) __asm__("__nt31_pow");
#endif
/* Intrinsics of <intrin.h>, which later SDK versions declare in <winnt.h>;
   for x86 clang has them, for the other processors the runtime. */
unsigned char _BitScanForward(unsigned long *index, unsigned long mask);
unsigned char _BitScanReverse(unsigned long *index, unsigned long mask);

/* The SDK has no 64-bit integers and no wide float parsing. */
long long strtoll(const char *nptr, char **endptr, int base);
unsigned long long strtoull(const char *nptr, char **endptr, int base);
long long wcstoll(const wchar_t *nptr, wchar_t **endptr, int base);
unsigned long long wcstoull(const wchar_t *nptr, wchar_t **endptr, int base);
/* strtod, atof and wcstod of C99 (nt31_strtod.c): those of the runtime of
   1993 have no "inf", "nan" and hexadecimal numbers and do not round
   correctly. */
double __nt31_strtod(const char *nptr, char **endptr);
double __nt31_atof(const char *nptr);
double __nt31_wcstod(const wchar_t *nptr, wchar_t **endptr);
#define strtod __nt31_strtod
#define atof __nt31_atof
#define wcstod __nt31_wcstod
float strtof(const char *nptr, char **endptr);
long double strtold(const char *nptr, char **endptr);
float wcstof(const wchar_t *nptr, wchar_t **endptr);
long double wcstold(const wchar_t *nptr, wchar_t **endptr);

/* MSVC secure-CRT / restartable-conversion additions, likewise absent. */
int snprintf(char *buf, size_t n, const char *fmt, ...);
int vsnprintf(char *buf, size_t n, const char *fmt, va_list ap);
/* The printf functions of the runtime of 1993 do not know the length
   modifiers for 64-bit integers ("ll", "I64") and the other ones of C99.
   These names go to the formatter of the run-time library (nt31_printf.c). */
struct _iobuf;
/* On the scanf functions of the runtime, and on nt31_scanf.c for the
   formats of C99 that these do not read. <stdio.h> declares FILE later. */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wbuiltin-requires-header"
int vsscanf(const char *text, const char *format, va_list arguments);
int vscanf(const char *format, va_list arguments);
int vfscanf(struct _iobuf *file, const char *format, va_list arguments);
#pragma clang diagnostic pop
int __nt31_sprintf(char *buf, const char *fmt, ...);
int __nt31_vsprintf(char *buf, const char *fmt, va_list ap);
int __nt31_printf(const char *fmt, ...);
int __nt31_vprintf(const char *fmt, va_list ap);
int __nt31_fprintf(struct _iobuf *file, const char *fmt, ...);
int __nt31_vfprintf(struct _iobuf *file, const char *fmt, va_list ap);
#define sprintf __nt31_sprintf
#define vsprintf __nt31_vsprintf
#define printf __nt31_printf
#define vprintf __nt31_vprintf
#define fprintf __nt31_fprintf
#define vfprintf __nt31_vfprintf
/* The names of the Microsoft runtime with their own rules: no zero at the
   end if the buffer is full, -1 if the text is longer than the buffer. */
int __nt31_msvc_snprintf(char *buf, size_t n, const char *fmt, ...);
int __nt31_msvc_vsnprintf(char *buf, size_t n, const char *fmt, va_list ap);
#define _snprintf __nt31_msvc_snprintf
#define _vsnprintf __nt31_msvc_vsnprintf
size_t mbrtowc(wchar_t *pwc, const char *s, size_t n, mbstate_t *ps);
errno_t wcrtomb_s(size_t *retval, char *mbchar, size_t sizeInBytes, wchar_t wc, mbstate_t *ps);
errno_t strerror_s(char *buf, size_t size, int errnum);
/* Source of std::random_device. Windows NT 3.x has no entropy service: the
   values come from the performance counter, the tick count and the process
   and thread identifiers. They are NOT suitable for cryptography. */
errno_t rand_s(unsigned int *value);

/* Wide-character file names: the SDK C runtime has only the narrow
   functions. The name is converted to the ANSI code page. */
struct _iobuf;
struct _iobuf *_wfopen(const wchar_t *name, const wchar_t *mode);
struct _iobuf *_wfsopen(const wchar_t *name, const wchar_t *mode, int share);
/* fopen with the mode "x" of C11 (the file must not exist); the function
   of the runtime of 1993 does not know it. */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wbuiltin-requires-header"
#if defined(_M_IX86)
struct _iobuf *__cdecl fopen(const char *name, const char *mode) __asm__("___nt31_fopen");
#else
struct _iobuf *__cdecl fopen(const char *name, const char *mode) __asm__("__nt31_fopen");
#endif
#pragma clang diagnostic pop
/* malloc, calloc and realloc of the runtime of 1993 give a small block for
   a size near 4 GB (the size is rounded up without an overflow check), and
   calloc does not check the product of its arguments; nt31_secure.c checks
   the size first. */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wbuiltin-requires-header"
#if defined(_M_IX86)
#define NT31_RUNTIME_NAME(name) __asm__("___nt31_" name)
#else
#define NT31_RUNTIME_NAME(name) __asm__("__nt31_" name)
#endif
void *__cdecl malloc(size_t size) __attribute__((malloc, alloc_size(1))) NT31_RUNTIME_NAME("malloc");
void *__cdecl calloc(size_t count, size_t size) __attribute__((malloc, alloc_size(1, 2))) NT31_RUNTIME_NAME("calloc");
void *__cdecl realloc(void *block, size_t size) __attribute__((alloc_size(2))) NT31_RUNTIME_NAME("realloc");
void __cdecl free(void *block);
/* _putenv of the runtime of 1993 keeps the string of the caller in the
   environment; nt31_wide.c puts a copy there, as later runtimes do. */
int __cdecl _putenv(const char *assignment) NT31_RUNTIME_NAME("putenv");
/* scanf of the runtime of 1993 has no length modifiers for 8-bit and
   64-bit numbers (hh, ll, j, z, t); nt31_scanf.c reads such formats. */
int __cdecl sscanf(const char *text, const char *format, ...) NT31_RUNTIME_NAME("sscanf");
int __cdecl fscanf(struct _iobuf *file, const char *format, ...) NT31_RUNTIME_NAME("fscanf");
int __cdecl scanf(const char *format, ...) NT31_RUNTIME_NAME("scanf");
/* signal of the runtime of 1993 reads past the table of exception actions
   of a thread; nt31_signal.c makes the table one entry longer. */
void(__cdecl *__cdecl signal(int sig, void(__cdecl *handler)(int)))(int) NT31_RUNTIME_NAME("signal");
#undef NT31_RUNTIME_NAME
#pragma clang diagnostic pop
/* As in <ctype.h> of later runtimes: the letters of ASCII, without the
   locale. */
static __inline int __ascii_iswalpha(int c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }
int _wopen(const wchar_t *name, int flags, ...);
errno_t _sopen_s(int *fd, const char *name, int flags, int share, int mode);
errno_t _wsopen_s(int *fd, const wchar_t *name, int flags, int share, int mode);
/* A path without the prefix \\?\ (nt31_plain_paths.c). */
const wchar_t *__nt31_plain_path(const wchar_t *path, wchar_t *buffer);
errno_t _set_fmode(int mode);
errno_t _get_fmode(int *mode);
/* The path of the program, as the variable _wpgmptr of later runtimes. */
errno_t _get_wpgmptr(wchar_t **program);
#ifndef _OFF_T_DEFINED
#define _OFF_T_DEFINED
typedef long _off_t;
/* As in later runtimes: no POSIX name if the program asks for that (a
   program with its own POSIX layer does). */
#if !defined(_CRT_DECLARE_NONSTDC_NAMES) || _CRT_DECLARE_NONSTDC_NAMES
typedef long off_t;
#endif
#endif

/* Later C runtime additions that programs for Windows use. */
long long llabs(long long value);
/* The headers of 1993 have no noreturn for these: this first declaration
   gives it to their declarations. */
__declspec(noreturn) void __cdecl abort(void);
__declspec(noreturn) void __cdecl exit(int status);
__declspec(noreturn) void __cdecl _exit(int status);
/* C99 and C11 <stdlib.h>. The types of div and ldiv are those of the SDK
   (_DIV_T_DEFINED), here for the overloads of div for C++ below. */
#ifndef _DIV_T_DEFINED
typedef struct _div_t {
    int quot;
    int rem;
} div_t;
typedef struct _ldiv_t {
    long quot;
    long rem;
} ldiv_t;
#define _DIV_T_DEFINED
#endif
typedef struct {
    long long quot;
    long long rem;
} lldiv_t;
ldiv_t __cdecl ldiv(long numerator, long denominator);
lldiv_t lldiv(long long numerator, long long denominator);
long long atoll(const char *text);
__declspec(noreturn) void _Exit(int status);
int at_quick_exit(void (*function)(void));
__declspec(noreturn) void quick_exit(int status);
unsigned short _byteswap_ushort(unsigned short value);
unsigned long _byteswap_ulong(unsigned long value);
unsigned long long _byteswap_uint64(unsigned long long value);
struct tm;
#ifndef _TIME_T_DEFINED
typedef long time_t;
#define _TIME_T_DEFINED
#endif
/* The 64-bit time type of later C runtimes. The functions of the runtime
   of 1993 have the 32-bit type time_t. */
typedef long long __time64_t;
typedef long __time32_t;
#define _time32 time
#define _gmtime32 gmtime
#define _localtime32 localtime
#define _mktime32 mktime
#define _ctime32 ctime
#define _difftime32 difftime
/* strftime with the conversions of C99 (nt31_strftime.c). */
size_t __nt31_strftime(char *buffer, size_t size, const char *format, const struct tm *time);
#define strftime __nt31_strftime
errno_t gmtime_s(struct tm *result, const time_t *time);
errno_t localtime_s(struct tm *result, const time_t *time);
/* mktime for a time in UTC (later runtimes). An own symbol: the static C
   runtime of Visual C++ 4.0 for MIPS has the function too. */
#if defined(_M_IX86)
time_t _mkgmtime(struct tm *time) __asm__("___nt31_mkgmtime");
#else
time_t _mkgmtime(struct tm *time) __asm__("__nt31_mkgmtime");
#endif
#define _mkgmtime32 _mkgmtime

/* The bounds-checked string functions of later runtimes; see
   nt31_secure.c. */
#ifndef _TRUNCATE
#define _TRUNCATE ((size_t)-1)
#endif
#ifndef _countof
#define _countof(array) (sizeof(array) / sizeof((array)[0]))
#endif
size_t strnlen(const char *text, size_t limit);
size_t wcsnlen(const wchar_t *text, size_t limit);
#define wcsnlen_s(text, limit) ((text) != NULL ? wcsnlen((text), (limit)) : 0)
int strcpy_s(char *to, size_t size, const char *from);
int strncpy_s(char *to, size_t size, const char *from, size_t count);
int strcat_s(char *to, size_t size, const char *from);
int strncat_s(char *to, size_t size, const char *from, size_t count);
int wcscpy_s(wchar_t *to, size_t size, const wchar_t *from);
int wcsncpy_s(wchar_t *to, size_t size, const wchar_t *from, size_t count);
int wcscat_s(wchar_t *to, size_t size, const wchar_t *from);
int wcsncat_s(wchar_t *to, size_t size, const wchar_t *from, size_t count);
wchar_t *wcstok_s(wchar_t *text, const wchar_t *delimiters, wchar_t **context);
int memcpy_s(void *to, size_t size, const void *from, size_t count);
int memmove_s(void *to, size_t size, const void *from, size_t count);
int _vsnprintf_s(char *buffer, size_t size, size_t count, const char *format, __builtin_va_list arguments);
int vsnprintf_s(char *buffer, size_t size, size_t count, const char *format, __builtin_va_list arguments);
int _snprintf_s(char *buffer, size_t size, size_t count, const char *format, ...);
int vsprintf_s(char *buffer, size_t size, const char *format, __builtin_va_list arguments);
int sprintf_s(char *buffer, size_t size, const char *format, ...);
int wcstombs_s(size_t *converted, char *to, size_t size, const wchar_t *from, size_t count);
int mbstowcs_s(size_t *converted, wchar_t *to, size_t size, const char *from, size_t count);
int _dupenv_s(char **value, size_t *size, const char *name);
int getenv_s(size_t *required, char *buffer, size_t size, const char *name);
int _vscprintf(const char *format, __builtin_va_list arguments);
int _vscwprintf(const wchar_t *format, __builtin_va_list arguments);
__int64 _strtoi64(const char *text, char **end, int base);
__int64 _atoi64(const char *text);
unsigned __int64 _strtoui64(const char *text, char **end, int base);
int _controlfp_s(unsigned int *current, unsigned int value, unsigned int mask);
/* The control words of the x87 unit and of SSE of later runtimes: the x87
   word of _control87 (<float.h>) on i386; MIPS has neither, and the
   programs use no SSE. */
unsigned int __cdecl _control87(unsigned int value, unsigned int mask);
static __inline int __control87_2(unsigned int value, unsigned int mask, unsigned int *x87, unsigned int *sse) {
#ifdef _M_IX86
    unsigned int word = _control87(value, mask);
#else
    unsigned int word = 0;
    (void)value, (void)mask;
#endif
    if (x87)
        *x87 = word;
    if (sse)
        *sse = 0;
    return 1;
}
int fopen_s(struct _iobuf **file, const char *name, const char *mode);
int tmpfile_s(struct _iobuf **file);
errno_t _mktemp_s(char *name_template, size_t size);
/* Also for sizes above 2 GB. */
errno_t _chsize_s(int fd, long long size);
void qsort_s(void *base, size_t count, size_t size,
             int (__cdecl *compare)(void *, const void *, const void *), void *context);
void *bsearch_s(const void *key, const void *base, size_t count, size_t size,
                int (__cdecl *compare)(void *, const void *, const void *), void *context);
void _wperror(const wchar_t *text);
/* Without the buffer sizes of the "%s" and "%c" conversions, which this
   name adds in later runtimes: for formats without these conversions. */
#define sscanf_s sscanf
__int64 _wcstoi64(const wchar_t *text, wchar_t **end, int base);
unsigned __int64 _wcstoui64(const wchar_t *text, wchar_t **end, int base);
/* abort of this runtime shows no message box and writes no dump: there is
   no behavior to set. */
#define _WRITE_ABORT_MSG 0x1
#define _CALL_REPORTFAULT 0x2
#define _set_abort_behavior(flags, mask) 0u
/* Where the C runtime of 1993 writes the message of a failed assertion: it
   has one place only, so the mode does not change; the result is the mode
   of that runtime (_OUT_TO_DEFAULT). */
#define _OUT_TO_DEFAULT 0
#define _OUT_TO_STDERR 1
#define _OUT_TO_MSGBOX 2
#define _REPORT_ERRMODE 3
#define _set_error_mode(mode) ((void)(mode), _OUT_TO_DEFAULT)
/* The runtime of 1993 has no parameter checks and thus no handler for
   them. */
typedef void (*_invalid_parameter_handler)(const wchar_t *, const wchar_t *, const wchar_t *, unsigned int,
                                           uintptr_t);
#define _set_invalid_parameter_handler(handler) ((void)(handler), (_invalid_parameter_handler)0)
#define _set_thread_local_invalid_parameter_handler(handler) ((void)(handler), (_invalid_parameter_handler)0)
/* After a stack overflow that the program caught: makes the guard page
   of the stack again (nt31_win32_compat.c). 0 if that is not possible. */
int _resetstkoflw(void);
/* The locale names of Windows Vista (nt31_locale_names.c): the identifier
   (LCID) of a name, 0 if it is not known; the name of an identifier and its
   length with the zero, 0 if it is not known. */
unsigned long __nt31_lcid_of_locale_name(const wchar_t *name);
int __nt31_locale_name_of_lcid(unsigned long lcid, const wchar_t **name);
/* <limits.h> of later runtimes. */
#ifndef _I64_MAX
#define _I64_MIN (-9223372036854775807LL - 1)
#define _I64_MAX 9223372036854775807LL
#define _UI64_MAX 0xffffffffffffffffULL
#endif
int _strnicoll(const char *first, const char *second, size_t count);
errno_t _get_tzname(size_t *length, char *buffer, size_t size, int index);
errno_t _get_timezone(long *seconds);
errno_t _get_daylight(int *hours);
errno_t _get_dstbias(long *seconds);

/* The arguments of the program as wide characters; see nt31_wargv.c. */
wchar_t **__nt31_wargv(int *count);
#define __wargv (__nt31_wargv((int *)0))
#ifndef __targv
#ifdef _UNICODE
#define __targv __wargv
#else
#define __targv __argv
#endif
#endif

/* The entry point names of <tchar.h> in later SDK versions. */
#ifndef _tmain
#ifdef _UNICODE
#define _tmain wmain
#define _tWinMain wWinMain
#else
#define _tmain main
#define _tWinMain WinMain
#endif
#endif

/* The bounds-checked copy functions of <tchar.h> in later SDK versions. */
#ifndef _tcscpy_s
#ifdef _UNICODE
#define _tcscpy_s wcscpy_s
#define _tcscat_s wcscat_s
#else
#define _tcscpy_s strcpy_s
#define _tcscat_s strcat_s
#endif
#endif

/* Wide-character functions of later runtimes; see nt31_wide.c. */
struct _stat;
struct _wfinddata_t {
    unsigned attrib;
    long time_create;
    long time_access;
    long time_write;
    unsigned long size;
    wchar_t name[260];
};
int _wstat(const wchar_t *path, struct _stat *status);
wchar_t *_wgetcwd(wchar_t *buffer, int size);
int _wchdir(const wchar_t *path);
int _wmkdir(const wchar_t *path);
int _wrmdir(const wchar_t *path);
int _wunlink(const wchar_t *path);
int _wremove(const wchar_t *path);
int _wrename(const wchar_t *from, const wchar_t *to);
int _wsystem(const wchar_t *command);
int _wchmod(const wchar_t *path, int mode);
int _waccess(const wchar_t *path, int mode);
wchar_t *_wfullpath(wchar_t *buffer, const wchar_t *path, size_t size);
wchar_t *_wgetdcwd(int drive, wchar_t *buffer, int size);
void _wsplitpath(const wchar_t *path, wchar_t *drive, wchar_t *directory, wchar_t *name, wchar_t *extension);
int _wsplitpath_s(const wchar_t *path, wchar_t *drive, size_t drive_size, wchar_t *directory,
                  size_t directory_size, wchar_t *name, size_t name_size, wchar_t *extension,
                  size_t extension_size);
int _wfopen_s(struct _iobuf **file, const wchar_t *name, const wchar_t *mode);
/* printf with positional arguments ("%2$s %1$d"), as later runtimes have it
   (nt31_positional.c). */
int _vsprintf_p(char *buffer, size_t size, const char *format, va_list arguments);
int _sprintf_p(char *buffer, size_t size, const char *format, ...);
struct _iobuf *_wfreopen(const wchar_t *name, const wchar_t *mode, struct _iobuf *stream);
int _wfreopen_s(struct _iobuf **file, const wchar_t *name, const wchar_t *mode, struct _iobuf *stream);
wchar_t *_wgetenv(const wchar_t *name);
/* The wide environment table of later C runtimes, made from the environment
   block of the process at each use. A declaration "extern wchar_t
   **_wenviron;" in a source fits this macro. */
wchar_t ***__nt31_wenviron(void);
#define _wenviron (*__nt31_wenviron())
int _wputenv(const wchar_t *assignment);
int _wputenv_s(const wchar_t *name, const wchar_t *value);
int _wdupenv_s(wchar_t **value, size_t *size, const wchar_t *name);
int _putenv_s(const char *name, const char *value);
int _umask_s(int mode, int *old);
int _wcslwr_s(wchar_t *text, size_t size);
int _wcsupr_s(wchar_t *text, size_t size);
int _vsnwprintf_s(wchar_t *buffer, size_t size, size_t count, const wchar_t *format, __builtin_va_list arguments);
int _snwprintf_s(wchar_t *buffer, size_t size, size_t count, const wchar_t *format, ...);
int swprintf_s(wchar_t *buffer, size_t size, const wchar_t *format, ...);
int wprintf_s(const wchar_t *format, ...);
int printf_s(const char *format, ...);
int fprintf_s(struct _iobuf *file, const char *format, ...);
wchar_t *fgetws(wchar_t *buffer, int size, struct _iobuf *file);
int ctime_s(char *buffer, size_t size, const time_t *time);
int _cputws(const wchar_t *text);
unsigned short _getwch(void);
unsigned short _getwche(void);
unsigned short _putwch(wchar_t character);
unsigned short _ungetwch(unsigned short character);
__INTPTR_TYPE__ _wspawnv(int mode, const wchar_t *path, const wchar_t *const *argv);
__INTPTR_TYPE__ _wspawnve(int mode, const wchar_t *path, const wchar_t *const *argv, const wchar_t *const *env);
__INTPTR_TYPE__ _wexecv(const wchar_t *path, const wchar_t *const *argv);
__INTPTR_TYPE__ _wexecve(const wchar_t *path, const wchar_t *const *argv, const wchar_t *const *env);
/* The heap of the runtime of 1993 gives no memory back: nothing to do. */
int _heapmin(void);
/* The largest environment of later runtimes. */
#define _MAX_ENV 32767
int _wtoi(const wchar_t *text);
__INTPTR_TYPE__ _wfindfirst(const wchar_t *pattern, struct _wfinddata_t *data);
int _wfindnext(__INTPTR_TYPE__ handle, struct _wfinddata_t *data);

/* 64-bit file positions; see nt31_file64.c and sys/stat.h. */
struct _iobuf;
__int64 _lseeki64(int fd, __int64 offset, int origin);
__int64 _telli64(int fd);
int _fseeki64(struct _iobuf *stream, __int64 offset, int origin);
__int64 _ftelli64(struct _iobuf *stream);

void *_aligned_malloc(size_t size, size_t alignment);
void  _aligned_free(void *ptr);
void *_aligned_realloc(void *ptr, size_t size, size_t alignment);
int  *_errno(void);

/* Runs the C++ initializers in a program without the start-up code of the
   C runtime (docs/using-details.md). */
void __nt31_run_global_constructors(void);

/* i386: the 64-bit helpers that clang calls (_alldiv, ...) are stdcall
   without the "@N" suffix. */
#if defined(_M_IX86)
unsigned long long __stdcall _aulldiv(unsigned long long a, unsigned long long b) __asm__("__aulldiv");
unsigned long long __stdcall _aullrem(unsigned long long a, unsigned long long b) __asm__("__aullrem");
long long __stdcall _alldiv(long long a, long long b) __asm__("__alldiv");
long long __stdcall _allrem(long long a, long long b) __asm__("__allrem");
long long __stdcall _allmul(long long a, long long b) __asm__("__allmul");
#endif

#ifdef __cplusplus
}
/* libc++ expects these overloads from the C runtime of Microsoft. The
   runtime of 1993 has none. */
inline long abs(long value) { return __builtin_labs(value); }
inline long long abs(long long value) { return __builtin_llabs(value); }
inline ldiv_t div(long numerator, long denominator) { return ldiv(numerator, denominator); }
inline lldiv_t div(long long numerator, long long denominator) { return lldiv(numerator, denominator); }
/* As in later C runtimes: the bounds-checked copy functions take an array
   without its size. */
template <size_t size> inline int strcpy_s(char (&to)[size], const char *from) { return strcpy_s(to, size, from); }
template <size_t size> inline int strcat_s(char (&to)[size], const char *from) { return strcat_s(to, size, from); }
template <size_t size> inline int wcscpy_s(wchar_t (&to)[size], const wchar_t *from) {
    return wcscpy_s(to, size, from);
}
template <size_t size> inline int wcscat_s(wchar_t (&to)[size], const wchar_t *from) {
    return wcscat_s(to, size, from);
}
#endif

#include "nt31_locale.h"
#ifdef __cplusplus
/* As with the C++ library of Visual C++: the debug report names. */
#include <crtdbg.h>
#endif

#endif /* !__ASSEMBLER__ && !RC_INVOKED && !CHECK_FUNCTION_EXISTS */

#endif
