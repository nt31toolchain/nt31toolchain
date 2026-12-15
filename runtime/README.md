# Run-time library: `runtime`

The C runtime of the Windows NT 3.1 SDK is from 1993, and so is the
system. This directory has what the compiler, libc++ and C programs of
today expect in addition. Each program that the toolchain builds uses
it; no option is necessary.

| Result | Contents |
| --- | --- |
| `nt31_crt[_dll].lib` | The C level: for C programs |
| `nt31_runtime[_dll].lib` | The C level and the C++ level: for C++ programs |
| `include/nt31/runtime` | The headers; `nt31_sdk.h` and `nt31_runtime.h` are prefix headers of each compilation |

The names with `_dll` are for the C runtime `crtdll.dll`
(`-fms-runtime-lib=dll`), the others for the static C runtime. The
linker takes only the members that a program refers to.

[docs/using-details.md](../docs/using-details.md) describes the functions
for a user. [docs/internals.md](../docs/internals.md) describes the
methods. [docs/api-coverage.md](../docs/api-coverage.md) lists the
functions of the Windows API.

## Files

`include/`:

| File | Subject |
| --- | --- |
| `nt31_sdk.h` | Prefix header: selects the C runtime and names the libraries (`#pragma comment(lib, ...)`) |
| `nt31_runtime.h` | Prefix header: declarations of later C runtimes, `_WIN32_WINNT` |
| `winbase.h`, `winuser.h`, `basetsd.h`, `excpt.h` | The SDK header (`#include_next`) and the declarations of later SDK versions |
| `math.h`, `fenv.h`, `inttypes.h`, `errno.h`, `sys/stat.h`, `string.h`, `wchar.h`, `wctype.h`, `uchar.h`, `stdlib.h` | C99, C11, C++ and later C runtimes |
| `winsock2.h`, `ws2tcpip.h`, `mswsock.h`, `wspiapi.h` | Windows Sockets 2 on version 1.1 |
| `sddl.h`, `aclapi.h`, `versionhelpers.h`, `sal.h`, `fibersapi.h`, `winapifamily.h` | Headers of later SDK versions |
| `nt31_locale.h`, `nt31_utf8.h` | Locale functions for libc++; the UTF-8 code page |
| `locale.h` | `struct lconv` with the wide fields of later runtimes (`_W_decimal_point`, ...): `localeconv` returns a copy of the structure of the runtime of 1993 with these fields |

`src/`, the C level (in both libraries):

| File | Subject |
| --- | --- |
| `nt31_runtime.c` | C95 and C99 library functions, `GetSystemTimeAsFileTime` |
| `nt31_math.c`, `nt31_openlibm_*` | C99 math: names for the functions of the C runtime, `<fenv.h>`, the build settings of OpenLibm (also for `atan2` with the special values of C99) |
| `THIRD-PARTY-NOTICES.txt`, `notices.py` | The copyright notices of the OpenLibm files of the library, which a distributed program must carry; `notices.py` makes the file from the file list of `CMakeLists.txt` (the test `runtime_notices` checks it) |
| `nt31_printf.c` | C99 `snprintf` |
| `nt31_secure.c` | The bounds-checked functions (`strcpy_s`, ...), aligned memory, `tmpfile_s`, `tmpfile` and `tmpnam` in the directory for temporary files, `qsort_s`, `bsearch_s` |
| `nt31_wide.c`, `nt31_file64.c` | Wide-character file functions (also `_wsopen_s`, `_get_wpgmptr`), 64-bit file positions |
| `nt31_locale.c` | `_locale_t` and the `_xxx_l` functions, the conversions and classes of `<wchar.h>`, `<wctype.h>` and `<uchar.h>`, the `v` forms of `scanf` |
| `nt31_scanf.c` | `scanf`, `fscanf`, `sscanf` for the formats of C99 that the runtime cannot read (`hh`, `ll`, `j`, `z`, `t`, floating-point numbers) |
| `nt31_errno.c` | `_errno()` for the C runtime that has `errno` as a variable |
| `nt31_atomic.c` | 64-bit atomic operations |
| `nt31_threads.c`, `nt31_apc.c`, `nt31_tls.c` | Thread functions of later systems, user APCs and waitable timers, `thread_local` |
| `nt31_win32_compat.c`, `nt31_security.c`, `nt31_utf8.c` | File, security, processor, locale and code page functions of later systems; `_resetstkoflw` |
| `nt31_locale_names.c` | The locale names of Windows Vista for the locale identifiers, for `GetLocaleInfoEx` here and the locale functions of `winapi/` |
| `nt31_winsock2.c` | Windows Sockets 2 |
| `nt31_wmain.c`, `nt31_wwinmain.c` | Start-up for `wmain` and `wWinMain` |
| `nt31_wargv.c` | The wide argument table `__wargv` |
| `nt31_strtod.c` | `strtod`, `atof`, `wcstod` of C99 (correct rounding with Ryu, `inf`, `nan`, hexadecimal numbers, `ERANGE`) |
| `nt31_strftime.c` | `strftime` with the conversions of C99, `%c` of C99 in the "C" locale |
| `nt31_signal.c` | `signal` with a table of exception actions that has an end for each thread |
| `nt31_plain_paths.c` | Windows NT 3.1: paths with `\\?\` in each program and DLL; the path functions of its import table take the prefix off (`nt31_sdk.h` names the object for the linker) |

`src/`, only in `nt31_crt`:

| File | Subject |
| --- | --- |
| `nt31_crt_i386.c`, `nt31_crt_i386_asm.s` | i386: 64-bit integer helpers, `_setjmp3` |
| `nt31_ieee_alpha.c` | Alpha: the IEEE results of masked floating-point exceptions on Windows NT 3.1, for code built with `-mieee` |
| `nt31_seh_i386.c`, `nt31_seh_mips.c`, `nt31_seh_ppc_asm.s` | Structured exception handling (`__try`); `nt31_seh_mips.c` also for PowerPC, with `__nt31_CallCode` of the `.s` file for the calls of filters and funclets |
| `nt31_fallback_objects.c` | PowerPC: `binmode.obj`, `commode.obj`, `setargv.obj` in `lib/nt31/<triple>/fallback`, for an SDK import without them (searched after the SDK) |
| `nt31_crtdll_startup.c`, `nt31_chkstk_ppc.s` | `nt31_crtdll_startup.lib`, PowerPC and Alpha: the start-up code of programs for `crtdll.dll` (one object file for each entry point) and the stack probe `_RtlCheckStack.12`, for an SDK import without them (see `nt31_msdk.h`); `nt31_dll_startup.lib`, all processors: the start-up code of DLLs for `crtdll.dll`, with `atexit` and `_onexit` that keep a list for each DLL |

`src/`, the C++ level (only in `nt31_runtime`):

| File | Subject |
| --- | --- |
| `nt31_eh_abi.h` | The structures of the Microsoft C++ ABI, and the interface between these files |
| `nt31_cxxeh.c`, `nt31_cxxeh_asm.s` | C++ exceptions: common part and i386 (`__CxxFrameHandler3`, and `__CxxFrameHandler` for code of Visual C++ 4.0) |
| `nt31_millicode_ppc.s` | PowerPC: the register save and restore routines that code of Visual C++ calls |
| `nt31_cxxeh_mips.c`, `nt31_cxxeh_mips_asm.s` | C++ exceptions: MIPS, with the tables and funclets of Visual C++ 4.0 for MIPS (`__CxxFrameHandler`); the `.s` file calls the funclets and has the catch trampoline |
| `nt31_cxxeh_mips.c`, `nt31_cxxeh_ppc_asm.s` | C++ exceptions: PowerPC, with the tables and funclets of Visual C++ for RISC processors (`__CxxFrameHandler`); the `.s` file calls the funclets and has the catch trampoline |
| `nt31_code_pointer.h` | `NT31_CALL_CODE`: the call of a code address from the exception tables (`__nt31_CallCode` on PowerPC) |
| `nt31_rtti.c`, `nt31_rtti_throw.cpp` | `dynamic_cast`, `typeid` |
| `nt31_exception_ptr.cpp` | `std::exception_ptr` |
| `nt31_runtime_cxx.cpp` | The constructors of global objects for a program with its own entry point, the table of `std::type_info` |
| `nt31_new.cpp` | `operator new` and `operator delete` (with `std::bad_alloc`, the new-handler, the forms with `std::nothrow` and with an alignment); each function in its own object file, so that a program can replace it |

On PowerPC the static C runtime is a `libcmt.lib` of 1995 (Win32 SDK for
Windows NT 3.51, Visual C++ 4.0), which has some of the functions of this
library already. These functions are defined with `NT31_CRT_WEAK`, so that
the one of `libcmt.lib` is used.

## Add a function

A function belongs here if libc++ needs it, or if C programs of many
kinds need it. A function of the Windows API that only some programs use
belongs to [`winapi/`](../winapi/README.md).

1. Declare it where a later C runtime or SDK declares it: in
   `nt31_runtime.h` for the C runtime, or in the header of this directory
   that has the name of the SDK header. A header that replaces an SDK
   header includes it first (`#include_next`).
2. Write it in the file of its subject, with the name of the function
   itself. A program has no import that Windows NT 3.1 does not have: a
   function of a later system that can be used is looked up at run time
   (`GetProcAddress`).
3. A new source file: add it to `CMakeLists.txt` (`c_level` for C,
   `cxx_level` for the C++ level, `crt_only` for the start-up).
4. Add a check to a test of [`tests/`](../tests/README.md), and run the
   tests for all targets and both C runtimes.

Rules:

- Build on a function of the SDK where there is one.
- A function must not report success for work that it did not do.
- No header of this directory changes the meaning of a function that the
  SDK has, except to give it the behaviour of C99 where the SDK function
  does not follow the standard (`strtod`, `strftime`, `atan2`, ...).
- Do not change a header while a large build uses it: clang stops if a
  header changes during a compilation.
