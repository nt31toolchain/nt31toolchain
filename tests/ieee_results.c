/* The IEEE results of masked floating-point exceptions: NaN, infinity,
 * denormal numbers, comparisons with NaN and the status flags. On Windows
 * NT 3.1 for Alpha the run-time library completes them (code built with
 * -mieee). */
#include <fenv.h>
#include <stdio.h>
#include <string.h>

static volatile double zero = 0.0, one = 1.0, big = 1e308, tiny = 1e-310, small = 1e-300;
static volatile float fzero = 0.0f, fone = 1.0f, fbig = 3e38f, ftiny = 1e-40f;
static int failures;

static unsigned long long bits(double d)
{
    unsigned long long b;
    memcpy(&b, &d, sizeof(b));
    return b;
}

static int is_nan(double d) { return (bits(d) & 0x7FF0000000000000ull) == 0x7FF0000000000000ull && (bits(d) << 12); }
static int is_inf(double d) { return (bits(d) & 0x7FFFFFFFFFFFFFFFull) == 0x7FF0000000000000ull; }

static void check(int ok, const char *what)
{
    if (!ok) {
        printf("FAIL %s\n", what);
        ++failures;
    }
}

int main(void)
{
    volatile double nan, r;
    volatile float fr;

    feclearexcept(FE_ALL_EXCEPT);
    nan = zero / zero;
    check(is_nan(nan), "0/0 is NaN");
    check(fetestexcept(FE_INVALID) != 0, "0/0 sets FE_INVALID");
    r = one / zero;
    check(is_inf(r) && r > 0, "1/0 is infinity");
    check(fetestexcept(FE_DIVBYZERO) != 0, "1/0 sets FE_DIVBYZERO");
    r = big * 10.0;
    check(is_inf(r), "overflow gives infinity");
    r = tiny * one;
    check(bits(r) == bits(1e-310), "denormal operand");
    r = small * small;
    check(r == 0.0, "underflow gives 0");
    r = tiny + tiny;
    check(r > tiny, "sum of denormal numbers");
    check(!(nan < one) && !(nan > one) && !(nan == nan) && nan != nan, "comparisons with NaN");
    r = nan + one;
    check(is_nan(r), "NaN propagates");
    fr = fone / fzero;
    check(is_inf(fr), "float 1/0 is infinity");
    fr = fbig * 10.0f;
    check(is_inf(fr), "float overflow gives infinity");
    fr = ftiny * fone;
    check(fr == ftiny && fr > 0, "float denormal operand");
    r = ftiny;
    check(r > 9.9e-41 && r < 1.01e-40, "float denormal to double");
    fr = fzero / fzero;
    r = fr;
    check(is_nan(r), "float NaN to double");
    printf("ieee results: %d failures\n", failures);
    return failures ? 1 : 42;
}
