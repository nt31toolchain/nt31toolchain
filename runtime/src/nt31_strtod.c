/* strtod, atof and wcstod as C99 has them: correct rounding, "inf", "nan",
   hexadecimal numbers, and ERANGE for a result that is out of range. The
   functions of the runtime of 1993 know decimal numbers only and do not
   round correctly. nt31_runtime.h gives the names of the functions of this
   file to strtod, atof and wcstod; strtof, strtold and their wide forms
   (nt31_runtime.c) call them.

   The decimal conversion is that of the library Ryu (third_party/ryu), which
   takes 17 significant digits. A number with more digits is cut there: its
   result can differ from the correctly rounded one by one unit in the last
   place, if the digits that were cut decide a tie. */
#include "nt31_runtime.h"

#include <windows.h>

#include <errno.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#undef strtod
#undef atof
#undef wcstod

/* Ryu, with the names that it has in this library. */
int __nt31_ryu_s2d_n(const char *buffer, const int length, double *result);

static int is_space(int c) { return c == ' ' || (c >= '\t' && c <= '\r'); }
static int lower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
static int is_digit(int c) { return c >= '0' && c <= '9'; }

static int hex_value(int c)
{
    if (is_digit(c))
        return c - '0';
    c = lower(c);
    return c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
}

static int matches(const char *text, const char *word)
{
    int length = 0;

    while (word[length] != 0 && lower((unsigned char)text[length]) == word[length])
        ++length;
    return word[length] == 0 ? length : 0;
}

static double bits_to_double(unsigned long long bits)
{
    union { unsigned long long bits; double value; } raw;

    raw.bits = bits;
    return raw.value;
}

/* A decimal exponent "e<sign><digits>" (or the binary one with 'p'); the
   text position moves only if there are digits. The value is limited, so
   that sums with it do not overflow. */
static int exponent_part(const char **text, int letter)
{
    const char *p = *text;
    int negative = 0, value = 0;

    if (lower((unsigned char)*p) != letter)
        return 0;
    ++p;
    if (*p == '+' || *p == '-')
        negative = *p++ == '-';
    if (!is_digit((unsigned char)*p))
        return 0;
    for (; is_digit((unsigned char)*p); ++p)
        if (value < 100000)
            value = value * 10 + (*p - '0');
    *text = p;
    return negative ? -value : value;
}

/* The digits of a hexadecimal number behind "0x"; NULL if there is none. */
static const char *hexadecimal(const char *p, double *result)
{
    unsigned long long mantissa = 0;
    int exponent = 0, digits = 0, sticky = 0, seen_point = 0, value;
    double number;

    for (;; ++p) {
        if (*p == '.' && !seen_point) {
            seen_point = 1;
            continue;
        }
        value = hex_value((unsigned char)*p);
        if (value < 0)
            break;
        ++digits;
        if (mantissa >> 60) {
            /* No room: the digit only says if the number is exact. */
            sticky |= value != 0;
            if (!seen_point)
                exponent += 4;
        } else {
            mantissa = (mantissa << 4) | (unsigned)value;
            if (seen_point)
                exponent -= 4;
        }
    }
    if (digits == 0)
        return NULL;
    exponent += exponent_part(&p, 'p');
    /* The lowest bit takes the part that was cut: the conversion to double
       then rounds as for the complete number. */
    number = (double)(mantissa | (unsigned)sticky);
    *result = mantissa == 0 ? 0.0 : ldexp(number, exponent);
    return p;
}

/* A decimal number; NULL if the text has no digit. */
static const char *decimal(const char *p, double *result)
{
    char digits[40];
    int count = 0, exponent = 0, any = 0, seen_point = 0, length;

    for (;; ++p) {
        if (*p == '.' && !seen_point) {
            seen_point = 1;
            continue;
        }
        if (!is_digit((unsigned char)*p))
            break;
        any = 1;
        if (count == 0 && *p == '0') {
            /* A zero ahead of the first digit that counts. */
            if (seen_point)
                --exponent;
            continue;
        }
        if (count < 17) {
            digits[count++] = *p;
            if (seen_point)
                --exponent;
        } else if (!seen_point) {
            ++exponent;
        }
    }
    if (!any)
        return NULL;
    exponent += exponent_part(&p, 'e');
    if (count == 0) {
        *result = 0.0;
        return p;
    }
    if (exponent + count > 310) {
        *result = HUGE_VAL;
    } else if (exponent + count < -330) {
        *result = 0.0;
    } else {
        digits[count] = 'e';
        length = count + 1;
        if (exponent < 0) {
            digits[length++] = '-';
            exponent = -exponent;
        }
        digits[length++] = (char)('0' + exponent / 100);
        digits[length++] = (char)('0' + exponent / 10 % 10);
        digits[length++] = (char)('0' + exponent % 10);
        if (__nt31_ryu_s2d_n(digits, length, result) != 0)
            *result = 0.0;
    }
    if (*result == 0.0 || *result == HUGE_VAL)
        errno = ERANGE;
    return p;
}

double __nt31_strtod(const char *text, char **end)
{
    const char *p = text, *after = NULL;
    double result = 0.0;
    int negative = 0, length;

    while (is_space((unsigned char)*p))
        ++p;
    if (*p == '+' || *p == '-')
        negative = *p++ == '-';

    if ((length = matches(p, "infinity")) != 0 || (length = matches(p, "inf")) != 0) {
        result = HUGE_VAL;
        after = p + length;
    } else if ((length = matches(p, "nan")) != 0) {
        result = bits_to_double(0x7ff8000000000000ULL);
        after = p + length;
        if (*after == '(') {
            /* "nan(<letters, digits, underscores>)" */
            const char *q = after + 1;
            while (is_digit((unsigned char)*q) || (lower((unsigned char)*q) >= 'a' && lower((unsigned char)*q) <= 'z') ||
                   *q == '_')
                ++q;
            if (*q == ')')
                after = q + 1;
        }
    } else {
        if (p[0] == '0' && lower((unsigned char)p[1]) == 'x')
            after = hexadecimal(p + 2, &result);
        /* "0x" without a hexadecimal digit is the number 0 and the letter x. */
        if (after == NULL)
            after = decimal(p, &result);
    }
    if (after == NULL) {
        if (end != NULL)
            *end = (char *)text;
        return 0.0;
    }
    if (end != NULL)
        *end = (char *)after;
    return negative ? -result : result;
}

double __nt31_atof(const char *text) { return __nt31_strtod(text, NULL); }

/* The wide form: a number has characters of ASCII only. */
double __nt31_wcstod(const wchar_t *text, wchar_t **end)
{
    char stack_buffer[128], *narrow = stack_buffer, *narrow_end;
    size_t length = 0, i;
    double result;

    while (text[length] != 0 && text[length] < 128)
        ++length;
    if (length >= sizeof(stack_buffer)) {
        narrow = (char *)HeapAlloc(GetProcessHeap(), 0, length + 1);
        if (narrow == NULL) {
            if (end != NULL)
                *end = (wchar_t *)text;
            return 0.0;
        }
    }
    for (i = 0; i < length; ++i)
        narrow[i] = (char)text[i];
    narrow[length] = 0;
    result = __nt31_strtod(narrow, &narrow_end);
    if (end != NULL)
        *end = (wchar_t *)text + (narrow_end - narrow);
    if (narrow != stack_buffer)
        HeapFree(GetProcessHeap(), 0, narrow);
    return result;
}
