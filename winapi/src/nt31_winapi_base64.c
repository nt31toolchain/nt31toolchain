/* Base64 text of crypt32.dll (Windows 2000 and later): CryptBinaryToStringA
   and CryptStringToBinaryA with CRYPT_STRING_BASE64. Binary to text only
   in one line (CRYPT_STRING_NOCRLF); text to binary with or without
   CRYPT_STRING_STRICT (without it, white space in the text is skipped).
   The other text formats and flags fail with ERROR_INVALID_PARAMETER. */
#include <windows.h>
#include <wincrypt.h>
#include <string.h>

static const char digits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

static BOOL fail(DWORD error)
{
    SetLastError(error);
    return FALSE;
}

BOOL WINAPI nt31_binary_to_base64(const BYTE *binary, DWORD size, DWORD flags, LPSTR text, DWORD *text_size)
{
    DWORD needed = (size + 2) / 3 * 4 + 1, in, out = 0;

    if (flags != (CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF) || binary == NULL || text_size == NULL)
        return fail(ERROR_INVALID_PARAMETER);
    if (text == NULL) {
        *text_size = needed;
        return TRUE;
    }
    if (*text_size < needed) {
        *text_size = needed;
        return fail(ERROR_MORE_DATA);
    }
    for (in = 0; in < size; in += 3) {
        DWORD group = (DWORD)binary[in] << 16;

        if (in + 1 < size)
            group |= (DWORD)binary[in + 1] << 8;
        if (in + 2 < size)
            group |= binary[in + 2];
        text[out++] = digits[(group >> 18) & 63];
        text[out++] = digits[(group >> 12) & 63];
        text[out++] = in + 1 < size ? digits[(group >> 6) & 63] : '=';
        text[out++] = in + 2 < size ? digits[group & 63] : '=';
    }
    text[out] = 0;
    *text_size = out;
    return TRUE;
}

BOOL WINAPI nt31_base64_to_binary(LPCSTR text, DWORD text_size, DWORD flags, BYTE *binary, DWORD *size,
                                  DWORD *skipped, DWORD *used_flags)
{
    BOOL strict = (flags & CRYPT_STRING_STRICT) != 0;
    DWORD group = 0, bits = 0, out = 0, i;

    if ((flags & ~(DWORD)CRYPT_STRING_STRICT) != CRYPT_STRING_BASE64 || text == NULL || size == NULL)
        return fail(ERROR_INVALID_PARAMETER);
    if (text_size == 0)
        text_size = (DWORD)strlen(text);
    for (i = 0; i < text_size && text[i] != '='; i++) {
        const char *digit = text[i] != 0 ? strchr(digits, text[i]) : NULL;

        if (digit == NULL) {
            if (!strict && (text[i] == ' ' || text[i] == '\t' || text[i] == '\r' || text[i] == '\n'))
                continue;
            return fail(ERROR_INVALID_DATA);
        }
        group = (group << 6) | (DWORD)(digit - digits);
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            if (binary != NULL) {
                if (out >= *size)
                    return fail(ERROR_MORE_DATA);
                binary[out] = (BYTE)(group >> bits);
            }
            out++;
        }
    }
    *size = out;
    if (skipped != NULL)
        *skipped = 0;
    if (used_flags != NULL)
        *used_flags = CRYPT_STRING_BASE64;
    return TRUE;
}
