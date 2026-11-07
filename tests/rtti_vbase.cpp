// dynamic_cast and typeid with virtual base classes, also cross casts,
// dynamic_cast<void *>, bad_cast and bad_typeid.
#include <cstdio>
#include <cstring>
#include <memory>
#include <typeinfo>
struct Base { virtual ~Base() = default; int b = 1; };
struct Left : virtual Base { int l = 2; };
struct Right : virtual Base { int r = 3; };
struct Both : Left, Right { int x = 4; };
struct Other { virtual ~Other() = default; };
struct Plain : Base { int p = 5; };
int main() {
  int ok = 0; setvbuf(stdout, 0, _IONBF, 0);
  std::unique_ptr<Base> pb = std::make_unique<Both>();
  std::printf("L%d ", __LINE__); ok += dynamic_cast<Both *>(pb.get()) != nullptr;
  std::printf("L%d ", __LINE__); ok += dynamic_cast<Left *>(pb.get()) != nullptr && dynamic_cast<Left *>(pb.get())->l == 2;
  std::printf("L%d ", __LINE__); ok += dynamic_cast<Right *>(pb.get())->r == 3;
  std::printf("L%d ", __LINE__); ok += dynamic_cast<Other *>(pb.get()) == nullptr;
  std::printf("L%d ", __LINE__); ok += dynamic_cast<Plain *>(pb.get()) == nullptr;
  Left *pl = dynamic_cast<Left *>(pb.get());
  std::printf("L%d ", __LINE__); ok += dynamic_cast<Right *>(pl) != nullptr;                 /* cross cast */
  std::printf("L%d ", __LINE__); ok += dynamic_cast<void *>(pl) == static_cast<void *>(dynamic_cast<Both *>(pb.get()));
  std::printf("L%d ", __LINE__); ok += typeid(*pb) == typeid(Both) && typeid(*pb) != typeid(Base);
  std::printf("L%d ", __LINE__); ok += std::strstr(typeid(*pb).name(), "Both") != nullptr;
  Plain plain; Base &rb = plain;
  std::printf("L%d ", __LINE__); ok += typeid(rb) == typeid(Plain) && dynamic_cast<Plain &>(rb).p == 5;
#if defined(__cpp_exceptions)
  try { (void)dynamic_cast<Other &>(rb); } catch (const std::bad_cast &) { ++ok; }
  Base *null = nullptr;
  try { (void)typeid(*null); } catch (const std::bad_typeid &) { ++ok; }
#else
  ok += dynamic_cast<Other *>(&rb) == nullptr;
  ++ok;
#endif
  std::printf("RTTI: %d of 12 ok, name=%s\n", ok, typeid(*pb).name());
  return ok == 12 ? 42 : 1;
}
