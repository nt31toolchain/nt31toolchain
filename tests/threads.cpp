// <thread>, <mutex>, <condition_variable>, <future>, <atomic> and exceptions
// in several threads. Link with the multithread C runtime (libcmt.lib).
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <future>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

static int pass, fail;
#define CHECK(c) do { if (c) ++pass; else { ++fail; std::printf("FAIL line %d\n", __LINE__); } } while (0)

static int throwing_worker(int n) {
  int caught = 0;
  for (int i = 0; i < 200; ++i) {
#if defined(__cpp_exceptions)
    try {
      std::string text = "worker " + std::to_string(n);
      if (i % 2 == 0)
        throw std::runtime_error(text);
    } catch (const std::runtime_error &e) {
      if (e.what() == "worker " + std::to_string(n))
        ++caught;
    }
#else
    if (i % 2 == 0)
      ++caught;
#endif
    if (i % 50 == 0)
      std::this_thread::yield();
  }
  return caught;
}

int main() {
  CHECK(std::thread::hardware_concurrency() >= 1);

  {
    long counter = 0;
    std::mutex m;
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t)
      threads.emplace_back([&] {
        for (int i = 0; i < 5000; ++i) {
          std::lock_guard<std::mutex> lock(m);
          ++counter;
        }
      });
    for (std::thread &t : threads)
      t.join();
    CHECK(counter == 20000);
  }

  {
    std::atomic<int> hits{0};
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t)
      threads.emplace_back([&] { for (int i = 0; i < 5000; ++i) hits.fetch_add(1); });
    for (std::thread &t : threads)
      t.join();
    CHECK(hits == 20000);
  }

  {
    std::mutex m;
    std::condition_variable cv;
    std::vector<int> queue;
    bool done = false;
    long sum = 0;
    std::thread consumer([&] {
      std::unique_lock<std::mutex> lock(m);
      for (;;) {
        cv.wait(lock, [&] { return done || !queue.empty(); });
        while (!queue.empty()) {
          sum += queue.back();
          queue.pop_back();
        }
        if (done)
          return;
      }
    });
    for (int i = 1; i <= 100; ++i) {
      { std::lock_guard<std::mutex> lock(m); queue.push_back(i); }
      cv.notify_one();
    }
    { std::lock_guard<std::mutex> lock(m); done = true; }
    cv.notify_all();
    consumer.join();
    CHECK(sum == 5050);

    std::unique_lock<std::mutex> lock(m);
    auto start = std::chrono::steady_clock::now();
    CHECK(cv.wait_for(lock, std::chrono::milliseconds(200)) == std::cv_status::timeout);
    CHECK(std::chrono::steady_clock::now() - start >= std::chrono::milliseconds(150));
  }

  {
    std::recursive_mutex rm;
    std::lock_guard<std::recursive_mutex> a(rm);
    CHECK(rm.try_lock());
    rm.unlock();
    bool otherGotIt = true;
    std::thread([&] { otherGotIt = rm.try_lock(); if (otherGotIt) rm.unlock(); }).join();
    CHECK(!otherGotIt);
  }

  {
    std::vector<std::future<int>> results;
    for (int t = 0; t < 3; ++t)
      results.push_back(std::async(std::launch::async, throwing_worker, t));
    int total = 0;
    for (auto &r : results)
      total += r.get();
    CHECK(total == 300);
  }

  {
    std::promise<int> p;
    std::future<int> f = p.get_future();
#if defined(__cpp_exceptions)
    std::thread([&] { p.set_exception(std::make_exception_ptr(std::logic_error("from thread"))); }).join();
    try { f.get(); CHECK(0); } catch (const std::logic_error &e) { CHECK(std::string(e.what()) == "from thread"); }
#else
    std::thread([&] { p.set_value(7); }).join();
    CHECK(f.get() == 7);
#endif
  }

  {
    std::once_flag once;
    std::atomic<int> calls{0};
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t)
      threads.emplace_back([&] { std::call_once(once, [&] { ++calls; }); });
    for (std::thread &t : threads)
      t.join();
    CHECK(calls == 1);
  }

  std::this_thread::sleep_for(std::chrono::milliseconds(20));
  CHECK(std::this_thread::get_id() != std::thread::id());

  std::printf("threads test: pass %d fail %d\n", pass, fail);
  return fail == 0 && pass == 12 ? 42 : 1;
}
