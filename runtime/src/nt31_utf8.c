/* MultiByteToWideChar and WideCharToMultiByte with the UTF-8 code page,
   which Windows NT 3.x does not have; see nt31_utf8.h of this directory. */

#include "nt31_runtime.h"

#include <windows.h>

#include <string.h>

#include "nt31_utf8.h"

#undef MultiByteToWideChar
#undef WideCharToMultiByte

static int utf8_decode(DWORD flags, const unsigned char *from, int fromSize,
                       WCHAR *to, int toSize)
{
    int in = 0, out = 0;

    while (in < fromSize) {
        unsigned long c = from[in++];
        int more = c < 0x80 ? 0 : c < 0xC2 ? -1 : c < 0xE0 ? 1
                   : c < 0xF0 ? 2 : c < 0xF5 ? 3 : -1;
        int valid = more >= 0 && in + more <= fromSize;
        int i;

        if (valid && more > 0) {
            c &= 0x3F >> more;
            for (i = 0; i < more; i++) {
                if ((from[in + i] & 0xC0) != 0x80)
                    valid = 0;
                c = (c << 6) | (from[in + i] & 0x3F);
            }
            if ((more == 2 && (c < 0x800 || (c >= 0xD800 && c <= 0xDFFF)))
                || (more == 3 && (c < 0x10000 || c > 0x10FFFF)))
                valid = 0;
        }
        if (!valid) {
            if (flags & MB_ERR_INVALID_CHARS) {
                SetLastError(ERROR_NO_UNICODE_TRANSLATION);
                return 0;
            }
            c = 0xFFFD;
        } else {
            in += more;
        }

        if (c >= 0x10000) {
            if (toSize != 0) {
                if (out + 2 > toSize)
                    goto too_small;
                c -= 0x10000;
                to[out] = (WCHAR)(0xD800 + (c >> 10));
                to[out + 1] = (WCHAR)(0xDC00 + (c & 0x3FF));
            }
            out += 2;
        } else {
            if (toSize != 0) {
                if (out + 1 > toSize)
                    goto too_small;
                to[out] = (WCHAR)c;
            }
            out += 1;
        }
    }
    return out;

too_small:
    SetLastError(ERROR_INSUFFICIENT_BUFFER);
    return 0;
}

static int utf8_encode(DWORD flags, const WCHAR *from, int fromSize,
                       unsigned char *to, int toSize)
{
    int in = 0, out = 0;

    while (in < fromSize) {
        unsigned long c = from[in++];
        unsigned char bytes[4];
        int count;

        if (c >= 0xD800 && c <= 0xDBFF && in < fromSize
            && from[in] >= 0xDC00 && from[in] <= 0xDFFF) {
            c = 0x10000 + ((c - 0xD800) << 10) + (from[in++] - 0xDC00);
        } else if (c >= 0xD800 && c <= 0xDFFF) {
            if (flags & WC_ERR_INVALID_CHARS) {
                SetLastError(ERROR_NO_UNICODE_TRANSLATION);
                return 0;
            }
            c = 0xFFFD;
        }

        if (c < 0x80) {
            bytes[0] = (unsigned char)c;
            count = 1;
        } else if (c < 0x800) {
            bytes[0] = (unsigned char)(0xC0 | (c >> 6));
            bytes[1] = (unsigned char)(0x80 | (c & 0x3F));
            count = 2;
        } else if (c < 0x10000) {
            bytes[0] = (unsigned char)(0xE0 | (c >> 12));
            bytes[1] = (unsigned char)(0x80 | ((c >> 6) & 0x3F));
            bytes[2] = (unsigned char)(0x80 | (c & 0x3F));
            count = 3;
        } else {
            bytes[0] = (unsigned char)(0xF0 | (c >> 18));
            bytes[1] = (unsigned char)(0x80 | ((c >> 12) & 0x3F));
            bytes[2] = (unsigned char)(0x80 | ((c >> 6) & 0x3F));
            bytes[3] = (unsigned char)(0x80 | (c & 0x3F));
            count = 4;
        }
        if (toSize != 0) {
            if (out + count > toSize) {
                SetLastError(ERROR_INSUFFICIENT_BUFFER);
                return 0;
            }
            memcpy(to + out, bytes, count);
        }
        out += count;
    }
    return out;
}

int WINAPI __nt31_MultiByteToWideChar(UINT codePage, DWORD flags, LPCSTR from,
                                    int fromSize, LPWSTR to, int toSize)
{
    if (codePage != CP_UTF8) {
        /* A flag of later systems that this system refuses. */
        flags &= ~(DWORD)MB_ERR_INVALID_CHARS;
        return MultiByteToWideChar(codePage, flags, from, fromSize, to, toSize);
    }
    if (fromSize < 0)
        fromSize = (int)strlen(from) + 1;
    if (fromSize == 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return 0;
    }
    return utf8_decode(flags, (const unsigned char *)from, fromSize, to, toSize);
}

int WINAPI __nt31_WideCharToMultiByte(UINT codePage, DWORD flags, LPCWSTR from,
                                    int fromSize, LPSTR to, int toSize,
                                    LPCSTR defaultChar, LPBOOL usedDefault)
{
    if (codePage != CP_UTF8) {
        /* Flags of later systems that this system refuses. */
        flags &= ~(DWORD)(WC_NO_BEST_FIT_CHARS | WC_ERR_INVALID_CHARS);
        return WideCharToMultiByte(codePage, flags, from, fromSize, to, toSize,
                                   defaultChar, usedDefault);
    }
    if (fromSize < 0)
        fromSize = (int)wcslen(from) + 1;
    if (fromSize == 0) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return 0;
    }
    return utf8_encode(flags, from, fromSize, (unsigned char *)to, toSize);
}
