/* C99 math functions that the C runtime of 1993 does not have: the float
   variants on the runtime functions (runtime/nt31_math.c), the
   functions from OpenLibm (runtime/CMakeLists.txt), and <fenv.h>. */
#include <fenv.h>
#include <math.h>
#include <stdio.h>

#include <stdlib.h>

#include "nt31_munit.h"

static int near(double value, double expected)
{
    double difference = value - expected;
    if (difference < 0)
        difference = -difference;
    return difference <= 4e-16 * (expected < 0 ? -expected : expected);
}

TEST(rounding)
{
    volatile double two = 2.0, half = 0.5, tiny = 1e-10, zero = 0.0;
    volatile float three = 3.0f, four = 4.0f;
    float whole;
    int exponent, quotient;

    CHECK(rint(2.5) == 2.0 && rint(3.5) == 4.0 && rint(-2.5) == -2.0 && rint(1e300) == 1e300);
    CHECK(nearbyint(half * 5) == 2.0 && lrint(-0.6) == -1 && llrint(two * 1e15 + 0.5) == 2000000000000000LL);
    CHECK(round(2.5) == 3.0 && round(-2.5) == -3.0 && trunc(-2.7) == -2.0);
    CHECK(lround(2.5) == 3 && llround(-2.5) == -3 && lrintf(2.5f) == 2 && roundf(0.5f) == 1.0f);
    CHECK(floorf(-1.5f) == -2.0f && ceilf(1.25f) == 2.0f && truncf(-1.5f) == -1.0f);
}

TEST(parts_of_a_number)
{
    volatile double two = 2.0, half = 0.5, tiny = 1e-10, zero = 0.0;
    volatile float three = 3.0f, four = 4.0f;
    float whole;
    int exponent, quotient;

    CHECK(isnan(nan("")) && isnan(nanf("1")) && isnan(nanl("0x55")));
    CHECK(copysign(1.0, -zero) == -1.0 && _copysign(two, -1.0) == -2.0 && fabsl(-2.0L) == 2.0L);
    CHECK(scalbn(1.0, 4) == 16.0 && ilogb(8.0) == 3 && logb(half) == -1.0);
    CHECK(ilogb(zero) == FP_ILOGB0 && ilogb(nan("")) == FP_ILOGBNAN && ilogbf(0.0f) == FP_ILOGB0);
    CHECK(scalbln(1.0, 4L) == 16.0 && scalblnf(1.0f, 3L) == 8.0f && scalblnl(1.0L, 2L) == 4.0L);
    CHECK(modff(2.75f, &whole) == 0.75f && whole == 2.0f);
    CHECK(frexpf(8.0f, &exponent) == 0.5f && exponent == 4 && ldexpf(1.0f, 3) == 8.0f);
    CHECK(nextafter(1.0, 2.0) > 1.0 && nextafter(1.0, 2.0) - 1.0 < 1e-15);
    CHECK(nextafterf(1.0f, 2.0f) > 1.0f && nextafterf(0.0f, -1.0f) < 0.0f);
}

TEST(arithmetic)
{
    volatile double two = 2.0, half = 0.5, tiny = 1e-10, zero = 0.0;
    volatile float three = 3.0f, four = 4.0f;
    float whole;
    int exponent, quotient;

    CHECK(remainder(5.0, 3.0) == -1.0 && remainder(4.5, 3.0) == -1.5 && remainder(7.5, 3.0) == 1.5);
    CHECK(remquo(7.0, two, &quotient) == -1.0 && (quotient & 7) == 4);
    CHECK(fmin(1.0, two) == 1.0 && fmax(1.0, two) == 2.0 && fdim(3.0, 1.0) == 2.0);
    /* (2^27 + 1) * (2^27 - 1) is 2^54 - 1, which a double product rounds to 2^54. */
    CHECK(fma(134217729.0, 134217727.0, -18014398509481984.0) == -1.0);
    CHECK(hypotf(three, four) == 5.0f && hypot(3.0, 4.0) == 5.0 && sqrtf(four) == 2.0f);
}

TEST(special_functions)
{
    volatile double two = 2.0, half = 0.5, tiny = 1e-10, zero = 0.0, infinity = HUGE_VAL;
    volatile float three = 3.0f, four = 4.0f;
    float whole;
    int exponent, quotient;

    CHECK(near(log1p(tiny), 9.9999999995e-11) && near(expm1(tiny), 1.00000000005e-10));
    CHECK(log2(8.0) == 3.0 && exp2(10.0) == 1024.0 && cbrt(27.0) == 3.0 && cbrtf(-8.0f) == -2.0f);
    CHECK(near(asinh(1.0), 0.881373587019543) && near(acosh(two), 1.3169578969248166) &&
          near(atanh(half), 0.5493061443340549));
    CHECK(near(erf(1.0), 0.8427007929497149) && near(erfc(1.0), 0.15729920705028513));
    CHECK(near(erfc(two), 0.004677734981047266));
    CHECK(tgamma(5.0) == 24.0 && near(lgamma(10.0), 12.801827480081469));
    CHECK(near(sinf(1.0f), sin(1.0)) == 0 && fabs(sinf(1.0f) - sin(1.0)) < 1e-7);
    CHECK(fabs(powf(2.0f, 0.5f) - 1.41421356f) < 1e-6 && fabs(expf(1.0f) - 2.71828183f) < 1e-6);
    CHECK(M_PI > 3.14159 && M_PI < 3.1416);
    /* The special values of atan2 (C99 annex F). */
    CHECK(atan2(zero, -zero) == M_PI && atan2(-zero, -zero) == -M_PI && atan2(-zero, zero) == 0.0);
    CHECK(atan2(infinity, infinity) == M_PI / 4 && atan2(two, -infinity) == M_PI && near(atan2(1.0, two), 0.4636476090008061));
    /* Results in the subnormal range. */
    CHECK(fabs(pow(10.0 * two / 2.0, -308.0) / 1e-308 - 1.0) < 1e-13);
    CHECK(fabs(pow(10.0 * two / 2.0, -310.0) / 1e-310 - 1.0) < 1e-10 && pow(two, -1060.5) > 0.0);
}

TEST(classification)
{
    volatile double negative_zero = -0.0, tiny = 1e-310, nan = NAN;
    CHECK(signbit(negative_zero) && !signbit(0.0) && signbit(-2.0f));
    CHECK(fpclassify(tiny) == FP_SUBNORMAL && fpclassify(1.0) == FP_NORMAL && fpclassify(nan) == FP_NAN &&
          fpclassify(0.0) == FP_ZERO && fpclassify(INFINITY) == FP_INFINITE);
    CHECK(isnormal(1.0) && !isnormal(tiny));
    CHECK(isunordered(nan, 1.0) && !isgreater(nan, 1.0) && isless(1.0, 2.0) && islessgreater(1.0, 2.0));
    /* An annotation of the code analysis of Visual C++ compiles. */
    __analysis_assume(tiny > 0);
}

TEST(environment)
{
    volatile double two = 2.0, half = 0.5, tiny = 1e-10, zero = 0.0;
    volatile float three = 3.0f, four = 4.0f;
    float whole;
    int exponent, quotient;

    CHECK(fegetround() == FE_TONEAREST);
    CHECK(fesetround(FE_UPWARD) == 0 && rint(half * 4.5) == 3.0);
    CHECK(fesetround(FE_TONEAREST) == 0 && rint(half * 4.5) == 2.0);
    feclearexcept(FE_ALL_EXCEPT);
    CHECK(fetestexcept(FE_DIVBYZERO) == 0);
    two = 1.0 / zero;
    CHECK(fetestexcept(FE_DIVBYZERO) != 0);
    feclearexcept(FE_ALL_EXCEPT);
}

static MunitTest tests[] = {
    NT31_TEST_ENTRY(rounding),
    NT31_TEST_ENTRY(parts_of_a_number),
    NT31_TEST_ENTRY(arithmetic),
    NT31_TEST_ENTRY(special_functions),
    NT31_TEST_ENTRY(classification),
    NT31_TEST_ENTRY(environment),
    NT31_TEST_END};

NT31_TEST_MAIN("/c99math", tests)
