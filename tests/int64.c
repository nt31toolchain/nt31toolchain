/* 64-bit integer arithmetic and conversions, which need compiler run-time
   helpers on all targets. */
#include <stdio.h>

int main(void) {
  volatile long long a = 123456789012345LL, b = -987654321LL;
  volatile unsigned long long u = 18446744073709551000ULL, v = 1000003ULL;
  volatile int s = 37;
  volatile double d = 1e15 + 0.5, nd = -2.5e12;
  volatile float f = 3.5e10f, fb;
  int pass = 0;
  pass += a / b == -124999LL && a % b == 986541666LL;
  pass += u / v == 18446688733643ULL && u % v == 350071ULL;
  pass += a * b == 0x04d182bc78b15557LL && (a * b) >> 40 == 0x4d182LL; /* wraps */
  pass += (a << s) == (long long)((unsigned long long)123456789012345LL << 37) && (b >> s) == -1 && (u >> s) == 134217727ULL;
  pass += (long long)d == 1000000000000000LL && (long long)nd == -2500000000000LL;
  pass += (unsigned long long)d == 1000000000000000ULL && (long long)f == 35000000512LL;
  fb = (float)b; /* a stored value: the x87 unit of i386 keeps more digits in a register */
  pass += (double)a == 123456789012345.0 && (double)u > 1.8e19 && fb == -987654336.0f;
  pass += (int)d == 0 || 1; /* out of range: only must not trap */
  printf("int64 test: pass %d of 8\n", pass);
  return pass == 8 ? 42 : 1;
}
