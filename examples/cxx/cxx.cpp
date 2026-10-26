// C++23 console example with libc++ and C++ exceptions for the NT 3.1
// SDK toolchain. Each CHECK is one library or language feature that needs
// the exception support of runtime/. Exit code 0 means that all checks
// passed.
#include <algorithm>
#include <cstdio>
#include <exception>
#include <expected>
#include <format>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

static int pass, fail;
#define CHECK(c) do { if (c) ++pass; else { ++fail; printf("FAIL line %d\n", __LINE__); } } while (0)

struct ParseError : std::runtime_error {
  int column;
  ParseError(const std::string &what, int col) : std::runtime_error(what), column(col) {}
};

static int live;
struct Tracked { Tracked() { ++live; } Tracked(const Tracked &) { ++live; } ~Tracked() { --live; } };

template <std::integral T> static T parse(const std::string &text) {
  Tracked t;
  auto owner = std::make_unique<Tracked>();
  T value = 0;
  int column = 0;
  for (char c : text) {
    if (c < '0' || c > '9')
      throw ParseError("bad digit '" + std::string(1, c) + "' in " + text, column);
    value = value * 10 + (c - '0');
    ++column;
  }
  return value;
}

static std::exception_ptr capture(const std::string &text) {
  try {
    parse<int>(text);
  } catch (...) {
    return std::current_exception();
  }
  return nullptr;
}

int main() {
  try { parse<int>("12x4"); CHECK(0); }
  catch (const ParseError &e) { CHECK(e.column == 2); CHECK(std::string(e.what()) == "bad digit 'x' in 12x4"); }
  CHECK(live == 0);
  CHECK(parse<long long>("123456789012") == 123456789012LL);

  try { parse<int>("7?"); CHECK(0); }
  catch (const std::exception &e) { CHECK(std::string(e.what()).starts_with("bad digit")); }

  std::vector<int> v{1, 2, 3};
  try { (void)v.at(7); CHECK(0); } catch (const std::out_of_range &) { CHECK(1); }

  std::map<std::string, int> m{{"a", 1}};
  try { (void)m.at("zz"); CHECK(0); } catch (const std::logic_error &e) { CHECK(e.what()[0] != 0); }

  std::optional<int> none;
  try { (void)none.value(); CHECK(0); } catch (const std::bad_optional_access &) { CHECK(1); }

  std::variant<int, std::string> var = 5;
  try { (void)std::get<std::string>(var); CHECK(0); } catch (const std::bad_variant_access &) { CHECK(1); }

  std::function<int()> empty;
  try { empty(); CHECK(0); } catch (const std::bad_function_call &) { CHECK(1); }

  try { (void)std::stoi("nope"); CHECK(0); } catch (const std::invalid_argument &) { CHECK(1); }

  std::exception_ptr p = capture("9z");
  CHECK(p != nullptr);
  CHECK(capture("99") == nullptr);
  try { std::rethrow_exception(p); CHECK(0); }
  catch (const ParseError &e) { CHECK(e.column == 1); }
  try { std::rethrow_exception(p); CHECK(0); }
  catch (const std::runtime_error &e) { CHECK(std::string(e.what()) == "bad digit 'z' in 9z"); }

  auto made = std::make_exception_ptr(std::length_error("len"));
  try { std::rethrow_exception(made); CHECK(0); } catch (const std::length_error &e) { CHECK(std::string(e.what()) == "len"); }

  CHECK(std::uncaught_exceptions() == 0);

  int total = 0;
  for (const auto &text : {"10", "2a", "30", "", "x"}) {
    try { total += parse<int>(text); } catch (const ParseError &e) { total += 1000 + e.column; }
  }
  CHECK(total == 10 + 1001 + 30 + 0 + 1000);

  std::vector<std::string> words{"7", "eleven", "13"};
  auto parsed = words | std::views::transform([](const std::string &w) {
    try { return parse<int>(w); } catch (const std::exception &) { return -1; }
  });
  std::vector<int> out(parsed.begin(), parsed.end());
  CHECK((out == std::vector<int>{7, -1, 13}));
  CHECK(live == 0);

  try {
    try { throw std::runtime_error("inner"); }
    catch (const std::exception &) { std::throw_with_nested(std::logic_error("outer")); }
  } catch (const std::logic_error &e) {
    CHECK(std::string(e.what()) == "outer");
    try { std::rethrow_if_nested(e); CHECK(0); }
    catch (const std::runtime_error &n) { CHECK(std::string(n.what()) == "inner"); }
  }

  std::expected<int, std::string> missing = std::unexpected(std::string("no value"));
  try { (void)missing.value(); CHECK(0); }
  catch (const std::bad_expected_access<std::string> &e) { CHECK(e.error() == "no value"); }
  try { (void)std::vformat("{:d}", std::make_format_args("text")); CHECK(0); }
  catch (const std::format_error &) { CHECK(1); }

  printf("%s\n", std::format("C++{} exceptions: pass {} fail {}", __cplusplus, pass, fail).c_str());
  return fail == 0 && pass == 24 ? 0 : 1;
}
