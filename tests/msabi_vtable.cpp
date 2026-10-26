// Virtual functions, templates, lambdas and a static object with a
// constructor and a destructor.
#include <stdio.h>
#include <stdlib.h>
struct Shape { virtual ~Shape() {} virtual int area() const = 0; };
struct Rect : Shape { int w, h; Rect(int w, int h) : w(w), h(h) {} int area() const override { return w * h; } };
struct Sq : Rect { Sq(int s) : Rect(s, s) {} };
struct Global { int v; Global() : v(7) { printf("static ctor\n"); } ~Global() { printf("static dtor\n"); } };
static Global g;
template <typename T, int N> struct Arr { T d[N]; constexpr int size() const { return N; } };
template <typename F> int apply(F f, int x) { return f(x); }
int main() {
  Shape *s[2] = { new Rect(2, 3), new Sq(5) };
  int total = 0;
  for (auto *p : s) { total += p->area(); delete p; }
  Arr<long long, 4> a{{1, 2, 3, 4}};
  long long sum = 0; for (auto v : a.d) sum += v;
  int r = apply([&](int x) { return x + total + (int)sum + g.v; }, 0);
  printf("total=%d sum=%d r=%d\n", total, (int)sum, r);
  return r == 48 ? 42 : 1;
}
