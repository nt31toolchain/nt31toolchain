// thread_local variables: constant and dynamic initialization, one copy for
// each thread. Link with the multithread C runtime (libcmt.lib).
#include <cstdio>
#include <string>
#include <thread>

static int pass, fail;
#define CHECK(c) do { if (c) ++pass; else { ++fail; std::printf("FAIL line %d\n", __LINE__); } } while (0)

static thread_local int counter = 5;
static thread_local char buffer[40000];
thread_local int shared = 100;
struct Tracked {
  int value;
  Tracked() : value(77) {}
};
static thread_local Tracked tracked;
static thread_local std::string text = "initial";

int main() {
  CHECK(counter == 5 && shared == 100);
  counter = 6;
  buffer[39999] = 'z';
  shared += 1;
  CHECK(tracked.value == 77);
  CHECK(text == "initial");
  text += " main";
  tracked.value = 1;

  int seenCounter = 0, seenShared = 0, seenTracked = 0;
  char seenBuffer = 1;
  std::string seenText;
  std::thread([&] {
    seenCounter = counter;
    seenShared = shared;
    seenBuffer = buffer[39999];
    seenTracked = tracked.value;
    seenText = text;
    counter = 9;
    text = "other";
  }).join();
  CHECK(seenCounter == 5 && seenShared == 100 && seenBuffer == 0);
  CHECK(seenTracked == 77);
  CHECK(seenText == "initial");
  CHECK(counter == 6 && shared == 101 && buffer[39999] == 'z' && text == "initial main" && tracked.value == 1);

  std::printf("thread_local test: pass %d fail %d\n", pass, fail);
  return fail == 0 && pass == 7 ? 42 : 1;
}
