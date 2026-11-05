/* XPTC__InvokebyIndex of the PowerPC xptcall code of Old Moon
 * (xptcinvoke_ppc_nt.cpp, xptcppc_nt.h) without XPCOM: a call with words,
 * an aligned int64, a float, a double and stack arguments must give the
 * callee each value. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "xptcppc_nt.h"

typedef int32_t nsresult;

extern "C" nsresult
XPTC__InvokebyIndex(const uint32_t* aGpr, const uint64_t* aFpr,
                     const uint8_t* aStackArgs, uint32_t aStackArgBytes,
                     const void* aDescriptor);

static int gFailures = 0;
static void* gSelf;
static int32_t gA, gB, gF, gG, gH, gI, gJ, gK;
static int64_t gC;
static float gD;
static double gE;

static int32_t
Callee(void* self, int32_t a, int32_t b, int64_t c, float d, double e,
       int32_t f, int32_t g, int32_t h, int32_t i, int32_t j, int32_t k)
{
  gSelf = self;
  gA = a; gB = b; gC = c; gD = d; gE = e;
  gF = f; gG = g; gH = h; gI = i; gJ = j; gK = k;
  return 1234;
}

#define CHECK(cond, msg) \
  do { \
    if (!(cond)) { \
      printf("FAIL: %s\n", msg); \
      gFailures++; \
    } \
  } while (0)

static void
PutWord(uint32_t* aGpr, uint8_t* aStack, uint32_t* aStackBytes,
        const nt31_ppc_cc::ArgSlot& aSlot, uint32_t aValue)
{
  if (aSlot.gprIndex >= 0) {
    aGpr[aSlot.gprIndex] = aValue;
    return;
  }
  uint32_t rel = (uint32_t)aSlot.stackOffset - nt31_ppc_cc::kStackArgBase;
  memcpy(&aStack[rel], &aValue, 4);
  if (rel + 4 > *aStackBytes) {
    *aStackBytes = rel + 4;
  }
}

static void
PutFloat(uint64_t* aFpr, uint8_t* aStack, uint32_t* aStackBytes,
         const nt31_ppc_cc::ArgSlot& aSlot, double aValue, uint32_t aSize)
{
  if (aSlot.fprIndex >= 0) {
    memcpy(&aFpr[aSlot.fprIndex], &aValue, 8);
  }
  if (aSlot.stackOffset >= 0) {
    uint32_t rel = (uint32_t)aSlot.stackOffset - nt31_ppc_cc::kStackArgBase;
    if (aSize == 8) {
      memcpy(&aStack[rel], &aValue, 8);
    } else {
      float f = (float)aValue;
      memcpy(&aStack[rel], &f, 4);
    }
    if (rel + aSize > *aStackBytes) {
      *aStackBytes = rel + aSize;
    }
  }
}

int
main(void)
{
  uint32_t gpr[nt31_ppc_cc::kNumGPRs] = {0};
  uint64_t fpr[nt31_ppc_cc::kNumFPRs] = {0};
  uint8_t stack[256] = {0};
  uint32_t stackBytes = 0;

  nt31_ppc_cc::Cursor cursor;

  void* selfValue = (void*)(uintptr_t)0x1234abcdu;
  int32_t a = 11, b = 22;
  int64_t c = 0x1122334455667788LL;
  float d = 3.5f;
  double e = 9.75;
  int32_t f = 101, g = 102, h = 103, i = 104, j = 105, k = 106;

  PutWord(gpr, stack, &stackBytes, cursor.Word(), (uint32_t)(uintptr_t)selfValue);
  PutWord(gpr, stack, &stackBytes, cursor.Word(), (uint32_t)a);
  PutWord(gpr, stack, &stackBytes, cursor.Word(), (uint32_t)b);
  {
    nt31_ppc_cc::ArgSlot lo, hi;
    cursor.Int64(lo, hi);
    PutWord(gpr, stack, &stackBytes, lo, (uint32_t)(uint64_t)c);
    PutWord(gpr, stack, &stackBytes, hi, (uint32_t)((uint64_t)c >> 32));
  }
  PutFloat(fpr, stack, &stackBytes, cursor.Float(false), (double)d, 4);
  PutFloat(fpr, stack, &stackBytes, cursor.Float(true), e, 8);
  PutWord(gpr, stack, &stackBytes, cursor.Word(), (uint32_t)f);
  PutWord(gpr, stack, &stackBytes, cursor.Word(), (uint32_t)g);
  PutWord(gpr, stack, &stackBytes, cursor.Word(), (uint32_t)h);
  PutWord(gpr, stack, &stackBytes, cursor.Word(), (uint32_t)i);
  PutWord(gpr, stack, &stackBytes, cursor.Word(), (uint32_t)j);
  PutWord(gpr, stack, &stackBytes, cursor.Word(), (uint32_t)k);

  const void* descriptor = (const void*)&Callee;
  nsresult result =
      XPTC__InvokebyIndex(gpr, fpr, stack, stackBytes, descriptor);

  CHECK(result == 1234, "return value");
  CHECK(gSelf == selfValue, "self");
  CHECK(gA == a, "a");
  CHECK(gB == b, "b");
  CHECK(gC == c, "c (int64)");
  CHECK(gD == d, "d (float)");
  CHECK(gE == e, "e (double)");
  CHECK(gF == f, "f (stack overflow)");
  CHECK(gG == g, "g (stack overflow)");
  CHECK(gH == h, "h (stack overflow)");
  CHECK(gI == i, "i (stack overflow)");
  CHECK(gJ == j, "j (stack overflow)");
  CHECK(gK == k, "k (stack overflow)");

  printf("xptc ppc invoke test: %d failures\n", gFailures);
  return gFailures == 0 ? 42 : 1;
}
