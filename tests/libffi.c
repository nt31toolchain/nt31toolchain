/* ffi_call and ffi_closure of the libffi port with int32, int64, float,
 * double, pointer and stack arguments (the arguments of
 * xptc_ppc_invoke.cpp). */
#include <ffi.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int gFailures = 0;
#define CHECK(cond, msg) \
  do { \
    if (!(cond)) { \
      printf("FAIL: %s\n", msg); \
      gFailures++; \
    } \
  } while (0)

/* The function that ffi_call calls. */
static int32_t
target(void *p, int32_t a, int32_t b, int64_t c, float d, double e,
       int32_t f, int32_t g, int32_t h, int32_t i, int32_t j, int32_t k)
{
  /* A simple, order-sensitive checksum: wrong argument placement almost
   * certainly changes this value. */
  int32_t sum = a + b + (int32_t)(c >> 32) + (int32_t)c +
                (int32_t)d + (int32_t)e + f + g + h + i + j + k;
  if ((uintptr_t)p != 0x1234abcdu)
    sum = -1;
  return sum;
}

static void
test_ffi_call(void)
{
  ffi_cif cif;
  ffi_type *arg_types[12];
  void *arg_values[12];
  ffi_status status;
  int32_t result = 0;

  void *p = (void *)(uintptr_t)0x1234abcdu;
  int32_t a = 11, b = 22;
  int64_t c = 0x1122334455667788LL;
  float d = 3.5f;
  double e = 9.75;
  int32_t f = 101, g = 102, h = 103, i = 104, j = 105, k = 106;

  arg_types[0] = &ffi_type_pointer; arg_values[0] = &p;
  arg_types[1] = &ffi_type_sint32;  arg_values[1] = &a;
  arg_types[2] = &ffi_type_sint32;  arg_values[2] = &b;
  arg_types[3] = &ffi_type_sint64;  arg_values[3] = &c;
  arg_types[4] = &ffi_type_float;   arg_values[4] = &d;
  arg_types[5] = &ffi_type_double;  arg_values[5] = &e;
  arg_types[6] = &ffi_type_sint32;  arg_values[6] = &f;
  arg_types[7] = &ffi_type_sint32;  arg_values[7] = &g;
  arg_types[8] = &ffi_type_sint32;  arg_values[8] = &h;
  arg_types[9] = &ffi_type_sint32;  arg_values[9] = &i;
  arg_types[10] = &ffi_type_sint32; arg_values[10] = &j;
  arg_types[11] = &ffi_type_sint32; arg_values[11] = &k;

  status = ffi_prep_cif(&cif, FFI_DEFAULT_ABI, 12, &ffi_type_sint32, arg_types);
  CHECK(status == FFI_OK, "ffi_prep_cif status");

  ffi_call(&cif, (void (*)(void))target, &result, arg_values);

  int32_t expect = target(p, a, b, c, d, e, f, g, h, i, j, k);
  CHECK(result == expect, "ffi_call result");
  printf("ffi_call: got %d, expect %d\n", result, expect);
}

/* The handler of the closure: it records its arguments. */
static void *gClosureSelf;
static int32_t gClosureA, gClosureB, gClosureF, gClosureG, gClosureH, gClosureI, gClosureJ, gClosureK;
static int64_t gClosureC;
static float gClosureD;
static double gClosureE;

static void
closure_handler(ffi_cif *cif, void *ret, void **args, void *user_data)
{
  (void)cif;
  (void)user_data;
  gClosureSelf = *(void **)args[0];
  gClosureA = *(int32_t *)args[1];
  gClosureB = *(int32_t *)args[2];
  gClosureC = *(int64_t *)args[3];
  gClosureD = *(float *)args[4];
  gClosureE = *(double *)args[5];
  gClosureF = *(int32_t *)args[6];
  gClosureG = *(int32_t *)args[7];
  gClosureH = *(int32_t *)args[8];
  gClosureI = *(int32_t *)args[9];
  gClosureJ = *(int32_t *)args[10];
  gClosureK = *(int32_t *)args[11];
  *(int32_t *)ret = gClosureA + gClosureF;
}

typedef int32_t (*target_fn)(void *, int32_t, int32_t, int64_t, float,
                              double, int32_t, int32_t, int32_t, int32_t,
                              int32_t, int32_t);

static void
test_ffi_closure(void)
{
  ffi_cif cif;
  ffi_type *arg_types[12];
  ffi_closure *closure;
  target_fn callable;
  ffi_status status;

  arg_types[0] = &ffi_type_pointer;
  arg_types[1] = &ffi_type_sint32;
  arg_types[2] = &ffi_type_sint32;
  arg_types[3] = &ffi_type_sint64;
  arg_types[4] = &ffi_type_float;
  arg_types[5] = &ffi_type_double;
  arg_types[6] = &ffi_type_sint32;
  arg_types[7] = &ffi_type_sint32;
  arg_types[8] = &ffi_type_sint32;
  arg_types[9] = &ffi_type_sint32;
  arg_types[10] = &ffi_type_sint32;
  arg_types[11] = &ffi_type_sint32;

  status = ffi_prep_cif(&cif, FFI_DEFAULT_ABI, 12, &ffi_type_sint32, arg_types);
  CHECK(status == FFI_OK, "ffi_prep_cif (closure) status");

  closure = ffi_closure_alloc(sizeof(ffi_closure), (void **)&callable);
  CHECK(closure != NULL, "ffi_closure_alloc");

  status = ffi_prep_closure_loc(closure, &cif, closure_handler, NULL, (void *)callable);
  CHECK(status == FFI_OK, "ffi_prep_closure_loc status");

  void *p = (void *)(uintptr_t)0x5678abcdu;
  int32_t a = 211, b = 222;
  int64_t c = 0x99aabbccddeeff00LL;
  float d = 1.5f;
  double e = 4.25;
  int32_t f = 201, g = 202, h = 203, i = 204, j = 205, k = 206;

  int32_t result = callable(p, a, b, c, d, e, f, g, h, i, j, k);

  CHECK(gClosureSelf == p, "closure self");
  CHECK(gClosureA == a, "closure a");
  CHECK(gClosureB == b, "closure b");
  CHECK(gClosureC == c, "closure c (int64)");
  CHECK(gClosureD == d, "closure d (float)");
  CHECK(gClosureE == e, "closure e (double)");
  CHECK(gClosureF == f, "closure f (stack overflow)");
  CHECK(gClosureG == g, "closure g (stack overflow)");
  CHECK(gClosureH == h, "closure h (stack overflow)");
  CHECK(gClosureI == i, "closure i (stack overflow)");
  CHECK(gClosureJ == j, "closure j (stack overflow)");
  CHECK(gClosureK == k, "closure k (stack overflow)");
  CHECK(result == a + f, "closure return value");
  printf("ffi_closure: got %d, expect %d\n", result, a + f);

  ffi_closure_free(closure);
}

int
main(void)
{
  test_ffi_call();
  test_ffi_closure();
  printf("libffi test: %d failures\n", gFailures);
  return gFailures == 0 ? 42 : 1;
}
