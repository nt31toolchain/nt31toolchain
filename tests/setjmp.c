/* longjmp out of nested calls with large stack frames. */
#include <setjmp.h>
#include <stdio.h>
#include <string.h>
/* The guard after the buffer shows a setjmp that stores more than
   sizeof(jmp_buf). */
static struct {
  jmp_buf jb;
  unsigned char guard[256];
} jump;
static volatile int depth;
__declspec(noinline) static void deep(int n) {
  char pad[300];
  pad[0] = (char)n;
  depth = n + pad[0] * 0;
  if (n == 5) longjmp(jump.jb, 7);
  deep(n + 1);
}
static int guard_intact(void) {
  size_t i;
  for (i = 0; i < sizeof(jump.guard); i++)
    if (jump.guard[i] != 0xa5) return 0;
  return 1;
}
int main(void) {
  int r;
  memset(jump.guard, 0xa5, sizeof(jump.guard));
  r = setjmp(jump.jb);
  if (r == 0) { deep(0); printf("FAIL no jump\n"); return 1; }
  printf("longjmp returned %d at depth %d, sizeof(jmp_buf) %u\n", r, depth, (unsigned)sizeof(jmp_buf));
  if (!guard_intact()) { printf("FAIL setjmp wrote after the jmp_buf\n"); return 3; }
  fflush(stdout);
  return r == 7 && depth == 5 ? 42 : 2;
}
