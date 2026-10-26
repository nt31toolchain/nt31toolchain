/* <wchar.h> with the names of C95 and C99 that the runtime of 1993 does
   not have. */
#include_next <wchar.h>

#ifndef NT31_WCHAR_H
#define NT31_WCHAR_H
#include <stdarg.h>
/* WCHAR_MIN and WCHAR_MAX. */
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
int fputws(const wchar_t *text, FILE *file);
/* The runtime has no orientation of streams: the result is always 0. */
int fwide(FILE *file, int mode);
size_t wcsrtombs(char *dst, const wchar_t **src, size_t len, mbstate_t *ps);
/* On the scanf functions of the runtime; at most 16 conversions with
   assignment (more: EOF and EINVAL). */
int vfwscanf(FILE *file, const wchar_t *format, va_list arguments);
int vswscanf(const wchar_t *text, const wchar_t *format, va_list arguments);
int vwscanf(const wchar_t *format, va_list arguments);
/* swprintf and vswprintf of C99 (with the size of the buffer): the result
   is -1 if the text does not fit, and the buffer always has the
   terminating null character. */
int __nt31_vswprintf(wchar_t *buffer, size_t size, const wchar_t *format, va_list arguments);
int __nt31_swprintf(wchar_t *buffer, size_t size, const wchar_t *format, ...);
#ifdef __cplusplus
}

/* The C99 forms beside the forms of the runtime of 1993 (C has only
   those): swprintf and vswprintf with the size, wcstok with the context. */
extern "C++" {
inline int vswprintf(wchar_t *buffer, size_t size, const wchar_t *format, va_list arguments) {
    return __nt31_vswprintf(buffer, size, format, arguments);
}
inline int swprintf(wchar_t *buffer, size_t size, const wchar_t *format, ...) {
    va_list arguments;
    int result;
    va_start(arguments, format);
    result = __nt31_vswprintf(buffer, size, format, arguments);
    va_end(arguments);
    return result;
}
inline wchar_t *wcstok(wchar_t *text, const wchar_t *delimiters, wchar_t **context) {
    return wcstok_s(text, delimiters, context);
}
}
#endif
#endif
