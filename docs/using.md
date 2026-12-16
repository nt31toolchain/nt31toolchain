# Use the toolchain

`<prefix>` is the directory of the installation (or `build/sdk` of a
build).

## First step: import the Microsoft SDK

```
<prefix>/bin/nt31-sdk-import /media/cdrom/MSTOOLS
```

This writes `<prefix>/msdk`: the SDK headers, corrected copies of some of
them, and the SDK libraries in a form that lld links. The installer does
this step if you give it the directory. Without `msdk`, a compilation
stops with "file not found".

The Windows NT 3.1 SDK is sufficient for all targets. More SDKs and
compilers are optional; give them after it, in any order. The import finds
out what each directory is (or the root of its CD-ROM):

```
<prefix>/bin/nt31-sdk-import /media/cdrom/MSTOOLS /media/sdk351/MSTOOLS /media/vc4ppc/MSDEV
```

| Source | Gives |
| --- | --- |
| Windows NT 3.1 SDK (`MSTOOLS`, necessary) | the headers and import libraries for all targets; for i386 and MIPS also the C runtime (`crtdll.dll` and static) |
| Windows NT 3.1 SDK for Alpha AXP (`MSTOOLS` on the CD-ROM of Windows NT 3.1 for Alpha AXP) | Alpha: the import libraries, the Microsoft start-up code for `crtdll.dll` and the static C runtime |
| Win32 SDK for Windows NT 3.51 (`MSTOOLS`) | PowerPC: the Microsoft start-up code for `crtdll.dll`, the static C runtime, `int64.lib`, `rpcndr.lib`, `scrnsave.lib` |
| Visual C++ (`MSDEV`), for example 4.0 RISC Edition for PowerPC | its processor: the static C runtime and other libraries with code that the SDKs above do not give |

A source can also be a CD-ROM image (`.iso`) of a known version.
`--download` takes the necessary files of the known images from
archive.org into `<prefix>/msdk-sources`: only the files that the import
reads, each compared with its check sum. Without a list it takes the best
combination: the Windows NT 3.1 SDK, the SDK for Alpha AXP (its archive is
109 MB) and the Win32 SDK for Windows NT 3.51:

```
<prefix>/bin/nt31-sdk-import --download
```

The SDKs are the property of Microsoft; a licence for their use is your
matter.

At the end the import shows a report: the sources, the source of each part
for each target, and what you can build (`<prefix>/msdk/IMPORTED` keeps
it; `--check` shows it without an import). Without one of the optional
sources, PowerPC and Alpha programs use `crtdll.dll` with the start-up
code of the toolchain, and a program that asks for the static runtime gets
`crtdll.dll`.

The installation can be moved to another directory afterwards.

### The group of a Windows installation

The installer of a Windows host makes the group "NT 3.1 Toolchain"
(Program Manager of Windows NT 3.x, Start menu of later systems):

| Item | Does |
| --- | --- |
| *processor* command prompt | a command prompt for one target, one item for each target that the imported SDKs give: `bin` of the installation, and Ninja, CMake and NMake (from the ports, `PATH` or Visual C++) in `PATH`; `NT31_SDK`, `NT31_TARGET`, `NT31_TRIPLE`; `CMAKE_TOOLCHAIN_FILE` and `CMAKE_GENERATOR` (Ninja, else NMake Makefiles), so that `cmake -S . -B build` needs no options; `NT31_MESON_CROSS_FILE` for `meson setup --cross-file`; `CC`, `CXX`, `AR` and `RC` for makefiles. It shows the target, the oldest system, the C runtimes of the import and the tools |
| Import SDKs | shows what the SDKs of the last import give, asks for more SDK directories or images, and imports all of them again; then the group gets the items of the new targets. If the installation is not writable for the user, Windows Vista and later ask for the rights of an administrator |
| Remove NT 3.1 Toolchain | the uninstaller; it removes the group too |

The import remembers its sources in `msdk/SOURCES`. After a move of the
installation, `nt31-sdk-import --program-items` makes the items again.
A silent installation (`/S`) takes the options `/DOWNLOAD=0` (not from
archive.org) and `/SDK=<directory or image>[,...]`.

## Compile

```
<prefix>/bin/clang hello.c -o hello.exe                              # i386
<prefix>/bin/clang --target=mipsel-windows-msvc hello.c -o hello.exe
<prefix>/bin/mipsel-windows-msvc-clang++ -std=c++23 hello.cpp -o hello.exe
<prefix>/bin/powerpcle-windows-msvc-clang hello.c -o hello.exe      # NT 3.5 for PowerPC
<prefix>/bin/alpha-windows-msvc-clang hello.c -o hello.exe          # Alpha
```

No other option is necessary: the configuration files beside `clang`
supply the header and library paths. The programs
`i686-pc-windows-msvc-clang[++]`, `mipsel-windows-msvc-clang[++]`,
`powerpcle-windows-msvc-clang[++]` and `alpha-windows-msvc-clang[++]`
select the target by their names. On Windows hosts the installer makes
them and `clang++.exe` as links to `clang.exe`: symbolic links where Windows and the rights
of the user allow it (Windows Vista and later), else hard links (NTFS),
else copies.

| Subject | Option |
| --- | --- |
| C runtime of the system (`crtdll.dll`) in place of the static one | `-fms-runtime-lib=dll` |
| Program for the window subsystem | a `WinMain` function is sufficient; or `-Wl,/subsystem:windows` |
| Debug information for the debuggers of Windows NT 3.x | `-g` |
| A DLL | `-shared`, with `-Wl,/implib:<name>.lib` for its import library |
| Resources | `llvm-windres --target=<triple> -O coff app.rc -o app_rc.o`, then link `app_rc.o` |

## CMake

```
cmake -G Ninja -S . -B build \
  -DCMAKE_TOOLCHAIN_FILE=<prefix>/share/nt31/cmake/nt31-mipsel.cmake
```

`nt31-i686.cmake`, `nt31-mipsel.cmake`, `nt31-powerpcle.cmake` and
`nt31-alpha.cmake` select the target. `-DNT31_CRT=static` or
`-DNT31_CRT=dll` selects the C runtime (the default of CMake for Windows
targets is the DLL runtime). Resource files (`.rc`) in `add_executable`
work with `project(... RC)`.

A simple project needs no toolchain file: `CC=mipsel-windows-msvc-clang
cmake ...` is sufficient; CMake then takes the conventions of the build
host (no `.exe` suffix).

## Meson, make, autoconf

```
meson setup --cross-file <prefix>/share/nt31/meson/nt31-mips.ini build
./configure --host=mipsel-mingw32 CC=mipsel-windows-msvc-clang
```

The Meson cross files are `nt31-i386.ini`, `nt31-mips.ini`,
`nt31-ppc.ini` and `nt31-alpha.ini`. Put `<prefix>/bin` into `PATH` for
these.

## Functions of later Windows versions

The SDK is that of Windows NT 3.1. `winapi/` adds the declarations and
functions of Windows 95 and later systems that programs of today expect;
see `<prefix>/share/doc/nt31/winapi.md`:

```
clang -I<prefix>/include/nt31/winapi app.c -o app.exe \
  -fms-runtime-lib=dll -lnt31_winapi -ladvapi32 -luser32
```

With the static C runtime, the library is `nt31_winapi_static`.

With CMake, `-DNT31_WINAPI=ON` gives the layer to all targets of a
project (also of a project that does not know the toolchain); in a
`CMakeLists.txt`, `include(NT31WinAPI)` and
`target_link_libraries(app PRIVATE nt31::winapi)` give it to one target.

## More

- [using-details.md](using-details.md): what the runtime adds to the C
  runtime of 1993, the two C runtimes, structured exception handling,
  programs without the C runtime, and the limits.
- [internals.md](internals.md): how the toolchain works.
- `<prefix>/share/nt31/examples`: example projects.
