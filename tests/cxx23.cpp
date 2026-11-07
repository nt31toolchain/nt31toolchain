// C++23 library and language features of libc++ 19: <expected>, <format>,
// ranges::to, deducing this, if consteval, multidimensional subscript.
#include <cstdio>
#include <expected>
#include <format>
#include <map>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

enum class ParseError { empty, bad_digit };

static std::expected<int, ParseError> parse(std::string_view text) {
  if (text.empty())
    return std::unexpected(ParseError::empty);
  int value = 0;
  for (char c : text) {
    if (c < '0' || c > '9')
      return std::unexpected(ParseError::bad_digit);
    value = value * 10 + (c - '0');
  }
  return value;
}

struct Counter {
  int count = 0;
  template <typename Self> auto &&next(this Self &&self) { ++self.count; return std::forward<Self>(self); }
};

struct Grid {
  int cells[2][3] = {{1, 2, 3}, {4, 5, 6}};
  int operator[](int row, int column) const { return cells[row][column]; }
};

constexpr int where() {
  if consteval { return 1; } else { return 2; }
}

int main() {
  int ok = 0;
  ok += parse("123").value_or(-1) == 123;
  ok += parse("").error() == ParseError::empty && parse("1x").error() == ParseError::bad_digit;
  auto doubled = parse("21").transform([](int v) { return v * 2; });
  ok += doubled && *doubled == 42;
  ok += std::format("{:>6}|{:#x}|{:.3f}", "ab", 255, 3.14159) == "    ab|0xff|3.142";
#if defined(__cpp_exceptions)
  try {
    (void)std::vformat("{:d}", std::make_format_args("text"));
  } catch (const std::format_error &) {
    ++ok;
  }
#else
  ++ok;
#endif
  auto squares = std::views::iota(1, 6) | std::views::transform([](int i) { return i * i; }) | std::ranges::to<std::vector>();
  ok += squares == std::vector<int>{1, 4, 9, 16, 25};
  auto table = std::vector<std::pair<std::string, int>>{{"a", 1}, {"b", 2}} | std::ranges::to<std::map>();
  ok += table.at("b") == 2;
  Counter counter;
  counter.next().next();
  ok += counter.count == 2;
  ok += Grid{}[1, 2] == 6;
  static_assert(where() == 1);
  ok += where() == 2;
  std::optional<int> missing;
  ok += missing.and_then([](int v) { return std::optional<int>(v + 1); }).or_else([] { return std::optional<int>(7); }) == 7;
  std::printf("C++%ld: %d of 11 checks ok\n", __cplusplus, ok);
  return ok == 11 ? 42 : 1;
}
