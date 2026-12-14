<p align="center"><img src="docs/nt31-toolchain-banner.svg" alt="NT 3.1 Toolchain" width="800"></p>

# NT 3.1 SDK toolchain

A current C and C++ compiler for Windows NT 3.1. The toolchain combines
clang and lld (LLVM 23) with the Microsoft Windows NT 3.1 SDK of 1993, a
run-time library that adds what the C runtime of that time does not have,
and a layer with functions of later Windows versions. Programs run on
Windows NT 3.1 and all later versions.

```
$ mipsel-windows-msvc-clang++ -std=c++23 hello.cpp -o hello.exe
```

## Features

- Four processors:

  | Processor | Triple | Tested on |
  | --- | --- | --- |
  | Intel 486 and later | `i686-pc-windows-msvc` | Windows NT 3.1 (QEMU), Windows 11, Wine |
  | MIPS R4000, little endian | `mipsel-windows-msvc` | Windows NT 3.51 (QEMU, Magnum) |
  | PowerPC 601 and later, little endian | `powerpcle-windows-msvc` | Windows NT 3.51 (QEMU, 40p) |
  | Alpha 21064 and later (experimental) | `alpha-windows-msvc` | Windows NT 3.1 (QEMU, Jensen) |

- C17 and C++ up to C++23 with libc++: exceptions, RTTI, threads,
  `thread_local`, structured exception handling, resources, and debug
  information for the debuggers of the system.
- Objects and libraries of Visual C++ 4.x link with the code of the
  toolchain, and C++ exceptions pass between both.
- CMake, Meson, make and autoconf work with the plain compiler commands.
- Ports of current software, with installers for the target systems:
  CPython, OpenSSH, curl, OpenSSL, nginx, Vim, 7-Zip, PuTTY, MuPDF, NSIS,
  the Pale Moon browser ("Old Moon"), games and more; see
  [ports/](ports/README.md).

![Ports on Windows NT 3.51 for MIPS: Old Moon, Python with Tk, IDLE,
MuPDF, Vim, 7-Zip, File Manager, PuTTY, nginx, curl, OpenSSH, an NSIS
installer, OpenTTD, Simutrans, ClassiCube and LEGO®
Island](docs/ports-montage.png)

The ports on Windows NT 3.51 for MIPS (QEMU). The `results/` directory of
each port has the full screenshots.

## Getting started

The toolchain needs the **Microsoft Windows NT 3.1 SDK** (the directory
`MSTOOLS` of the "Win32 SDK, Final Release" CD-ROM). The SDK is the
property of Microsoft and is not part of this repository or of the
packages. `nt31-sdk-import` reads it from a directory or a CD-ROM image,
or takes it from archive.org with `--download`; a licence for its use is
your matter.

With a package (Linux, x86-64):

```
sh nt31-sdk-<version>-linux-x86_64.sh      # asks for a directory and the SDKs
<prefix>/bin/clang hello.c -o hello.exe
```

A Windows host (x86-64) has an installer,
`nt31-sdk-<version>-windows-x86_64-setup.exe`. The toolchain also runs on
Windows NT 3.x on all four processors, with the installers
`nt31-sdk-<version>-nt3-<i386|mips|ppc|alpha>-setup.exe`.
[docs/using.md](docs/using.md) tells how to use the toolchain.

From source:

```
git clone --recurse-submodules https://github.com/nt31toolchain/nt31toolchain.git
cmake -G Ninja -S nt31toolchain -B build -DNT31_SDK_DIRS=/media/cdrom/MSTOOLS
cmake --build build                    # the toolchain in build/sdk
cmake --build build --target package   # the installer
```

[docs/building.md](docs/building.md) tells how the build works: the
requirements, the options, the Windows hosts and the build environment.

## Status and limits

- PowerPC programs need Windows NT 3.51 or later; the other processors run
  on Windows NT 3.1.
- Alpha is experimental. Windows NT 3.1 for Alpha stops a program at an
  IEEE floating-point exception also when the exception is masked; the
  run-time library completes the exceptions, which makes floating-point
  code slower.
- Further SDKs give more libraries: the Win32 SDK for Windows NT 3.51 (the
  static C runtime for PowerPC) and the Windows NT 3.1 SDK for Alpha AXP
  (the static C runtime for Alpha). Without them, these processors use the
  C runtime DLL of the system.
- [docs/internals.md](docs/internals.md#known-limits) lists the known
  limits.

## Repository layout

| Path | Contents |
| --- | --- |
| `llvm-project/` | LLVM, clang and lld with the changes for Windows NT 3.x (submodule) |
| `runtime/` | The run-time library: the C99 and C++ support that the C runtime of 1993 does not have |
| `winapi/` | Functions and headers of later Windows versions for Windows NT 3.x |
| `sdk-import/` | `nt31-sdk-import`, which converts the Microsoft SDKs |
| `sdk/` | Files of an installation: clang configuration, CMake toolchain files, Meson cross files |
| `ports/` | Ported libraries and applications |
| `tests/` | Tests of the toolchain on the target systems, and the conformance tests |
| `examples/` | Small example programs |
| `third_party/` | OpenLibm, Ryu, µnit and the LLVM test-suite |
| `tools/`, `cmake/`, `docker/` | Development helpers and the build |

## Documentation

- [docs/using.md](docs/using.md) and [docs/using-details.md](docs/using-details.md):
  build programs with the toolchain.
- [docs/building.md](docs/building.md): build the toolchain and its packages.
- [docs/internals.md](docs/internals.md): how it works, and the known limits.
- [docs/api-coverage.md](docs/api-coverage.md): which Windows API functions
  a program can use.
- [runtime/](runtime/README.md), [winapi/](winapi/README.md),
  [tests/](tests/README.md), [ports/](ports/README.md): the parts of the
  repository.
- [CHANGELOG.md](CHANGELOG.md): the changes of each release.

## Contributing

Read [CONTRIBUTING.md](CONTRIBUTING.md) before your first change;
[AGENTS.md](AGENTS.md) adds the rules for AI agents.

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
