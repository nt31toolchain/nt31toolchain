/* Complex division: the compiler calls __divsc3 and __divdc3 of the builtins
   library and expects the result in the return registers of a complex type. */
#include <stdio.h>

static int near(double value, double expected)
{
    return value > expected - 1e-5 && value < expected + 1e-5;
}

int main(void)
{
    volatile float _Complex xf = __builtin_complex(3.0f, 4.0f);
    volatile float _Complex yf = __builtin_complex(1.0f, 2.0f);
    volatile double _Complex xd = __builtin_complex(3.0, 4.0);
    volatile double _Complex yd = __builtin_complex(1.0, 2.0);
    float _Complex qf = xf / yf;
    double _Complex qd = xd / yd;
    float _Complex pf = xf * yf;
    /* (3+4i) / (1+2i) = 2.2-0.4i, (3+4i) * (1+2i) = -5+10i */
    int ok = near(__real__ qf, 2.2) && near(__imag__ qf, -0.4) && near(__real__ qd, 2.2) &&
             near(__imag__ qd, -0.4) && __real__ pf == -5.0f && __imag__ pf == 10.0f;
    printf("complex: %s\n", ok ? "PASS" : "FAIL");
    return ok ? 42 : 1;
}
