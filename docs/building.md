# Build the toolchain

## Requirements

- The directory `MSTOOLS` of the Microsoft Windows NT 3.1 SDK (see
  `README.md`). The file names can be in upper or lower case.
- Optional, for the Microsoft start-up code and the static C runtime of
  PowerPC: the directory `MSTOOLS` of the Win32 SDK for Windows NT 3.51
  (1995), or the directory `MSDEV` of Visual C++ 4.0 RISC Edition for
  PowerPC. For Alpha: the directory `MSTOOLS` of the Windows NT 3.1 SDK
  for Alpha AXP (on the CD-ROM of Windows NT 3.1 for Alpha AXP).
  `nt31-sdk-import --help` tells what each source gives.
- A Linux system with CMake 3.20 or later, Ninja, Python 3 and a C++17
  compiler for the host (the requirements of LLVM 23).
- About 10 GB of disk space for a build of LLVM.
- For the tests: Wine and Windows NT 3.1 (i386), Windows NT 3.51 (MIPS,
  PowerPC) and Windows NT 3.1 (Alpha); see `tests/README.md`.

## Build

```
git submodule update --init --depth 1 llvm-project third_party/openlibm third_party/ryu
cmake -G Ninja -S . -B build "-DNT31_SDK_DIRS=<MSTOOLS>[;<more SDK directories>]"
cmake --build build
```

The result is the complete toolchain in `build/sdk`; use it from there, or
install it:

```
cmake --install build --prefix /opt/nt31-sdk
/opt/nt31-sdk/bin/nt31-sdk-import <MSTOOLS> [<more SDK directories>]
```

The installation and the packages do not contain the files that are made
from the Microsoft SDK (`build/sdk/msdk`): `nt31-sdk-import` makes them
again at the place of the installation.

The steps of the build, each a target:

| Target | Result |
| --- | --- |
| `llvm` | clang, lld and the LLVM tools in `build/sdk/bin` |
| `sdk-files` | configuration files, runtime headers, `nt31-sdk-import`, CMake and Meson files |
| `msdk` | the imported Microsoft SDK in `build/sdk/msdk` |
| `runtime` | libc++, the libraries of `runtime/` and the compiler-rt builtins, for each target and C runtime |
| `winapi` | the library of `winapi/` for each target |
| `header-map` | the list of the header names, for the header search without letter case |
| `libs` | the optional libraries of `NT31_PACKAGE_LIBS`, built with the finished toolchain |
| `api-coverage` | `docs/api-coverage.md` (with `NT31_WIN32JSON_DIR`) |
| `conformance` | The conformance tests (`tests/conformance`, with the C torture tests of GCC) for each target in `conformance-<target>/stage`, ready for `runtests.exe` on a target system; not part of the default build, needs `third_party/llvm-test-suite` |
| `examples`, `check` | with `NT31_BUILD_EXAMPLES` and `NT31_BUILD_TESTS` |
| `package` | the installer for this host |
| `package-windows` | the installer for a Windows host (with `NT31_HOST_WINDOWS`) |
| `package-nt3-<processor>` | the installer for a Windows NT 3.x host with that processor (with `NT31_HOSTS_NT3`) |

## Options

| Option | Default | Meaning |
| --- | --- | --- |
| `NT31_SDK_DIRS` | `mstools` in the source directory | The SDK and compiler directories for the SDK import: the Windows NT 3.1 SDK (`MSTOOLS`, necessary), optional the Win32 SDK for Windows NT 3.51 and Visual C++. The configuration shows the report of the import, and stops if the Windows NT 3.1 SDK is not there. |
| `NT31_SDK_DOWNLOAD` | empty | Take SDKs from archive.org in addition to `NT31_SDK_DIRS` (into `msdk-sources` of the build directory): `recommended` (the Windows NT 3.1 SDK, the SDK for Alpha AXP and the Win32 SDK for Windows NT 3.51) or a list of `nt31sdk`, `nt31alpha`, `nt351sdk`. A licence for their use is your matter. |
| `NT31_VERIFY_SDK` | `ON` | Compare the SDK files with the lists of known files (`sdk-import/*.sha256`); other files give a warning (a version that is not tested). |
| `NT31_LLVM_ROOT` | empty | Use the clang, lld and LLVM tools of this directory (a build or an installation of the `llvm-project` of this repository) and do not build LLVM. For work on the other parts. |
| `NT31_TARGETS` | the targets that the SDKs give | The target processors (`i686`, `mipsel`, `powerpcle`, `alpha`; Alpha is experimental, and without the SDK for Alpha AXP it has the DLL C runtime only). The tests of a target run with each C runtime that the SDKs give. |
| `NT31_BUILD_WINAPI` | `ON` | Build `winapi/`. |
| `NT31_BUILD_EXAMPLES` | `OFF` | Build `examples/` with the finished toolchain. |
| `NT31_BUILD_TESTS` | `OFF` | Build the tests (`tests/`, `runtime/tests`, `winapi/tests`); the target `check` runs them. |
| `NT31_PACKAGE_LIBS` | `zlib;bzip2;xz;zstd;libpng;libjpeg;tcl;openssl;sqlite;libffi;sdl3` (`tcl` includes Tk) | Library ports that a package offers as optional parts. Empty: none. |
| `NT31_HOST_WINDOWS` | `OFF` | Build the programs for a Windows host too. |
| `NT31_HOSTS_NT3` | empty | The processors of Windows NT 3.x hosts (`i686`, `mipsel`, `powerpcle`, `alpha`): build the programs for them too. |
| `NT31_WIN32JSON_DIR` | empty | A copy of <https://github.com/marlersoft/win32json>, for the target `api-coverage`. |
| `NT31_TEST_SUITE_DIR` | `third_party/llvm-test-suite` | The LLVM test-suite, for the target `conformance`. |
| `CMAKE_C_COMPILER_LAUNCHER` | empty | The usual CMake variable for ccache; the build of LLVM and of the libraries uses it. |
| `NT31_TEST_LAUNCHER_<target>` | Wine for `i686` | The program that runs a test on a target system; see `tests/README.md`. |

## Packages

`cmake --build build --target package` makes
`nt31-sdk-<version>-linux-<processor>.sh`, a self-extracting archive. It
asks for the directory of the installation and whether to take the
Microsoft SDKs from archive.org (the default). If not, it asks for the
directory of the Microsoft SDK, then for more SDK or compiler directories
(optional). Then it imports them; the import shows what you can do with
them. All questions have options (`--prefix=`, `--sdk=` once for each
directory, `--download-sdk[=<images>]`, `--no-import`, `--libs=`,
`--skip-license`).

The optional libraries (`NT31_PACKAGE_LIBS`) are installed to
`<prefix>/ports/<triple>/<library>`; the installer asks for each one, and
the CMake toolchain files of the SDK find them. The applications of
`ports/` are not a part of a package; each has its own installer for the
target system.

### Windows host

```
cmake -G Ninja -S . -B build -DNT31_SDK_DIRS=<MSTOOLS> -DNT31_HOST_WINDOWS=ON
cmake --build build --target package-windows
```

makes `nt31-sdk-<version>-windows-x86_64-setup.exe` for Windows 10 and
later on x86-64. The build host needs the MinGW-w64 compilers for x86-64
with POSIX threads and `makensis`. clang, lld and the LLVM tools are
built again as Windows programs; the libraries for the targets are those
of this build. The installer copies the files, lets the user select the
optional libraries, takes the SDKs from archive.org (the default) or
asks for the directory `MSTOOLS` of the Windows NT 3.1 SDK and for up to
two more SDK or compiler directories, and imports them. The package has
the Python port for the import (`python\`: CPython for i686 with only
the modules for sockets and TLS, built with `NT31_PYTHON_MINIMAL`), so
the Windows host needs no Python of its own.

On Windows, select the target with `clang --target=<triple>` or with a
CMake toolchain file; there are no programs with the triple in their
names. The ports are built on Linux only.

### Windows NT 3.x hosts

```
cmake -G Ninja -S . -B build -DNT31_SDK_DIRS=<MSTOOLS> "-DNT31_HOSTS_NT3=i686;mipsel"
cmake --build build --target package-nt3-i686
```

makes `nt31-sdk-<version>-nt3-<i386|mips|ppc|alpha>-setup.exe`: the same
package as for the Windows host, with clang, lld and the LLVM tools for
Windows NT 3.1 and later on that processor (PowerPC: 3.51), the Python
port for that processor, and an installer of the NSIS port. This
toolchain builds the programs, with the static C runtime and `winapi/`.
The installation needs an NTFS drive (the headers of libc++ have long
names) and about 650 MB with the SDKs from archive.org.

## Release builds in a container

`docker/Dockerfile` builds the packages on an old distribution, so that the
programs run on all current ones:

```
docker build -f docker/Dockerfile --build-context mstools=<MSTOOLS> \
  [--build-context sdk351=<MSTOOLS of the Win32 SDK for Windows NT 3.51>] \
  [--build-context sdkalpha=<MSTOOLS of the SDK for Alpha AXP>] -o out .
```

The optional SDKs give the static C runtime: `sdk351` that of PowerPC,
`sdkalpha` that of Alpha. The build of LLVM is kept in a BuildKit cache
between builds; for a release, give a new cache with
`--build-arg NT31_LLVM_CACHE=<name>` (a cached object file can be newer
than a changed source, and ninja then does not compile it again). With
`--target ports` (and `-o out-ports`) the result is the installers of all
applications for each target of the package, built with the installed
package. See the head of that file.

## Work on the toolchain

- A change in `runtime/`, `winapi/` or `sdk/`: `cmake --build build` builds
  the affected libraries again.
- A change in `llvm-project/`: with a build of LLVM in the same build
  directory, `cmake --build build` is sufficient. With `NT31_LLVM_ROOT`,
  build LLVM there and run `cmake --build build --target llvm` (it copies
  the programs).
- Do not change headers of `runtime/` or `winapi/` while a build of a large
  port runs: a compiler that reads a file during the change can fail.
