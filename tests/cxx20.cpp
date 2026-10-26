// C++20 language and library features: concepts, ranges, <=>, span, variant.
#include <algorithm>
#include <array>
#include <compare>
#include <concepts>
#include <cstdio>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <variant>
#include <vector>

template <std::integral T> constexpr T twice(T v) { return v * 2; }
template <typename T> concept Named = requires(const T &t) { { t.name() } -> std::convertible_to<std::string_view>; };

struct Point { int x, y; auto operator<=>(const Point &) const = default; };
struct Animal { virtual ~Animal() = default; virtual std::string name() const = 0; };
struct Dog : Animal { std::string name() const override { return "dog"; } };
struct Cat : Animal { std::string name() const override { return "cat"; } };
template <Named T> std::string greet(const T &t) { return "hello " + std::string(t.name()); }

constinit int g_counter = twice(4);
static std::vector<std::string> g_log = {"static", "init"};

int main() {
  int ok = 0;
  std::vector<int> v(10);
  std::iota(v.begin(), v.end(), 1);
  auto even_sq = v | std::views::filter([](int i) { return i % 2 == 0; }) | std::views::transform([](int i) { return i * i; });
  int sum = 0;
  for (int i : even_sq) sum += i;                       // 4+16+36+64+100 = 220
  ok += sum == 220;
  std::ranges::sort(v, std::greater{});
  ok += v.front() == 10 && std::ranges::is_sorted(v, std::greater{});
  std::span<int> sp(v);
  ok += sp.subspan(2, 3).size() == 3;
  std::map<std::string, std::unique_ptr<Animal>> zoo;
  zoo["rex"] = std::make_unique<Dog>();
  zoo["tom"] = std::make_unique<Cat>();
  std::string names;
  for (const auto &[k, a] : zoo) names += k + "=" + a->name() + ";";
  ok += names == "rex=dog;tom=cat;";
  ok += greet(Dog{}) == "hello dog";
  std::optional<Point> p = Point{1, 2};
  ok += p && (*p <=> Point{1, 3}) < 0 && *p == Point{1, 2};
  std::variant<int, std::string, double> var = std::string("v");
  ok += std::visit([](auto &&a) -> int { return sizeof(a) > 0; }, var) == 1 && std::holds_alternative<std::string>(var);
  auto [a, b, c] = std::tuple{1, 2.5, std::string_view("sv")};
  ok += a == 1 && b == 2.5 && c.size() == 2;
  std::array<long long, 3> big{1LL << 40, 2, 3};
  ok += std::accumulate(big.begin(), big.end(), 0LL) / 5 == ((1LL << 40) + 5) / 5;
  ok += std::to_string(1234567) == "1234567" && std::stoi("42") == 42;
  ok += g_counter == 8 && g_log.size() == 2;
  std::shared_ptr<Animal> sh = std::make_shared<Cat>();
  std::weak_ptr<Animal> wk = sh;
  ok += wk.lock()->name() == "cat" && sh.use_count() == 1;
  std::printf("C++%ld on NT/MIPS: %d of 11 checks ok, names=%s sum=%d\n", __cplusplus, ok, names.c_str(), sum);
  return ok == 11 ? 42 : 1;
}
