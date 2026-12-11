#include_next <math.h>

/* The math.h of the SDK defines these names as macros for its underscore
   names ("#define hypot _hypot"). The macros change C++ names such as
   std::exception and std::__math::hypot of libc++. _HUGE and HUGE stay. */
#undef exception
#undef complex
#undef matherr
#undef cabs
#undef hypot
#undef hypotl
#undef j0
#undef j1
#undef jn
#undef y0
#undef y1
#undef yn
#undef cabsl

#ifndef NT31_MATH_H
#define NT31_MATH_H
/* The classification macros of C99 (C++ has its functions in <cmath>). */
#if !defined(__cplusplus) && !defined(signbit)
#define signbit(x) __builtin_signbit(x)
#define fpclassify(x) __builtin_fpclassify(FP_NAN, FP_INFINITE, FP_NORMAL, FP_SUBNORMAL, FP_ZERO, x)
#define isnormal(x) __builtin_isnormal(x)
#define isgreater(x, y) __builtin_isgreater(x, y)
#define isgreaterequal(x, y) __builtin_isgreaterequal(x, y)
#define isless(x, y) __builtin_isless(x, y)
#define islessequal(x, y) __builtin_islessequal(x, y)
#define islessgreater(x, y) __builtin_islessgreater(x, y)
#define isunordered(x, y) __builtin_isunordered(x, y)
#endif
#ifdef __cplusplus
/* The C runtime of Visual C++ has these functions of C99 for C++ as
   templates in the global namespace, and libc++ takes them from there
   (_LIBCPP_MSVCRT). fpclassify and signbit are in libc++. */
#if __cplusplus >= 201103L
#define __NT31_NOEXCEPT noexcept
#else
#define __NT31_NOEXCEPT throw()
#endif
extern "C++" {
inline float __nt31_floating(float _X) __NT31_NOEXCEPT { return _X; }
inline double __nt31_floating(double _X) __NT31_NOEXCEPT { return _X; }
inline long double __nt31_floating(long double _X) __NT31_NOEXCEPT { return _X; }
template <class _Ty> inline double __nt31_floating(_Ty _X) __NT31_NOEXCEPT { return (double)_X; }
template <class _Ty> inline bool isfinite(_Ty _X) __NT31_NOEXCEPT { return __builtin_isfinite(__nt31_floating(_X)); }
template <class _Ty> inline bool isinf(_Ty _X) __NT31_NOEXCEPT { return __builtin_isinf(__nt31_floating(_X)); }
template <class _Ty> inline bool isnan(_Ty _X) __NT31_NOEXCEPT { return __builtin_isnan(__nt31_floating(_X)); }
template <class _Ty> inline bool isnormal(_Ty _X) __NT31_NOEXCEPT { return __builtin_isnormal(__nt31_floating(_X)); }
template <class _Ty1, class _Ty2> inline bool isgreater(_Ty1 _X, _Ty2 _Y) __NT31_NOEXCEPT {
    return __builtin_isgreater(__nt31_floating(_X), __nt31_floating(_Y));
}
template <class _Ty1, class _Ty2> inline bool isgreaterequal(_Ty1 _X, _Ty2 _Y) __NT31_NOEXCEPT {
    return __builtin_isgreaterequal(__nt31_floating(_X), __nt31_floating(_Y));
}
template <class _Ty1, class _Ty2> inline bool isless(_Ty1 _X, _Ty2 _Y) __NT31_NOEXCEPT {
    return __builtin_isless(__nt31_floating(_X), __nt31_floating(_Y));
}
template <class _Ty1, class _Ty2> inline bool islessequal(_Ty1 _X, _Ty2 _Y) __NT31_NOEXCEPT {
    return __builtin_islessequal(__nt31_floating(_X), __nt31_floating(_Y));
}
template <class _Ty1, class _Ty2> inline bool islessgreater(_Ty1 _X, _Ty2 _Y) __NT31_NOEXCEPT {
    return __builtin_islessgreater(__nt31_floating(_X), __nt31_floating(_Y));
}
template <class _Ty1, class _Ty2> inline bool isunordered(_Ty1 _X, _Ty2 _Y) __NT31_NOEXCEPT {
    return __builtin_isunordered(__nt31_floating(_X), __nt31_floating(_Y));
}
}
#undef __NT31_NOEXCEPT
#endif
/* C99 functions that the C runtime of 1993 does not have. The float
   variants of the functions of the runtime calculate with the double
   function (nt31_math.c); the other functions are from OpenLibm
   (runtime/CMakeLists.txt). */
#ifdef __cplusplus
extern "C" {
#endif
double copysign(double magnitude, double sign);
float copysignf(float magnitude, float sign);
double round(double value);
float roundf(float value);
double trunc(double value);
float truncf(float value);
double nextafter(double from, double to);
double fma(double x, double y, double addend);
double log1p(double x);
double expm1(double x);
double log2(double x);
double exp2(double x);
double cbrt(double x);
double asinh(double x);
double acosh(double x);
double atanh(double x);
double erf(double x);
double erfc(double x);
float floorf(float value);
float ceilf(float value);
float sqrtf(float value);
float fabsf(float value);
float fmodf(float x, float y);
float powf(float base, float exponent);
float sinf(float x);
float cosf(float x);
float tanf(float x);
float atanf(float x);
float atan2f(float y, float x);
float expf(float x);
float logf(float x);
float log10f(float x);
float asinf(float x);
float acosf(float x);
float sinhf(float x);
float coshf(float x);
float tanhf(float x);
float ldexpf(float x, int exponent);
float frexpf(float x, int *exponent);
float modff(float x, float *whole);
float hypotf(float x, float y);
double rint(double x);
float rintf(float x);
double nearbyint(double x);
float nearbyintf(float x);
long lrint(double x);
long lrintf(float x);
long long llrint(double x);
long long llrintf(float x);
long lround(double x);
long lroundf(float x);
long long llround(double x);
long long llroundf(float x);
double scalbn(double x, int exponent);
float scalbnf(float x, int exponent);
/* The results of ilogb of OpenLibm for 0 and NaN. */
#define FP_ILOGB0 (-0x7fffffff)
#define FP_ILOGBNAN 0x7fffffff
int ilogb(double x);
int ilogbf(float x);
double logb(double x);
float logbf(float x);
double fmin(double x, double y);
float fminf(float x, float y);
double fmax(double x, double y);
float fmaxf(float x, float y);
double fdim(double x, double y);
float fdimf(float x, float y);
double remainder(double x, double y);
float remainderf(float x, float y);
float nextafterf(float from, float to);
float log2f(float x);
float exp2f(float x);
float cbrtf(float x);
float log1pf(float x);
float expm1f(float x);
float asinhf(float x);
float acoshf(float x);
float atanhf(float x);
float erff(float x);
float erfcf(float x);
float fmaf(float x, float y, float addend);
double scalbln(double x, long exponent);
float scalblnf(float x, long exponent);
double remquo(double x, double y, int *quotient);
float remquof(float x, float y, int *quotient);
double lgamma(double x);
float lgammaf(float x);
double tgamma(double x);
float tgammaf(float x);
/* Later C runtimes declare these functions of <float.h> here too. */
double __cdecl _copysign(double magnitude, double sign);
double __cdecl _nextafter(double from, double to);
double __cdecl _logb(double x);
double __cdecl _scalb(double x, long exponent);
/* long double has the format of double. */
static __inline long double fabsl(long double value) { return __builtin_fabs((double)value); }
long double acosl(long double x);
long double asinl(long double x);
long double atanl(long double x);
long double atan2l(long double y, long double x);
long double cosl(long double x);
long double sinl(long double x);
long double tanl(long double x);
long double acoshl(long double x);
long double asinhl(long double x);
long double atanhl(long double x);
long double coshl(long double x);
long double sinhl(long double x);
long double tanhl(long double x);
long double expl(long double x);
long double exp2l(long double x);
long double expm1l(long double x);
long double logl(long double x);
long double log10l(long double x);
long double log1pl(long double x);
long double log2l(long double x);
long double powl(long double base, long double exponent);
long double sqrtl(long double x);
long double cbrtl(long double x);
long double hypotl(long double x, long double y);
long double erfl(long double x);
long double erfcl(long double x);
long double lgammal(long double x);
long double tgammal(long double x);
long double ceill(long double x);
long double floorl(long double x);
long double truncl(long double x);
long double roundl(long double x);
long lroundl(long double x);
long long llroundl(long double x);
long double rintl(long double x);
long lrintl(long double x);
long long llrintl(long double x);
long double nearbyintl(long double x);
long double fmodl(long double x, long double y);
long double remainderl(long double x, long double y);
long double remquol(long double x, long double y, int *quotient);
long double frexpl(long double x, int *exponent);
long double ldexpl(long double x, int exponent);
long double modfl(long double x, long double *whole);
int ilogbl(long double x);
long double logbl(long double x);
long double scalbnl(long double x, int exponent);
long double scalblnl(long double x, long exponent);
long double copysignl(long double magnitude, long double sign);
long double nextafterl(long double from, long double to);
double nexttoward(double from, long double to);
float nexttowardf(float from, long double to);
long double nexttowardl(long double from, long double to);
long double fdiml(long double x, long double y);
long double fminl(long double x, long double y);
long double fmaxl(long double x, long double y);
long double fmal(long double x, long double y, long double addend);
/* A quiet NaN; a number in the text is the payload. */
double nan(const char *payload);
float nanf(const char *payload);
long double nanl(const char *payload);
#ifdef __cplusplus
}
#endif

#ifndef HUGE_VALF
#define HUGE_VALF (__builtin_huge_valf())
#define HUGE_VALL (__builtin_huge_vall())
#endif

/* The constants of POSIX. */
#ifndef M_PI
#define M_E 2.7182818284590452354
#define M_LOG2E 1.4426950408889634074
#define M_LOG10E 0.43429448190325182765
#define M_LN2 0.69314718055994530942
#define M_LN10 2.30258509299404568402
#define M_PI 3.14159265358979323846
#define M_PI_2 1.57079632679489661923
#define M_PI_4 0.78539816339744830962
#define M_1_PI 0.31830988618379067154
#define M_2_PI 0.63661977236758134308
#define M_2_SQRTPI 1.12837916709551257390
#define M_SQRT2 1.41421356237309504880
#define M_SQRT1_2 0.70710678118654752440
#endif
#endif /* NT31_MATH_H */
