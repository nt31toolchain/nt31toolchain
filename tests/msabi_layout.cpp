// Class layout of the Microsoft C++ ABI: multiple and virtual base classes,
// member pointers, class results and static objects.
#include <stdio.h>
#include <stdlib.h>
struct Str { char b[24]; int n; Str(const char *s) : n(0) { while ((b[n] = s[n])) n++; } Str(const Str &o) : n(o.n) { for (int i = 0; i <= n; i++) b[i] = o.b[i]; } ~Str() {} };
struct A { int a = 1; virtual ~A() {} virtual int f() { return a; } };
struct B { int b = 2; virtual ~B() {} virtual int g() { return b; } };
struct C : A, B { int c = 4; int f() override { return 10 + c; } int g() override { return 20 + c; } Str name(int k) { Str s("cname"); s.n += k; return s; } };
struct V { int v = 100; virtual ~V() {} };
struct L : virtual V { int l = 1; };
struct R : virtual V { int r = 2; };
struct Dm : L, R { int d = 3; virtual int sum() { return v + l + r + d; } };
struct Global { int v; Global() : v(7) { printf("static ctor\n"); } ~Global() { printf("static dtor\n"); } };
static Global g;
static Str mk(int i) { return Str(i ? "one" : "zero"); }
static long long big(long long a, double d, int i, long long b) { return a * 2 + (long long)d + i + b; }
int main() {
  C *c = new C; A *pa = c; B *pb = c;
  int r1 = pa->f() + pb->g();              /* 14 + 24 = 38 */
  Str s = c->name(2); Str t = mk(1);
  int (C::*pm)() = &C::g; int C::*pd = &C::c;
  int r2 = (c->*pm)() + c->*pd;            /* 24 + 4 = 28 */
  Dm *d = new Dm; V *pv = d; R *pr = d;
  int r3 = d->sum() + pv->v + pr->r;       /* 106 + 100 + 2 = 208 */
  long long r4 = big(1LL << 33, 2.5, 3, 4); /* 2^34 + 2 + 3 + 4 */
  printf("r1=%d r2=%d r3=%d s=%s/%d t=%s r4hi=%d r4lo=%d g=%d\n", r1, r2, r3, s.b, s.n, t.b, (int)(r4 >> 32), (int)r4, g.v);
  delete pb; delete pv;
  return (r1 == 38 && r2 == 28 && r3 == 208 && s.n == 7 && (int)(r4 >> 32) == 4 && (int)r4 == 9) ? 42 : 1;
}
