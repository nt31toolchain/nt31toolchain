/* Standalone test of the PowerPC Windows NT xptcall stubs
 * (ports/apps/palemoon/.../xptcall/md/win32/xptcstubs_asm_ppc_nt.s,
 * xptcppc_nt.h), without XPCOM: a naked virtual method jumps to the shared
 * stub as nsXPTCStubBase::StubN does, and a test PrepareAndDispatch decodes
 * the captured registers and stack with the real Cursor. The arguments
 * overflow the FPRs and GPRs and need int64 alignment. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "xptcppc_nt.h"

static int gFailures = 0;

#define CHECK(cond, msg) \
  do { \
    if (!(cond)) { \
      printf("FAIL: %s\n", msg); \
      gFailures++; \
    } \
  } while (0)

static const uint32_t kMethodIndex = 7;
static const int kDoubles = 13;
static const int kTrailing = 9;

struct Target {
  virtual int32_t Method(int32_t i1, int32_t i2, int64_t l, double d0,
                         float f, double d1, double d2, double d3, double d4,
                         double d5, double d6, double d7, double d8,
                         double d9, double d10, double d11, double d12,
                         int32_t j0, int32_t j1, int32_t j2, int32_t j3,
                         int32_t j4, int32_t j5, int32_t j6, int32_t j7,
                         int32_t j8);
};

__attribute__((naked)) int32_t
Target::Method(int32_t, int32_t, int64_t, double, float, double, double,
               double, double, double, double, double, double, double,
               double, double, double, int32_t, int32_t, int32_t, int32_t,
               int32_t, int32_t, int32_t, int32_t, int32_t)
{
  __asm__("li 11, 7\n"
          "b nt31_ppc_xptc_shared_stub\n");
}

static Target gTarget;

static double
ExpectedDouble(int k)
{
  return k + 0.25;
}

static uint32_t
ReadWord(const nt31_ppc_cc::ArgSlot& aSlot, const uint32_t* aGpr,
         const uint8_t* aStack)
{
  if (aSlot.gprIndex >= 0) {
    return aGpr[aSlot.gprIndex];
  }
  uint32_t value;
  memcpy(&value, &aStack[aSlot.stackOffset - nt31_ppc_cc::kStackArgBase], 4);
  return value;
}

static double
ReadFloat(const nt31_ppc_cc::ArgSlot& aSlot, const uint64_t* aFpr,
          const uint8_t* aStack, bool aIsDouble)
{
  double d;
  if (aSlot.fprIndex >= 0) {
    memcpy(&d, &aFpr[aSlot.fprIndex], 8);
    return d;
  }
  const uint8_t* p = &aStack[aSlot.stackOffset - nt31_ppc_cc::kStackArgBase];
  if (aIsDouble) {
    memcpy(&d, p, 8);
    return d;
  }
  float f;
  memcpy(&f, p, 4);
  return f;
}

extern "C" int32_t
PrepareAndDispatch(void* self, uint32_t methodIndex, const uint32_t* aGpr,
                   const uint64_t* aFpr, const uint8_t* aStack)
{
  CHECK(self == &gTarget, "self");
  CHECK(methodIndex == kMethodIndex, "method index");

  nt31_ppc_cc::Cursor cursor;
  cursor.Word();
  CHECK(ReadWord(cursor.Word(), aGpr, aStack) == 101, "i1");
  CHECK(ReadWord(cursor.Word(), aGpr, aStack) == 102, "i2");
  nt31_ppc_cc::ArgSlot lo, hi;
  cursor.Int64(lo, hi);
  uint64_t l = ReadWord(lo, aGpr, aStack) |
               ((uint64_t)ReadWord(hi, aGpr, aStack) << 32);
  CHECK(l == 0x1122334455667788ULL, "l (int64, aligned)");
  CHECK(ReadFloat(cursor.Float(true), aFpr, aStack, true) == ExpectedDouble(0),
        "d0");
  CHECK(ReadFloat(cursor.Float(false), aFpr, aStack, false) == 3.5, "f");
  for (int k = 1; k < kDoubles; k++) {
    if (ReadFloat(cursor.Float(true), aFpr, aStack, true) != ExpectedDouble(k)) {
      printf("FAIL: d%d\n", k);
      gFailures++;
    }
  }
  for (int k = 0; k < kTrailing; k++) {
    if (ReadWord(cursor.Word(), aGpr, aStack) != (uint32_t)(200 + k)) {
      printf("FAIL: j%d\n", k);
      gFailures++;
    }
  }
  return 4321;
}

int
main(void)
{
  Target* volatile target = &gTarget;
  int32_t result = target->Method(
      101, 102, 0x1122334455667788LL, ExpectedDouble(0), 3.5f,
      ExpectedDouble(1), ExpectedDouble(2), ExpectedDouble(3),
      ExpectedDouble(4), ExpectedDouble(5), ExpectedDouble(6),
      ExpectedDouble(7), ExpectedDouble(8), ExpectedDouble(9),
      ExpectedDouble(10), ExpectedDouble(11), ExpectedDouble(12),
      200, 201, 202, 203, 204, 205, 206, 207, 208);
  CHECK(result == 4321, "return value");

  printf("xptc ppc stubs test: %d failures\n", gFailures);
  return gFailures == 0 ? 42 : 1;
}
