# Tests of the run-time library

| File | Subject |
| --- | --- |
| `crt_names.c` | Functions of later C runtimes: bounds-checked string functions, 64-bit conversions, wide memory functions, the environment (also `_wenviron`), `tmpfile_s`, time functions, aligned memory, path parts |
| `system_names.c` | Functions of later Windows versions: `GetSystemInfo` members, slim locks and condition variables with two threads, one-time initialization, fiber-local storage, file functions by handle, UTF-8, security identifiers and security descriptor strings |
| `compat.c` | C99 math, 64-bit atomics and `Interlocked*` with two threads, 64-bit file positions, Windows Sockets 2 (no network needed), user APCs, waitable timers, environment functions, `CreateProcess` with a program name in quotes |
| `c99math.c` | C99 math functions: `float` variants on the runtime functions, the functions from OpenLibm, `<fenv.h>` |
| `c99math_cxx.cpp` | The C99 classification functions in C++ (`std::isnormal`, ...) |
| `snprintf.c` | The printf family: result value, C99 and 64-bit length modifiers in `snprintf`, `sprintf` and `fprintf`; `wcsftime` with a wide format |
| `widepath.c` | Wide-character file names with the C runtime of 1993 |
| `wmain.c`, `wwinmain.c` | Programs with `wmain` and `wWinMain` |
| `resource_languages.c` | Resources in two languages: `FindResource` with the neutral language, `LoadString`, `LoadMenu` (Windows NT 3.1 finds none without the runtime) |
| `winmain.c` | A program with `WinMain` that uses the file functions of the C library (one copy of `_amsg_exit` in the static runtime) |
| `wmain_cxx.cpp` | `wmain.c` as a C++ program, which links both run-time libraries |

The tests are a part of the test project of the toolchain
([tests/README.md](../../tests/README.md)): they are built for each
target and C runtime and run with the same launchers.

The run-time library has no replaceable look-up of system functions: most
of its functions use the functions of Windows NT 3.1 directly, and a few
use native calls of `ntdll.dll`. The tests examine the results on the
system that runs them (see [tests/README.md](../../tests/README.md)).
