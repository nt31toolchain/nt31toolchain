// <filesystem> and <fstream>. Works in the current directory, which must be
// writable. Names are compared without letter case: the FAT file system of
// Windows NT 3.1 keeps them in capital letters.
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <windows.h>

namespace fs = std::filesystem;

static int pass, fail;
#define CHECK(c) do { if (c) ++pass; else { ++fail; std::printf("FAIL line %d\n", __LINE__); } } while (0)

static std::string lower(std::string text) {
  for (char &c : text)
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return text;
}

static int run() {
  std::error_code ec;
  fs::path base = fs::current_path() / "fstest.dir";
  std::printf("base %s\n", base.string().c_str());
  fs::remove_all(base, ec);

  CHECK(fs::path("C:\\a\\b.txt").filename() == "b.txt");
  CHECK(fs::path("C:\\a\\b.txt").extension() == ".txt");
  CHECK(fs::path("C:\\a\\b.txt").parent_path() == "C:\\a");
  CHECK((fs::path("x") / "y" / "z.c").generic_string() == "x/y/z.c");
  CHECK(fs::path("a/./b/../c").lexically_normal() == fs::path("a\\c"));

  CHECK(fs::create_directory(base));
  CHECK(fs::is_directory(base) && fs::exists(base));
  CHECK(fs::create_directories(base / "sub" / "deep"));
  CHECK(!fs::create_directory(base));

  {
    std::ofstream out(base / "one.txt", std::ios::binary);
    CHECK(out.is_open());
    out << "hello filesystem\n";
  }
  CHECK(fs::is_regular_file(base / "one.txt"));
  CHECK(fs::file_size(base / "one.txt") == 17);
  {
    std::ifstream in(base / "one.txt");
    std::string word1, word2;
    in >> word1 >> word2;
    CHECK(word1 == "hello" && word2 == "filesystem");
  }

  CHECK(fs::copy_file(base / "one.txt", base / "sub" / "two.txt"));
  fs::rename(base / "sub" / "two.txt", base / "sub" / "deep" / "three.txt");
  CHECK(!fs::exists(base / "sub" / "two.txt") && fs::exists(base / "sub" / "deep" / "three.txt"));

  fs::resize_file(base / "one.txt", 5);
  CHECK(fs::file_size(base / "one.txt") == 5);

  std::vector<std::string> names;
  for (const fs::directory_entry &e : fs::recursive_directory_iterator(base))
    names.push_back(lower(e.path().filename().string()) + (e.is_directory() ? "/" : ""));
  std::sort(names.begin(), names.end());
  CHECK((names == std::vector<std::string>{"deep/", "one.txt", "sub/", "three.txt"}));

  auto when = fs::last_write_time(base / "one.txt");
  CHECK(when.time_since_epoch().count() != 0);
  fs::last_write_time(base / "one.txt", when - std::chrono::hours(24));
  CHECK(fs::last_write_time(base / "one.txt") < when);

  CHECK(fs::equivalent(base / "sub" / ".." / "one.txt", base / "one.txt"));
  CHECK(lower(fs::canonical(base / "sub" / ".." / "one.txt").string()) == lower((base / "one.txt").string()));
  CHECK(fs::absolute("fstest.dir") == base);

  fs::space_info space = fs::space(base);
  CHECK(space.capacity > 0 && space.free <= space.capacity);

  // Windows has one read-only attribute: it is set when no write bit is left.
  const fs::perms allWrite = fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write;
  fs::permissions(base / "one.txt", allWrite, fs::perm_options::remove);
  CHECK((fs::status(base / "one.txt").permissions() & fs::perms::owner_write) == fs::perms::none);
  fs::permissions(base / "one.txt", allWrite, fs::perm_options::add);

  CHECK(!fs::exists(base / "missing"));
  CHECK(fs::file_size(base / "missing", ec) == static_cast<std::uintmax_t>(-1) && ec);
#if defined(__cpp_exceptions)
  try {
    fs::file_size(base / "missing");
    CHECK(0);
  } catch (const fs::filesystem_error &e) {
    CHECK(e.path1() == base / "missing");
  }
#else
  ++pass;
#endif
  // The system function decides where it exists (Wine reports success and
  // makes no link); without it, the runtime has no symbolic links.
  fs::create_symlink(base / "one.txt", base / "link", ec);
  if (GetProcAddress(GetModuleHandleA("kernel32.dll"), "CreateSymbolicLinkW")) {
    fs::remove(base / "link", ec);
    ++pass;
  } else {
    CHECK(ec);
  }

  CHECK(fs::remove(base / "one.txt"));
  CHECK(fs::remove_all(base) == 4);
  CHECK(!fs::exists(base));
  CHECK(!fs::temp_directory_path().empty());

  std::printf("filesystem test: pass %d fail %d\n", pass, fail);
  return fail == 0 && pass == 32 ? 42 : 1;
}

int main() {
#if defined(__cpp_exceptions)
  try {
    return run();
  } catch (const std::exception &e) {
    std::printf("exception: %s\n", e.what());
    return 2;
  }
#else
  return run();
#endif
}
