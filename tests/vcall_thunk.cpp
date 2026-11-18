// A call through a pointer to a virtual member function goes through the
// vcall thunk of the Microsoft C++ ABI, which must pass all arguments on:
// also those on the stack, and floating-point ones in registers.
#include <stdio.h>

struct Base {
  virtual ~Base() {}
  virtual int check(int a, double b, int c, float d, int e, double f, int g, int h, int *out) = 0;
};

struct Impl : Base {
  int check(int a, double b, int c, float d, int e, double f, int g, int h, int *out) override {
    *out = a + c + e + g + h;
    return b == 2.5 && d == 4.5f && f == 6.25 ? 1 : 0;
  }
};

typedef int (Base::*Check)(int, double, int, float, int, double, int, int, int *);

static volatile Check pick = &Base::check;

int main() {
  Impl object;
  Base *base = &object;
  int sum = 0;
  int ok = (base->*pick)(1, 2.5, 3, 4.5f, 5, 6.25, 7, 8, &sum);
  printf("ok=%d sum=%d\n", ok, sum);
  return ok && sum == 24 ? 42 : 1;
}
