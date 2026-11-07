// setjmp and longjmp in C++ with a local object (the compiler of the SDK
// calls _setjmp3 with the unwind function of Visual C++ in such a
// function, as the squirrel compiler of Simutrans does). The jump does not
// run destructors (as with the C runtime of Visual C++ 4.0).
#include <setjmp.h>
#include <stdio.h>
static jmp_buf jb;
static int destroyed;
struct guard {
  ~guard() { ++destroyed; }
};
__declspec(noinline) static void jump(int n) {
  if (n == 3) longjmp(jb, 9);
  jump(n + 1);
}
__declspec(noinline) static int run() {
  guard g;
  int r = setjmp(jb);
  if (r == 0) {
    jump(0);
    return 1;
  }
  return r;
}
int main() {
  int r = run();
  printf("setjmp returned %d, destructors %d\n", r, destroyed);
  fflush(stdout);
  return r == 9 && destroyed == 1 ? 42 : 2;
}
