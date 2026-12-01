// The C99 classification functions in C++: the templates of <math.h> in the
// global namespace, which libc++ uses for those of <cmath>.
#include <cmath>
#include <cstdio>
#include <limits>

int main()
{
    volatile double one = 1.0, zero = 0.0;
    volatile float tiny = std::numeric_limits<float>::denorm_min();
    double infinity = std::numeric_limits<double>::infinity();
    double nan = std::numeric_limits<double>::quiet_NaN();
    bool ok = std::isnormal(one) && !std::isnormal(tiny) && !std::isnormal(zero) && std::isnormal(3) &&
              std::isfinite(one) && !std::isfinite(infinity) && std::isinf(-infinity) && std::isnan(nan) &&
              isnormal(1.0f) && isnan(nan) && !isinf(one) &&
              std::isgreater(2, 1.0) && std::islessgreater(1.0f, 2.0) && std::isunordered(nan, one);
    std::printf("c99math_cxx: %s\n", ok ? "PASS" : "FAIL");
    return ok ? 42 : 1;
}
