/* The printf family of C99 on top of the SDK C runtime.

   The functions of the runtime of 1993 do not know the length modifiers
   for 64-bit integers ("ll", "I64") and the other ones of C99 (j, z, t,
   hh), and its _vsnprintf returns -1 when the buffer is too small. The
   formatter here parses the format itself, converts integers and
   floating-point numbers itself, and passes every other conversion (%p),
   one at a time, to _snprintf of the runtime. nt31_runtime.h gives sprintf, printf, fprintf and their "v"
   forms the names of the functions of this file; wcsftime with a wide
   format (C95) is here too. */

#include "nt31_runtime.h"

#include <windows.h>

#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* The formatter passes single conversions to the function of the runtime. */
#undef _snprintf
#undef _vsnprintf
int __cdecl _snprintf(char *buffer, size_t count, const char *format, ...);

typedef struct {
    char *buf;
    size_t size;
    size_t count; /* characters that the complete output has so far */
} Output;

static void put(Output *out, const char *text, size_t length) {
    size_t i;
    for (i = 0; i < length; ++i, ++out->count)
        if (out->count + 1 < out->size)
            out->buf[out->count] = text[i];
}

static void pad(Output *out, char c, int n) {
    for (; n > 0; --n)
        put(out, &c, 1);
}

typedef struct {
    int left, plus, space, alt, zero;
    int width;
    int precision; /* -1 = not given */
} Spec;

static void put_integer(Output *out, const Spec *spec, unsigned long long value, int negative, char conv) {
    char digits[32];
    const char *alphabet = conv == 'X' ? "0123456789ABCDEF" : "0123456789abcdef";
    unsigned base = (conv == 'x' || conv == 'X') ? 16 : conv == 'o' ? 8 : 10;
    char prefix[3];
    int prefixLength = 0, digitCount = 0, zeros, total;

    while (value) {
        digits[digitCount++] = alphabet[value % base];
        value /= base;
    }
    if (digitCount == 0 && spec->precision != 0)
        digits[digitCount++] = '0';

    if (conv == 'd' || conv == 'i') {
        if (negative)
            prefix[prefixLength++] = '-';
        else if (spec->plus)
            prefix[prefixLength++] = '+';
        else if (spec->space)
            prefix[prefixLength++] = ' ';
    } else if (spec->alt && base == 16 && !(digitCount == 1 && digits[0] == '0') && digitCount) {
        prefix[prefixLength++] = '0';
        prefix[prefixLength++] = conv;
    }

    zeros = spec->precision > digitCount ? spec->precision - digitCount : 0;
    if (spec->alt && base == 8 && zeros == 0 && !(digitCount && digits[digitCount - 1] == '0'))
        zeros = 1;
    total = prefixLength + zeros + digitCount;
    if (spec->zero && !spec->left && spec->precision < 0 && spec->width > total) {
        zeros += spec->width - total;
        total = spec->width;
    }

    if (!spec->left)
        pad(out, ' ', spec->width - total);
    put(out, prefix, (size_t)prefixLength);
    pad(out, '0', zeros);
    while (digitCount)
        put(out, &digits[--digitCount], 1);
    if (spec->left)
        pad(out, ' ', spec->width - total);
}

static void put_string(Output *out, const Spec *spec, const char *text) {
    size_t length = 0;
    if (!text)
        text = "(null)";
    while ((spec->precision < 0 || length < (size_t)spec->precision) && text[length])
        ++length;
    if (!spec->left)
        pad(out, ' ', spec->width - (int)length);
    put(out, text, length);
    if (spec->left)
        pad(out, ' ', spec->width - (int)length);
}

/* "%ls": the wide string in the ANSI code page. */
static void put_wide_string(Output *out, const Spec *spec, const wchar_t *text) {
    char stackBuffer[512];
    char *buffer = stackBuffer;
    int length;
    if (!text)
        text = L"(null)";
    length = WideCharToMultiByte(CP_ACP, 0, text, -1, NULL, 0, NULL, NULL);
    if (length > (int)sizeof(stackBuffer))
        buffer = (char *)HeapAlloc(GetProcessHeap(), 0, (size_t)length);
    if (!buffer || length <= 0 || !WideCharToMultiByte(CP_ACP, 0, text, -1, buffer, length, NULL, NULL)) {
        if (buffer && buffer != stackBuffer)
            HeapFree(GetProcessHeap(), 0, buffer);
        return;
    }
    put_string(out, spec, buffer);
    if (buffer != stackBuffer)
        HeapFree(GetProcessHeap(), 0, buffer);
}

static char *put_decimal(char *p, int value) {
    char digits[12];
    int n = 0;
    do {
        digits[n++] = (char)('0' + value % 10);
        value /= 10;
    } while (value);
    while (n)
        *p++ = digits[--n];
    return p;
}

/* Builds "%<flags><width>.<precision><length><conv>" for the SDK runtime. */
static void native_format(char *format, const Spec *spec, const char *length, char conv) {
    char *p = format;
    *p++ = '%';
    if (spec->left) *p++ = '-';
    if (spec->plus) *p++ = '+';
    if (spec->space) *p++ = ' ';
    if (spec->alt) *p++ = '#';
    if (spec->zero) *p++ = '0';
    if (spec->width > 0)
        p = put_decimal(p, spec->width);
    if (spec->precision >= 0) {
        *p++ = '.';
        p = put_decimal(p, spec->precision);
    }
    while (*length)
        *p++ = *length++;
    *p++ = conv;
    *p = 0;
}

static void put_native(Output *out, const char *format, size_t capacity, int isDouble, double d, void *pointer) {
    char stackBuffer[512];
    char *buffer = stackBuffer;
    int length;
    if (capacity > sizeof(stackBuffer)) {
        buffer = (char *)HeapAlloc(GetProcessHeap(), 0, capacity);
        if (!buffer)
            return;
    } else {
        capacity = sizeof(stackBuffer);
    }
    length = isDouble ? _snprintf(buffer, capacity, format, d) : _snprintf(buffer, capacity, format, pointer);
    if (length < 0)
        length = (int)capacity;
    put(out, buffer, (size_t)length);
    if (buffer != stackBuffer)
        HeapFree(GetProcessHeap(), 0, buffer);
}

/* Floating-point conversions (e, f, g, a) as C99 has them: the exact decimal
   value with correct rounding, an exponent of two digits, "inf" and "nan".
   The functions of the runtime of 1993 give 17 significant digits, three
   exponent digits and other texts.

   The decimal digits come from the library Ryu (third_party/ryu, in the
   run-time library with the names below); this file does the flags, the
   width, the form of "%g" and the hexadecimal form. */
int __nt31_ryu_d2fixed_buffered_n(double value, unsigned precision, char *result);
int __nt31_ryu_d2exp_buffered_n(double value, unsigned precision, char *result);

/* Writes the sign, the digits and the padding of a conversion. */
static void put_number(Output *out, const Spec *spec, const char *sign, const char *text, int length,
                       int zeroPadding) {
    int signLength = (int)strlen(sign), total = signLength + length;

    if (!spec->left && !zeroPadding)
        pad(out, ' ', spec->width - total);
    put(out, sign, (size_t)signLength);
    if (!spec->left && zeroPadding)
        pad(out, '0', spec->width - total);
    put(out, text, (size_t)length);
    if (spec->left)
        pad(out, ' ', spec->width - total);
}

/* "%a": the bits of the number, with a precision that rounds to the even
   digit. The text has at most 13 hexadecimal digits behind the point. */
static int hexadecimal_float(char *text, unsigned long long bits, int precision, int alt, int upper) {
    static const char lower_digits[] = "0123456789abcdef", upper_digits[] = "0123456789ABCDEF";
    const char *digits = upper ? upper_digits : lower_digits;
    unsigned long long mantissa = bits & 0xfffffffffffffULL;
    int exponent = (int)((bits >> 52) & 0x7ff), lead = 1, count = 13, i;
    char *p = text;

    if (exponent == 0) {
        if (mantissa == 0) {
            lead = 0;
        } else {
            /* A subnormal number: shifted so that the first digit is 1. */
            exponent = -1022;
            while (!(mantissa & 0x10000000000000ULL)) {
                mantissa <<= 1;
                --exponent;
            }
            mantissa &= 0xfffffffffffffULL;
        }
    } else {
        exponent -= 1023;
    }
    if (precision >= 0 && precision < 13) {
        int dropped = (13 - precision) * 4;
        unsigned long long all = ((unsigned long long)lead << 52) | mantissa;
        unsigned long long rest = all & ((1ULL << dropped) - 1), half = 1ULL << (dropped - 1);

        all >>= dropped;
        if (rest > half || (rest == half && (all & 1)))
            ++all;
        lead = (int)(all >> (precision * 4));
        mantissa = (all & ((1ULL << (precision * 4)) - 1)) << dropped;
        count = precision;
    } else if (precision < 0) {
        while (count > 0 && !((mantissa >> ((13 - count) * 4)) & 0xf))
            --count;
    }
    *p++ = '0';
    *p++ = upper ? 'X' : 'x';
    *p++ = digits[lead];
    if (count > 0 || precision > 0 || alt)
        *p++ = '.';
    for (i = 0; i < count; ++i)
        *p++ = digits[(mantissa >> ((12 - i) * 4)) & 0xf];
    for (i = 13; i < precision; ++i)
        *p++ = '0';
    *p++ = upper ? 'P' : 'p';
    if (exponent < 0) {
        *p++ = '-';
        exponent = -exponent;
    } else {
        *p++ = '+';
    }
    p = put_decimal(p, exponent);
    return (int)(p - text);
}

static void put_float(Output *out, const Spec *spec, double value, char conv) {
    union { double value; unsigned long long bits; } raw;
    char stackBuffer[512];
    char *text = stackBuffer;
    const char *sign;
    int upper = !(conv & 32), precision = spec->precision, length;
    char kind = (char)(conv | 32);
    size_t capacity;

    raw.value = value;
    sign = (raw.bits >> 63) ? "-" : spec->plus ? "+" : spec->space ? " " : "";
    raw.bits &= 0x7fffffffffffffffULL;

    if ((raw.bits >> 52) == 0x7ff) {
        const char *name = (raw.bits << 12) ? (upper ? "NAN" : "nan") : (upper ? "INF" : "inf");
        put_number(out, spec, sign, name, 3, 0);
        return;
    }

    /* The longest text: all digits of the largest number, the precision,
       and for "%a" the digits of the precision. */
    capacity = (size_t)(340 + (precision > 0 ? precision : 6));
    if (capacity > sizeof(stackBuffer)) {
        text = (char *)HeapAlloc(GetProcessHeap(), 0, capacity);
        if (!text)
            return;
    }

    if (kind == 'a') {
        length = hexadecimal_float(text, raw.bits, precision, spec->alt, upper);
    } else {
        int exponentStyle = kind == 'e';
        char *mark;

        if (precision < 0)
            precision = 6;
        if (kind == 'f') {
            length = __nt31_ryu_d2fixed_buffered_n(raw.value, (unsigned)precision, text);
        } else if (kind == 'e') {
            length = __nt31_ryu_d2exp_buffered_n(raw.value, (unsigned)precision, text);
        } else {
            /* "%g": the form depends on the exponent that "%e" gives. */
            int significant = precision == 0 ? 1 : precision, exponent;

            length = __nt31_ryu_d2exp_buffered_n(raw.value, (unsigned)(significant - 1), text);
            text[length] = 0;
            exponent = atoi(strchr(text, 'e') + 1);
            exponentStyle = exponent < -4 || exponent >= significant;
            if (!exponentStyle)
                length = __nt31_ryu_d2fixed_buffered_n(raw.value, (unsigned)(significant - 1 - exponent), text);
            precision = 1; /* the text has a point only if it has digits behind it */
            if (!spec->alt) {
                /* No zeros at the end of the fraction, and no point without
                   a fraction. */
                char *end, *tail;
                text[length] = 0;
                tail = exponentStyle ? strchr(text, 'e') : text + length;
                end = tail;
                if (memchr(text, '.', (size_t)(tail - text)) != NULL) {
                    while (end[-1] == '0')
                        --end;
                    if (end[-1] == '.')
                        --end;
                    memmove(end, tail, (size_t)(text + length - tail));
                    length -= (int)(tail - end);
                }
            }
        }
        text[length] = 0;
        mark = exponentStyle ? strchr(text, 'e') : text + length;
        /* "#": a point also without digits behind it. */
        if (spec->alt && memchr(text, '.', (size_t)(mark - text)) == NULL) {
            memmove(mark + 1, mark, (size_t)(text + length - mark));
            *mark = '.';
            ++length;
        }
        if (upper && exponentStyle)
            *strchr(text, 'e') = 'E';
    }
    put_number(out, spec, sign, text, length, spec->zero);
    if (text != stackBuffer)
        HeapFree(GetProcessHeap(), 0, text);
}

int vsnprintf(char *buf, size_t size, const char *format, va_list ap) {
    Output out;
    const char *f = format;
    out.buf = buf;
    out.size = buf ? size : 0;
    out.count = 0;

    while (*f) {
        Spec spec;
        int longCount = 0, isShort = 0, isLongDouble = 0, is64 = 0;
        char conv;
        const char *literal = f;

        while (*f && *f != '%')
            ++f;
        put(&out, literal, (size_t)(f - literal));
        if (!*f)
            break;
        ++f;

        memset(&spec, 0, sizeof(spec));
        spec.precision = -1;
        for (;; ++f) {
            if (*f == '-') spec.left = 1;
            else if (*f == '+') spec.plus = 1;
            else if (*f == ' ') spec.space = 1;
            else if (*f == '#') spec.alt = 1;
            else if (*f == '0') spec.zero = 1;
            else break;
        }
        if (*f == '*') {
            spec.width = va_arg(ap, int);
            if (spec.width < 0) {
                spec.left = 1;
                spec.width = -spec.width;
            }
            ++f;
        } else {
            while (*f >= '0' && *f <= '9')
                spec.width = spec.width * 10 + (*f++ - '0');
        }
        if (*f == '.') {
            ++f;
            spec.precision = 0;
            if (*f == '*') {
                spec.precision = va_arg(ap, int);
                ++f;
            } else {
                while (*f >= '0' && *f <= '9')
                    spec.precision = spec.precision * 10 + (*f++ - '0');
            }
        }
        for (;; ++f) {
            if (*f == 'l') ++longCount;
            else if (*f == 'h') ++isShort;
            else if (*f == 'L') isLongDouble = 1;
            else if (*f == 'j') is64 = 1;
            else if (*f == 'z' || *f == 't') ; /* 32 bits, as int */
            else if (*f == 'I' && f[1] == '6' && f[2] == '4') { is64 = 1; f += 2; }
            else break;
        }
        if (longCount >= 2)
            is64 = 1;
        conv = *f;
        if (!conv)
            break;
        ++f;

        switch (conv) {
        case '%':
            put(&out, "%", 1);
            break;
        case 'd':
        case 'i': {
            long long value = is64 ? va_arg(ap, long long) : (long long)va_arg(ap, int);
            if (isShort == 1) value = (short)value;
            if (isShort >= 2) value = (signed char)value;
            put_integer(&out, &spec, value < 0 ? 0ULL - (unsigned long long)value : (unsigned long long)value,
                        value < 0, conv);
            break;
        }
        case 'u':
        case 'x':
        case 'X':
        case 'o': {
            unsigned long long value = is64 ? va_arg(ap, unsigned long long) : (unsigned long long)va_arg(ap, unsigned);
            if (isShort == 1) value = (unsigned short)value;
            if (isShort >= 2) value = (unsigned char)value;
            put_integer(&out, &spec, value, 0, conv);
            break;
        }
        case 'c': {
            char c = (char)va_arg(ap, int);
            if (!spec.left)
                pad(&out, ' ', spec.width - 1);
            put(&out, &c, 1);
            if (spec.left)
                pad(&out, ' ', spec.width - 1);
            break;
        }
        case 's':
            if (longCount)
                put_wide_string(&out, &spec, va_arg(ap, const wchar_t *));
            else
                put_string(&out, &spec, va_arg(ap, const char *));
            break;
        case 'n':
            *va_arg(ap, int *) = (int)out.count;
            break;
        case 'e': case 'E': case 'f': case 'F': case 'g': case 'G': case 'a': case 'A':
            put_float(&out, &spec, isLongDouble ? (double)va_arg(ap, long double) : va_arg(ap, double), conv);
            break;
        default: { /* 'p' and anything unknown: one pointer-sized argument */
            char native[48];
            native_format(native, &spec, "", conv);
            put_native(&out, native, (size_t)(64 + spec.width), 0, 0.0, va_arg(ap, void *));
            break;
        }
        }
    }

    if (out.size)
        out.buf[out.count < out.size ? out.count : out.size - 1] = 0;
    return (int)out.count;
}

int snprintf(char *buf, size_t size, const char *format, ...) {
    va_list ap;
    int result;
    va_start(ap, format);
    result = vsnprintf(buf, size, format, ap);
    va_end(ap);
    return result;
}

int __nt31_msvc_vsnprintf(char *buf, size_t size, const char *format, va_list ap) {
    va_list again;
    char *complete;
    int length;

    va_copy(again, ap);
    length = vsnprintf(buf, size, format, ap);
    if (length < 0 || (size_t)length < size) {
        va_end(again);
        return length;
    }
    /* vsnprintf put a zero at the last place; the old functions fill it. */
    complete = malloc((size_t)length + 1);
    if (complete != NULL) {
        vsnprintf(complete, (size_t)length + 1, format, again);
        memcpy(buf, complete, size);
        free(complete);
    }
    va_end(again);
    return (size_t)length == size && complete != NULL ? length : -1;
}

int __nt31_msvc_snprintf(char *buf, size_t size, const char *format, ...) {
    va_list ap;
    int length;

    va_start(ap, format);
    length = __nt31_msvc_vsnprintf(buf, size, format, ap);
    va_end(ap);
    return length;
}

int __nt31_vsprintf(char *buf, const char *format, va_list ap) { return vsnprintf(buf, (size_t)INT_MAX, format, ap); }

int __nt31_sprintf(char *buf, const char *format, ...) {
    va_list ap;
    int result;
    va_start(ap, format);
    result = vsnprintf(buf, (size_t)INT_MAX, format, ap);
    va_end(ap);
    return result;
}

int __nt31_vfprintf(FILE *file, const char *format, va_list ap) {
    char local[512], *text = local;
    va_list again;
    int length;
    va_copy(again, ap);
    length = vsnprintf(local, sizeof(local), format, ap);
    if (length >= (int)sizeof(local)) {
        text = (char *)malloc((size_t)length + 1);
        if (text == NULL) {
            va_end(again);
            return -1;
        }
        vsnprintf(text, (size_t)length + 1, format, again);
    }
    va_end(again);
    if (length > 0 && fwrite(text, 1, (size_t)length, file) != (size_t)length)
        length = -1;
    if (text != local)
        free(text);
    return length;
}

int __nt31_fprintf(FILE *file, const char *format, ...) {
    va_list ap;
    int result;
    va_start(ap, format);
    result = __nt31_vfprintf(file, format, ap);
    va_end(ap);
    return result;
}

int __nt31_vprintf(const char *format, va_list ap) { return __nt31_vfprintf(stdout, format, ap); }

int __nt31_printf(const char *format, ...) {
    va_list ap;
    int result;
    va_start(ap, format);
    result = __nt31_vfprintf(stdout, format, ap);
    va_end(ap);
    return result;
}

/* wcsftime of the runtime of 1993 takes a narrow format. */
size_t __nt31_wcsftime(wchar_t *buf, size_t size, const wchar_t *format, const struct tm *time) {
    char narrow_format[256], narrow[512];
    size_t length;
    int converted;
    if (WideCharToMultiByte(CP_ACP, 0, format, -1, narrow_format, sizeof(narrow_format), NULL, NULL) == 0)
        return 0;
    length = strftime(narrow, sizeof(narrow), narrow_format, time);
    if (length == 0 || size == 0)
        return 0;
    converted = MultiByteToWideChar(CP_ACP, 0, narrow, (int)length, buf, (int)size - 1);
    if (converted == 0)
        return 0;
    buf[converted] = 0;
    return (size_t)converted;
}
