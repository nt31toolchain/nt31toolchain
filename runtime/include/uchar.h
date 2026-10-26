/* <uchar.h> of C11. wchar_t has 16 bits (UTF-16 code units); the code
   pages of the system have no characters outside the Basic Multilingual
   Plane, so a surrogate or a character above U+FFFF gives EILSEQ. */
#ifndef NT31_UCHAR_H
#define NT31_UCHAR_H
#include <stddef.h>
#include <wchar.h>

#ifdef __cplusplus
extern "C" {
#else
typedef unsigned short char16_t;
typedef unsigned int char32_t;
#endif
size_t mbrtoc16(char16_t *pc16, const char *s, size_t n, mbstate_t *ps);
size_t c16rtomb(char *s, char16_t c16, mbstate_t *ps);
size_t mbrtoc32(char32_t *pc32, const char *s, size_t n, mbstate_t *ps);
size_t c32rtomb(char *s, char32_t c32, mbstate_t *ps);
#ifdef __cplusplus
}
#endif
#endif
