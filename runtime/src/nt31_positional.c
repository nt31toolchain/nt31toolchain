/* _vsprintf_p and _sprintf_p of later C runtimes: printf with positional
   arguments ("%2$s %1$d"). Each conversion names its argument, or none
   does; a format without positions is that of vsnprintf. The arguments are
   read in the order of their numbers, then each conversion is formatted
   alone with snprintf. The result is that of vsnprintf of C99: the length
   of the whole text, also if the buffer is too small. */

#include "nt31_runtime.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ARGUMENTS 64

enum kind { NONE, INT, LONG, LONG_LONG, SIZE, DOUBLE, POINTER };

union value {
    int i;
    long l;
    long long ll;
    size_t z;
    double d;
    void *p;
};

/* One conversion: its text without the position, its argument and the
   arguments of a width or precision "*n$". */
struct conversion {
    const char *start, *end;
    int argument, width_argument, precision_argument;
    enum kind kind;
};

/* Reads "n$" at *text; 0 if there is none. */
static int position(const char **text)
{
    const char *p = *text;
    int n = 0;
    while (*p >= '0' && *p <= '9')
        n = n * 10 + (*p++ - '0');
    if (*p != '$' || n == 0)
        return 0;
    *text = p + 1;
    return n;
}

/* Parses the conversion after '%'; returns the character after it. */
static const char *parse(const char *p, struct conversion *c)
{
    int lengths = 0;
    char size = 0;

    c->argument = position(&p);
    c->width_argument = c->precision_argument = 0;
    while (strchr("-+ #0'", *p) != NULL && *p != 0)
        ++p;
    /* A width or precision "*" needs its position too (-1: none). */
    if (*p == '*') {
        ++p;
        c->width_argument = position(&p);
        if (c->width_argument == 0)
            c->width_argument = -1;
    }
    while (*p >= '0' && *p <= '9')
        ++p;
    if (*p == '.') {
        ++p;
        if (*p == '*') {
            ++p;
            c->precision_argument = position(&p);
            if (c->precision_argument == 0)
                c->precision_argument = -1;
        }
        while (*p >= '0' && *p <= '9')
            ++p;
    }
    for (;; ++p) {
        if (*p == 'l') {
            ++lengths;
            size = 'l';
        } else if (*p == 'h' || *p == 'L' || *p == 'w') {
            size = size ? size : *p;
        } else if (*p == 'z' || *p == 't' || *p == 'j') {
            size = *p;
        } else if (*p == 'I') {
            if (p[1] == '6' && p[2] == '4') {
                size = 'q';
                p += 2;
            } else if (p[1] == '3' && p[2] == '2') {
                size = 'h';
                p += 2;
            } else {
                size = 'z';
            }
        } else {
            break;
        }
    }
    switch (*p) {
    case 'd': case 'i': case 'o': case 'u': case 'x': case 'X':
        c->kind = lengths >= 2 || size == 'q' || size == 'j' ? LONG_LONG
                  : size == 'l' ? LONG : size == 'z' || size == 't' ? SIZE : INT;
        break;
    case 'c': case 'C':
        c->kind = INT;
        break;
    case 'e': case 'E': case 'f': case 'F': case 'g': case 'G': case 'a': case 'A':
        c->kind = DOUBLE;
        break;
    case 's': case 'S': case 'p': case 'n': case 'Z':
        c->kind = POINTER;
        break;
    default:
        c->kind = NONE;
        return *p ? p + 1 : p;
    }
    return p + 1;
}

/* Appends text to the output, as far as the buffer has room. */
static void put(char *buffer, size_t size, size_t *length, const char *text, size_t count)
{
    if (*length < size) {
        size_t room = size - *length - 1;
        memcpy(buffer + *length, text, count < room ? count : room);
    }
    *length += count;
}

int _vsprintf_p(char *buffer, size_t size, const char *format, va_list arguments)
{
    struct conversion conversions[MAX_ARGUMENTS];
    enum kind kinds[MAX_ARGUMENTS + 1];
    union value values[MAX_ARGUMENTS + 1];
    int count = 0, highest = 0, i;
    size_t length = 0;
    const char *p;

    /* The conversions and the kinds of the arguments by their numbers. */
    memset(kinds, 0, sizeof(kinds));
    for (p = format; *p != 0;) {
        struct conversion *c;
        if (*p++ != '%')
            continue;
        if (*p == '%') {
            ++p;
            continue;
        }
        if (count == MAX_ARGUMENTS)
            return -1;
        c = &conversions[count++];
        c->start = p - 1;
        p = parse(p, c);
        c->end = p;
        if (c->argument == 0) {
            /* No positions: the format of vsnprintf. Positions only for
               some conversions are an error. */
            if (count > 1)
                return -1;
            return vsnprintf(buffer, size, format, arguments);
        }
        if (c->argument > MAX_ARGUMENTS || c->width_argument > MAX_ARGUMENTS || c->width_argument < 0 ||
            c->precision_argument > MAX_ARGUMENTS || c->precision_argument < 0 || c->kind == NONE)
            return -1;
        kinds[c->argument] = c->kind;
        if (c->width_argument)
            kinds[c->width_argument] = INT;
        if (c->precision_argument)
            kinds[c->precision_argument] = INT;
        if (c->argument > highest)
            highest = c->argument;
        if (c->width_argument > highest)
            highest = c->width_argument;
        if (c->precision_argument > highest)
            highest = c->precision_argument;
    }
    if (count == 0)
        return vsnprintf(buffer, size, format, arguments);
    for (i = 1; i <= highest; ++i) {
        switch (kinds[i]) {
        case INT: values[i].i = va_arg(arguments, int); break;
        case LONG: values[i].l = va_arg(arguments, long); break;
        case LONG_LONG: values[i].ll = va_arg(arguments, long long); break;
        case SIZE: values[i].z = va_arg(arguments, size_t); break;
        case DOUBLE: values[i].d = va_arg(arguments, double); break;
        case POINTER: values[i].p = va_arg(arguments, void *); break;
        default: return -1; /* an argument that no conversion names */
        }
    }

    /* The text: each conversion without its positions. */
    p = format;
    for (i = 0; i < count; ++i) {
        const struct conversion *c = &conversions[i];
        char spec[64], piece[512];
        const char *s = c->start + 1;
        size_t n = 0;
        int written;

        /* The literal text before the conversion, with "%%" as "%". */
        while (p < c->start) {
            if (p[0] == '%' && p[1] == '%') {
                put(buffer, size, &length, "%", 1);
                p += 2;
            } else {
                put(buffer, size, &length, p++, 1);
            }
        }
        spec[n++] = '%';
        while (*s != '$')
            ++s;
        for (++s; s < c->end && n < sizeof(spec) - 16; ++s) {
            if (*s == '*') {
                int value = values[spec[n - 1] == '.' ? c->precision_argument : c->width_argument].i;
                n += (size_t)sprintf(spec + n, "%d", value);
                while (s[1] >= '0' && s[1] <= '9')
                    ++s;
                if (s[1] == '$')
                    ++s;
            } else {
                spec[n++] = *s;
            }
        }
        spec[n] = 0;
        switch (c->kind) {
        case INT: written = snprintf(piece, sizeof(piece), spec, values[c->argument].i); break;
        case LONG: written = snprintf(piece, sizeof(piece), spec, values[c->argument].l); break;
        case LONG_LONG: written = snprintf(piece, sizeof(piece), spec, values[c->argument].ll); break;
        case SIZE: written = snprintf(piece, sizeof(piece), spec, values[c->argument].z); break;
        case DOUBLE: written = snprintf(piece, sizeof(piece), spec, values[c->argument].d); break;
        default: written = snprintf(piece, sizeof(piece), spec, values[c->argument].p); break;
        }
        if (written < 0)
            return -1;
        if ((size_t)written < sizeof(piece)) {
            put(buffer, size, &length, piece, (size_t)written);
        } else if (c->kind != POINTER) {
            return -1;
        } else {
            /* A long string: format it again into the output. */
            char *large = (char *)malloc((size_t)written + 1);
            if (large == NULL)
                return -1;
            snprintf(large, (size_t)written + 1, spec, values[c->argument].p);
            put(buffer, size, &length, large, (size_t)written);
            free(large);
        }
        p = c->end;
    }
    while (*p != 0) {
        if (p[0] == '%' && p[1] == '%') {
            put(buffer, size, &length, "%", 1);
            p += 2;
        } else {
            put(buffer, size, &length, p++, 1);
        }
    }
    if (size > 0)
        buffer[length < size ? length : size - 1] = 0;
    return (int)length;
}

int _sprintf_p(char *buffer, size_t size, const char *format, ...)
{
    va_list arguments;
    int result;

    va_start(arguments, format);
    result = _vsprintf_p(buffer, size, format, arguments);
    va_end(arguments);
    return result;
}
