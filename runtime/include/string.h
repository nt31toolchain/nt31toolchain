/* <string.h> with the C++ forms of the search functions: a const string
   gives a const result. libc++ expects them from the C runtime of
   Microsoft, but the runtime of 1993 does not have them. The clang
   attribute enable_if lets them stand beside the C declarations. */
#include_next <string.h>

#if defined(__cplusplus) && !defined(NT31_STRING_H_CXX)
#define NT31_STRING_H_CXX
#define NT31_PREFERRED_OVERLOAD __attribute__((__enable_if__(true, "")))
extern "C++" {
inline NT31_PREFERRED_OVERLOAD const char *strchr(const char *s, int c) { return __builtin_strchr(s, c); }
inline NT31_PREFERRED_OVERLOAD char *strchr(char *s, int c) { return __builtin_strchr(s, c); }
inline NT31_PREFERRED_OVERLOAD const char *strpbrk(const char *s, const char *set) { return __builtin_strpbrk(s, set); }
inline NT31_PREFERRED_OVERLOAD char *strpbrk(char *s, const char *set) { return __builtin_strpbrk(s, set); }
inline NT31_PREFERRED_OVERLOAD const char *strrchr(const char *s, int c) { return __builtin_strrchr(s, c); }
inline NT31_PREFERRED_OVERLOAD char *strrchr(char *s, int c) { return __builtin_strrchr(s, c); }
inline NT31_PREFERRED_OVERLOAD const char *strstr(const char *s, const char *part) { return __builtin_strstr(s, part); }
inline NT31_PREFERRED_OVERLOAD char *strstr(char *s, const char *part) { return __builtin_strstr(s, part); }
inline NT31_PREFERRED_OVERLOAD const void *memchr(const void *s, int c, size_t n) { return __builtin_memchr(s, c, n); }
inline NT31_PREFERRED_OVERLOAD void *memchr(void *s, int c, size_t n) { return __builtin_memchr(s, c, n); }
}
#undef NT31_PREFERRED_OVERLOAD
#endif
