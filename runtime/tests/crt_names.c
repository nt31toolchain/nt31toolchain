/* Functions of later C runtimes that the run-time library adds to the
   runtime of 1993: bounds-checked string functions, 64-bit conversions,
   wide memory functions, the environment, temporary files, time, and the
   names of C99 and C11 (<stdlib.h>, <wchar.h>, <wctype.h>, <uchar.h>, the
   v forms of scanf). */
#include <errno.h>
#include <fcntl.h>
#include <intrin.h>
#include <io.h>
#include <locale.h>
#include <inttypes.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <share.h>
#include <windows.h>

#include <stddef.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <time.h>
#include <uchar.h>
#include <wchar.h>
#include <wctype.h>

#include "nt31_munit.h"

TEST(bounds_checked_copies)
{
    char text[8];
    wchar_t wide[8];

    munit_assert_int(strcpy_s(text, sizeof(text), "seven77"), ==, 0);
    munit_assert_string_equal(text, "seven77");
    /* A text that has no room: an error, and the target is an empty text. */
    munit_assert_int(strcpy_s(text, sizeof(text), "eight888"), !=, 0);
    munit_assert_int(text[0], ==, 0);
    munit_assert_int(strncpy_s(text, sizeof(text), "abcdefghij", 3), ==, 0);
    munit_assert_string_equal(text, "abc");
    munit_assert_int(strcat_s(text, sizeof(text), "def"), ==, 0);
    munit_assert_string_equal(text, "abcdef");
    munit_assert_int(strcat_s(text, sizeof(text), "ghi"), !=, 0);
    munit_assert_int(wcscpy_s(wide, 8, L"wide"), ==, 0);
    munit_assert_int(wcscat_s(wide, 8, L"12"), ==, 0);
    munit_assert_int(wcscmp(wide, L"wide12"), ==, 0);
    munit_assert_int(memcpy_s(text, sizeof(text), "xy", 2), ==, 0);
    munit_assert_int(memcpy_s(text, 1, "xy", 2), !=, 0);
    munit_assert_size(strnlen("abc", 2), ==, 2);
    munit_assert_size(strnlen("abc", 10), ==, 3);
    munit_assert_size(wcsnlen(L"abc", 10), ==, 3);
}

TEST(formatted_output_with_size)
{
    char text[8];

    munit_assert_int(sprintf_s(text, sizeof(text), "%d-%s", 12, "ab"), ==, 5);
    munit_assert_string_equal(text, "12-ab");
    munit_assert_int(_snprintf_s(text, sizeof(text), _TRUNCATE, "%s", "longer than the buffer"), ==, -1);
    munit_assert_string_equal(text, "longer ");
}

TEST(tokens)
{
    wchar_t text[] = L"one,two;;three", *context = NULL, *token;

    token = wcstok_s(text, L",;", &context);
    munit_assert_int(wcscmp(token, L"one"), ==, 0);
    token = wcstok_s(NULL, L",;", &context);
    munit_assert_int(wcscmp(token, L"two"), ==, 0);
    token = wcstok_s(NULL, L",;", &context);
    munit_assert_int(wcscmp(token, L"three"), ==, 0);
    munit_assert_null(wcstok_s(NULL, L",;", &context));
}

/* _mkgmtime: a time in UTC, also with fields out of their range. */
TEST(time_in_utc)
{
    struct tm time = {0};
    time.tm_year = 126; /* 2026 */
    time.tm_mon = 1;
    time.tm_mday = 29;  /* 2026-03-01 */
    time.tm_hour = 12;
    munit_assert_long(_mkgmtime(&time), ==, 1772366400L);
    munit_assert_int(time.tm_mon, ==, 2);
    munit_assert_int(time.tm_mday, ==, 1);
    time.tm_year = 100; time.tm_mon = 1; time.tm_mday = 29; time.tm_hour = 0; /* 2000-02-29 */
    munit_assert_long(_mkgmtime(&time), ==, 951782400L);
    time.tm_year = 69;
    munit_assert_long(_mkgmtime(&time), ==, -1L);
}

int old_name_fileno(void);
int stat_of_file(const char *path, long *size);
int sharing_mode_deny_none(void);

/* POSIX names of the C runtime that a program defines as macros. */
TEST(old_names_as_macros)
{
    munit_assert_int(old_name_fileno(), ==, 1);
}

/* struct stat before and after <sys/stat.h> (crt_stat.c). */
TEST(stat_structure)
{
    FILE *file = fopen("crt_stat.tmp", "wb");
    long size = 0;
    munit_assert_not_null(file);
    fputs("12345", file);
    fclose(file);
    munit_assert_int(stat_of_file("crt_stat.tmp", &size), ==, 0);
    munit_assert_long(size, ==, 5);
    remove("crt_stat.tmp");
}

TEST(numbers_of_64_bits)
{
    char *end;

    munit_assert_true(strtoull("18446744073709551615", &end, 10) == 18446744073709551615ULL && *end == 0);
    munit_assert_true(strtoll("-9223372036854775807", NULL, 10) == -9223372036854775807LL);
    munit_assert_true(_strtoi64("0x100000000", NULL, 0) == 0x100000000LL);
    munit_assert_true(_atoi64("-5000000000x") == -5000000000LL);
    munit_assert_true(_strtoui64("ffffffffffffffff", NULL, 16) == 0xffffffffffffffffULL);
    munit_assert_true(_wcstoi64(L"-5000000000", NULL, 10) == -5000000000LL);
    munit_assert_true(_byteswap_ushort(0x1234) == 0x3412 && _byteswap_ulong(0x12345678UL) == 0x78563412UL);
    munit_assert_true(_byteswap_uint64(0x0102030405060708ULL) == 0x0807060504030201ULL);
    munit_assert_true(_I64_MAX == 9223372036854775807LL && _UI64_MAX == 18446744073709551615ULL);
}

/* The rules of the C standard for the conversion of text to integers. */
TEST(integer_parsing)
{
    char *end;
    wchar_t *wide_end;

    errno = 0;
    munit_assert_true(strtoll("9223372036854775808", &end, 10) == 9223372036854775807LL && errno == ERANGE && *end == 0);
    errno = 0;
    munit_assert_true(strtoll("-9223372036854775809", NULL, 10) == -9223372036854775807LL - 1 && errno == ERANGE);
    errno = 0;
    munit_assert_true(strtoll("-9223372036854775808", NULL, 10) == -9223372036854775807LL - 1 && errno == 0);
    errno = 0;
    munit_assert_true(strtoull("18446744073709551616", NULL, 10) == 18446744073709551615ULL && errno == ERANGE);
    munit_assert_true(strtoull("-1", NULL, 10) == 18446744073709551615ULL);

    /* No number: the end is the start of the text. */
    munit_assert_true(strtoll("", &end, 10) == 0 && *end == 0);
    munit_assert_true(strtoll("  - 8", &end, 10) == 0 && end[0] == ' ' && end[2] == '-');
    munit_assert_true(strtoll("  +", &end, 10) == 0 && end[0] == ' ');
    munit_assert_true(strtoll("\t\n\v\f\r 42x", &end, 10) == 42 && *end == 'x');

    /* The prefix of the base counts only with a digit behind it. */
    munit_assert_true(strtoll("0x", &end, 16) == 0 && *end == 'x');
    munit_assert_true(strtoll("0x1f", &end, 0) == 31 && *end == 0);
    munit_assert_true(strtoll("017", &end, 0) == 15 && *end == 0);
    munit_assert_true(strtoll("z", &end, 36) == 35 && *end == 0);
    munit_assert_true(strtoull("0xFFFFFFFFFFFFFFFF", &end, 16) == 0xFFFFFFFFFFFFFFFFULL && *end == 0);

    munit_assert_true(wcstoll(L" -12ab", &wide_end, 10) == -12 && *wide_end == L'a');
    errno = 0;
    munit_assert_true(wcstoull(L"99999999999999999999", NULL, 10) == 18446744073709551615ULL && errno == ERANGE);
}

/* strtod of C99. */
TEST(floating_point_parsing)
{
    union { double value; unsigned long long bits; } number;
    char *end;
    wchar_t *wide_end;

    munit_assert_true(strtod("1.5", &end) == 1.5 && *end == 0);
    munit_assert_true(strtod("  -0.001e3x", &end) == -1.0 && *end == 'x');
    munit_assert_true(strtod(".5", NULL) == 0.5 && strtod("5.", NULL) == 5.0 && strtod("1e2", NULL) == 100.0);
    munit_assert_true(strtod("1e", &end) == 1.0 && *end == 'e');
    munit_assert_true(strtod("abc", &end) == 0.0 && *end == 'a');
    munit_assert_true(strtod("", &end) == 0.0 && strtod(" .", &end) == 0.0 && *end == ' ');
    munit_assert_true(atof("2.25") == 2.25);

    /* Correct rounding: the nearest numbers of these texts. */
    number.value = strtod("0.1", NULL);
    munit_assert_true(number.bits == 0x3fb999999999999aULL);
    number.value = strtod("1.7976931348623157e308", NULL);
    munit_assert_true(number.bits == 0x7fefffffffffffffULL);
    number.value = strtod("4.9406564584124654e-324", NULL);
    munit_assert_true(number.bits == 1);
    number.value = strtod("9007199254740993", NULL);
    munit_assert_true(number.bits == 0x4340000000000000ULL);
    number.value = strtod("123456789012345678901234567890", NULL);
    /* More than 17 digits: at most one unit in the last place from the
       nearest number. */
    munit_assert_true(number.value >= 1.2345678901234566e29 && number.value <= 1.2345678901234570e29);
    number.value = strtod("0.000000000000000000000000000001", NULL);
    munit_assert_true(number.value == 1e-30);
    number.value = strtod("-0.0", NULL);
    munit_assert_true(number.bits == 0x8000000000000000ULL);

    /* Out of range. */
    errno = 0;
    munit_assert_true(strtod("1e999", NULL) == HUGE_VAL && errno == ERANGE);
    errno = 0;
    munit_assert_true(strtod("-1e999", NULL) == -HUGE_VAL && errno == ERANGE);
    errno = 0;
    munit_assert_true(strtod("1e-999", NULL) == 0.0 && errno == ERANGE);
    errno = 0;
    munit_assert_true(strtod("0e999", NULL) == 0.0 && errno == 0);
    errno = 0;
    munit_assert_true(isinf(strtof("1e60", NULL)) && errno == ERANGE);
    errno = 0;
    munit_assert_true(strtof("1e-60", NULL) == 0.0f && errno == ERANGE);
    errno = 0;
    munit_assert_true(strtof("1e30", NULL) == 1e30f && errno == 0);

    /* Infinity, not-a-number, hexadecimal numbers. */
    munit_assert_true(strtod("inf", &end) == HUGE_VAL && *end == 0);
    munit_assert_true(strtod("-INFINITY!", &end) == -HUGE_VAL && *end == '!');
    number.value = strtod("nan", &end);
    munit_assert_true(number.value != number.value && *end == 0);
    number.value = strtod("NaN(abc_1))", &end);
    munit_assert_true(number.value != number.value && *end == ')');
    munit_assert_true(strtod("0x1p4", &end) == 16.0 && *end == 0);
    munit_assert_true(strtod("0x1.8p1", NULL) == 3.0 && strtod("-0xA.8", NULL) == -10.5);
    munit_assert_true(strtod("0x", &end) == 0.0 && *end == 'x');

    munit_assert_true(strtof("0.5", NULL) == 0.5f && strtold("0.25", NULL) == 0.25L);
    munit_assert_true(wcstod(L" 12.5e1z", &wide_end) == 125.0 && *wide_end == L'z');
    munit_assert_true(wcstof(L"inf", NULL) > 3.4e38f);
}

/* The conversions of C99 in strftime. */
TEST(time_formats)
{
    struct tm time;
    char text[128];

    memset(&time, 0, sizeof(time));
    time.tm_year = 109; /* Saturday 2 May 2009, 13:03:06, day 121 of the year */
    time.tm_mon = 4;
    time.tm_mday = 2;
    time.tm_hour = 13;
    time.tm_min = 3;
    time.tm_sec = 6;
    time.tm_wday = 6;
    time.tm_yday = 121;
    time.tm_isdst = -1;
    munit_assert_size(strftime(text, sizeof(text), "%C|%D|%e|%F|%h|%R|%T|%u|%V|%G|%g|%Om|%Ey|%n%t|%%|%r", &time), >, 0);
    munit_assert_string_equal(text, "20|05/02/09| 2|2009-05-02|May|13:03|13:03:06|6|18|2009|09|05|09|\n\t|%|01:03:06 PM");
    munit_assert_size(strftime(text, sizeof(text), "%Y-%m-%d %H:%M:%S %a %j", &time), ==, 27);
    munit_assert_string_equal(text, "2009-05-02 13:03:06 Sat 122");
    strftime(text, sizeof(text), "%c", &time);
    munit_assert_string_equal(text, "Sat May  2 13:03:06 2009");
    /* The text does not fit. */
    munit_assert_size(strftime(text, 5, "%F", &time), ==, 0);

    /* Friday 1 January 2021 is in week 53 of 2020; Monday 31 December 2018
       is in week 1 of 2019. */
    time.tm_year = 121, time.tm_mon = 0, time.tm_mday = 1, time.tm_wday = 5, time.tm_yday = 0;
    strftime(text, sizeof(text), "%G-W%V-%u", &time);
    munit_assert_string_equal(text, "2020-W53-5");
    time.tm_year = 118, time.tm_mon = 11, time.tm_mday = 31, time.tm_wday = 1, time.tm_yday = 364;
    strftime(text, sizeof(text), "%G-W%V-%u", &time);
    munit_assert_string_equal(text, "2019-W01-1");
}

TEST(wide_memory)
{
    wchar_t from[4] = L"abc", to[4], filled[3];

    munit_assert_ptr_equal(wmemcpy(to, from, 4), to);
    munit_assert_int(wmemcmp(to, from, 4), ==, 0);
    wmemset(filled, L'x', 3);
    munit_assert_true(filled[0] == L'x' && filled[2] == L'x');
    munit_assert_int(wmemcmp(L"abd", L"abc", 3), >, 0);
    munit_assert_ptr_equal(wmemchr(from, L'c', 3), from + 2);
    wmemmove(from + 1, from, 2);
    munit_assert_true(from[1] == L'a' && from[2] == L'b');
}

TEST(environment)
{
    char value[32], *copy = NULL;
    size_t needed = 0;
    wchar_t **entry;
    int found = 0;

    munit_assert_int(_putenv_s("NT31_CRT_NAMES", "value"), ==, 0);
    munit_assert_int(getenv_s(&needed, value, sizeof(value), "NT31_CRT_NAMES"), ==, 0);
    munit_assert_size(needed, ==, 6);
    munit_assert_string_equal(value, "value");
    munit_assert_int(getenv_s(&needed, value, 2, "NT31_CRT_NAMES"), !=, 0);
    munit_assert_int(getenv_s(&needed, NULL, 0, "NT31_NO_SUCH_NAME"), ==, 0);
    munit_assert_size(needed, ==, 0);
    munit_assert_int(_dupenv_s(&copy, &needed, "NT31_CRT_NAMES"), ==, 0);
    munit_assert_string_equal(copy, "value");
    free(copy);
    munit_assert_int(wcscmp(_wgetenv(L"NT31_CRT_NAMES"), L"value"), ==, 0);
    /* The wide table has the variable, and no entry of the system that
       begins with "=". */
    for (entry = _wenviron; *entry != NULL; ++entry) {
        munit_assert_true((*entry)[0] != L'=');
        if (wcscmp(*entry, L"NT31_CRT_NAMES=value") == 0)
            found = 1;
    }
    munit_assert_int(found, ==, 1);
}

TEST(environment_strings_of_the_caller)
{
    char assignment[64], value[64];

    /* _putenv keeps no pointer to the string of the caller. */
    strcpy(assignment, "NT31_PUTENV=first");
    munit_assert_int(_putenv(assignment), ==, 0);
    strcpy(assignment, "XXXXXXXXXXXXXXXXXXXXXXXX");
    munit_assert_string_equal(getenv("NT31_PUTENV"), "first");
    strcpy(assignment, "NT31_PUTENV=");
    munit_assert_int(_putenv(assignment), ==, 0);
    munit_assert_null(getenv("NT31_PUTENV"));
    munit_assert_int(GetEnvironmentVariableA("NT31_PUTENV", value, sizeof(value)), ==, 0);
}

TEST(temporary_file)
{
    FILE *file = NULL;
    char line[16];

    munit_assert_int(tmpfile_s(&file), ==, 0);
    munit_assert_not_null(file);
    munit_assert_int(fputs("kept\n", file), >=, 0);
    rewind(file);
    munit_assert_not_null(fgets(line, sizeof(line), file));
    munit_assert_string_equal(line, "kept\n");
    fclose(file);
    munit_assert_int(tmpfile_s(NULL), ==, EINVAL);
}

/* tmpfile and tmpnam use the directory for temporary files. */
TEST(temporary_names)
{
    char first[L_tmpnam], second[L_tmpnam], directory[MAX_PATH];
    FILE *file = tmpfile();

    munit_assert_not_null(file);
    munit_assert_int(fputs("x", file), >=, 0);
    fclose(file);
    munit_assert_ptr_equal(tmpnam(first), first);
    munit_assert_not_null(tmpnam(second));
    munit_assert_string_not_equal(first, second);
    munit_assert_size(GetTempPathA(sizeof(directory), directory), >, 0);
    munit_assert_memory_equal(strlen(directory), first, directory);
    file = fopen(first, "w");
    munit_assert_not_null(file);
    fclose(file);
    munit_assert_int(remove(first), ==, 0);
}

static int __cdecl compare_scaled(void *context, const void *a, const void *b)
{
    int scale = *(int *)context;
    int left = *(const int *)a * scale, right = *(const int *)b * scale;

    return (left > right) - (left < right);
}

TEST(sort_and_search_with_context)
{
    int values[257], descending = -1, ascending = 1, key, i;
    unsigned seed = 12345;

    for (i = 0; i < 257; ++i) {
        seed = seed * 1103515245u + 12345u;
        values[i] = (int)((seed >> 8) % 100);
    }
    qsort_s(values, 257, sizeof(values[0]), compare_scaled, &descending);
    for (i = 1; i < 257; ++i)
        munit_assert_int(values[i - 1], >=, values[i]);
    qsort_s(values, 257, sizeof(values[0]), compare_scaled, &ascending);
    for (i = 1; i < 257; ++i)
        munit_assert_int(values[i - 1], <=, values[i]);
    key = values[200];
    munit_assert_int(*(int *)bsearch_s(&key, values, 257, sizeof(values[0]), compare_scaled, &ascending), ==, key);
    key = 1000;
    munit_assert_null(bsearch_s(&key, values, 257, sizeof(values[0]), compare_scaled, &ascending));
    qsort_s(values, 0, sizeof(values[0]), compare_scaled, &ascending);
}

/* A library that was built for a later runtime reads these structures. */
TEST(file_status_layout_of_later_runtimes)
{
    munit_assert_size(offsetof(struct _stati64, st_size), ==, 24);
    munit_assert_size(offsetof(struct _stati64, st_atime), ==, 32);
    munit_assert_size(offsetof(struct _stati64, st_ctime), ==, 40);
    munit_assert_size(offsetof(struct _stat64, st_size), ==, 24);
    munit_assert_size(offsetof(struct _stat64, st_atime), ==, 32);
    munit_assert_size(offsetof(struct _stat64, st_ctime), ==, 48);
    munit_assert_size(sizeof(struct __stat64), ==, 56);
}

TEST(time_functions)
{
    time_t moment = 743731200; /* 1993-07-27 00:00:00 UTC */
    struct tm parts;
    char text[32], zone[64];
    size_t length = 0;

    munit_assert_int(gmtime_s(&parts, &moment), ==, 0);
    munit_assert_true(parts.tm_year == 93 && parts.tm_mon == 6 && parts.tm_mday == 27 && parts.tm_hour == 0);
    munit_assert_int(localtime_s(&parts, &moment), ==, 0);
    munit_assert_int(parts.tm_year, ==, 93);
    munit_assert_int(ctime_s(text, sizeof(text), &moment), ==, 0);
    munit_assert_not_null(strstr(text, "1993"));
    munit_assert_int(ctime_s(text, 4, &moment), !=, 0);
    munit_assert_int(_get_tzname(&length, zone, sizeof(zone), 0), ==, 0);
    munit_assert_size(length, ==, strlen(zone) + 1);
    munit_assert_int(_get_tzname(&length, zone, sizeof(zone), 2), ==, EINVAL);
    munit_assert_true(sizeof(__time64_t) == 8);
}

TEST(aligned_memory)
{
    char *block = _aligned_malloc(100, 64);

    munit_assert_true(block != NULL && (size_t)block % 64 == 0);
    memset(block, 0x5a, 100);
    block = _aligned_realloc(block, 5000, 128);
    munit_assert_true(block != NULL && (size_t)block % 128 == 0 && block[0] == 0x5a && block[99] == 0x5a);
    _aligned_free(block);
    _aligned_free(NULL);
}

TEST(sizes_without_a_block)
{
    volatile size_t largest = (size_t)-1, half = (size_t)-1 / 2 + 1;
    void *block = malloc(16);

    munit_assert_true(malloc(largest) == NULL && malloc(largest - 16) == NULL);
    munit_assert_true(calloc(2, half) == NULL && calloc(half, 2) == NULL);
    munit_assert_true(realloc(block, largest) == NULL && _aligned_malloc(largest - 8, 16) == NULL);
    free(block);
}

/* struct lconv of later runtimes: the wide fields have the text of the
   narrow ones. */
TEST(locale_conventions_with_wide_fields)
{
    static const char *const locales[] = {"C", "", "German", NULL};
    int i;

    for (i = 0; locales[i] != NULL; i++) {
        struct lconv *conventions;
        wchar_t expected[16];

        if (setlocale(LC_ALL, locales[i]) == NULL)
            continue;
        conventions = localeconv();
        munit_assert_not_null(conventions);
        munit_assert_not_null(conventions->_W_decimal_point);
        mbstowcs(expected, conventions->decimal_point, 16);
        munit_assert_true(wcscmp(conventions->_W_decimal_point, expected) == 0);
        mbstowcs(expected, conventions->thousands_sep, 16);
        munit_assert_true(wcscmp(conventions->_W_thousands_sep, expected) == 0);
        mbstowcs(expected, conventions->currency_symbol, 16);
        munit_assert_true(wcscmp(conventions->_W_currency_symbol, expected) == 0);
        mbstowcs(expected, conventions->negative_sign, 16);
        munit_assert_true(wcscmp(conventions->_W_negative_sign, expected) == 0);
    }
    setlocale(LC_ALL, "C");
    munit_assert_true(wcscmp(localeconv()->_W_decimal_point, L".") == 0);
    munit_assert_string_equal(localeconv()->decimal_point, ".");
}

TEST(wide_names_of_later_runtimes)
{
    wchar_t *program = NULL, module[MAX_PATH], path[MAX_PATH];
    char text[8] = "";
    int fd = 0, other = 0;

    munit_assert_int(_get_wpgmptr(&program), ==, 0);
    GetModuleFileNameW(NULL, module, MAX_PATH);
    munit_assert_true(program != NULL && wcscmp(program, module) == 0);
    munit_assert_int(_get_wpgmptr(NULL), ==, EINVAL);

    GetTempPathW(MAX_PATH, path);
    wcscat(path, L"nt31wso.tmp");
    munit_assert_int(_wsopen_s(&fd, path, _O_CREAT | _O_TRUNC | _O_RDWR | _O_BINARY, _SH_DENYNO,
                               _S_IREAD | _S_IWRITE), ==, 0);
    munit_assert_int(fd, >=, 0);
    munit_assert_int(_write(fd, "wide", 4), ==, 4);
    _close(fd);
    munit_assert_int(_wsopen_s(&fd, path, _O_RDONLY | _O_BINARY, _SH_DENYNO, 0), ==, 0);
    munit_assert_int(_read(fd, text, 4), ==, 4);
    _close(fd);
    munit_assert_string_equal(text, "wide");
    {
        /* A stream opened again with a wide name (miniz). */
        FILE *stream = fopen("nt31wfr.tmp", "wb"), *again = NULL;
        munit_assert_not_null(stream);
        munit_assert_int(_wfreopen_s(&again, path, L"rb", stream), ==, 0);
        munit_assert_true(again == stream && fread(text, 1, 4, again) == 4);
        fclose(again);
        remove("nt31wfr.tmp");
    }
    _wremove(path);
    munit_assert_int(_wsopen_s(&fd, path, _O_RDONLY, _SH_DENYNO, 0), ==, ENOENT);
    munit_assert_int(fd, ==, -1);
    munit_assert_int(_wsopen_s(NULL, path, _O_RDONLY, _SH_DENYNO, 0), ==, EINVAL);
    {
        int mode = 0, old = 0;
        munit_assert_int(_get_fmode(&old), ==, 0);
        munit_assert_int(_set_fmode(_O_BINARY), ==, 0);
        munit_assert_int(_get_fmode(&mode), ==, 0);
        munit_assert_int(mode, ==, _O_BINARY);
        munit_assert_int(_set_fmode(0x1234), ==, EINVAL);
        munit_assert_int(_set_fmode(old), ==, 0);
    }
    munit_assert_int(_sopen_s(&fd, "nt31so.tmp", _O_CREAT | _O_TRUNC | _O_RDWR, _SH_DENYRW, _S_IREAD | _S_IWRITE),
                     ==, 0);
    munit_assert_int(fd, >=, 0);
    munit_assert_int(_sopen_s(&other, "nt31so.tmp", _O_RDONLY, _SH_DENYNO, 0), ==, EACCES);
    munit_assert_int(other, ==, -1);
    _close(fd);
    remove("nt31so.tmp");
    /* The sharing modes of <io.h> with an own share.h of the program (crt_own_share.c). */
    munit_assert_int(sharing_mode_deny_none(), ==, _SH_DENYNO);

    munit_assert_true(__ascii_iswalpha(L'a') && __ascii_iswalpha(L'Z'));
    munit_assert_false(__ascii_iswalpha(L'1') || __ascii_iswalpha(0xE4) || __ascii_iswalpha(L'['));
}

TEST(path_parts)
{
    wchar_t drive[4], directory[32], name[16], extension[8], full[260];

    munit_assert_int(_wsplitpath_s(L"C:\\dir\\sub\\file.txt", drive, 4, directory, 32, name, 16, extension, 8), ==, 0);
    munit_assert_true(wcscmp(drive, L"C:") == 0 && wcscmp(directory, L"\\dir\\sub\\") == 0);
    munit_assert_true(wcscmp(name, L"file") == 0 && wcscmp(extension, L".txt") == 0);
    munit_assert_int(_wsplitpath_s(L"C:\\dir\\file.txt", drive, 4, directory, 2, name, 16, extension, 8), !=, 0);
    munit_assert_not_null(_wfullpath(full, L"relative.txt", 260));
    munit_assert_true(full[1] == L':' && wcsstr(full, L"relative.txt") != NULL);
}

TEST(stdlib_of_c99_and_c11)
{
    lldiv_t parts = lldiv(-7000000000LL, 3);
    struct timespec now;
    char name[] = "ntXXXXXX";

    munit_assert_true(parts.quot == -2333333333LL && parts.rem == -1);
    munit_assert_true(atoll("-9000000000") == -9000000000LL);
    munit_assert_int(timespec_get(&now, TIME_UTC), ==, TIME_UTC);
    /* After 2020-01-01. */
    munit_assert_true(now.tv_sec > 1577836800L && now.tv_nsec >= 0 && now.tv_nsec < 1000000000L);
    munit_assert_int(_mktemp_s(name, sizeof(name)), ==, 0);
    munit_assert_true(strncmp(name, "nt", 2) == 0 && strchr(name, 'X') == NULL);
    munit_assert_int(_mktemp_s(name, 4), ==, EINVAL);
}

static int scan_with_list(const char *text, const char *format, ...)
{
    va_list arguments;
    int result;

    va_start(arguments, format);
    result = vsscanf(text, format, arguments);
    va_end(arguments);
    return result;
}

TEST(wide_and_scan_functions)
{
    const wchar_t *from;
    char narrow[8];
    char16_t unit;
    int number = 0, second = 0;
    char word[8];

    munit_assert_int(scan_with_list("12 x 34", "%d %*s %d", &number, &second), ==, 2);
    munit_assert_true(number == 12 && second == 34);
    munit_assert_int(scan_with_list("abc", "%7s", word), ==, 1);
    munit_assert_string_equal(word, "abc");
    from = L"abc";
    munit_assert_size(wcsrtombs(NULL, &from, 0, NULL), ==, 3);
    munit_assert_size(wcsrtombs(narrow, &from, sizeof(narrow), NULL), ==, 3);
    munit_assert_true(strcmp(narrow, "abc") == 0 && from == NULL);
    munit_assert_true(towctrans(L'a', wctrans("toupper")) == L'A' && towctrans(L'B', wctrans("tolower")) == L'b');
    munit_assert_true(iswctype(L'7', wctype("digit")) && !iswctype(L'x', wctype("digit")));
    munit_assert_true(iswblank(L'\t') && iswblank(L' ') && !iswblank(L'x'));
    munit_assert_size(mbrtoc16(&unit, "Q", 1, NULL), ==, 1);
    munit_assert_int(unit, ==, 'Q');
    munit_assert_size(c16rtomb(narrow, 0xD800, NULL), ==, (size_t)-1);
    munit_assert_int(fwide(stdout, 1), ==, 0);
    munit_assert_true(strcmp(PRIdLEAST64, "lld") == 0 && strcmp(SCNuFAST16, "hu") == 0);
}

TEST(long_double_math)
{
    volatile long double one = 1.0L, two = 2.0L;
    volatile double double_one = 1.0, expected[3];
    volatile long double result[3];

    /* Stored values: the x87 returns results with more precision. */
    expected[0] = sin(double_one), expected[1] = cos(double_one), expected[2] = exp(double_one);
    result[0] = sinl(one), result[1] = cosl(one), result[2] = expl(one);
    munit_assert_true(result[0] == expected[0] && result[1] == expected[1] && result[2] == expected[2]);
    munit_assert_true(sqrtl(two * two) == 2.0L && powl(two, 10.0L) == 1024.0L && hypotl(3.0L, 4.0L) == 5.0L);
    munit_assert_true(roundl(2.5L) == 3.0L && truncl(-1.5L) == -1.0L && fmaxl(one, two) == 2.0L);
    munit_assert_true(nexttowardf(1.0f, 2.0L) > 1.0f && nextafterl(one, two) > 1.0L);
    munit_assert_true(isinf(HUGE_VALF) && isinf(HUGE_VALL));
}

static int scan_list(const char *text, const char *format, ...)
{
    va_list arguments;
    int result;

    va_start(arguments, format);
    result = vsscanf(text, format, arguments);
    va_end(arguments);
    return result;
}

TEST(scan_c99_formats)
{
    signed char small = 0;
    unsigned char byte = 0;
    long long big = 0;
    unsigned long long hex = 0;
    size_t size = 0;
    int count = 0, values[20], i;
    double number = 0;
    float single = 0;
    char word[16], set[16], character[2];
    FILE *file;

    munit_assert_int(sscanf("-12 250 -9000000000 ffffffffff 42", "%hhd %hhu %lld %llx %zu%n", &small, &byte, &big, &hex,
                            &size, &count), ==, 5);
    munit_assert_true(small == -12 && byte == 250 && big == -9000000000LL && hex == 0xffffffffffULL && size == 42);
    munit_assert_int(count, ==, 33);
    munit_assert_int(sscanf("x=" "123456789012", "x=%" SCNd64, &big), ==, 1);
    munit_assert_true(big == 123456789012LL);
    munit_assert_int(sscanf("0x1p4 5e-1", "%a %lf", &single, &number), ==, 2);
    munit_assert_true(single == 16.0f && number == 0.5);
    munit_assert_int(sscanf("0x1p4 -inf abc]def Z", "%" SCNx8 "%*s %lf %15[]a-c]def %1c", &byte, &number, set, character),
                     ==, 4);
    munit_assert_true(byte == 1 && isinf(number) && number < 0 && strcmp(set, "abc]") == 0 && character[0] == 'Z');
    munit_assert_int(sscanf("", "%lld", &big), ==, EOF);
    munit_assert_int(sscanf("x", "%lld", &big), ==, 0);
    /* More conversions than the runtime can take. */
    munit_assert_int(scan_list("0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19",
                               "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d", &values[0], &values[1],
                               &values[2], &values[3], &values[4], &values[5], &values[6], &values[7], &values[8],
                               &values[9], &values[10], &values[11], &values[12], &values[13], &values[14], &values[15],
                               &values[16], &values[17], &values[18], &values[19]),
                     ==, 20);
    for (i = 0; i < 20; ++i)
        munit_assert_int(values[i], ==, i);
    file = tmpfile();
    munit_assert_not_null(file);
    fputs("77777777777 rest", file);
    rewind(file);
    munit_assert_int(fscanf(file, "%llo %15s", &hex, word), ==, 2);
    munit_assert_true(hex == 077777777777ULL && strcmp(word, "rest") == 0);
    fclose(file);
}

TEST(bit_scan_intrinsics)
{
    volatile unsigned long mask = 0x00012300ul, zero = 0;
    unsigned long index = 99;

    munit_assert_true(_BitScanForward(&index, mask) == 1 && index == 8);
    munit_assert_true(_BitScanReverse(&index, mask) == 1 && index == 16);
    munit_assert_true(_BitScanForward(&index, zero) == 0 && _BitScanReverse(&index, zero) == 0);
}

static MunitTest tests[] = {
    NT31_TEST_ENTRY(wide_names_of_later_runtimes),
    NT31_TEST_ENTRY(locale_conventions_with_wide_fields),
    NT31_TEST_ENTRY(stdlib_of_c99_and_c11),
    NT31_TEST_ENTRY(wide_and_scan_functions),
    NT31_TEST_ENTRY(long_double_math),
    NT31_TEST_ENTRY(scan_c99_formats),
    NT31_TEST_ENTRY(bit_scan_intrinsics),
    NT31_TEST_ENTRY(bounds_checked_copies),
    NT31_TEST_ENTRY(formatted_output_with_size),
    NT31_TEST_ENTRY(tokens),
    NT31_TEST_ENTRY(numbers_of_64_bits),
    NT31_TEST_ENTRY(integer_parsing),
    NT31_TEST_ENTRY(floating_point_parsing),
    NT31_TEST_ENTRY(time_formats),
    NT31_TEST_ENTRY(wide_memory),
    NT31_TEST_ENTRY(environment),
    NT31_TEST_ENTRY(environment_strings_of_the_caller),
    NT31_TEST_ENTRY(temporary_file),
    NT31_TEST_ENTRY(temporary_names),
    NT31_TEST_ENTRY(file_status_layout_of_later_runtimes),
    NT31_TEST_ENTRY(sort_and_search_with_context),
    NT31_TEST_ENTRY(time_functions),
    NT31_TEST_ENTRY(aligned_memory),
    NT31_TEST_ENTRY(sizes_without_a_block),
    NT31_TEST_ENTRY(path_parts),
    NT31_TEST_ENTRY(old_names_as_macros),
    NT31_TEST_ENTRY(stat_structure),
    NT31_TEST_ENTRY(time_in_utc),
    NT31_TEST_END};

NT31_TEST_MAIN("/crt_names", tests)
