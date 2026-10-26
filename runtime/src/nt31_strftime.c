/* strftime with the conversions of C99. The function of the runtime of 1993
   has those of C89 (a A b B c d H I j m M p S U w W x X y Y Z); this one
   makes the other ones itself (C D e F g G h n r R t T u V z, and the
   modifiers E and O, which have no other form in the locales of this
   runtime) and passes the first group to the runtime, one at a time. In
   the "C" locale, %c has the form of C99 and not that of the runtime.
   nt31_runtime.h gives strftime the name of this function. */
#include "nt31_runtime.h"

#include <locale.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#undef strftime
size_t __cdecl strftime(char *buffer, size_t size, const char *format, const struct tm *time);

typedef struct {
    char *buffer;
    size_t size, length;
    int overflow;
} Target;

static void add(Target *target, const char *text, size_t length)
{
    if (target->length + length >= target->size) {
        target->overflow = 1;
        return;
    }
    memcpy(target->buffer + target->length, text, length);
    target->length += length;
}

static void add_number(Target *target, int value, int width, char fill)
{
    char text[16];
    int length = 0, negative = value < 0;
    unsigned magnitude = negative ? 0u - (unsigned)value : (unsigned)value;

    do {
        text[sizeof(text) - ++length] = (char)('0' + magnitude % 10);
        magnitude /= 10;
    } while (magnitude != 0);
    while (length < width - negative)
        text[sizeof(text) - ++length] = fill;
    if (negative)
        text[sizeof(text) - ++length] = '-';
    add(target, text + sizeof(text) - length, (size_t)length);
}

static int is_leap(int year) { return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0); }

/* The week of ISO 8601 (the week with the first Thursday of the year is
   week 1; weeks start on Monday) and the year that the week belongs to. */
static int iso_week(const struct tm *time, int *year)
{
    int weekday = (time->tm_wday + 6) % 7; /* Monday = 0 */
    int week = (time->tm_yday - weekday + 10) / 7;

    *year = time->tm_year + 1900;
    if (week < 1) {
        /* The last week of the year before: 53 if that year started on a
           Thursday, or on a Wednesday and was a leap year. */
        int first = (weekday - time->tm_yday % 7 + 7) % 7; /* weekday of 1 January */
        int before = (first - (is_leap(*year - 1) ? 2 : 1) + 7) % 7;

        --*year;
        return before == 3 || (before == 2 && is_leap(*year)) ? 53 : 52;
    }
    if (week == 53) {
        int first = (weekday - time->tm_yday % 7 + 7) % 7;

        if (!(first == 3 || (first == 2 && is_leap(*year)))) {
            ++*year;
            return 1;
        }
    }
    return week;
}

/* One conversion of C89 with the function of the runtime. A space ahead of
   the conversion makes the result different from that of a failure. */
static void add_native(Target *target, char conversion, const struct tm *time)
{
    char format[4], text[128];
    size_t length;

    format[0] = ' ';
    format[1] = '%';
    format[2] = conversion;
    format[3] = 0;
    length = strftime(text, sizeof(text), format, time);
    if (length > 1)
        add(target, text + 1, length - 1);
}

size_t __nt31_strftime(char *buffer, size_t size, const char *format, const struct tm *time)
{
    Target target;
    const char *f, *locale;
    char text[64];
    int year, offset;

    if (size == 0)
        return 0;
    target.buffer = buffer;
    target.size = size;
    target.length = 0;
    target.overflow = 0;
    for (f = format; *f != 0 && !target.overflow; ++f) {
        if (*f != '%') {
            add(&target, f, 1);
            continue;
        }
        ++f;
        if ((*f == 'E' || *f == 'O') && f[1] != 0)
            ++f;
        switch (*f) {
        case 0:
            --f;
            break;
        case '%': add(&target, "%", 1); break;
        case 'n': add(&target, "\n", 1); break;
        case 't': add(&target, "\t", 1); break;
        case 'C': add_number(&target, (time->tm_year + 1900) / 100, 2, '0'); break;
        case 'e': add_number(&target, time->tm_mday, 2, ' '); break;
        case 'h': add_native(&target, 'b', time); break;
        case 'u': add_number(&target, time->tm_wday == 0 ? 7 : time->tm_wday, 1, '0'); break;
        case 'V': add_number(&target, iso_week(time, &year), 2, '0'); break;
        case 'G':
            iso_week(time, &year);
            add_number(&target, year, 4, '0');
            break;
        case 'g':
            iso_week(time, &year);
            add_number(&target, year % 100, 2, '0');
            break;
        case 'D':
            add_number(&target, time->tm_mon + 1, 2, '0');
            add(&target, "/", 1);
            add_number(&target, time->tm_mday, 2, '0');
            add(&target, "/", 1);
            add_number(&target, time->tm_year % 100, 2, '0');
            break;
        case 'F':
            add_number(&target, time->tm_year + 1900, 4, '0');
            add(&target, "-", 1);
            add_number(&target, time->tm_mon + 1, 2, '0');
            add(&target, "-", 1);
            add_number(&target, time->tm_mday, 2, '0');
            break;
        case 'R':
        case 'T':
            add_number(&target, time->tm_hour, 2, '0');
            add(&target, ":", 1);
            add_number(&target, time->tm_min, 2, '0');
            if (*f == 'T') {
                add(&target, ":", 1);
                add_number(&target, time->tm_sec, 2, '0');
            }
            break;
        case 'r':
            add_number(&target, time->tm_hour % 12 == 0 ? 12 : time->tm_hour % 12, 2, '0');
            add(&target, ":", 1);
            add_number(&target, time->tm_min, 2, '0');
            add(&target, ":", 1);
            add_number(&target, time->tm_sec, 2, '0');
            add(&target, " ", 1);
            add_native(&target, 'p', time);
            break;
        case 'c':
            locale = setlocale(LC_TIME, NULL);
            if (locale != NULL && strcmp(locale, "C") == 0)
                add(&target, text, __nt31_strftime(text, sizeof(text), "%a %b %e %H:%M:%S %Y", time));
            else
                add_native(&target, 'c', time);
            break;
        case 'z':
            /* The offset from UTC as +hhmm; nothing if it is not known. */
            if (time->tm_isdst < 0)
                break;
            _tzset();
            offset = -(int)_timezone / 60 + (time->tm_isdst > 0 ? 60 : 0);
            add(&target, offset < 0 ? "-" : "+", 1);
            if (offset < 0)
                offset = -offset;
            add_number(&target, offset / 60, 2, '0');
            add_number(&target, offset % 60, 2, '0');
            break;
        default:
            add_native(&target, *f, time);
            break;
        }
    }
    if (target.overflow) {
        buffer[0] = 0;
        return 0;
    }
    buffer[target.length] = 0;
    return target.length;
}
