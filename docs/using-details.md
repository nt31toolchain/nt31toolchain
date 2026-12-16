# Use the toolchain: details

The first steps are in [using.md](using.md). `<prefix>` is the directory
of the installation.

## Building a program

The configuration files beside `clang` (`<prefix>/bin/*.cfg`)
supply the SDK headers, the libraries, the C++ library and the linker
settings. The plain commands work:

```
clang hello.c -o hello.exe                                   # i386
clang++ hello.cpp -o hello.exe
clang --target=mipsel-windows-msvc hello.c -o hello.exe   # MIPS
clang++ --target=mipsel-windows-msvc hello.cpp -o hello.exe
clang --target=powerpcle-windows-msvc hello.c -o hello.exe  # PowerPC
clang --target=alpha-windows-msvc hello.c -o hello.exe      # Alpha
```

`i686-pc-windows-msvc-clang`, `mipsel-windows-msvc-clang`,
`powerpcle-windows-msvc-clang`, `alpha-windows-msvc-clang` and the
`-clang++` names select the target by program name (Linux hosts).

The triples of the RISC targets have no vendor name (`pc` is the name
for a PC-compatible machine, which these machines are not); clang
completes them, for example to `mipsel-unknown-windows-msvc`.
`i686-windows-msvc` is accepted too.

Alpha (experimental) differs from the other targets:

- The static C runtime and the Microsoft start-up code come from the
  Windows NT 3.1 SDK for Alpha AXP, if the SDK import has it; without it
  there is only the DLL C runtime (`crtdll.dll`), and a program that asks
  for the static one gets the DLL one.
- Windows NT 3.1 for Alpha stops a program at a floating-point division
  by zero, an overflow, a denormal operand or a signaling NaN, also when
  the exception is masked (on QEMU also at an underflow); Inf and quiet NaN
  as operands work. The toolchain builds code for Alpha with `-mieee`
  (`/QAieee` with `clang-cl`), which gets the IEEE results (NaN, infinity,
  denormal numbers): the run-time library completes these exceptions on
  Windows NT 3.1, later versions do it themselves (not tested). The
  completion runs in the unhandled exception filter of the program: a
  program that sets its own filter, or a `__except` block that takes all
  exceptions, stops it. `-mno-ieee` gives faster code that stops there.
- The 21064 has no byte and word stores: a store to a `char` or a `short`
  reads and writes the 8 bytes around it. If two threads write to
  neighbouring bytes at the same time, one write can be lost (the compiler
  of Microsoft has the same limit). Atomic operations (`std::atomic`,
  `Interlocked*`) are not affected.
- The assembler takes `$0`-`$31`, `$f0`-`$f31` and the names of the
  software convention (`$sp`, `$ra`, `$a0`, ...), `%hi(sym)`, `%lo(sym)`
  and `disp($reg)`; inline assembly takes the constraints `r`, `f`, `I`
  (0 to 255) and `J` (0).

What the defaults are:

- C runtime: the static multithread runtime (`libcmt.lib`) for a
  plain compiler command, as with clang for current Windows. `_DLL`
  (`-fms-runtime-lib=dll`, or a build system that asks for the DLL
  runtime) selects `crtdll.dll`; see **C runtime: static or
  `crtdll.dll`**.
- Entry point and subsystem: the linker selects `mainCRTStartup` and
  the console subsystem for `main`, `WinMainCRTStartup` and the GUI
  subsystem for `WinMain`. The subsystem version is 3.10, so the
  program loads on Windows NT 3.1 and later.
- Libraries: `kernel32.lib` by default. Add others with `-luser32`,
  `-lgdi32` and so on.
- C++: libc++ with exceptions, RTTI, `<iostream>`, `<filesystem>`,
  `<thread>`; any `-std=` that clang 23 knows (up to `c++26`). The libc++
  tests of `tests/conformance/` use the latest standard.
- C: the run-time library (`runtime/`) is active for C too
  (see **C programs** below).
- `__try`/`__except`/`__finally` work on all targets (see
  **Structured exception handling**).
- A header of the SDK is found by a name in any letter case
  (`<Windows.h>`, `<WINDOWSX.H>`), as on Windows. `nt31-sdk-import`
  writes the list of the header names (`<prefix>/msdk/headers.yaml`);
  after a change of the headers in the installation,
  `nt31-sdk-import --header-map` writes it again. Headers of your own
  project are found by their exact names.
- A library is found by a name in any letter case too
  (`-lUser32`, `#pragma comment(lib, "Shlwapi.lib")`): `lld-link` looks
  for a file whose name differs only in letter case when the exact name
  is not there.
- `-lfoo` finds `foo.lib` and also `libfoo.a`, the name that build
  systems for Unix-like toolchains give a static library.
- Processor: i386 code is for a 486 or later (`-march=i486` in the
  configuration file). clang's own default for this triple is a
  Pentium 4 with SSE2; Windows NT 3.x does not enable SSE, so such a
  program stops with an illegal instruction there. The MMX intrinsics
  of `mmintrin.h` use SSE2 instructions in clang 20 and later, so i386
  code cannot use them. MIPS code is for the R4000, PowerPC code for
  the 601 and later.
- `-g` writes debug information for the debuggers of Windows NT 3.x
  into the program; see **Debug information**.
- clang's own `stdarg.h`, `stddef.h`, `limits.h` come before the SDK
  ones (the SDK directories are searched with `-idirafter`). The SDK
  `va_start` macros work only with the Microsoft compilers.

`--no-default-config` turns the configuration files off; then every
path and library must be given by hand.

### C programs

The SDK C runtime is from 1993. Two things make current C code compile
and link without changes to the SDK:

- The prefix header `nt31_runtime.h` and the library
  `nt31_crt.lib` add what later C runtimes have: C99 `snprintf` and
  `vsnprintf` (with `%lld`), `strtoll`/`strtoull`, `<inttypes.h>`,
  `gmtime_s`, `_byteswap_*`, `_wfopen`, the C99 classification macros
  (in C++ the templates of later runtimes, which libc++ uses), and the
  Win32 functions that `<filesystem>` and `<thread>` need (they
  are C functions). `nt31_crt.lib` is a default library; the linker
  takes only the members that a program refers to.
- The header overlay (`<prefix>/msdk/include/overlay`) declares the non-ANSI
  function names (`write`, `open`, `strdup`, `stricmp`, `getpid`, ...)
  as functions that refer to the underscore functions of the runtime.
  The SDK has them as macros (`#define write _write`), in C only. A
  macro also renames a structure member or a pasted token of the same
  name, and C++ has no such name.

The `printf` functions (`printf`, `fprintf`, `sprintf`, `snprintf` and
their `v` forms) are those of the run-time library: they know the length
modifiers of C99 and of Microsoft (`%lld`, `%zu`, `%I64d`, `%I32d`, and
`%Iu` for the size of a pointer). `_snprintf` and `_vsnprintf` know them
too, with the rules of the Microsoft runtime for a full buffer. The
`scanf` functions are below. `wcsftime` takes a wide format, as C95 says
(the function of the SDK runtime takes a narrow one).

`CreateThread` accepts a null `lpThreadId`, as on later systems
(Windows NT 3.x writes through the pointer without a check; the
`winbase.h` of the run-time library routes the call through a small wrapper).
Other parameters that only later systems accept as null, for example
the byte count pointer of `ReadFile`/`WriteFile`, have no such wrapper.

`<winsock2.h>` and `ws2_32.lib` exist and give Windows Sockets 1.1
(`wsock32.dll`), the only version that Windows NT 3.x has. A part of
version 2 is emulated on top of it (`nt31_winsock2.c`):

- `getaddrinfo`, `freeaddrinfo`, `getnameinfo`, `inet_pton` and
  `inet_ntop`, for IPv4 only.
- The event functions (`WSACreateEvent`, `WSAEventSelect`,
  `WSAEnumNetworkEvents`, `WSAWaitForMultipleEvents`).
  `WSAEventSelect` gets the notifications of the system through
  `WSAAsyncSelect` and a hidden window of a thread of the run-time
  library, which sets the events; at most `FD_SETSIZE` sockets have an
  event. `WSAEventSelect` must not be called from `DllMain` (see "DLLs
  and the threads of the libraries").
- `WSAStartup` reports version 2 to a program that asks for it and
  includes `<winsock2.h>`; the system library is started with
  version 1.1.
- `WSAPoll`, on top of `select`.
- Overlapped I/O: `WSARecv` and `WSASend` with an `OVERLAPPED`
  structure (and a completion routine) use `ReadFile(Ex)` and
  `WriteFile(Ex)`, which the system accepts for a socket handle;
  `WSAGetOverlappedResult`.
- `WSAIoctl` knows only `SIO_GET_EXTENSION_FUNCTION_POINTER`: it gives
  `AcceptEx`, `GetAcceptExSockaddrs` and `TransmitFile` if the system
  library has them (Windows NT 3.51 on MIPS has `TransmitFile` only), and
  a `ConnectEx` that connects before it returns. `DisconnectEx` is not
  available.
- `WSAConnect` without caller data and quality of service;
  `WSASendTo` and `WSARecvFrom` with one buffer and without overlapped
  I/O; `WSAStringToAddress` for IPv4.
- `WSADuplicateSocket` and `WSASocket` with its result: a socket of
  Windows NT is a file handle, so the duplicate is a duplicate of the
  handle. This also passes a socket to a child process.

The 64-bit file functions of later runtimes exist: `_lseeki64`,
`_telli64`, `_fseeki64`, `_ftelli64`, `_fstati64` and `_stati64`. Past
2 GB, `_ftelli64` gives the correct position only for a stream in binary
mode.

More of later systems and runtimes, in the run-time library:

- C99 `<math.h>`. The rule: a function that the C runtime of the
  system has is used from there; only the others come from OpenLibm.
  - From the runtime: `sin`, `exp`, `pow`, `sqrt`, `floor`, `fmod`,
    `ldexp` and the other functions of 1993. Their `float` variants
    (`sinf`, `powf`, `floorf`, ...) calculate with the `double`
    function; their `long double` variants (`sinl`, `powl`, ...) are
    the `double` function, because `long double` has the format of
    `double`. `copysign`, `nextafter`, `logb`, `scalbn` and `scalbln`
    are the runtime's `_copysign`, `_nextafter`, `_logb` and `_scalb`
    (`nt31_math.c`). `HUGE_VALF`, `HUGE_VALL`, and `nan`, `nanf` and
    `nanl` (a quiet NaN of the target, with the number of the text as
    payload).
  - From OpenLibm 0.8.8 (<https://github.com/JuliaMath/openlibm>,
    built into the run-time libraries):
    `rint`, `nearbyint`, `lrint`, `llrint`, `round`, `lround`,
    `trunc`, `fma`, `log1p`, `expm1`, `log2`, `exp2`, `cbrt`, `asinh`,
    `acosh`, `atanh`, `erf`, `erfc`, `ilogb`, `fmin`, `fmax`, `fdim`,
    `remainder`, `remquo`, `lgamma`, `tgamma`, their `float` variants
    and `nextafterf`; also `atan2`, because the one of the runtime gives
    a NaN for zeros and infinities, where C99 has defined values. Each
    of these functions has its `long double` name too. On MIPS with the
    DLL runtime, `pow` gives subnormal results correctly; `pow` of
    `crtdll.dll` gives 0 for them.
  - The `M_PI` constants, and C99 `<fenv.h>` on
    `_controlfp`/`_statusfp`/`_clearfp`. The runtime can clear the
    exception flags only all together, so `feclearexcept` clears all
    flags.
  - Licence note: the OpenLibm parts are under MIT and BSD licences and
    the Sun Microsystems permission notice. A program that uses one of
    these functions has that code linked in. A distributed program
    MUST then carry the copyright notices of these files: give
    `<prefix>/share/doc/nt31/runtime/THIRD-PARTY-NOTICES.txt` with each
    copy (the installers of the ports do that). The other parts of the
    run-time library have no such condition.
- C99 and C11 `<stdlib.h>`: `lldiv`, `atoll`, `_Exit`, `quick_exit`,
  `at_quick_exit`; `abort`, `exit` and `_exit` are `noreturn`.
  `timespec_get` with `TIME_UTC`.
- `scanf`, `fscanf`, `sscanf` and their `v` forms read the formats of C99:
  the length modifiers `hh`, `ll`, `j`, `z`, `t` (and `I64`), and
  floating-point numbers as `strtod` reads them (hexadecimal, `inf`,
  `nan`). Formats without these go to the `scanf` functions of the
  runtime. `<inttypes.h>` has all `SCN` names, and `imaxdiv`,
  `wcstoimax`, `wcstoumax`. The wide `v` forms (`vswscanf`, `vfwscanf`,
  `vwscanf`) use the functions of the runtime, with at most 16
  conversions with assignment.
- C++: the `const` forms of `strchr`, `strpbrk`, `strrchr`, `strstr` and
  `memchr`; `swprintf` and `vswprintf` with the size of the buffer and
  `wcstok` with the context (C99). C programs have the forms of the
  runtime of 1993 (`swprintf` without the size): there `_snwprintf` and
  `wcstok_s` are the C99 functions.
- `<wchar.h>`, `<wctype.h>` and `<uchar.h>`: `fputws`, `wcsrtombs`,
  `fwide` (always 0: the streams have no orientation), `wctrans`,
  `towctrans`, `wctype`, `iswblank`, and `mbrtoc16`, `c16rtomb`,
  `mbrtoc32`, `c32rtomb` for the characters of the Basic Multilingual
  Plane. `wctype("blank")` has only the space character, as the
  runtime's class `_BLANK`.
- `_mktemp_s`, and `_chsize_s` also for sizes above 2 GB.
- Corrections of the runtime of 1993: `malloc`, `calloc`, `realloc`,
  `_aligned_malloc` and `operator new` give no block for a size above
  2 GB (the runtime and `HeapAlloc` of Windows NT 3.x round a size near
  4 GB up to a small block, and `calloc` does not check the product of
  its arguments); `_putenv` (and `putenv`) keeps a copy of the string, as
  later runtimes do.
- `GetDiskFreeSpaceExA`, `SetFileApisToANSI` (Windows NT 3.1 has only
  `SetFileApisToOEM`).
- `CreateHardLinkW` and `CreateHardLinkA`: hard links on NTFS also on
  Windows NT 3.x and 4.0. `CreateSymbolicLinkW` and `CreateSymbolicLinkA`
  fail with `ERROR_CALL_NOT_IMPLEMENTED` before Windows Vista.
- For C++: the `abs` and `div` overloads for `long` and `long long`,
  which libc++ expects from the C runtime.
- `__atomic_is_lock_free` for the calls that the compiler makes (lock free
  for 1, 2 and 4 bytes).
- On MIPS: `_BitScanForward` and `_BitScanReverse`, which clang has as
  intrinsics only for x86 and ARM (libc++ uses `_BitScanForward`).
- The `Interlocked*` functions after Windows NT 3.1
  (`InterlockedCompareExchange`, `InterlockedExchangeAdd`, the 64-bit
  ones, ...), `MemoryBarrier`, and the `__atomic_*_8` helper functions
  for `<stdatomic.h>` and `std::atomic` with 64-bit values
  (`nt31_atomic.c`).
- Corrections of system functions: `InterlockedIncrement` and
  `InterlockedDecrement` give the new value (Windows NT 3.x for Intel
  386 gives only its sign); `CreateProcess` starts a program whose name
  is in quotes at the start of the command line (Windows NT 3.1 does not
  find it).
- Resources in several languages on Windows NT 3.1: the system finds a
  resource with the neutral language (`LoadString`, `LoadMenu`, dialogs)
  only if it has one language. At start, each program and DLL keeps one
  language of each resource: that of the user interface of the system,
  else the thread, the user, the system, English
  (`nt31_resource_languages.c`).
- `_endthreadex`, and `thread_local` / `__declspec(thread)` in C
  programs.
- `thread_local`, `__declspec(thread)` and the thread-safe start of
  static variables in C++ functions use static thread-local storage.
  Windows before Vista sets it up for a DLL only when a program imports
  the DLL, not when `LoadLibrary` loads it: such a DLL then uses the
  storage of another module or stops with an access violation. The linker
  gives a warning for such a DLL. Compile a DLL that `LoadLibrary` loads
  with `-fno-threadsafe-statics` (the static variables of functions are
  then not safe for threads), and without `thread_local`.
- `WSASocket` (as `socket`), and the IPv6 address types so that code
  compiles; the system has no IPv6.
- `QueueUserAPC`, `OpenThread`, `CancelIo` and waitable timers
  (`nt31_apc.c`). The system queues a user APC only for the completion
  of an I/O operation: each thread that gets APCs has a pipe with a
  pending read, and `QueueUserAPC` writes to that pipe. The thread
  must do its alertable waits with `SleepEx`, `WaitForSingleObjectEx`
  or `WaitForMultipleObjectsEx`.
- The bounds-checked functions of later runtimes (`strcpy_s`,
  `sprintf_s`, `_dupenv_s`, ...; `nt31_secure.c`; also `_tcscpy_s`) and wide-character
  variants of file and environment functions (`_wfopen_s`, `_wstat`,
  `_wgetenv`, `_wputenv_s`, ...; `nt31_wide.c`), which convert to the
  ANSI code page for the 1993 runtime.
- Security functions after Windows NT 3.1: `ConvertSidToStringSid`,
  `ConvertStringSecurityDescriptorToSecurityDescriptor` (owner, group
  and access list), `CreateWellKnownSid`, `CheckTokenMembership`,
  `GetNamedSecurityInfo` for files (`nt31_security.c`, `<sddl.h>`,
  `<aclapi.h>`).
- `<nt31_utf8.h>`, for a program that asks for it: `CP_UTF8` for
  `MultiByteToWideChar` and `WideCharToMultiByte`.

The plain words `try`, `except`, `finally` and `leave` are not
keywords: the SDK header defines them as macros for the compiler of
1993, and they break code such as `goto finally;`. Use `__try`,
`__except`, `__finally` and `__leave`.

The macro `WIN32` is defined, as the SDK's own makefiles and MinGW do;
much portable code tests it and not `_WIN32`.

The macro `__NT31_SDK__` marks this toolchain, as `__MINGW32__` marks
MinGW. A source change for Windows NT 3.x tests it
(`#ifdef __NT31_SDK__`). A program can set `WINVER` and `_WIN32_WINNT`
to a later version.

`<basetsd.h>` has the sized integer types of later SDK versions (`UINT32`, `ULONG_PTR`, ...);
`INT_PTR` and `UINT_PTR` are `int` types and `LONG_PTR` is `long`, as in
the SDK for 32 bits (a dialog procedure with the result type `INT_PTR`
then fits the type `DLGPROC` of this SDK).
`<errno.h>` also has the POSIX error names of later Microsoft runtimes
(`EINPROGRESS`, `EWOULDBLOCK`, `ETIMEDOUT`, ...); the 1993 runtime
never sets them. `errno` keeps the error code of the system
(`GetLastError`): the 1993 runtime clears it when it gets the address of
`errno`.

### Resources and `wmain`

`llvm-windres` compiles a resource script for all targets. Give it the
target triple: it then runs the C preprocessor with the configuration
of the toolchain, and `#include <windows.h>` finds the SDK header:

```
llvm-windres --target=mipsel-windows-msvc -O coff app.rc -o app_rc.o
clang --target=mipsel-windows-msvc app.c app_rc.o -o app.exe
```

A resource script with characters outside ASCII needs a code page: the
CMake toolchain file passes `/C 1252` to `llvm-rc` (the ANSI code page of
Western Windows systems); with `llvm-windres`, give `--codepage=1252`.

The standard icon and cursor identifiers (`IDI_APPLICATION`,
`IDC_ARROW`, ...) are plain numbers in a resource script, as in later
SDK versions (the SDK header has casts; the header overlay has numbers).

A program can have `wmain` in place of `main`. The C runtime of 1993
has no start-up code for it: `nt31_wmain.c` supplies
`wmainCRTStartup`, which splits the wide command line with the rules
of the Microsoft C runtime. `nt31_wwinmain.c` does the same for a
program with `wWinMain`: `wWinMainCRTStartup`, and a function that
passes the wide command line behind the program name.

### C runtime: static or `crtdll.dll`

The runtime is selected for each translation unit, as with the tools
for current Windows:

| Selection | Runtime |
|---|---|
| nothing, `-fms-runtime-lib=static`, CMake `MultiThreaded` | static: `libcmt.lib` is linked into the program or DLL |
| `-fms-runtime-lib=dll`, `-D_DLL`, CMake `MultiThreadedDLL` (CMake's default) | `crtdll.dll`, the C runtime DLL of Windows NT |

```
clang --target=mipsel-windows-msvc -fms-runtime-lib=dll hello.c -o hello.exe
cmake -DCMAKE_SYSTEM_NAME=Windows -DCMAKE_C_COMPILER=mipsel-windows-msvc-clang \
    -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded ...       # static runtime
```

With the static runtime, each DLL of a program has its own copy: a
`FILE *`, a file descriptor, `errno` and memory from `malloc` belong to
one module and are not valid in another. With `crtdll.dll`, all modules
of a process share one runtime.

How it works:

- The prefix header `nt31_sdk.h` names the libraries in each object
  file (`#pragma comment(lib, ...)`), for C and C++: the runtime
  (`nt31_libcmt.lib` or `nt31_crtdll.lib`) and the libraries of the
  toolchain, which exist in two sets: `nt31_crt.lib`,
  `nt31_runtime.lib`, `libc++.lib`, and the same names with
  `_dll` (from the same sources with `_DLL`).
- `nt31_libcmt.lib` and `nt31_crtdll.lib` are `libcmt.lib` and
  `crtdll.lib` of the SDK without `operator new` and `operator delete`,
  which the C++ library of the toolchain defines. The order of the
  libraries at link time then has no effect.
- `libcmt.lib` has start-up code for `main`, `WinMain` and DLLs, and each
  part has its own copy of `_amsg_exit` and `_aexit_rtn`. The linker of
  the SDK chose the entry point first and so took only one; lld-link
  chooses it last. The import gives the identical copies of the parts
  for `WinMain` and DLLs other names, so every program takes those of
  the part for `main`; its reference to `main` goes to a function of the
  runtime when the program has no `main`.
- The runtime names that clang and build systems put into object files
  (`libcmt.lib`, `msvcrt.lib`, the debug names) are empty libraries
  (`<prefix>/msdk/lib/<arch>/alias`): only `_DLL` decides, together with the
  declarations of the SDK headers that depend on it.
- All objects and static libraries of one program or DLL must agree:
  the SDK headers declare the data of the runtime (`_iob`, `_pctype`,
  ...) differently for each kind. The prefix header marks each object
  (`#pragma detect_mismatch`), and the linker refuses a mix.
- With `crtdll.dll`, the start-up code of programs comes from
  `crtdll.lib` (PowerPC without the Win32 SDK for Windows NT 3.51, and
  Alpha: from `nt31_crtdll_startup.lib` of the toolchain). The functions
  that the run-time library adds are in each module; only what
  `crtdll.dll` exports is shared.
- The start-up code of DLLs with `crtdll.dll` comes from
  `nt31_dll_startup.lib` of the toolchain on all processors. A DLL keeps
  its own list of `atexit` functions and destructors of static objects,
  and calls them when it detaches from the process (`FreeLibrary` or the
  end of the process), as with the C runtime DLLs of later versions.
  The list of `crtdll.dll` itself is one list for all modules: it runs
  the functions at the end of the process, also after `FreeLibrary`, and
  does not run them when the process ends with `ExitProcess`. A program
  gives its `atexit` functions to `crtdll.dll`.
- `crtdll.dll` is a file of the target system. The import library is
  the one of the Windows NT 3.1 SDK; all its functions are in the
  `crtdll.dll` of Windows NT 3.51 for MIPS.
- PowerPC: the SDK import makes the import library from the MIPS one of
  the SDK; the `crtdll.dll` of Windows NT 3.51 for PowerPC exports all
  its functions. The start-up code and the static runtime come from the
  Win32 SDK for Windows NT 3.51 or from Visual C++ 4.0 RISC Edition, if
  the import had one of them (see the report in `<prefix>/msdk/IMPORTED`).
  Without the static runtime, `crtdll.dll` is used also when the static
  runtime is selected.
- An object file that was not compiled with the prefix header (an
  assembly file, for example) names no runtime; a program of such
  files only must name the libraries itself.

### DLLs and the threads of the libraries

The run-time library and the Windows API layer are static libraries:
each module (program, DLL) has its own copy, with its own data.

- Some functions start a thread that runs code of the module: waitable
  timers, timer queues of the layer, and the Winsock event functions.
  A DLL that starts such a thread stays loaded until the process ends,
  also after `FreeLibrary`. Windows NT 3.x has no
  `FreeLibraryAndExitThread`, with which the thread could unload the DLL
  safely.
- Each module uses up to two TLS slots. Windows NT 3.x has 64 for the
  whole process; when none is left, the program stops with a message.
- `WSAEventSelect` must not be called from `DllMain` (also not from the
  constructor of a static object in a DLL): its first call starts a
  thread, which cannot start while `DllMain` runs. The call fails after
  10 seconds. On later versions of Windows, `DllMain` must not call
  these functions either.
- A DLL that uses the controls of the Windows API layer
  (`InitCommonControls` with an old `comctl32.dll`) must stay loaded
  until the process ends: the layer registers the window classes for
  the program, with the window procedures in the DLL.

### Object files of the C runtime

The SDK import also takes the object files of the C runtime into
`<prefix>/msdk/lib/<arch>`; the linker finds them by name in the library
directories:

| Object file | Effect |
| --- | --- |
| `setargv.obj` | The start-up code expands wildcards in the arguments (`*.c`) |
| `binmode.obj` | Files open in binary mode by default |
| `commode.obj` | `fflush` writes the data to the disk |

```
clang app.c -o app.exe -Wl,setargv.obj
```

For PowerPC without an SDK that has them, the toolchain has its own
(`lib/nt31/powerpcle-windows-msvc/fallback`).

### Debug information

`-g` works on all targets and gives two results:

- COFF debug information in the image, the format that the linker of
  the SDK wrote and that the tools of Windows NT 3.x read (`ntsd`,
  WinDbg through `symcvt.dll`, Dr. Watson, `link32 -dump`): a symbol
  table with the functions and variables of each object file, and the
  source line numbers. The image is larger, but the data is not
  loaded into memory when the program runs.
- A PDB file next to the image, for the tools of the build host:

  ```sh
  clang --target=mipsel-windows-msvc -g -Xlinker /debugtype:cv,coff hello.c -o hello.exe
  llvm-symbolizer --obj=hello.exe 0x401040     # function, file and line
  ```

  `/debugtype:cv,coff` adds the reference to the PDB file to the
  image. It is not the default: the tools of the SDK ignore the COFF
  line numbers of an image that has such a reference.

Limits of the COFF format and of its readers:

- Names of functions and variables, addresses and line numbers only.
  No local variables, no parameters and no types: a debugger shows
  the source line and the call stack, and variables as raw memory.
- Each object file has line numbers for one source file (the one with
  most lines). Code from header files has no line numbers.
- Names are cut at 255 characters, the size of the name buffers in
  the SDK tools. Long C++ names are affected.
- `link32 -dump` and `symcvt.dll` of the SDK read the debug
  information on Windows NT 3.51 for MIPS. A session with `ntsd` or
  WinDbg is not tested.

### Structured exception handling

`__try`/`__except`/`__finally`/`__leave`, `GetExceptionCode`,
`GetExceptionInformation` and `AbnormalTermination` work in C and C++
code on all targets. clang generates the code for the handlers
`_except_handler3` (i386) and `__nt31_C_specific_handler` (MIPS, PowerPC,
Alpha); the
SDK runtime has neither, so `nt31_crt.lib` has them
(`nt31_seh_i386.c`, `nt31_seh_mips.c`).

As with clang for other Windows targets, a `__try` block reliably
catches exceptions that come from a function call in the block. For a
hardware fault of an instruction in the block itself (for example a
read through a bad pointer, with no call), compile the C file with
`-fasync-exceptions`. Do not use that option for C++ files: it changes
the C++ exception tables in a way that this runtime does not support.

### C++ objects of Visual C++

The C++ exception tables are those of Visual C++ 4.0 for the processor
(on i386 those of clang, which have the same fields), and the frame
handler of the run-time library reads the tables of both compilers
(`__CxxFrameHandler`, `__CxxFrameHandler3`). So C++ objects and
libraries of Visual C++ 4.x can be linked into a program of the
toolchain, and exceptions pass between the code of both compilers.
Tested on i386, MIPS and PowerPC (`tests/eh_vc4.cpp`).

### Programs without the C runtime

A program with its own entry point and no C runtime:

```
clang foo.c -o foo.exe -nostdlib -luser32 -lkernel32 \
    -Wl,/entry:WinMainCRTStartup -Wl,/subsystem:windows
```

A C++ program of this kind calls `__nt31_run_global_constructors()`
first: the start-up code of the C runtime, which such a program does not
have, calls the constructors of global objects.

### File names on Windows NT 3.1

On a FAT drive, Windows NT 3.1 takes only 8.3 names (up to 8 characters,
a dot and up to 3 characters); a longer name fails with
`ERROR_INVALID_NAME`. NTFS and HPFS drives take long names, and Windows
NT 3.5 and later also have long names on FAT. A program or an installer
for Windows NT 3.1 must give its files 8.3 names, or install them only to
a drive with long names.

> **Warning.** On Windows NT 3.1, put the system drive, the home
> directory of the users and the directory of `TEMP`/`TMP` on NTFS (or
> HPFS). Many programs make files with long names there: temporary files
> (`tmpwuf11bty`), the profiles of the browser, the settings of Python.
> On a FAT drive of Windows NT 3.1 these programs fail. Windows NT 3.5
> and 3.51 are not affected: they have long names on FAT.

### State of the tests

- MIPS: on Windows NT 3.51 (QEMU, machine `magnum`): all programs of
  `tests/` at `-O0` and `-O2` with both C runtimes, and the ports of
  `ports/`.
- PowerPC: on Windows NT 3.51 (QEMU, machine `40p`, PowerPC 604): all
  programs of `tests/` at `-O0` and `-O2` with both C runtimes, and the
  ports that [ports/README.md](../ports/README.md) lists for PowerPC. Not
  on real hardware.
- i386: on Windows NT 3.1 (QEMU, machine `pc`): all programs of
  `tests/` at `-O0` and `-O2` with both C runtimes, on NTFS and on FAT;
  also on Windows 11 and under Wine.
- Alpha: on Windows NT 3.1 (QEMU, machine `jensen`, 21064): all
  programs of `tests/` at `-O0` and `-O2` with both C runtimes, and the
  ports that [ports/README.md](../ports/README.md) lists for Alpha. Not
  on real hardware. See the known limits in
  [internals.md](internals.md#known-limits).

[tests/README.md](../tests/README.md) lists the tests.

## CMake and other build systems

**CMake.** Use a toolchain file of the SDK:

```
cmake -G Ninja -S . -B build \
  -DCMAKE_TOOLCHAIN_FILE=<prefix>/share/nt31/cmake/nt31-mipsel.cmake
```

| Variable | Meaning |
| --- | --- |
| `NT31_CRT` | `static` or `dll`; without it CMake selects the DLL C runtime (`CMAKE_MSVC_RUNTIME_LIBRARY`) |
| `NT31_FIND_ROOT_PATH` | More directories for `find_library`, `find_path` and `find_package` |

The toolchain file adds the optional libraries of the installation
(`<prefix>/ports/<triple>/*`) to the search path, and the directory with
`NT31WinAPI.cmake` to the module path. All four standard build types
work. `<prefix>/share/nt31/examples` has example projects.

Without a toolchain file, `CC=mipsel-windows-msvc-clang cmake ...`
also works: CMake then takes the conventions of the build host (the
programs are correct Windows programs, but have no `.exe` suffix).

What makes the default command lines of CMake work: the runtime
selection of CMake is honoured (see **C runtime: static or
`crtdll.dll`**); `ole32.lib`, `oleaut32.lib` and `uuid.lib`, which CMake
links by default but the SDK does not have, exist as empty libraries;
`lld-link` embeds the manifest that CMake asks for (Windows NT ignores
it).

**Meson** needs a cross file for every cross build:

```
meson setup --cross-file <prefix>/share/nt31/meson/nt31-i386.ini build
meson setup --cross-file <prefix>/share/nt31/meson/nt31-mips.ini build
```

**Other build systems** (make, autoconf): set `CC`/`CXX` to the
`<triple>-clang` and `<triple>-clang++` names.
