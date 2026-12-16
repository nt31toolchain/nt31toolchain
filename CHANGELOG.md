# Changelog

All notable changes to this project are in this file. The format is that
of [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and the
project follows [Semantic Versioning](https://semver.org/).

## [Unreleased]

### Added

- The Windows installers of the toolchain make a group in the Program
  Manager (Start menu on later systems) with a command prompt for each
  target processor, ready for clang, CMake and Ninja, and an item that
  imports more SDKs.
- A port of Ninja 1.13.2, the build system, for Windows NT 3.x. Its
  installer can add the directory to the `PATH` of the user.
- The Windows API layer has `GetSystemTimes` (it fails: Windows NT 3.x
  has no processor times of the system) and the types of the processor
  rate of job objects.
- A port of CMake 4.5.1 (`cmake.exe`, `ctest.exe`, `cpack.exe`) for
  Windows NT 3.x, and the libraries that it uses as ports: libuv,
  libarchive, Expat, JsonCpp and RHash.
- The Windows API layer has the functions of later systems that libuv
  uses: wait registrations, work items, `GetQueuedCompletionStatusEx`,
  `WaitOnAddress`, `GetCPInfoExW`, `GetModuleBaseNameW`, the random
  number provider of BCrypt, and declarations of `iptypes.h`,
  `powerbase.h` and `sysinfoapi.h`.
- The run-time library has shared slim reader/writer locks,
  `SleepConditionVariableCS`, `_wfsopen`, `_sopen_s`, `_set_fmode`,
  `_get_fmode`, the multicast socket options, and the documented layout of
  `WSAPROTOCOL_INFO`.
- The OpenSSH installer has the option "Foreground and background
  programs equally responsive" (`/TASKING`). With it, SSH sessions stay
  fast while a program runs in the foreground.
- Installers of the toolchain for Windows NT 3.x hosts with an Intel 386,
  MIPS, PowerPC or Alpha processor: clang, lld and the LLVM tools run
  on Windows NT 3.1 (PowerPC: 3.5) and compile for all four targets.
- The Windows installations have the programs `<triple>-clang` and
  `<triple>-clang++` of the Linux package, and `clang++`, as links to
  `clang.exe` (not as copies of 100 MB), and the command prompts give the
  Meson cross file in `NT31_MESON_CROSS_FILE`.
- `docs/api-coverage.md` gives the coverage of the Windows API for each
  target processor, and lists the functions that differ between them.
- `CreateHardLinkW` and `CreateHardLinkA` make hard links on Windows NT
  3.x too, and the link functions of the run-time library use those of
  later systems. The NSIS port has a plug-in `Link` for links.
- The Windows API layer has a library for the static C runtime
  (`nt31_winapi_static`). `NT31_WINAPI=ON` and `nt31::winapi` select the
  library for the C runtime of the program.
- The Windows API layer has more functions of later Windows versions:
  the processor groups of Windows 7, `RtlCaptureContext`, and the
  headers `winhttp.h` and `afunix.h` (WinHTTP and local sockets fail on
  Windows NT 3.x).
- I/O completion ports of the Windows API layer take pipes on Windows
  NT 3.1 too: the overlapped `ReadFile`, `WriteFile` and
  `ConnectNamedPipe` of a pipe of a port give their packets, as on
  Windows NT 3.5 and later.
- More functions of later C runtimes and of Windows Vista: `_heapwalk`,
  `_CrtSetReportHook`, `FP_ILOGB0`, `FP_ILOGBNAN` and the rename with
  `SetFileInformationByHandle`.

### Changed

- The installers, the documents and the program group use the name of
  the project, "NT 3.1 Toolchain", in place of "NT 3.1 SDK toolchain".
- The removal programs of the applications ("Remove ..." in their groups)
  have an uninstall icon: the one of the project (7-Zip) or the one of
  NSIS, in place of the icon of the application.
- The build has three parts that can be released separately: the
  toolchain for Linux, the toolchain for each Windows host (`hosts/`,
  built from an installed Linux package) and the applications (`ports/`).
  Each part has CMake presets; `docker/Dockerfile` is one build
  environment for all of them.
- The applications use the libraries of the installed toolchain.
- The Linux package runs on systems with glibc 2.31 or later (for
  example Debian 11 and Ubuntu 20.04): the build environment is Debian 11.
- The Python port no longer needs Python 3.13 on the build host: the
  build makes its own host interpreter from the CPython source.
- Python has the CA certificates of Mozilla (`cacert.pem`, as curl) and
  uses them together with the certificate store of the system: TLS works
  on Windows NT 3.x too.
- The Windows host package has a minimal Python port of the toolchain
  for the SDK import, in place of the Python of python.org.
- clang and lld are LLVM 23 (from LLVM 19). In C, clang stops with an
  error for incompatible pointer types. Intel 386 programs cannot use the
  MMX intrinsics (`mmintrin.h`).

### Fixed

- The pkg-config files of the library ports in the package name their
  installation directory; before, they named the build directory, and a
  port that found a library through pkg-config failed to configure.
- Programs on Windows NT 3.1 take paths with the prefix `\\?\` (long
  paths of later systems): the run-time library takes the prefix off.
- `check_function_exists` of CMake finds the functions of the run-time
  library (for example `vprintf`).
- The Windows installers of the toolchain import SDK directories that are
  given in the installer; before, only the download from archive.org
  worked.
- The VNC server in the Startup group also starts when the network is
  not ready yet at the logon: it tries to open its port for 2 minutes.
- Python starts subprocesses and measures time also on systems without a
  performance counter (for example Windows NT 3.51 on the MIPS Magnum).
- A build of the ports builds again the ports whose files changed in this
  repository, not only the ports whose submodule changed.
- sshd on Windows NT 3.x keeps taking connections after a session that
  started a program with `start`.
- Intel 386 programs do not stop when a `try` block in a `catch` block
  calls a function with a class argument by value.
- Complex multiplication and division work on MIPS and PowerPC, and
  Intel 386 programs can use them.
- More C99 math functions compile and link (`std::isnormal` and the
  other classification functions of `<cmath>`, `scalblnf`).
- `_fseeki64` and `_ftelli64` work with positions past 4 GB on
  Windows NT.
- IDLE starts on slow systems.
- OpenTTD without base graphics shows the message that a graphics set is
  missing.
- MuPDF shows pages on MIPS.
- Old Moon on Alpha does not stop when a script fills a typed array
  (`new Uint8Array([1, 2])`).
- Programs on Windows NT 3.51 do not stop at times in
  `signal(SIGFPE, ...)`, for example Python and IDLE at their start.
- Old Moon on Intel 386 uses no SSE code on Windows NT 3.x, also in
  its graphics and video libraries.
- Alpha programs compare unsigned 8-bit values correctly.
- clang compiles an Alpha function that gets a large structure by value.
- PowerPC programs get the correct value of a `bool` argument after the
  eighth argument: 7-Zip writes the selected archive format. Build
  PowerPC programs and libraries again to get the correction.
- The input method functions (`Imm...`) use their ANSI forms when
  `UNICODE` is not defined.
- OpenSSH gives the correct file times.

## [0.1.0] - 2026-11-19

The first release.

### Added

- clang and lld (LLVM 19) build programs for Windows NT 3.1 and later on
  four processors: Intel 486 and later, MIPS R4000, PowerPC (Windows NT
  3.51) and, as an experimental target, Alpha AXP (21064 and later), with
  the Microsoft Windows NT 3.1 SDK of 1993.
- C17 and C++ up to C++23 with libc++, C++ exceptions, RTTI, threads,
  structured exception handling, resources and debug information for the
  debuggers of the system.
- Alpha: IEEE results (NaN, infinity) of masked floating-point exceptions,
  as on the other processors; on Windows NT 3.1 the run-time library
  completes them.
- C++ objects and libraries of Visual C++ 4.x can be linked with the code
  of the toolchain on Intel 486, MIPS and PowerPC; exceptions pass between
  both.
- PowerPC: large programs with `-mcmodel=large`, whose data do not fit the
  64 KB TOC, and branches of more than 32 MB.
- The linker warns when a DLL for a Windows version before Vista has
  static thread-local storage, which these versions set up only for a DLL
  that a program imports.
- `nt31-sdk-import` takes the Windows NT 3.1 SDK, the Windows NT 3.1 SDK
  for Alpha AXP, the Win32 SDK for Windows NT 3.51 and Visual C++ 4.0 RISC
  Edition for PowerPC from a directory or a CD-ROM image, and the SDKs
  also from archive.org.
- Functions of later Windows versions for programs on Windows NT 3.x
  (`winapi/`), and the parts of the C runtime that the runtime of 1993
  does not have. Among them job objects, I/O completion ports, `LogonUser`
  and `CreateProcessAsUser`, the locale names of Windows Vista and the ISO
  locale names of Windows NT 4.0, dialogs of the extended format and the
  controls of later `comctl32.dll` versions on Windows NT 3.1. Where a later system has a function, the layer uses it.
- The run-time library adds positional `printf` arguments and the size
  modifiers `%I` and `%I32`, `_resetstkoflw`, `crtdbg.h`, the wide fields
  of `localeconv`, the access control functions of Windows NT 4.0 and
  resources in several languages on Windows NT 3.1. A DLL with
  `crtdll.dll` calls its `atexit` functions and the destructors of its
  static objects when it is unloaded, as with the C runtime DLLs of later
  versions.
- The SDK has the copyright notices of the OpenLibm functions of the
  run-time library (`share/doc/nt31/runtime/THIRD-PARTY-NOTICES.txt`); the
  installers of the ports put them beside the programs.
- CMake toolchain files and Meson cross files; make and autoconf work with
  the plain compiler commands. With CMake, `-DNT31_WINAPI=ON` gives all
  targets of a project the Windows API layer.
- Packages: a self-extracting installer for Linux hosts and an installer
  for Windows hosts (x86-64); both can take the Microsoft SDKs from
  archive.org. The installer for Windows hosts has the icon of the
  project.
- Conformance tests for each target: the LLVM test-suite with the C
  torture tests of GCC, and the known failures (`tests/conformance`).
- Ports with installers for the target systems: OpenSSL, curl, CPython,
  OpenSSH (client and server, the server also as a service on Windows NT
  3.1), SQLite, SDL 3, 7-Zip with its File Manager, Vim and gVim, the
  Windows File Manager, a VNC server, NSIS, LEGO Island (isle-portable),
  the Pale Moon browser ("Old Moon"), ClassiCube, PuTTY, nginx (with a
  program that runs it as a service), MuPDF, Simutrans and OpenTTD.
  Library ports: PCRE2 and FreeType. The games download their game data,
  or take it from a separate download. All ports also build for Alpha.
