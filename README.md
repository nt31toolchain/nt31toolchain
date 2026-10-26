# NT 3.1 SDK toolchain

A current compiler for a system of 1993: clang and lld (LLVM 19) build
programs for Windows NT 3.1 and 3.51 with the Microsoft Windows NT 3.1 SDK,
for three processors:

| Target | Triple | Tested on |
| --- | --- | --- |
| Intel 386 and later | `i686-pc-windows-msvc` | Wine |
| MIPS R4000, little endian | `mipsel-windows-msvc` | Windows NT 3.51 (QEMU, Magnum) |
| PowerPC 601 and later, little endian | `powerpcle-windows-msvc` | Windows NT 3.51 (QEMU, 40p) |

PowerPC is a target of Windows NT 3.51 and later. The SDK of 1993 has no
PowerPC part: the toolchain makes the PowerPC import libraries from the
MIPS ones, so all targets have the same API. Programs use `crtdll.dll`.
The Microsoft start-up code and the static C runtime for PowerPC come from
the **Win32 SDK for Windows NT 3.51** or **Visual C++ 4.0 RISC Edition for
PowerPC**, if you have one of them: give it to the SDK import as a further
directory.

The plain commands work: `clang hello.c -o hello.exe`, CMake, Meson, make
and autoconf need no changes. C (C17) and C++ up to C++23 (and the C++26
parts of clang 19 and libc++ 19) are supported, with libc++, C++
exceptions, RTTI, threads, structured exception handling, resources and
debug information for the debuggers of the system.

```
$ mipsel-windows-msvc-clang++ -std=c++23 hello.cpp -o hello.exe
```

Ports of current software show what the toolchain can do: OpenSSL, curl,
CPython, OpenSSH (client and server), SQLite, SDL 3, 7-Zip with its File
Manager, Vim and gVim, the Windows File Manager, a VNC server, NSIS,
isle-portable (LEGO Island), and the Pale Moon browser ("Old Moon"); see
[ports/](ports/README.md).

## The Microsoft SDK is not included

The toolchain uses the headers and libraries of the **Microsoft Windows NT
3.1 SDK** ("Win32 SDK, Final Release", 1993). The SDK is the property of
Microsoft: it is not in this repository and not in the packages of the
toolchain. You need the directory `MSTOOLS` of the SDK CD-ROM. The build
and the installed toolchain read it and never change it. The same applies
to the optional SDKs and compilers (the Win32 SDK for Windows NT 3.51,
Visual C++). The SDK import (`nt31-sdk-import`) finds out what each
directory is and shows at the end what you can do with the imported SDKs.
It also reads CD-ROM images (`.iso`), and `--download` takes the files that
it needs from the copies on archive.org; a licence for the use of the SDKs
is your matter.

## Use a package

```
sh nt31-sdk-<version>-linux-x86_64.sh        # asks for a directory; takes the SDKs from archive.org or a directory
<prefix>/bin/nt31-sdk-import <MSTOOLS> [<more SDKs>]   # if not done by the installer
<prefix>/bin/clang hello.c -o hello.exe
```

[docs/using.md](docs/using.md) describes the use of the installed
toolchain. A package for Windows hosts (x86-64) is an installer
(`nt31-sdk-<version>-windows-x86_64-setup.exe`).

## Build from source

```
git clone --recurse-submodules https://github.com/nt31toolchain/nt31toolchain.git
cmake -G Ninja -S nt31toolchain -B build -DNT31_SDK_DIRS=/media/cdrom/MSTOOLS
cmake --build build                    # the toolchain in build/sdk
cmake --build build --target package   # the installer
```

The configuration shows the report of the SDK import, and stops with a
message if the Windows NT 3.1 SDK is not in `NT31_SDK_DIRS`. [docs/building.md](docs/building.md) has the options,
the requirements and the build in a container.

## Layout

| Path | Contents |
| --- | --- |
| `llvm-project/` | LLVM, clang and lld (submodule) with the changes for this toolchain. |
| `runtime/` | The run-time libraries: what the C runtime of 1993 does not have, and the C++ support (exceptions, RTTI) for libc++. |
| `winapi/` | Headers and functions of Windows 95 and later systems for programs on Windows NT 3.x, with an overview of what is covered. |
| `sdk-import/` | `nt31-sdk-import`: makes the forms of the Microsoft SDK that the toolchain reads. |
| `sdk/` | Files of an installation: clang configuration, CMake toolchain files, Meson cross files. |
| `third_party/` | Sources of other projects: OpenLibm and Ryu (parts of the run-time libraries), µnit (the test framework) and the LLVM test-suite (the conformance tests). |
| `examples/` | Small programs: hello world, a window, C++23, the sample application of the SDK. |
| `ports/` | Ported software, as submodules with build definitions: `libs/` and `apps/`. |
| `tests/` | Test programs for the toolchain as a whole, run on the target systems with CTest. The tests of the two libraries are in `runtime/tests` and `winapi/tests`. |
| `tools/` | Helpers for development and for the test systems. |
| `cmake/`, `CMakeLists.txt` | The build. |
| `docker/` | The container for release builds. |
| `docs/` | Documentation. |

## Documentation

- [docs/using.md](docs/using.md): build programs with the toolchain.
- [docs/building.md](docs/building.md): build the toolchain and its packages.
- [docs/internals.md](docs/internals.md): how it works, and the known limits.
- [runtime/README.md](runtime/README.md): the run-time library, and how to extend it.
- [winapi/README.md](winapi/README.md): the functions of later Windows versions, and how to extend them.
- [docs/api-coverage.md](docs/api-coverage.md): the Windows API functions that are available, compared with later Windows versions.
- [tests/README.md](tests/README.md): the tests.
- [ports/README.md](ports/README.md): the ports.
- [CHANGELOG.md](CHANGELOG.md): the changes of each release.

## Licence

MIT; see [LICENSE](LICENSE). Third-party components have their own
licences; see [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).

## Disclaimer

This project does not include, distribute, or claim ownership of
Microsoft Windows NT SDK components. The SDK acquisition utility can
locate and extract SDK components from installation media supplied by the
user or from external sources. Microsoft Windows NT SDK headers,
libraries, and other proprietary components remain the property of their
respective copyright holders and are subject to their applicable license
terms. Users are responsible for ensuring that they have the legal right
to obtain, use, and install these components.

This project is an independent toolchain project. It is not affiliated
with, endorsed by, or supported by Microsoft Corporation.
