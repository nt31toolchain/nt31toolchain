// C++ exceptions: catch by type and base class, rethrow, nesting, destructors.
#include <stdio.h>
static int pass, fail;
#define CHECK(c) do { if (c) ++pass; else { ++fail; printf("FAIL line %d\n", __LINE__); } } while (0)
static int dtors, copies;
struct Base { int b; Base(int v) : b(v) {} virtual ~Base() {} virtual int id() const { return 1; } };
struct Other { int o = 7; virtual ~Other() {} };
struct Derived : Other, Base { int d; Derived(int v) : Base(v), d(v * 2) {} int id() const override { return 2; } };
struct VDerived : virtual Base { int v; VDerived(int x) : Base(x), v(x + 1) {} int id() const override { return 3; } };
struct Guard { int *p; Guard(int *q) : p(q) {} ~Guard() { ++*p; ++dtors; } };
struct Counted {
  int v;
  Counted(int x) : v(x) {}
  Counted(const Counted &o) : v(o.v) { ++copies; }
  ~Counted() { ++dtors; }
};
__attribute__((noinline)) static void thrower(int kind) {
  Guard g(&kind);
  switch (kind) {
  case 1: throw 42;
  case 2: throw Derived(5);
  case 3: throw VDerived(9);
  case 4: throw Counted(11);
  case 5: throw "text";
  case 6: throw 2.5;
  }
}
__attribute__((noinline)) static void middle(int kind, int *count) {
  Guard g1(count);
  char big[6000];
  big[0] = (char)kind; big[5999] = 1;
  Guard g2(count);
  thrower(kind + big[5999] - 1);
  ++*count;
}
__attribute__((noinline)) static int rethrower(int kind) {
  int local = 0;
  try {
    middle(kind, &local);
  } catch (int &i) {
    i += 1;
    throw;
  } catch (...) {
    Guard g(&local);
    throw;
  }
  return local;
}
__attribute__((noinline)) static int nested(int kind) {
  int r = 0;
  try {
    try {
      thrower(kind);
    } catch (int i) {
      r += i;
      try {
        thrower(5);
      } catch (const char *s) {
        r += s[0] == 't' ? 1000 : 0;
      }
      throw Derived(r);
    }
  } catch (const Base &b) {
    r = b.b * 10 + b.id();
  }
  return r;
}
static int deep(int n) {
  Guard g(&n);
  if (n > 50) throw n;
  return deep(n + 1) + 1;
}
int main() {
  int count = 0;
  try { middle(1, &count); CHECK(0); } catch (int i) { CHECK(i == 42); }
  CHECK(count == 2);
  try { thrower(2); CHECK(0); } catch (const Base &b) { CHECK(b.b == 5 && b.id() == 2); }
  try { thrower(2); CHECK(0); } catch (Derived d) { CHECK(d.d == 10 && d.o == 7); }
  try { thrower(3); CHECK(0); } catch (const Base &b) { CHECK(b.b == 9 && b.id() == 3); }
  dtors = 0;
  try { thrower(4); CHECK(0); } catch (Counted c) { CHECK(c.v == 11 && copies == 1); }
  CHECK(dtors == 3);
  try { thrower(5); CHECK(0); } catch (int) { CHECK(0); } catch (const char *s) { CHECK(s[1] == 'e'); }
  try { thrower(6); CHECK(0); } catch (int) { CHECK(0); } catch (...) { CHECK(1); }
  try { rethrower(1); CHECK(0); } catch (int i) { CHECK(i == 43); }
  try { rethrower(6); CHECK(0); } catch (double d) { CHECK(d == 2.5); }
  CHECK(nested(1) == 10422);
  try { deep(0); CHECK(0); } catch (int n) { CHECK(n == 51); }
  int sum = 0;
  for (int i = 0; i < 200; ++i) {
    try { if (i & 1) throw i; sum += 1; } catch (int v) { sum += v; }
  }
  CHECK(sum == 100 + 10000);
  try { thrower(0); CHECK(1); } catch (...) { CHECK(0); }
  printf("pass %d fail %d\n", pass, fail);
  return fail == 0 && pass == 15 ? 42 : 1;
}
