/* Math functions of the run-time library that are not from OpenLibm (see
   CMakeLists.txt): the float variants and the C99 names of the functions
   of the C runtime, and C99 <fenv.h>. */

#include "nt31_runtime.h"
#include <math.h>
#include <float.h>

/* The float variants calculate with the double function of the C runtime.
   The compiler must not know the library functions here: it changes
   "(float)floor(x)" back to a call of floorf, which is this function. */
#pragma clang attribute push(__attribute__((no_builtin)), apply_to = function)
float floorf(float value) { return (float)floor(value); }
float ceilf(float value) { return (float)ceil(value); }
float sqrtf(float value) { return (float)sqrt(value); }
float fabsf(float value) { return (float)fabs(value); }
float fmodf(float x, float y) { return (float)fmod(x, y); }
float powf(float base, float exponent) { return (float)pow(base, exponent); }
float sinf(float x) { return (float)sin(x); }
float cosf(float x) { return (float)cos(x); }
float tanf(float x) { return (float)tan(x); }
float asinf(float x) { return (float)asin(x); }
float acosf(float x) { return (float)acos(x); }
float atanf(float x) { return (float)atan(x); }
float expf(float x) { return (float)exp(x); }
float logf(float x) { return (float)log(x); }
float log10f(float x) { return (float)log10(x); }
float sinhf(float x) { return (float)sinh(x); }
float coshf(float x) { return (float)cosh(x); }
float tanhf(float x) { return (float)tanh(x); }
float ldexpf(float x, int exponent) { return (float)ldexp(x, exponent); }
float frexpf(float x, int *exponent) { return (float)frexp(x, exponent); }
float hypotf(float x, float y) { return (float)hypot(x, y); }

/* C99 names of functions that the C runtime has with other names. */
double copysign(double magnitude, double sign) { return _copysign(magnitude, sign); }
float copysignf(float magnitude, float sign) { return (float)_copysign(magnitude, sign); }
double nextafter(double from, double to) { return _nextafter(from, to); }
double logb(double x) { return _logb(x); }
float logbf(float x) { return (float)_logb(x); }
double scalbn(double x, int exponent) { return _scalb(x, exponent); }
float scalbnf(float x, int exponent) { return (float)_scalb(x, exponent); }
double scalbln(double x, long exponent) { return _scalb(x, exponent); }
float scalblnf(float x, long exponent) { return (float)_scalb(x, exponent); }

float modff(float x, float *whole) {
    double part, fraction = modf(x, &part);
    *whole = (float)part;
    return (float)fraction;
}

/* long double has the format of double: the long double functions are the
   double functions. Those from OpenLibm have their long double names there
   (nt31_openlibm_config.h). */
long double acosl(long double x) { return acos(x); }
long double asinl(long double x) { return asin(x); }
long double atanl(long double x) { return atan(x); }
long double cosl(long double x) { return cos(x); }
long double sinl(long double x) { return sin(x); }
long double tanl(long double x) { return tan(x); }
long double coshl(long double x) { return cosh(x); }
long double sinhl(long double x) { return sinh(x); }
long double tanhl(long double x) { return tanh(x); }
long double expl(long double x) { return exp(x); }
long double logl(long double x) { return log(x); }
long double log10l(long double x) { return log10(x); }
long double powl(long double base, long double exponent) { return pow(base, exponent); }
long double sqrtl(long double x) { return sqrt(x); }
long double ceill(long double x) { return ceil(x); }
long double floorl(long double x) { return floor(x); }
long double fmodl(long double x, long double y) { return fmod(x, y); }
long double frexpl(long double x, int *exponent) { return frexp(x, exponent); }
long double ldexpl(long double x, int exponent) { return ldexp(x, exponent); }
long double modfl(long double x, long double *whole) {
    double part, fraction = modf(x, &part);
    *whole = part;
    return fraction;
}
long double cbrtl(long double x) { return cbrt(x); }
long double roundl(long double x) { return round(x); }
long lroundl(long double x) { return lround(x); }
long long llroundl(long double x) { return llround(x); }
long double nearbyintl(long double x) { return nearbyint(x); }
long lrintl(long double x) { return lrint(x); }
long long llrintl(long double x) { return llrint(x); }
long double fminl(long double x, long double y) { return fmin(x, y); }
long double fmaxl(long double x, long double y) { return fmax(x, y); }
int ilogbl(long double x) { return ilogb(x); }
long double logbl(long double x) { return _logb(x); }
long double scalbnl(long double x, int exponent) { return _scalb(x, exponent); }
long double scalblnl(long double x, long exponent) { return _scalb(x, exponent); }
long double lgammal(long double x) { return lgamma(x); }
long double copysignl(long double magnitude, long double sign) { return _copysign(magnitude, sign); }
long double nextafterl(long double from, long double to) { return _nextafter(from, to); }
double nexttoward(double from, long double to) { return _nextafter(from, to); }
long double nexttowardl(long double from, long double to) { return _nextafter(from, to); }
float nexttowardf(float from, long double to) {
    if (from != from || to != to)
        return (float)(from + to);
    if (from == to)
        return (float)to;
    return nextafterf(from, from < to ? HUGE_VAL : -HUGE_VAL);
}
#pragma clang attribute pop

/* The symbol "hypot" for programs that do not have the declaration of
   nt31_runtime.h (which gives hypot the symbol of OpenLibm's function).
   The static runtime has the symbol in oldnames.lib. */
#ifdef _DLL
#ifdef _M_IX86
#define NT31_C_SYMBOL(name) __asm__("_" name)
#else
#define NT31_C_SYMBOL(name) __asm__(name)
#endif
double nt31_hypot_symbol(double x, double y) NT31_C_SYMBOL("hypot");
double nt31_hypot_symbol(double x, double y) { return hypot(x, y); }
#endif

/* pow of crtdll.dll on MIPS gives 0 for a result in the subnormal range:
   there the function of OpenLibm gives the result. */
#if defined(_DLL) && !defined(_M_IX86)
double __cdecl nt31_crt_pow(double x, double y) __asm__("pow");
double __nt31_openlibm_pow(double x, double y);

double __cdecl pow(double x, double y) {
    double result = nt31_crt_pow(x, y);
    if (result == 0.0 && x != 0.0 && isfinite(x) && isfinite(y))
        return __nt31_openlibm_pow(x, y);
    return result;
}
#endif

/* C99 <fenv.h>; see fenv.h of this directory. */
#include <fenv.h>

static const fenv_t default_environment = {_CW_DEFAULT, 0};
const fenv_t *__nt31_default_fenv(void) { return &default_environment; }

int fegetround(void) { return _controlfp(0, 0) & _MCW_RC; }

int fesetround(int mode) {
    if (mode & ~_MCW_RC)
        return 1;
    _controlfp(mode, _MCW_RC);
    return 0;
}

int fetestexcept(int exceptions) { return _statusfp() & exceptions & FE_ALL_EXCEPT; }

int feclearexcept(int exceptions) {
    if (exceptions & FE_ALL_EXCEPT)
        _clearfp();
    return 0;
}

int feraiseexcept(int exceptions) {
    volatile double zero = 0.0, one = 1.0, large = DBL_MAX, small = DBL_MIN, result;
    if (exceptions & FE_INVALID)
        result = zero / zero;
    if (exceptions & FE_DIVBYZERO)
        result = one / zero;
    if (exceptions & FE_OVERFLOW)
        result = large * large;
    if (exceptions & FE_UNDERFLOW)
        result = small * small;
    if (exceptions & FE_INEXACT)
        result = one / 3.0;
    (void)result;
    return 0;
}

int fegetexceptflag(fexcept_t *flags, int exceptions) {
    *flags = fetestexcept(exceptions);
    return 0;
}

int fesetexceptflag(const fexcept_t *flags, int exceptions) { return feraiseexcept(*flags & exceptions); }

int fegetenv(fenv_t *environment) {
    environment->control = _controlfp(0, 0);
    environment->status = _statusfp();
    return 0;
}

int fesetenv(const fenv_t *environment) {
    _clearfp();
    _controlfp(environment->control, _MCW_EM | _MCW_RC);
    return 0;
}

int feholdexcept(fenv_t *environment) {
    fegetenv(environment);
    _clearfp();
    _controlfp(_MCW_EM, _MCW_EM);
    return 0;
}

int feupdateenv(const fenv_t *environment) {
    int raised = fetestexcept(FE_ALL_EXCEPT);
    fesetenv(environment);
    return feraiseexcept(raised);
}
