// dynamic_cast with more than one base class subobject of the same type.
#include <cstdio>
static int ok;
#define CHECK(c) do { if (c) ++ok; else std::printf("FAIL line %d\n", __LINE__); } while (0)
struct Base { virtual ~Base() = default; int b = 1; };
struct Left : Base { int l = 2; };
struct Right : Base { int r = 3; };
struct Both : Left, Right { int x = 4; };
struct Mid : Both { int m = 5; };
struct Hidden : private Left { Left *left() { return this; } virtual void f() {} };
struct Other { virtual ~Other() = default; };
struct Wide : Left, Other { };
int main() {
  Mid mid;
  Base *viaLeft = static_cast<Left *>(&mid);
  Base *viaRight = static_cast<Right *>(&mid);
  CHECK(viaLeft != viaRight);
  CHECK(dynamic_cast<Left *>(viaLeft) == static_cast<Left *>(&mid));
  CHECK(dynamic_cast<Right *>(viaRight) == static_cast<Right *>(&mid));
  CHECK(dynamic_cast<Right *>(viaLeft) == static_cast<Right *>(&mid));   // cross cast, Right is unique
  CHECK(dynamic_cast<Both *>(viaRight) == static_cast<Both *>(&mid));
  CHECK(dynamic_cast<Mid *>(viaLeft) == &mid && dynamic_cast<Mid *>(viaRight) == &mid);
  CHECK(dynamic_cast<void *>(viaRight) == static_cast<void *>(&mid));
  Left *left = &mid;
  Right *right = &mid;
  CHECK(dynamic_cast<Base *>(static_cast<Both *>(&mid)->Left::b ? static_cast<Base *>(left) : nullptr) == viaLeft);
  CHECK(dynamic_cast<Right *>(left) == right && dynamic_cast<Left *>(right) == left);
  Wide wide;
  Other *other = &wide;
  CHECK(dynamic_cast<Base *>(other) == static_cast<Base *>(&wide));   // unique Base
  Other *otherInMid = nullptr;
  CHECK(dynamic_cast<Base *>(otherInMid) == nullptr);
  struct Diamond : Left, Right, Other { } diamond;
  other = &diamond;
  CHECK(dynamic_cast<Base *>(other) == nullptr);                       // ambiguous Base
  CHECK(dynamic_cast<Left *>(other) == static_cast<Left *>(&diamond));
  Hidden hidden;
  CHECK(dynamic_cast<Hidden *>(hidden.left()) == nullptr);             // private base
  std::printf("rtti_ambiguous: %d of 14 ok\n", ok);
  return ok == 14 ? 42 : 1;
}
