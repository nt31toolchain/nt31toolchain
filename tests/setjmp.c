/* longjmp out of nested calls with large stack frames. */
#include <setjmp.h>
#include <stdio.h>
static jmp_buf jb;
static volatile int depth;
__declspec(noinline) static void deep(int n) {
  char pad[300];
  pad[0] = (char)n;
  depth = n + pad[0] * 0;
  if (n == 5) longjmp(jb, 7);
  deep(n + 1);
}
int main(void) {
  int r = setjmp(jb);
  if (r == 0) { deep(0); printf("FAIL no jump\n"); return 1; }
  printf("longjmp returned %d at depth %d\n", r, depth);
  fflush(stdout);
  return r == 7 && depth == 5 ? 42 : 2;
}
