# Tests

Programs for the target system that examine the toolchain as a whole: the
compiler, the linker, the start-up code, exceptions, thread-local storage
and the C++ library. The tests of the two libraries of the toolchain are
in the directories of the libraries:

- [runtime/tests](../runtime/tests): the functions that the run-time
  library adds to the C runtime and the system of 1993.
- [winapi/tests](../winapi/tests/README.md): the Windows API layer, with
  mocks of the system functions.

[conformance](conformance/README.md) has test suites of other projects
(the LLVM test-suite, the tests of libc++): thousands of small programs for
the breadth; they are built and run apart from this project.

This project builds and runs the tests of `tests/`, `runtime/tests` and
`winapi/tests`. Each program prints its result and gives the exit
code 42 if all checks passed. Each is built without and with optimization
(`<name>_O0`, `<name>_O2`), for each target and for both C runtimes.

## Run the tests

From the top-level build:

```
cmake -S . -B build -DNT31_BUILD_TESTS=ON \
  -DNT31_TEST_LAUNCHER_mipsel=$PWD/tools/test-launcher-ssh.sh
cmake --build build --target check
```

A test runs on a target system, and a *launcher* does that: a program that
gets the path of a test program, runs it and gives 0 if the exit code was
42. CTest calls the launcher for each test.

| Launcher | Runs a test |
| --- | --- |
| `tools/test-launcher-wine.sh` | under Wine. The default for i386 if Wine is installed. |
| `tools/test-launcher-ssh.sh` | on a Windows NT system with the OpenSSH server of `ports/apps/openssh`: the program is copied with `scp` and started with `ssh`. Set `NT31_TEST_HOST=user@host` and `NT31_TEST_DIR` (a directory on the target system, for example `c:/nt31test`), and `NT31_SSH_OPTIONS` if necessary. |

Without a launcher for a target, its tests are built and not run.

Wine does not behave as Windows NT 3.x in all cases. `sigsegv` with the DLL
C runtime fails under Wine and passes on Windows NT 3.51, so CTest does not
run it with the Wine launcher; other defects are visible only on the real
system (see `docs/internals.md`, "Known limits"). [CONTRIBUTING.md](../CONTRIBUTING.md#tests) gives the system
for each target before a release.

Before a release, also run the tests of a build with only the Windows NT
3.1 SDK (`NT31_SDK_DIRS=<MSTOOLS>`). The optional SDKs replace parts of
the toolchain: with the Win32 SDK for Windows NT 3.51, PowerPC programs
get the start-up code and the stack probe of that SDK, so only a build
without it tests those of the toolchain (`nt31_crtdll_startup.c`,
`nt31_chkstk_ppc.s`); Alpha programs then also have the import libraries
that are made from the function lists of MIPS.

The tests are a normal CMake project for the installed SDK, and can be
built alone:

```
cmake -G Ninja -S tests -B build-tests \
  -DCMAKE_TOOLCHAIN_FILE=<prefix>/share/nt31/cmake/nt31-i686.cmake \
  -DNT31_CRT=static -DNT31_TEST_LAUNCHER=$PWD/tools/test-launcher-wine.sh
cmake --build build-tests && ctest --test-dir build-tests
```

## Test framework

The programs with many checks (the tests of the libraries) use
[µnit](https://nemequ.github.io/munit/) (`third_party/munit`, one C file).
`nt31_munit.h` has the macros:

```c
#include "nt31_munit.h"

TEST(rounding)
{
    CHECK(round(2.5) == 3.0);
    munit_assert_int(lround(2.5), ==, 3);
}

static MunitTest tests[] = {NT31_TEST_ENTRY(rounding), NT31_TEST_END};

NT31_TEST_MAIN("/c99math", tests)
```

In `CMakeLists.txt`: `nt31_test(<name> <name>.c MUNIT)`. The program
prints one line for each test, and an assertion that fails prints its
file, line and values. Arguments of the program select tests (`--help`).

The other programs examine one mechanism each (an exception path, the
start-up code, a relocation): many of them end in a way that a framework
cannot observe from inside the process (a fault, `std::terminate`, an
exit code of the system). They stay plain programs with the exit code 42.

## The tests

| File | Subject |
| --- | --- |
| `setjmp.c` | `setjmp`/`longjmp` across frames |
| `sigsegv.c` | hardware fault reaches a C runtime signal handler |
| `unhandled_filter.c` | `RaiseException` reaches the unhandled-exception filter |
| `unwind_walk.c` | manual stack walk with the system unwinder, 70 KB frame |
| `jump_table.c` | `switch` jump table (delay slot after the indirect jump) |
| `alloca.c` | stack allocations larger than a page (also a large frame in a function without calls) |
| `destructor_attribute.c` | functions with `__attribute__((constructor))` and `__attribute__((destructor))` |
| `operator_new.cpp` | `operator new`: `std::bad_alloc`, the forms with `std::nothrow`, the new-handler, alignment |
| `operator_new_replace.cpp` | a program with its own `operator new` and `operator delete` |
| `int64.c` | 64-bit integer arithmetic and conversions |
| `complex.c` | complex division and multiplication: the functions of compiler-rt that clang calls |
| `ieee_results.c` | IEEE results of masked floating-point exceptions (on Windows NT 3.1 for Alpha: the completion of the run-time library) |
| `stack_overflow.c` | a stack overflow that the program catches, two times: `_resetstkoflw` makes the guard page again (not on Windows NT 3.1, which gives the program no stack overflow exception) |
| `seh.c` | `__try`/`__except`/`__finally`: filters, nesting, unwinding across frames, access violation, continue execution |
| `reloc.c`, `reloc_dll.c` | Base relocations and export tables: two DLLs with the same preferred base address |
| `import.c`, `import_dll.c` | Import library of a DLL: `dllimport` data and functions |
| `vcall_thunk.cpp` | a call through a pointer to a virtual member function with stack arguments |
| `eh_basic.cpp` as `eh_lto` | C++ exceptions in a program built with LTO |
| `dll_atexit.c`, `dll_atexit_dll.cpp` | A DLL calls its `atexit` functions and static destructors at `FreeLibrary` |
| `dll_pin.c`, `dll_pin_dll.c` | A DLL whose waitable timer runs stays loaded after `FreeLibrary` |
| `setargv.c`, `binmode.c` | The object files `setargv.obj` (wildcards in the arguments: the program starts itself with a pattern) and `binmode.obj` of the SDK |
| `debuginfo.c` | `-g`: COFF symbols and line numbers of the program's own image |
| `resource.c`, `resource.rc`, `resource.ico` | Resources from `llvm-windres`: string table, version information, icon with a standard identifier |
| `hypot.cpp` | `std::hypot`: the symbol `hypot` that the compiler calls itself |
| `msabi_vtable.cpp`, `msabi_layout.cpp` | Microsoft C++ ABI: virtual calls, layout, static objects |
| `cxx20.cpp` | C++20 library and language features |
| `cxx23.cpp` | C++23 library and language features (`<expected>`, `<format>`, `ranges::to`, deducing `this`) |
| `rtti.cpp`, `rtti_vbase.cpp`, `rtti_ambiguous.cpp` | `typeid`, `dynamic_cast` (virtual, repeated and private base classes) |
| `eh_basic.cpp`, `eh_libcxx.cpp`, `eh_edge.cpp`, `eh_uncaught.cpp` | C++ exceptions |
| `eh_nested_catch.cpp` | a `try` block in a catch block around a call with a class argument by value |
| `eh_vc4.cpp`, `vc4/eh_vc4_part.cpp` | C++ exceptions between the code of clang and of Visual C++ 4.x (optional, see below) |
| `iostream.cpp` | `<iostream>`, `<sstream>`, `<locale>`, `<regex>` |
| `filesystem.cpp` | `<filesystem>`, `<fstream>` |
| `threads.cpp` | `<thread>`, `<mutex>`, `<condition_variable>`, `<future>` |
| `thread_local.cpp` | `thread_local` variables with constant and dynamic initialization |
| `static_init.cpp` | thread-safe initialization of function-local statics |

`unwind_walk.c` is for MIPS only, `unwind_walk_ppc.c` for PowerPC only
(function table interface of the system). On PowerPC, run
`unwind_walk_ppc` first: it shows if the unwinder of the system accepts
the prologues of the compiler, which the exception tests need.

`eh_vc4` needs an object file of Visual C++ 4.x: compile
`vc4/eh_vc4_part.cpp` with its compiler for the processor of the target
(`cl /c /GX /O2 eh_vc4_part.cpp`; the compilers for MIPS and PowerPC run
on Windows NT for that processor, the one for x86 also under Wine) and
give the object to CMake with `-DNT31_VC4_OBJECT=<path>`. The test throws
exceptions in both directions and through frames of the other compiler,
also from a catch handler in a catch handler. It passes with the objects
of Visual C++ 4.0 for x86 (Wine), 4.x for MIPS and 4.0a for PowerPC, built
with `/O2` and `/Od`.

## Add a test

Put the source file into this directory and add its name to a list in
`CMakeLists.txt` (or call `nt31_test` for a test with other libraries or
options). The program must give the exit code 42 if it passed, and print
the cause if it did not.
