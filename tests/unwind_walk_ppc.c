/* Stack walk with the function table interface of Windows NT for PowerPC
   (RtlLookupFunctionEntry, RtlVirtualUnwind): the system unwinder must
   understand the prologues of the compiler, for a frame larger than 32 KB
   (stack probe, stwux) and for a function with a variable-length array
   (frame pointer). The output shows the establisher frame of each function. */
#include <stdio.h>
#include <string.h>

typedef struct { unsigned long Begin, End, Handler, HandlerData, PrologEnd; } RF;
unsigned long RtlVirtualUnwind(unsigned long pc, RF *fe, void *ctx, unsigned char *inFunc, unsigned long *establisher,
                               void *ctxPtrs);
RF *RtlLookupFunctionEntry(unsigned long pc);
int main(int, char **);
static int f1(int), f2(int), f3(int);
static unsigned long g_f1_marker;
static int g_ok;

/* CONTEXT of PowerPC: Fpr0..Fpr31 and Fpscr (8 bytes each), then Gpr0..Gpr31,
   Cr, Xer, Msr, Iar, Lr, Ctr, ContextFlags. */
#define CONTEXT_SIZE 0x1C8
#define GPR(c, r) (*(unsigned long *)((char *)(c) + 0x108 + 4 * (r)))
#define IAR(c) (*(unsigned long *)((char *)(c) + 0x194))

/* capture(ctx): the nonvolatile registers, r1, r2 and the return address
   (as Iar and Lr) of the caller. */
void capture(void *ctx);
__asm__(".text\n"
        ".globl ..capture\n"
        ".p2align 2\n"
        "..capture:\n"
        "  stw 1, 0x10c(3)\n"
        "  stw 2, 0x110(3)\n"
        "  stw 13, 0x13c(3)\n  stw 14, 0x140(3)\n  stw 15, 0x144(3)\n  stw 16, 0x148(3)\n"
        "  stw 17, 0x14c(3)\n  stw 18, 0x150(3)\n  stw 19, 0x154(3)\n  stw 20, 0x158(3)\n"
        "  stw 21, 0x15c(3)\n  stw 22, 0x160(3)\n  stw 23, 0x164(3)\n  stw 24, 0x168(3)\n"
        "  stw 25, 0x16c(3)\n  stw 26, 0x170(3)\n  stw 27, 0x174(3)\n  stw 28, 0x178(3)\n"
        "  stw 29, 0x17c(3)\n  stw 30, 0x180(3)\n  stw 31, 0x184(3)\n"
        "  mflr 0\n"
        "  stw 0, 0x194(3)\n"
        "  stw 0, 0x198(3)\n"
        "  li 0, 7\n"
        "  stw 0, 0x1a0(3)\n"
        "  blr\n");

/* The address of the code of a function: a function pointer is the address
   of its descriptor { code, TOC }. */
#define CODE(f) (*(unsigned long *)(void *)(f))

__attribute__((noinline)) static int f3(int d) {
  unsigned long ctx[CONTEXT_SIZE / 4];
  unsigned long pc, est = 0, prevEst = 0;
  unsigned char inFunc;
  int i, seen = 0;
  const char *want[] = {"f3", "f2", "f1", "main"};
  unsigned long addr[4];
  addr[0] = CODE(f3); addr[1] = CODE(f2); addr[2] = CODE(f1); addr[3] = CODE(main);
  memset(ctx, 0, sizeof ctx);
  capture(ctx);
  pc = IAR(ctx) - 4;
  for (i = 0; i < 8; i++) {
    RF *fe = RtlLookupFunctionEntry(pc);
    const char *name = "?";
    int k;
    if (!fe) { printf("  #%d pc=%08lx no entry\n", i, pc); break; }
    for (k = 0; k < 4; k++) if (fe->Begin == addr[k]) name = want[k];
    pc = RtlVirtualUnwind(pc, fe, ctx, &inFunc, &est, 0);
    printf("  #%d %-4s begin=%08lx est=%08lx sp=%08lx nextpc=%08lx\n", i, name, fe->Begin, est, GPR(ctx, 1), pc);
    if (i < 4 && strcmp(name, want[i]) == 0 && est > prevEst) seen++;
    if (i == 1) g_ok += (GPR(ctx, 1) <= g_f1_marker && g_f1_marker < GPR(ctx, 1) + 4096);  /* popped f2: sp of f1 */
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
  int r = f1(argc);
  printf("r=%d ok=%d\n", r, g_ok);
  return g_ok == 2 ? 42 : 1;
}
