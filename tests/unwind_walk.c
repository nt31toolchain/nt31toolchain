/* Stack walk with the function table interface of Windows NT for MIPS
   (RtlLookupFunctionEntry, RtlVirtualUnwind). */
#include <stdio.h>
#include <string.h>
typedef struct { unsigned long Begin, End, Handler, HandlerData, PrologEnd; } RF;
unsigned long RtlVirtualUnwind(unsigned long pc, RF *fe, void *ctx, unsigned char *inFunc, unsigned long *establisher, void *ctxPtrs);
RF *RtlLookupFunctionEntry(unsigned long pc);
void RtlCaptureContext(void *ctx);
int main(int, char **);
static int f1(int), f2(int), f3(int);
static unsigned long g_main_marker, g_f1_marker;
static int g_ok;
#define REG(c, r) (*(unsigned long *)((char *)(c) + 0x90 + 4 * (r)))
__attribute__((noinline)) static int f3(int d) {
  unsigned long ctx[0x140 / 4];
  unsigned long pc, est = 0, prevEst = 0;
  unsigned char inFunc;
  int i, seen = 0;
  const char *want[] = {"f3", "f2", "f1", "main"};
  unsigned long addr[4];
  addr[0] = (unsigned long)f3; addr[1] = (unsigned long)f2; addr[2] = (unsigned long)f1; addr[3] = (unsigned long)main;
  memset(ctx, 0, sizeof ctx);
  RtlCaptureContext(ctx);
  pc = REG(ctx, 31) - 4;
  for (i = 0; i < 8; i++) {
    RF *fe = RtlLookupFunctionEntry(pc);
    const char *name = "?";
    int k;
    if (!fe) { printf("  #%d pc=%08lx no entry\n", i, pc); break; }
    for (k = 0; k < 4; k++) if (fe->Begin == addr[k]) name = want[k];
    pc = RtlVirtualUnwind(pc, fe, ctx, &inFunc, &est, 0);
    printf("  #%d %-4s begin=%08lx est=%08lx sp=%08lx nextpc=%08lx\n", i, name, fe->Begin, est, REG(ctx, 29), pc);
    if (i < 4 && strcmp(name, want[i]) == 0 && est > prevEst) seen++;
    if (i == 1) g_ok += (REG(ctx, 29) <= g_f1_marker && g_f1_marker < REG(ctx, 29) + 4096);  /* popped f2: sp is the sp of f1 */
    if (i == 3) g_ok += (est > g_main_marker && REG(ctx, 29) == est);        /* popped main: sp == entry sp */
    prevEst = est;
  }
  g_ok += (seen == 4);
  return d + seen;
}
__attribute__((noinline)) static int f2(int d) {
  volatile char big[70000];
  big[0] = (char)d; big[69999] = 1;
  return f3(d + 1) + big[0] + big[69999];
}
__attribute__((noinline)) static int f1(int d) {
  volatile int n = 40 + d;
  int vla[n];
  volatile double fd = 1.5;
  register int a = d * 3, b = d * 5, c = d * 7;
  g_f1_marker = (unsigned long)&n;
  vla[0] = a; vla[n - 1] = b;
  return f2(d + 1) + vla[0] + vla[n - 1] + c + (int)fd + a + b;
}
int main(int argc, char **argv) {
  volatile int marker = argc;
  int r;
  g_main_marker = (unsigned long)&marker;
  r = f1(1);
  printf("r=%d ok=%d\n", r, g_ok);
  return g_ok == 3 ? 42 : 1;
}
