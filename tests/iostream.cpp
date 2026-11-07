// <iostream>, <sstream>, <fstream>, <iomanip>, <locale> and <regex>.
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>
#include <regex>
#include <sstream>
#include <string>

static int pass, fail;
#define CHECK(c) do { if (c) ++pass; else { ++fail; std::printf("FAIL line %d\n", __LINE__); } } while (0)

int main() {
  std::cout << "hello from std::cout " << 42 << ' ' << 3.5 << std::endl;

  std::ostringstream os;
  os << std::setw(6) << std::setfill('0') << 123 << ' ' << std::hex << 255 << ' ' << std::fixed
     << std::setprecision(3) << 2.0 / 3.0 << ' ' << std::boolalpha << true << ' ' << 1234567890123LL;
  CHECK(os.str() == "000123 ff 0.667 true 11f71fb04cb");

  std::istringstream is("17 -4 2.5 word 0x1f");
  int a = 0, b = 0, h = 0;
  double d = 0;
  std::string w;
  is >> a >> b >> d >> w >> std::hex >> h;
  CHECK(a == 17 && b == -4 && d == 2.5 && w == "word" && h == 31);
  CHECK(!is.fail());
  is >> a;
  CHECK(is.fail() && is.eof());

  std::wostringstream wos;
  wos << L"wide " << 7 << L' ' << 1.25;
  CHECK(wos.str() == L"wide 7 1.25");

#if !defined(_LIBCPP_HAS_NO_FILESYSTEM) // libc++ couples <fstream> to <filesystem>
  {
    std::ofstream out("iostest.tmp");
    CHECK(out.is_open());
    out << "line one\n" << 2 << " two\n";
  }
  {
    std::ifstream in("iostest.tmp");
    std::string line;
    int n = 0;
    CHECK(std::getline(in, line) && line == "line one");
    in >> n >> line;
    CHECK(n == 2 && line == "two");
  }
  std::remove("iostest.tmp");
#else
  pass += 3;
#endif

  std::locale classic = std::locale::classic();
  CHECK(classic.name() == "C");
  CHECK(std::toupper('q', classic) == 'Q' && std::isdigit('7', classic) && !std::isalpha('7', classic));
  CHECK(std::use_facet<std::numpunct<char>>(classic).decimal_point() == '.');
#if defined(__cpp_exceptions)
  try {
    std::locale named("C");
    CHECK(named == classic);
  } catch (const std::runtime_error &) {
    CHECK(0);
  }
  try {
    std::locale bad("no-such-locale-name");
    CHECK(0);
  } catch (const std::runtime_error &) {
    CHECK(1);
  }
#else
  CHECK(std::locale("C") == classic);
  pass += 1;
#endif

  std::regex re("([a-z]+)-(\\d+)");
  std::smatch m;
  std::string text = "item-42 and part-7";
  CHECK(std::regex_search(text, m, re) && m[1] == "item" && m[2] == "42");
  CHECK(std::regex_replace(text, re, "$2:$1") == "42:item and 7:part");

  std::cerr << "written to std::cerr" << std::endl;
  std::cout << "iostream test: pass " << pass << " fail " << fail << std::endl;
  return fail == 0 && pass == 15 ? 42 : 1;
}
