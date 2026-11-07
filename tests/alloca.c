/* Stack allocations larger than a page (alloca, variable-length arrays,
   a large frame): the stack must grow through its guard page in order. A
   function without calls of its own also calls the stack probe in its
   prologue, and must return to its caller after it. An exception goes
   through a function with alloca (its frame pointer): the unwinder of the
   system restores the stack from it, and runs the __finally of it. */
#include <windows.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>

__declspec(noinline) static int use(char *p, int n) {
  int i, sum = 0;
  memset(p, 1, (size_t)n);
  for (i = 0; i < n; i += 997)
    sum += p[i];
  return sum;
}
__declspec(noinline) static int vla(int n) {
  char block[n];
  return use(block, n);
}
__declspec(noinline) static int nested(int n, int depth) {
  char *a = (char *)_alloca((size_t)n);
  int r = use(a, n);
  if (depth)
    r += nested(n + 4096, depth - 1);
  return r + a[n - 1];
}
__declspec(noinline) static int large_frame(int n) {
  volatile char block[8192];
  volatile int step = 512;
  int i, sum = 0;
  for (i = 0; i < (int)sizeof(block); i += step)
    block[i] = (char)n;
  for (i = 0; i < (int)sizeof(block); i += step)
    sum += block[i];
  return sum;
}
static volatile int finally_ran;
__declspec(noinline) static void raise_it(void) {
  RaiseException(0xE0000042, 0, 0, NULL);
}
__declspec(noinline) static int through_alloca(int n) {
  char *a = (char *)_alloca((size_t)n);
  int r;
  __try {
    r = use(a, n);
    raise_it();
  } __finally {
    finally_ran = a[n - 1];
  }
  return r;
}
static int exception_through_alloca(void) {
  volatile int before = 1234, caught = 0;
  __try {
    through_alloca(20000);
  } __except (GetExceptionCode() == 0xE0000042) {
    caught = 1;
  }
  return caught && finally_ran == 1 && before == 1234;
}
int main(void) {
  volatile int big = 300000, small = 100;
  int r1 = vla(big), r2 = vla(small), r3 = nested(50000, 4), r4 = large_frame(2);
  int r5 = exception_through_alloca();
  printf("vla %d %d nested %d large frame %d exception %d\n", r1, r2, r3, r4, r5);
  return r1 == 301 && r2 == 1 && r3 > 0 && r4 == 32 && r5 ? 42 : 1;
}
