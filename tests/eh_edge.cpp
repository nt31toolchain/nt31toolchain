// C++ exceptions from large and variable stack frames, catch blocks and
// destructors.
#include <cstdio>
#include <cstring>
#include <exception>
#include <stdexcept>
#include <string>
static int pass, fail;
#define CHECK(c) do { if (c) ++pass; else { ++fail; printf("FAIL line %d\n", __LINE__); } } while (0)
static int live;
struct T { T() { ++live; } ~T() { --live; } };
__attribute__((noinline)) static void boom(int v) { T t; throw std::runtime_error("boom" + std::to_string(v)); }
__attribute__((noinline)) static int bigCatch(int n) {
  char big[70000];
  std::memset(big, 1, sizeof big);
  T t;
  try { boom(n); } catch (const std::exception &e) { return (int)std::strlen(e.what()) + big[69999]; }
  return -1;
}
__attribute__((noinline)) static int vlaCatch(int n) {
  char vla[n * 100];
  vla[n * 100 - 1] = 3;
  int r = 0;
  for (int i = 0; i < 3; ++i) {
    char inner[n + i + 1];
    inner[0] = (char)i;
    try { T t; boom(i); } catch (const std::runtime_error &e) { r += e.what()[4] - '0' + inner[0] + vla[n * 100 - 1]; }
  }
  return r;
}
__attribute__((noinline)) static int recurse(int depth) {
  T t;
  try {
    if (depth == 0) boom(0);
    return recurse(depth - 1) + 1;
  } catch (const std::runtime_error &) {
    if (depth == 3) return 100;
    throw;
  }
}
__attribute__((noinline)) static int inCatch(int n) {
  int r = 0;
  try { boom(n); }
  catch (const std::exception &) {
    T t;
    for (int i = 0; i < 4; ++i) {
      try { T u; if (i & 1) boom(i); r += 1; } catch (const std::exception &e) { r += 10; }
    }
    try { throw; } catch (const std::runtime_error &e) { r += e.what()[4] == '7' ? 100 : 0; }
  }
  return r;
}
static double fpsum(double a, double b) {
  double x = a * 1.5, y = b * 2.5;
  try { boom(1); } catch (...) { return x + y; }
  return 0;
}
/* A rethrow from a catch handler to an enclosing try block of the same
   function: the handler and the cleanups run once. */
static int outerCatches;
__attribute__((noinline)) static int enclosingTry(int n) {
  try {
    T t;
    try { boom(n); } catch (...) { throw; }
  } catch (const std::runtime_error &) {
    ++outerCatches;
    return live;
  }
  return -1;
}
struct WithMembers {
  T a, b;
  int value;
  WithMembers(int n) try : value(enclosingTry(n) + (boom(n), 0)) {
  } catch (...) {
    ++outerCatches;
  }
};
/* A destructor that throws and catches an exception of its own while the
   unwind of another exception runs it, in the frame of the catch and in a
   frame between the throw and the catch. */
static int innerCatches;
struct CatchesInDestructor {
  ~CatchesInDestructor() {
    try { throw 2; } catch (int) { ++innerCatches; }
  }
};
__attribute__((noinline)) static void throwPastDestructor() { CatchesInDestructor c; throw 3; }
__attribute__((noinline)) static int destructorCatches() {
  int caught = 0;
  try { CatchesInDestructor c; throw 1; } catch (int v) { caught += v; }
  try { throwPastDestructor(); } catch (int v) { caught += v; }
  return caught;
}
static void quiet() noexcept { boom(9); }
int main(int argc, char **) {
  printf("bigCatch\n"); fflush(stdout);
  CHECK(bigCatch(12) == 7);
  printf("vlaCatch\n"); fflush(stdout);
  CHECK(vlaCatch(5) == 0 + 1 + 2 + 0 + 1 + 2 + 9);
  printf("recurse\n"); fflush(stdout);
  CHECK(recurse(6) == 100 + 3);
  printf("inCatch\n"); fflush(stdout);
  CHECK(inCatch(7) == 122);
  printf("fpsum\n"); fflush(stdout);
  CHECK(fpsum(2.0, 4.0) == 13.0);
  printf("enclosingTry\n"); fflush(stdout);
  CHECK(enclosingTry(3) == 0 && outerCatches == 1);
  outerCatches = 0;
  try { WithMembers w(4); } catch (const std::runtime_error &) { ++outerCatches; }
  CHECK(outerCatches == 3);
  CHECK(live == 0);
  CHECK(std::uncaught_exceptions() == 0);
  printf("destructorCatches\n"); fflush(stdout);
  CHECK(destructorCatches() == 4 && innerCatches == 2);
  std::set_terminate([] { printf("pass %d fail %d\nterminate called\n", pass, fail); fflush(stdout); printf("code %d\n", pass == 10 && fail == 0 ? 42 : 2); fflush(stdout); exit(pass == 10 && fail == 0 ? 42 : 2); });
  printf("before noexcept\n"); fflush(stdout);
  if (argc > 1) throw 1;
  quiet();
  return 1;
}
