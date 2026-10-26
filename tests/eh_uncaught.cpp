// An uncaught exception calls the handler of std::set_terminate.
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <stdexcept>
int main() {
  std::set_terminate([] { printf("terminate called for uncaught exception\n"); fflush(stdout); exit(42); });
  printf("throwing\n"); fflush(stdout);
  throw std::runtime_error("nobody catches this");
}
