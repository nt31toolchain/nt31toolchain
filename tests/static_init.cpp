// Function-local static objects initialized from several threads at the same
// time. Compiled without -fno-threadsafe-statics. Link with libcmt.lib.
#include <atomic>
#include <cstdio>
#include <stdexcept>
#include <thread>
#include <vector>

static std::atomic<int> constructions{0};
struct Slow {
  int value;
  Slow() : value(41) {
    ++constructions;
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    ++value;
  }
};
static Slow &instance() {
  static Slow s;
  return s;
}
#if defined(__cpp_exceptions)
static int attempts;
static int &flaky() {
  static int v = (++attempts < 3 ? throw std::runtime_error("not yet") : 7);
  return v;
}
#endif

int main() {
  int pass = 0;
  std::atomic<int> sum{0};
  std::vector<std::thread> threads;
  for (int t = 0; t < 6; ++t)
    threads.emplace_back([&] { sum += instance().value; });
  for (std::thread &t : threads)
    t.join();
  pass += constructions == 1;
  pass += sum == 6 * 42;
#if defined(__cpp_exceptions)
  int failures = 0;
  for (int i = 0; i < 2; ++i)
    try { flaky(); } catch (const std::runtime_error &) { ++failures; }
  pass += failures == 2 && flaky() == 7 && attempts == 3;
#else
  ++pass;
#endif
  std::printf("static init test: pass %d of 3\n", pass);
  return pass == 3 ? 42 : 1;
}
