/* scanf, fscanf and sscanf, and the reader for the formats of C99 that the
   scanf functions of the runtime of 1993 cannot read: the length
   modifiers hh, ll, j, z and t (and I64 of Microsoft), with which a value
   has 8 or 64 bits, floating-point numbers as strtod reads them, and more
   conversions than nt31_locale.c can pass on. Other formats go to the
   functions of the runtime. */
#include "nt31_runtime.h"
#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The functions of the runtime; nt31_runtime.h gives their names to the
   functions below. */
#if defined(_M_IX86)
#define NT31_CRT_NAME(name) __asm__("_" name)
#else
#define NT31_CRT_NAME(name) __asm__(name)
#endif
int __cdecl nt31_crt_sscanf(const char *text, const char *format, ...) NT31_CRT_NAME("sscanf");
int __cdecl nt31_crt_fscanf(FILE *file, const char *format, ...) NT31_CRT_NAME("fscanf");

/* At most this number of conversions with assignment goes to the scanf
   functions of the runtime (nt31_locale.c). */
#define NT31_SCAN_ARGUMENTS 16

enum length { DEFAULT, CHAR, SHORT, LONG, LONG_LONG, SIZE, PTRDIFF, DOUBLE_LONG };

typedef struct input {
    FILE *file;
    const unsigned char *text;
    int count;
} input;

static int next(input *in)
{
    int c;

    if (in->file != NULL)
        c = getc(in->file);
    else if ((c = *in->text) == 0)
        c = EOF;
    else
        ++in->text;
    if (c != EOF)
        ++in->count;
    return c;
}

static void back(input *in, int c)
{
    if (c == EOF)
        return;
    if (in->file != NULL)
        ungetc(c, in->file);
    else
        --in->text;
    --in->count;
}

static const unsigned char *length_of(const unsigned char *f, enum length *length)
{
    *length = DEFAULT;
    switch (*f) {
    case 'h':
        if (f[1] == 'h') {
            *length = CHAR;
            return f + 2;
        }
        *length = SHORT;
        return f + 1;
    case 'l':
        if (f[1] == 'l') {
            *length = LONG_LONG;
            return f + 2;
        }
        *length = LONG;
        return f + 1;
    case 'j':
        *length = LONG_LONG;
        return f + 1;
    case 'z':
        *length = SIZE;
        return f + 1;
    case 't':
        *length = PTRDIFF;
        return f + 1;
    case 'L':
        *length = DOUBLE_LONG;
        return f + 1;
    case 'I':
        if (f[1] == '6' && f[2] == '4') {
            *length = LONG_LONG;
            return f + 3;
        }
        if (f[1] == '3' && f[2] == '2') {
            *length = LONG;
            return f + 3;
        }
        *length = SIZE;
        return f + 1;
    }
    return f;
}

/* The end of a scan set: the character behind "%[" is the first one of it. */
static const unsigned char *scan_set_end(const unsigned char *f)
{
    if (*f == '^')
        ++f;
    if (*f == ']')
        ++f;
    while (*f != 0 && *f != ']')
        ++f;
    return f;
}

/* True if the runtime cannot read the format. */
static int needs_reader(const char *format)
{
    const unsigned char *f = (const unsigned char *)format;
    enum length length;
    int assignments = 0;

    while (*f != 0) {
        int suppressed;
        if (*f++ != '%')
            continue;
        if (*f == '%') {
            ++f;
            continue;
        }
        suppressed = *f == '*';
        if (suppressed)
            ++f;
        while (isdigit(*f))
            ++f;
        f = length_of(f, &length);
        if (length == CHAR || length == LONG_LONG || length == SIZE || length == PTRDIFF)
            return 1;
        /* Floating-point numbers as strtod reads them (hexadecimal, inf,
           nan, correct rounding). */
        if (*f != 0 && strchr("aAeEfFgG", *f) != NULL)
            return 1;
        if (*f == '[')
            f = scan_set_end(f + 1);
        if (*f != 'n' && !suppressed)
            ++assignments;
        if (*f != 0)
            ++f;
    }
    return assignments > NT31_SCAN_ARGUMENTS;
}

static void store_integer(va_list *arguments, enum length length, int is_signed, unsigned long long value)
{
    switch (length) {
    case CHAR:
        if (is_signed)
            *va_arg(*arguments, signed char *) = (signed char)value;
        else
            *va_arg(*arguments, unsigned char *) = (unsigned char)value;
        break;
    case SHORT:
        *va_arg(*arguments, unsigned short *) = (unsigned short)value;
        break;
    case LONG_LONG:
        *va_arg(*arguments, unsigned long long *) = value;
        break;
    case LONG:
        *va_arg(*arguments, unsigned long *) = (unsigned long)value;
        break;
    case SIZE:
        *va_arg(*arguments, size_t *) = (size_t)value;
        break;
    case PTRDIFF:
        *va_arg(*arguments, ptrdiff_t *) = (ptrdiff_t)value;
        break;
    default:
        *va_arg(*arguments, unsigned int *) = (unsigned int)value;
        break;
    }
}

static int digit_in_base(int c, int base)
{
    if (base == 8)
        return c >= '0' && c <= '7';
    if (base == 16)
        return isxdigit(c);
    return isdigit(c);
}

/* Reads the text of a number into buffer; the result is its length, 0 for
   a matching failure and -1 for an input failure. */
static int read_integer(input *in, int width, int *base, char *buffer, int size)
{
    int length = 0, digits = 0, c = next(in);

    if (width <= 0 || width > size - 1)
        width = size - 1;
    if (c == EOF)
        return -1;
    if ((c == '+' || c == '-') && length < width) {
        buffer[length++] = (char)c;
        c = next(in);
    }
    if ((*base == 16 || *base == 0) && c == '0' && length < width) {
        buffer[length++] = (char)c;
        c = next(in);
        if ((c == 'x' || c == 'X') && length < width) {
            buffer[length++] = (char)c;
            *base = 16;
            c = next(in);
        } else {
            digits = 1;
            if (*base == 0)
                *base = 8;
        }
    }
    if (*base == 0)
        *base = 10;
    while (length < width && digit_in_base(c, *base)) {
        buffer[length++] = (char)c;
        ++digits;
        c = next(in);
    }
    back(in, c);
    buffer[length] = 0;
    return digits > 0 ? length : 0;
}

static int matches_word(input *in, const char *word, char *buffer, int *length, int width)
{
    for (; *word != 0; ++word) {
        int c = next(in);
        if (*length >= width || tolower(c) != *word) {
            back(in, c);
            return 0;
        }
        buffer[(*length)++] = (char)c;
    }
    return 1;
}

/* Reads the text of a floating-point number as strtod knows it. */
static int read_float(input *in, int width, char *buffer, int size)
{
    int length = 0, digits = 0, hexadecimal = 0, c;

    if (width <= 0 || width > size - 1)
        width = size - 1;
    c = next(in);
    if (c == EOF)
        return -1;
    if (c == '+' || c == '-') {
        buffer[length++] = (char)c;
        c = next(in);
    }
    if (tolower(c) == 'i' || tolower(c) == 'n') {
        back(in, c);
        if (tolower(c) == 'i') {
            if (!matches_word(in, "inf", buffer, &length, width))
                return 0;
            c = next(in);
            back(in, c);
            if (tolower(c) == 'i' && !matches_word(in, "inity", buffer, &length, width))
                return 0;
        } else {
            if (!matches_word(in, "nan", buffer, &length, width))
                return 0;
            c = next(in);
            if (c == '(' && length < width) {
                buffer[length++] = (char)c;
                while ((c = next(in)) != EOF && (isalnum(c) || c == '_') && length < width)
                    buffer[length++] = (char)c;
                if (c != ')' || length >= width) {
                    back(in, c);
                    return 0;
                }
                buffer[length++] = (char)c;
            } else {
                back(in, c);
            }
        }
        buffer[length] = 0;
        return length;
    }
    if (c == '0' && length < width) {
        buffer[length++] = (char)c;
        digits = 1;
        c = next(in);
        if ((c == 'x' || c == 'X') && length < width) {
            buffer[length++] = (char)c;
            hexadecimal = 1;
            digits = 0;
            c = next(in);
        }
    }
    while (length < width && (hexadecimal ? isxdigit(c) : isdigit(c))) {
        buffer[length++] = (char)c;
        ++digits;
        c = next(in);
    }
    if (c == '.' && length < width) {
        buffer[length++] = (char)c;
        c = next(in);
        while (length < width && (hexadecimal ? isxdigit(c) : isdigit(c))) {
            buffer[length++] = (char)c;
            ++digits;
            c = next(in);
        }
    }
    if (digits > 0 && length < width && tolower(c) == (hexadecimal ? 'p' : 'e')) {
        buffer[length++] = (char)c;
        c = next(in);
        if ((c == '+' || c == '-') && length < width) {
            buffer[length++] = (char)c;
            c = next(in);
        }
        while (length < width && isdigit(c)) {
            buffer[length++] = (char)c;
            c = next(in);
        }
    }
    back(in, c);
    buffer[length] = 0;
    return digits > 0 ? length : 0;
}

/* One character of the input as a wide character (a lead byte of the code
   page and the byte after it give one). */
static wchar_t widened(input *in, int c)
{
    char bytes[2];
    wchar_t result = (wchar_t)(unsigned char)c;
    int count = 1;

    bytes[0] = (char)c;
    if (isleadbyte(c)) {
        int second = next(in);
        if (second != EOF)
            bytes[count++] = (char)second;
    }
    if (mbtowc(&result, bytes, count) < 0)
        result = (wchar_t)(unsigned char)c;
    return result;
}

static int read_formatted(input *in, const char *format, va_list arguments)
{
    const unsigned char *f = (const unsigned char *)format;
    char number[512];
    int assigned = 0, converted = 0, c;
    va_list list;

    va_copy(list, arguments);
    while (*f != 0) {
        enum length length;
        int suppressed = 0, width = 0, conversion, base = 10, is_signed = 0, result;

        if (isspace(*f)) {
            while (isspace(*f))
                ++f;
            while ((c = next(in)) != EOF && isspace(c))
                ;
            back(in, c);
            continue;
        }
        if (*f != '%' || f[1] == '%') {
            if (*f == '%') {
                ++f;
                while ((c = next(in)) != EOF && isspace(c))
                    ;
                back(in, c);
            }
            c = next(in);
            if (c == EOF)
                goto input_failure;
            if (c != *f) {
                back(in, c);
                goto done;
            }
            ++f;
            continue;
        }
        ++f;
        if (*f == '*') {
            suppressed = 1;
            ++f;
        }
        while (isdigit(*f))
            width = width * 10 + (*f++ - '0');
        f = length_of(f, &length);
        conversion = *f++;
        if (conversion != '[' && conversion != 'c' && conversion != 'n') {
            while ((c = next(in)) != EOF && isspace(c))
                ;
            back(in, c);
        }
        switch (conversion) {
        case 'n':
            if (!suppressed)
                store_integer(&list, length, 1, (unsigned long long)(long long)in->count);
            continue;
        case 'd':
            is_signed = 1;
            break;
        case 'i':
            is_signed = 1;
            base = 0;
            break;
        case 'u':
            break;
        case 'o':
            base = 8;
            break;
        case 'x':
        case 'X':
        case 'p':
            base = 16;
            break;
        case 'a': case 'A': case 'e': case 'E': case 'f': case 'F': case 'g': case 'G':
            result = read_float(in, width, number, sizeof(number));
            if (result < 0)
                goto input_failure;
            if (result == 0)
                goto done;
            if (!suppressed) {
                double value = strtod(number, NULL);
                if (length == LONG || length == DOUBLE_LONG)
                    *va_arg(list, double *) = value;
                else
                    *va_arg(list, float *) = (float)value;
                ++assigned;
            }
            ++converted;
            continue;
        case 'c': {
            char *narrow = NULL;
            wchar_t *wide = NULL;
            int count;
            if (width == 0)
                width = 1;
            if (!suppressed) {
                if (length == LONG)
                    wide = va_arg(list, wchar_t *);
                else
                    narrow = va_arg(list, char *);
            }
            for (count = 0; count < width; ++count) {
                if ((c = next(in)) == EOF)
                    break;
                if (wide != NULL)
                    wide[count] = widened(in, c);
                else if (narrow != NULL)
                    narrow[count] = (char)c;
            }
            if (count == 0)
                goto input_failure;
            if (count < width)
                goto done;
            if (!suppressed)
                ++assigned;
            ++converted;
            continue;
        }
        case 's':
        case '[': {
            unsigned char set[256];
            char *narrow = NULL;
            wchar_t *wide = NULL;
            int count = 0;
            if (conversion == '[') {
                int invert = 0, i;
                const unsigned char *end;
                if (*f == '^') {
                    invert = 1;
                    ++f;
                }
                memset(set, invert, sizeof(set));
                end = scan_set_end(f);
                for (; f < end; ++f) {
                    if (f[1] == '-' && f + 2 < end && f[2] >= f[0]) {
                        for (i = f[0]; i <= f[2]; ++i)
                            set[i] = (unsigned char)!invert;
                        f += 2;
                    } else {
                        set[*f] = (unsigned char)!invert;
                    }
                }
                if (*f == ']')
                    ++f;
            } else {
                int i;
                for (i = 0; i < 256; ++i)
                    set[i] = (unsigned char)!isspace(i);
            }
            set[0] = set[0] && conversion == '[';
            if (!suppressed) {
                if (length == LONG)
                    wide = va_arg(list, wchar_t *);
                else
                    narrow = va_arg(list, char *);
            }
            while ((width == 0 || count < width) && (c = next(in)) != EOF) {
                if (!set[c]) {
                    back(in, c);
                    break;
                }
                if (wide != NULL)
                    wide[count] = widened(in, c);
                else if (narrow != NULL)
                    narrow[count] = (char)c;
                ++count;
            }
            if (count == 0) {
                if (c == EOF)
                    goto input_failure;
                goto done;
            }
            if (wide != NULL)
                wide[count] = 0;
            else if (narrow != NULL)
                narrow[count] = 0;
            if (!suppressed)
                ++assigned;
            ++converted;
            continue;
        }
        default:
            goto done;
        }
        /* Integers. */
        result = read_integer(in, width, &base, number, sizeof(number));
        if (result < 0)
            goto input_failure;
        if (result == 0)
            goto done;
        if (!suppressed) {
            unsigned long long value = is_signed ? (unsigned long long)strtoll(number, NULL, base)
                                                 : strtoull(number, NULL, base);
            if (conversion == 'p')
                *va_arg(list, void **) = (void *)(size_t)value;
            else
                store_integer(&list, length, is_signed, value);
            ++assigned;
        }
        ++converted;
    }
done:
    va_end(list);
    return assigned;
input_failure:
    va_end(list);
    return converted == 0 && assigned == 0 ? EOF : assigned;
}

int __nt31_vsscanf(const char *text, const char *format, va_list arguments, int *handled)
{
    input in;

    *handled = needs_reader(format);
    if (!*handled)
        return 0;
    in.file = NULL;
    in.text = (const unsigned char *)text;
    in.count = 0;
    return read_formatted(&in, format, arguments);
}

int __nt31_vfscanf(FILE *file, const char *format, va_list arguments, int *handled)
{
    input in;

    *handled = needs_reader(format);
    if (!*handled)
        return 0;
    in.file = file;
    in.text = NULL;
    in.count = 0;
    return read_formatted(&in, format, arguments);
}

int __cdecl sscanf(const char *text, const char *format, ...)
{
    va_list arguments;
    int result;

    va_start(arguments, format);
    result = vsscanf(text, format, arguments);
    va_end(arguments);
    return result;
}

int __cdecl fscanf(FILE *file, const char *format, ...)
{
    va_list arguments;
    int result;

    va_start(arguments, format);
    result = vfscanf(file, format, arguments);
    va_end(arguments);
    return result;
}

int __cdecl scanf(const char *format, ...)
{
    va_list arguments;
    int result;

    va_start(arguments, format);
    result = vfscanf(stdin, format, arguments);
    va_end(arguments);
    return result;
}
