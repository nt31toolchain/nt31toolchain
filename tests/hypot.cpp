// std::hypot: the compiler calls the symbol "hypot" itself, which the C
// runtime of 1993 has under the name _hypot (runtime/nt31_math.c).
#include <cmath>
#include <cstdio>

int main()
{
    volatile double three = 3.0, four = 4.0;
    volatile float threeF = 3.0f, fourF = 4.0f;
    bool ok = std::hypot(three, four) == 5.0 && std::hypot(threeF, fourF) == 5.0f &&
              hypot(three * 2, four * 2) == 10.0;
    std::printf("hypot: %s\n", ok ? "PASS" : "FAIL");
    return ok ? 42 : 1;
}
