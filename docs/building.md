# Build the toolchain

## How the build works

The build has three parts. Each part is a CMake project with presets
(`CMakePresets.json`).

```mermaid
flowchart LR
  base["1. Toolchain for Linux<br/>(top directory)"] -- "installed package" --> hosts["2. Toolchain for Windows hosts<br/>(hosts/)"]
  base -- "installed package" --> apps["3. Applications<br/>(ports/)"]
```

1. **The toolchain for Linux** (the top directory): clang, lld, the
   libraries for the targets, the import of the Microsoft SDKs, the tests,
   and the package `nt31-sdk-<version>-linux-x86_64.sh` with the libraries
   of `ports/libs`.
2. **The toolchain for Windows hosts** (`hosts/`): clang, lld and the LLVM
   tools for one Windows host, and its installer. The files for the
   targets come from an installation of the package of part 1.
3. **The applications** (`ports/`): the applications for one target, each
   with its installer, built with an installation of the package of part 1.

Parts 2 and 3 need only the installed package. Their builds can run at the
same time, and each part has its own release.

## Requirements

- The directory `MSTOOLS` of the Microsoft Windows NT 3.1 SDK (see
  `README.md`). The file names can be in upper or lower case.
- Optional, for the Microsoft start-up code and the static C runtime of
  PowerPC: the directory `MSTOOLS` of the Win32 SDK for Windows NT 3.51
  (1995), or the directory `MSDEV` of Visual C++ 4.0 RISC Edition for
  PowerPC. For Alpha: the directory `MSTOOLS` of the Windows NT 3.1 SDK
  for Alpha AXP (on the CD-ROM of Windows NT 3.1 for Alpha AXP).
  `nt31-sdk-import --help` tells what each source gives.
- The build environment of `docker/Dockerfile` (see below), or a Linux
  system with CMake 3.25 or later, Ninja, Python 3 and a C++17 compiler
  for the host (GCC 7.4 or later). The toolchain for Windows x86-64 also
  needs the MinGW-w64 compilers for x86-64 with POSIX threads.
- About 10 GB of disk space for a build of LLVM.
- For the tests: Wine and Windows NT 3.1 (i386), Windows NT 3.51 (MIPS,
  PowerPC) and Windows NT 3.1 (Alpha); see `tests/README.md`.

## Build

```
git submodule update --init --depth 1 llvm-project third_party/openlibm third_party/ryu
cmake --workflow --preset release
```

The preset `release` takes the SDKs from archive.org, builds the tests, and
makes the package in `build/release`. With your own SDK directories, build
without the preset:

```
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
| `package` | the package for Linux |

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

### Windows hosts

```
sh nt31-sdk-<version>-linux-x86_64.sh --prefix=/opt/nt31-sdk --download-sdk --libs=all --skip-license
cd hosts
NT31_SDK=/opt/nt31-sdk cmake --workflow --preset <host>
```

makes `build/host-<host>/nt31-sdk-<version>-<name>-setup.exe` from the
installed package (with its libraries and the imported Microsoft SDK):

| Host | Name | Runs on | Programs built with |
| --- | --- | --- | --- |
| `windows-x86_64` | `windows-x86_64` | Windows 10 and later, x86-64 | MinGW-w64 |
| `i686` | `nt3-i386` | Windows NT 3.1 and later, Intel 386 | this toolchain |
| `mipsel` | `nt3-mips` | Windows NT 3.1 and later, MIPS | this toolchain |
| `powerpcle` | `nt3-ppc` | Windows NT 3.5 and later (tested on 3.51), PowerPC | this toolchain |
| `alpha` | `nt3-alpha` | Windows NT 3.1 and later, Alpha | this toolchain |

clang, lld and the LLVM tools are built again as programs for the host;
the files for the targets are those of the installed package. The programs
for Windows NT 3.x use the static C runtime and `winapi/`, so PowerPC and
Alpha need the static C runtime of their processor in the SDK import. The
installer copies the files, lets the user select the optional libraries,
takes the SDKs from archive.org (the default) or asks for the directory
`MSTOOLS` of the Windows NT 3.1 SDK and for up to two more SDK or compiler
directories, and imports them. The package has the Python port for the
import (`python\`: CPython with only the modules for sockets and TLS; for
i686 on Windows x86-64), so the host needs no Python of its own. On
Windows NT 3.x the installation needs an NTFS drive (the headers of libc++
have long names) and about 650 MB with the SDKs from archive.org.

On Windows, select the target with `clang --target=<triple>` or with a
CMake toolchain file; there are no programs with the triple in their
names. Without `--target`, clang makes programs for i386, on Windows NT 3.x
for the processor of the host. The ports are built on Linux only.

## Applications

`ports/` builds the applications for one target with an installed package;
see [ports/README.md](../ports/README.md):

```
cd ports
NT31_SDK=/opt/nt31-sdk cmake --workflow --preset mipsel
```

## Build environment

`docker/Dockerfile` is the build environment of all three parts: Debian 11,
so that the Linux programs of the package run on systems with glibc 2.31
and later. It contains no source and builds nothing:

```
docker build -t nt31-build docker
docker run --rm --init --ulimit nofile=65536 -u "$(id -u):$(id -g)" -e HOME=/src/build/home \
  -v "$PWD:/src" -w /src nt31-build cmake --workflow --preset release
```

The build directories are in `build/` of the source tree. The home
directory must belong to the user of the build (Wine refuses other
directories); in `build/home` it also keeps the Wine configuration and the
cache of ccache (`-e CMAKE_C_COMPILER_LAUNCHER=ccache`) between builds.
The tests of i686 run under Wine and need a display: run them with
`xvfb-run -a cmake --build --preset check`. `--init` is necessary for
this: as the first process of a container, `xvfb-run` waits without end.
The MinGW-w64 linker keeps all archives of a link open, so the limit of
open files must be higher than the usual 1024 (`--ulimit`). The 32-bit
Wine of Debian 11 opens its sockets with `socketcall()`, which the seccomp
profile of some Docker versions denies: each Wine program then stops with
"wine: socket: Function not implemented". With such a Docker version, run
the tests with `--security-opt seccomp=unconfined`.

## Continuous integration

`.github/workflows/build.yml` builds the three parts on GitHub, each in a
job of its own, in the build environment of `docker/Dockerfile`:

| Job | Needs | Result |
| --- | --- | --- |
| Build environment | | the image, in the cache of GitHub Actions |
| Microsoft SDKs | | the files of the SDK images from archive.org, in the cache |
| Toolchain for Linux | both | the preset `release`, the tests of i686 on Wine, the package |
| Toolchain for *host* | toolchain | the installer for each Windows host |
| Documents up to date | toolchain | `docs/api-coverage.md` made again from the package (with win32json); the job fails if it differs |
| List of the ports | | the default list of `ports/CMakeLists.txt` |
| *port* for *target* | toolchain, list | the installer of one port (and of the ports that it needs) |
| Draft release | toolchain, hosts, ports, ports list | for a tag `v*`: a draft release with download tables and changesets; unreleased changes are included, noted, and marked as a prerelease |

A pull request builds the toolchain for Linux with its tests, runs the
tests of i686 on Wine and checks the documents; the hosts and the ports
are not built. Each job keeps the cache of ccache in GitHub
Actions; a job of a runner of GitHub may take 6 hours at most. The jobs
run the steps in the image with `docker run`: an image in the cache of
GitHub Actions cannot be the container of a job, which the runner needs
from a registry before the first step. `.github/build-env.sh <command>`
runs a command in the image `nt31-build`, as the jobs do; `NT31_DOCKER_ARGS`
gives it more options of `docker run` (the tests of i686 use
`--security-opt seccomp=unconfined`).

## Work on the toolchain

- A change in `runtime/`, `winapi/` or `sdk/`: `cmake --build build` builds
  the affected libraries again.
- A change in `llvm-project/`: with a build of LLVM in the same build
  directory, `cmake --build build` is sufficient. With `NT31_LLVM_ROOT`,
  build LLVM there and run `cmake --build build --target llvm` (it copies
  the programs).
- Do not change headers of `runtime/` or `winapi/` while a build of a large
  port runs: a compiler that reads a file during the change can fail.
