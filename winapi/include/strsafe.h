#ifndef NT31_WINAPI_STRSAFE_H
#define NT31_WINAPI_STRSAFE_H
/* Header of later SDK versions: string functions that get the size of the
   target and always end the text with a zero. The functions with "Cch"
   count characters, those with "Cb" count bytes. */
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>

#define STRSAFE_MAX_CCH 2147483647
#define STRSAFE_E_INSUFFICIENT_BUFFER ((HRESULT)0x8007007AL)
#define STRSAFE_E_INVALID_PARAMETER ((HRESULT)0x80070057L)
#define STRSAFE_E_END_OF_FILE ((HRESULT)0x80070026L)

#ifdef __cplusplus
#define NT31_STRSAFE_INLINE inline
#else
#define NT31_STRSAFE_INLINE static __inline
#endif

/* The functions for one character type: `suffix` A or W, `type` the
   character, `length` and `format` the functions of the C runtime. */
#define NT31_STRSAFE_FUNCTIONS(suffix, type, length, format) \
    NT31_STRSAFE_INLINE HRESULT StringCchLength##suffix(const type *text, size_t limit, size_t *result) { \
        size_t count = 0; \
        if (text == NULL || limit > STRSAFE_MAX_CCH) \
            return STRSAFE_E_INVALID_PARAMETER; \
        while (count < limit && text[count] != 0) \
            ++count; \
        if (count == limit) \
            return STRSAFE_E_INVALID_PARAMETER; \
        if (result != NULL) \
            *result = count; \
        return S_OK; \
    } \
    NT31_STRSAFE_INLINE HRESULT StringCchCopyN##suffix(type *to, size_t size, const type *from, size_t count) { \
        size_t i = 0; \
        if (to == NULL || size == 0 || size > STRSAFE_MAX_CCH) \
            return STRSAFE_E_INVALID_PARAMETER; \
        for (; i < count && from[i] != 0; ++i) { \
            if (i == size - 1) { \
                to[i] = 0; \
                return STRSAFE_E_INSUFFICIENT_BUFFER; \
            } \
            to[i] = from[i]; \
        } \
        to[i] = 0; \
        return S_OK; \
    } \
    NT31_STRSAFE_INLINE HRESULT StringCchCopy##suffix(type *to, size_t size, const type *from) { \
        return StringCchCopyN##suffix(to, size, from, STRSAFE_MAX_CCH); \
    } \
    NT31_STRSAFE_INLINE HRESULT StringCchCatN##suffix(type *to, size_t size, const type *from, size_t count) { \
        size_t used; \
        HRESULT result = StringCchLength##suffix(to, size, &used); \
        if (FAILED(result)) \
            return result; \
        return StringCchCopyN##suffix(to + used, size - used, from, count); \
    } \
    NT31_STRSAFE_INLINE HRESULT StringCchCat##suffix(type *to, size_t size, const type *from) { \
        return StringCchCatN##suffix(to, size, from, STRSAFE_MAX_CCH); \
    } \
    NT31_STRSAFE_INLINE HRESULT StringCchVPrintf##suffix(type *to, size_t size, const type *text, va_list arguments) { \
        int written; \
        if (to == NULL || size == 0 || size > STRSAFE_MAX_CCH) \
            return STRSAFE_E_INVALID_PARAMETER; \
        written = format(to, size - 1, text, arguments); \
        to[size - 1] = 0; \
        return written < 0 || (size_t)written > size - 1 ? STRSAFE_E_INSUFFICIENT_BUFFER : S_OK; \
    } \
    NT31_STRSAFE_INLINE HRESULT StringCchPrintf##suffix(type *to, size_t size, const type *text, ...) { \
        HRESULT result; \
        va_list arguments; \
        va_start(arguments, text); \
        result = StringCchVPrintf##suffix(to, size, text, arguments); \
        va_end(arguments); \
        return result; \
    } \
    NT31_STRSAFE_INLINE HRESULT StringCbLength##suffix(const type *text, size_t limit, size_t *result) { \
        HRESULT status = StringCchLength##suffix(text, limit / sizeof(type), result); \
        if (SUCCEEDED(status) && result != NULL) \
            *result *= sizeof(type); \
        return status; \
    } \
    NT31_STRSAFE_INLINE HRESULT StringCbCopy##suffix(type *to, size_t size, const type *from) { \
        return StringCchCopy##suffix(to, size / sizeof(type), from); \
    } \
    NT31_STRSAFE_INLINE HRESULT StringCbCopyN##suffix(type *to, size_t size, const type *from, size_t count) { \
        return StringCchCopyN##suffix(to, size / sizeof(type), from, count / sizeof(type)); \
    } \
    NT31_STRSAFE_INLINE HRESULT StringCbCat##suffix(type *to, size_t size, const type *from) { \
        return StringCchCat##suffix(to, size / sizeof(type), from); \
    } \
    NT31_STRSAFE_INLINE HRESULT StringCbVPrintf##suffix(type *to, size_t size, const type *text, va_list arguments) { \
        return StringCchVPrintf##suffix(to, size / sizeof(type), text, arguments); \
    } \
    NT31_STRSAFE_INLINE HRESULT StringCbPrintf##suffix(type *to, size_t size, const type *text, ...) { \
        HRESULT result; \
        va_list arguments; \
        va_start(arguments, text); \
        result = StringCchVPrintf##suffix(to, size / sizeof(type), text, arguments); \
        va_end(arguments); \
        return result; \
    }

/* The Ex forms also give the end of the text and the rest of the target.
   The layer has them without the STRSAFE_* flags: a flag fails. */
#define NT31_STRSAFE_EX_FUNCTIONS(suffix, type) \
    NT31_STRSAFE_INLINE HRESULT StringCchVPrintfEx##suffix(type *to, size_t size, type **end, size_t *remaining, \
                                                           DWORD flags, const type *text, va_list arguments) { \
        HRESULT result; \
        size_t used = 0; \
        if (flags != 0) \
            return STRSAFE_E_INVALID_PARAMETER; \
        result = StringCchVPrintf##suffix(to, size, text, arguments); \
        if (result == STRSAFE_E_INVALID_PARAMETER) \
            return result; \
        while (to[used] != 0) \
            ++used; \
        if (end != NULL) \
            *end = to + used; \
        if (remaining != NULL) \
            *remaining = size - used; \
        return result; \
    } \
    NT31_STRSAFE_INLINE HRESULT StringCchPrintfEx##suffix(type *to, size_t size, type **end, size_t *remaining, \
                                                          DWORD flags, const type *text, ...) { \
        HRESULT result; \
        va_list arguments; \
        va_start(arguments, text); \
        result = StringCchVPrintfEx##suffix(to, size, end, remaining, flags, text, arguments); \
        va_end(arguments); \
        return result; \
    } \
    NT31_STRSAFE_INLINE HRESULT StringCbPrintfEx##suffix(type *to, size_t size, type **end, size_t *remaining, \
                                                         DWORD flags, const type *text, ...) { \
        HRESULT result; \
        va_list arguments; \
        va_start(arguments, text); \
        result = StringCchVPrintfEx##suffix(to, size / sizeof(type), end, remaining, flags, text, arguments); \
        va_end(arguments); \
        if (remaining != NULL && result != STRSAFE_E_INVALID_PARAMETER) \
            *remaining *= sizeof(type); \
        return result; \
    }

NT31_STRSAFE_FUNCTIONS(A, char, strlen, _vsnprintf)
NT31_STRSAFE_FUNCTIONS(W, WCHAR, wcslen, _vsnwprintf)
NT31_STRSAFE_EX_FUNCTIONS(A, char)
NT31_STRSAFE_EX_FUNCTIONS(W, WCHAR)
#undef NT31_STRSAFE_FUNCTIONS
#undef NT31_STRSAFE_EX_FUNCTIONS

#ifdef UNICODE
#define NT31_STRSAFE_NAME(name) name##W
#else
#define NT31_STRSAFE_NAME(name) name##A
#endif
#define StringCchLength NT31_STRSAFE_NAME(StringCchLength)
#define StringCchCopy NT31_STRSAFE_NAME(StringCchCopy)
#define StringCchCopyN NT31_STRSAFE_NAME(StringCchCopyN)
#define StringCchCat NT31_STRSAFE_NAME(StringCchCat)
#define StringCchCatN NT31_STRSAFE_NAME(StringCchCatN)
#define StringCchPrintf NT31_STRSAFE_NAME(StringCchPrintf)
#define StringCchVPrintf NT31_STRSAFE_NAME(StringCchVPrintf)
#define StringCbLength NT31_STRSAFE_NAME(StringCbLength)
#define StringCbCopy NT31_STRSAFE_NAME(StringCbCopy)
#define StringCbCopyN NT31_STRSAFE_NAME(StringCbCopyN)
#define StringCbCat NT31_STRSAFE_NAME(StringCbCat)
#define StringCbPrintf NT31_STRSAFE_NAME(StringCbPrintf)
#define StringCbVPrintf NT31_STRSAFE_NAME(StringCbVPrintf)
#define StringCchPrintfEx NT31_STRSAFE_NAME(StringCchPrintfEx)
#define StringCchVPrintfEx NT31_STRSAFE_NAME(StringCchVPrintfEx)
#define StringCbPrintfEx NT31_STRSAFE_NAME(StringCbPrintfEx)
#endif
