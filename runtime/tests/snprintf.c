/* The printf family of the run-time library (runtime/src/nt31_printf.c):
   the result value, the length modifiers of C99 and 64-bit integers, in
   snprintf, sprintf and fprintf; wcsftime with a wide format. */
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <wchar.h>

#include "nt31_munit.h"

/* The text and the result value of a call that has room for its text. */
#define FORMATS(expected, ...) \
    do { \
        char buffer[128]; \
        int result = snprintf(buffer, sizeof(buffer), __VA_ARGS__); \
        munit_assert_string_equal(buffer, expected); \
        munit_assert_int(result, ==, (int)strlen(expected)); \
    } while (0)

/* Positional arguments of _sprintf_p (Visual C++ 2005 and later). */
TEST(positional_arguments)
{
    char buffer[64], small[6];
    CHECK(_sprintf_p(buffer, sizeof(buffer), "%2$s %1$d %3$.2f %1$05d", 42, "text", 2.5) == 18);
    CHECK(strcmp(buffer, "text 42 2.50 00042") == 0);
    CHECK(_sprintf_p(buffer, sizeof(buffer), "%2$*1$d|%3$lld|100%%", 4, 7, 5000000000LL) > 0);
    CHECK(strcmp(buffer, "   7|5000000000|100%") == 0);
    CHECK(_sprintf_p(buffer, sizeof(buffer), "plain %d %s", 3, "x") == 9 && strcmp(buffer, "plain 3 x") == 0);
    /* As vsnprintf of C99: the whole length, the text cut. */
    CHECK(_sprintf_p(small, sizeof(small), "%1$s", "abcdefgh") == 8 && strcmp(small, "abcde") == 0);
    CHECK(_sprintf_p(buffer, sizeof(buffer), "%1$d %d", 1, 2) == -1);
}

TEST(integers)
{
    FORMATS("-1234567890123 11f71fb04cb 18446744073709551615", "%lld %llx %llu", -1234567890123LL, 0x11f71fb04cbULL,
            18446744073709551615ULL);
    FORMATS("   42|42   |00042|+42| 42|007", "%5d|%-5d|%05d|%+d|% d|%.3d", 42, 42, 42, 42, 42, 7);
    FORMATS("0xff 010 FF 10 4000000000", "%#x %#o %X %o %u", 255, 8, 255, 8, 4000000000u);
    FORMATS("ok % 99 -3    7 1.24", "%c%c %% %zu %hd %*d %.*f", 'o', 'k', (size_t)99, (short)-3, 4, 7, 2, 1.239);
    FORMATS("4000000000 ff -7 x", "%Iu %Ix %I32d %c", (size_t)4000000000u, (size_t)255, -7, 'x');
}

TEST(strings)
{
    FORMATS("abc|       abc|abc       |ab", "%s|%10s|%-10s|%.2s", "abc", "abc", "abc", "abc");
    FORMATS("[wide text] [narrow]", "[%ls] [%s]", L"wide text", "narrow");
}

TEST(floating_point)
{
    FORMATS("1.500000 0.67 1.234568e+04 0.0001      3.142|2.5       |", "%f %.2f %e %g %10.3f|%-10.1f|", 1.5, 2.0 / 3,
            12345.678, 0.0001, 3.14159, 2.5);
    FORMATS("100000000000000000000.0 0.500000", "%.1f %Lf", 1e20, (long double)0.5);
    FORMATS("-00003.142|+1.0|1.e+00|1.00000|1e-05|123457|1.23457e+06", "%010.3f|%+.1f|%#.0e|%#g|%g|%g|%g", -3.14159, 1.0,
            1.0, 1.0, 1e-5, 123456.7, 1234567.0);
}

/* The value that the number has, to the last digit; ties go to the even
   digit. */
TEST(floating_point_exact)
{
    FORMATS("2 0 2 4 2.67 0.1250", "%.0f %.0f %.0f %.0f %.2f %.4f", 2.5, 0.5, 1.5, 3.5, 2.675, 0.125);
    FORMATS("1267650600228229401496703205376.000000", "%f", 1267650600228229401496703205376.0);
    FORMATS("18446744073709551616 9007199254740992", "%.0f %.0f", 18446744073709551616.0, 9007199254740992.0);
    FORMATS("0.1000000000000000055511151231257827021181583404541015625", "%.55f", 0.1);
    FORMATS("4.9406564584124654e-324 1.7976931348623157e+308", "%.16e %.16e", 4.9406564584124654e-324,
            1.7976931348623157e+308);
}

TEST(floating_point_special)
{
    union { unsigned long long bits; double value; } nan, negative_nan;
    double zero = 0.0;

    nan.bits = 0x7ff8000000000000ULL;
    negative_nan.bits = 0xfff8000000000000ULL;
    FORMATS("-0.000000 -0 inf -inf INF nan NAN -nan", "%f %g %f %f %F %f %G %e", -zero, -zero, 1.0 / zero, -1.0 / zero,
            1.0 / zero, nan.value, nan.value, negative_nan.value);
    FORMATS("  inf|nan  |0x1p+0 0x1.8p+1 0X1.FP+3 0x0p+0", "%5f|%-5f|%a %a %A %a", 1.0 / zero, nan.value, 1.0, 3.0, 15.5,
            zero);
}

/* A buffer that is too small: the result is the length of the whole text. */
TEST(truncation)
{
    char buffer[8];

    munit_assert_int(snprintf(buffer, 5, "%s", "truncated"), ==, 9);
    munit_assert_string_equal(buffer, "trun");
    munit_assert_int(snprintf(NULL, 0, "%d-%s", 12345, "xyz"), ==, 9);
}

/* The old names keep the rules of the Microsoft runtime and get the new
   modifiers. */
TEST(old_names_with_size)
{
    char buffer[8];

    memset(buffer, '#', sizeof(buffer));
    munit_assert_int(_snprintf(buffer, 8, "%I64d", 1099511627776LL), ==, -1);
    munit_assert_memory_equal(8, buffer, "10995116");
    memset(buffer, '#', sizeof(buffer));
    munit_assert_int(_snprintf(buffer, 4, "%s", "full"), ==, 4);
    munit_assert_memory_equal(5, buffer, "full#");
    munit_assert_int(_snprintf(buffer, 8, "%lld", -5LL), ==, 2);
    munit_assert_string_equal(buffer, "-5");
}

/* The functions that the runtime of 1993 has without these modifiers. */
static void write_formatted(FILE *file, const char *format, ...) __attribute__((format(printf, 2, 3)));
static void write_formatted(FILE *file, const char *format, ...)
{
    va_list arguments;

    va_start(arguments, format);
    vfprintf(file, format, arguments);
    va_end(arguments);
}

TEST(sprintf_and_files)
{
    char buffer[128], line[128];
    FILE *file;

    munit_assert_int(sprintf(buffer, "%lld %I64d %I64u", -5000000000LL, 6000000000LL, 18446744073709551615ULL), ==,
                     43);
    munit_assert_string_equal(buffer, "-5000000000 6000000000 18446744073709551615");

    file = fopen("snprintf.tmp", "w+");
    munit_assert_not_null(file);
    munit_assert_int(fprintf(file, "%llx|%zu\n", 0x123456789abcdefLL, (size_t)7), ==, 18);
    write_formatted(file, "%lld\n", 1LL << 40);
    rewind(file);
    munit_assert_not_null(fgets(line, sizeof(line), file));
    munit_assert_string_equal(line, "123456789abcdef|7\n");
    munit_assert_not_null(fgets(line, sizeof(line), file));
    munit_assert_string_equal(line, "1099511627776\n");
    fclose(file);
    remove("snprintf.tmp");
}

TEST(wide_date_format)
{
    struct tm date = {0};
    wchar_t text[32];

    date.tm_year = 93;
    date.tm_mon = 6;
    date.tm_mday = 27;
    munit_assert_size(wcsftime(text, 32, L"%Y-%m-%d", &date), ==, 10);
    munit_assert_int(wcscmp(text, L"1993-07-27"), ==, 0);
}

static MunitTest tests[] = {
    NT31_TEST_ENTRY(positional_arguments),
    NT31_TEST_ENTRY(integers),
    NT31_TEST_ENTRY(strings),
    NT31_TEST_ENTRY(floating_point),
    NT31_TEST_ENTRY(floating_point_exact),
    NT31_TEST_ENTRY(floating_point_special),
    NT31_TEST_ENTRY(truncation),
    NT31_TEST_ENTRY(old_names_with_size),
    NT31_TEST_ENTRY(sprintf_and_files),
    NT31_TEST_ENTRY(wide_date_format),
    NT31_TEST_END};

NT31_TEST_MAIN("/snprintf", tests)
