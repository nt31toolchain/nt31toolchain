# CMake for Windows NT 3.x

CMake (<https://cmake.org>, release 4.5.1): `cmake.exe`, `ctest.exe` and
`cpack.exe`, without `cmake-gui` and `ccmake`. The submodule `src` is the
source of CMake with small changes for these systems (see
[../../CHANGES.md](../../CHANGES.md)).

Build (see [../../README.md](../../README.md)):

```
cmake --build <ports build directory> --target cmake
```

The result is in `<build>/dist/cmake`, and an installer in
`<build>/dist/installers`. The installer can add its directory `bin` to
the `PATH` of the user (selected by default; the option is active at the
next logon).

## State

| System | Works |
| --- | --- |
| Windows NT 3.1, i386 | a C and C++ project with the toolchain and Ninja: configure, build; the programs run |
| Windows NT 3.51, MIPS (RM300) | the same |
| Windows NT 3.51, PowerPC | the same |
| Windows NT 3.1, Alpha | the same |
| Wine (i386) | `cmake --version`, `cmake -P` with a child process |

## How it is done

- The CMake build of CMake with the toolchain file of the SDK.
- The libraries that CMake has copies of come from the ports, as static
  libraries, as in the release of CMake for Windows: curl, zlib, bzip2,
  xz, zstd, libuv, libarchive, expat, jsoncpp and RHash.
- libuv runs its processes, pipes and waits through the Windows API
  layer (`winapi/`): wait registrations, work items and the completion
  ports of the layer on Windows NT 3.1.
- PowerPC: the large code model (`-mcmodel=large`), as the programs have
  more global symbols than the 64 KB TOC can address.
- Windows NT 3.1 does not take paths with `\\?\`; the run-time library of
  the toolchain takes the prefix off (`runtime/src/nt31_plain_paths.c`).
