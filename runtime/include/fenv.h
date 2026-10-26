#ifndef NT31_FENV_H
#define NT31_FENV_H
/* C99 <fenv.h> on the floating-point control functions of the C runtime of
   1993 (_controlfp, _statusfp, _clearfp); see nt31_math.c.

   The runtime can clear the exception flags only all together:
   feclearexcept clears all flags, and fesetenv restores the rounding mode
   and the exception masks and clears the flags. */
#include <float.h>

#define FE_INEXACT _EM_INEXACT
#define FE_UNDERFLOW _EM_UNDERFLOW
#define FE_OVERFLOW _EM_OVERFLOW
#define FE_DIVBYZERO _EM_ZERODIVIDE
#define FE_INVALID _EM_INVALID
#define FE_ALL_EXCEPT (FE_INEXACT | FE_UNDERFLOW | FE_OVERFLOW | FE_DIVBYZERO | FE_INVALID)

#define FE_TONEAREST _RC_NEAR
#define FE_DOWNWARD _RC_DOWN
#define FE_UPWARD _RC_UP
#define FE_TOWARDZERO _RC_CHOP

typedef struct {
    unsigned int control;
    unsigned int status;
} fenv_t;
typedef unsigned int fexcept_t;

#ifdef __cplusplus
extern "C" {
#endif
const fenv_t *__nt31_default_fenv(void);
#define FE_DFL_ENV (__nt31_default_fenv())

int feclearexcept(int exceptions);
int fegetexceptflag(fexcept_t *flags, int exceptions);
int feraiseexcept(int exceptions);
int fesetexceptflag(const fexcept_t *flags, int exceptions);
int fetestexcept(int exceptions);
int fegetround(void);
int fesetround(int mode);
int fegetenv(fenv_t *environment);
int feholdexcept(fenv_t *environment);
int fesetenv(const fenv_t *environment);
int feupdateenv(const fenv_t *environment);
#ifdef __cplusplus
}
#endif
#endif
