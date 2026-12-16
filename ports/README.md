# Ports

Current software for Windows NT 3.x, built with the NT 3.1 Toolchain.
The ports show what the toolchain can do, and the libraries are for use in
other programs.

| Port | Version | Result | Tested on |
| --- | --- | --- | --- |
| `libs/zlib` | 1.3.1 | static library, `zlib.dll` | (used by OpenSSH, CPython) |
| `libs/bzip2` | 1.0.8 | static library, `bzip2.exe` | Windows NT 3.51 MIPS, Wine, Windows NT 3.1 Alpha |
| `libs/xz` | 5.8.4 | static library `liblzma` (with threads), `xz.exe` | Windows NT 3.51 MIPS, Wine, Windows NT 3.1 Alpha |
| `libs/zstd` | 1.5.7 | static library (no threads), `zstd.exe` | Windows NT 3.51 MIPS, Wine, Windows NT 3.1 Alpha |
| `libs/libpng` | 1.6.59 | static library | (built only) |
| `libs/libjpeg` | 3.1.4.1 | libjpeg-turbo without SIMD: static libraries, `cjpeg.exe`, `djpeg.exe`, `jpegtran.exe` | Windows NT 3.51 MIPS, Wine |
| `libs/tcl` | 8.6.18 | `tcl86.dll`, `tclsh86.exe`, stub library, script library | Windows NT 3.51 MIPS, Wine |
| `libs/tk` | 8.6.18 | `tk86.dll`, `wish86.exe`, in the directory of Tcl | Windows NT 3.51 MIPS, Wine (no display) |
| `libs/openssl` | 3.5.9 | static libraries, `openssl.exe`, self-test | Windows NT 3.51 MIPS, Wine, Windows NT 3.1 Alpha (`openssl` version and digest) |
| `libs/sqlite` | 3.45.1 | static library (file layer of SQLite for Windows, WAL, FTS5), `sqlite3.exe` | Wine, Windows NT 3.1 Alpha |
| `libs/libffi` | 3.4.6 | static library | (used by CPython) |
| `libs/libvncserver` | 0.9.15 | static library with zlib, JPEG and PNG | (used by the VNC server) |
| `libs/sdl3` | 3.4.18 | static library: Windows video, software renderer, waveOut audio | Windows NT 3.51 MIPS (video; audio without sound card) |
| `libs/iniparser` | 4.2.6 | static library | (used by isle-portable) |
| `libs/pcre2` | 10.49 | static library (8 bit, no JIT), `pcre2grep.exe`, `pcre2test.exe` | Wine (`pcre2test` with a part of its test inputs), Windows NT 3.1 Alpha (`pcre2grep`) |
| `libs/freetype` | 2.15.0 | static library with zlib, bzip2 and libpng | (used by Simutrans) |
| `libs/libuv` | 1.53.0 | static library | (used by CMake) |
| `libs/libarchive` | 3.8.11 | static library with zlib, bzip2, xz and zstd | (used by CMake) |
| `libs/expat` | 2.11.0 | static library | (used by CMake) |
| `libs/jsoncpp` | 1.9.8 | static library | (used by CMake) |
| `libs/rhash` | 1.4.7 | static library librhash | (used by CMake) |
| `apps/curl` | 8.14.1 | `curl.exe` with HTTPS, gzip and zstd | Windows NT 3.51 MIPS and PowerPC, Wine, Windows NT 3.1 Alpha (`--version`) |
| `apps/python` | 3.13.7 | CPython with `ssl`, `ctypes`, `sqlite3`, `bz2`, `lzma`, `decimal`, `tkinter`, IDLE, pip and venv | Windows NT 3.51 MIPS and PowerPC, Wine, Windows NT 3.1 Alpha (`ssl`, `sqlite3`, `ctypes`, `lzma`, `decimal`) |
| `apps/openssh` | 9.8.3.0 | OpenSSH client and server | Windows NT 3.1 i386, Windows NT 3.51 MIPS and PowerPC, Windows NT 3.1 Alpha, Wine (client) |
| `apps/vnc` | | VNC server for the desktop | Windows NT 3.51 MIPS |
| `apps/nsis` | 3.11 | NSIS: `makensis` for the build host, stubs and plug-ins for the targets | Windows NT 3.1 i386, Windows NT 3.51 MIPS and PowerPC, Wine, Windows NT 3.1 Alpha (silent installer) |
| `apps/7zip` | 26.04 | `7zz.exe`: 7-Zip for the console; `7zFM.exe`: the 7-Zip File Manager; all formats but RAR | Windows NT 3.51 MIPS, Windows NT 3.51 PowerPC (`7zz.exe`), Wine (`7zz.exe`), Windows NT 3.1 Alpha (`7zz.exe`) |
| `apps/winfile` | 10.4.0.0 | the Windows File Manager | Windows NT 3.1 i386, Windows NT 3.51 MIPS |
| `apps/vim` | 9.2.1178 | Vim: `vim.exe`, `gvim.exe`, `xxd.exe` and the runtime files, `:py3` and `:tcl` with the ports Python and Tcl | Windows NT 3.1 i386, Windows NT 3.51 MIPS and PowerPC, Wine (script mode), Windows NT 3.1 Alpha (`vim.exe` with `:py3`) |
| `apps/isle` | (2026-10-18) | isle-portable: LEGO Island on SDL 3 (software renderer; game data from the original CD-ROM) | Windows NT 3.51 MIPS (the Information Center; play and sound not tested) |
| `apps/palemoon` | 35.0.2 | the Pale Moon browser as "Old Moon" | Windows NT 3.1 i386, Windows NT 3.51 MIPS and PowerPC, Wine (no display), Windows NT 3.1 Alpha (local pages, scripts, form controls) |
| `apps/classicube` | 1.3.9 | ClassiCube, a game with blocks (software renderer; game data downloaded at the first start) | Windows NT 3.1 i386, Windows NT 3.51 MIPS and PowerPC |
| `apps/putty` | 0.85 | PuTTY: `putty.exe`, `plink.exe`, `pscp.exe`, `psftp.exe`, `pageant.exe`, `puttygen.exe` | Windows NT 3.1 i386, Windows NT 3.51 MIPS and PowerPC, Windows NT 3.1 Alpha (`plink`) |
| `apps/nginx` | 1.31.8 | nginx with HTTP/2, TLS, PCRE2, gzip, stream and mail modules; `nginx-service.exe` | Windows NT 3.1 i386, Windows NT 3.51 MIPS and PowerPC, Windows NT 3.1 Alpha (`nginx -v`) |
| `apps/mupdf` | 1.28.6 | MuPDF: `mupdf.exe` (viewer), `mutool.exe`; PDF, XPS, EPUB, CBZ | Windows NT 3.1 i386, Windows NT 3.51 MIPS, Windows NT 3.1 Alpha (`mutool`) |
| `apps/simutrans` | 125.0.1 | Simutrans with the GDI backend (game and server; pakset not included) | Windows NT 3.1 i386, Windows NT 3.51 MIPS and PowerPC |
| `apps/openttd` | 15.3 | OpenTTD with the GDI driver and the dedicated server (base graphics not included) | Windows NT 3.1 i386, Windows NT 3.51 MIPS and PowerPC |
| `apps/ninja` | 1.13.2 | Ninja, the build system: `ninja.exe` | Windows NT 3.1 i386, Windows NT 3.51 MIPS and PowerPC, Wine, Windows NT 3.1 Alpha |
| `apps/cmake` | 4.5.1 | CMake: `cmake.exe`, `ctest.exe`, `cpack.exe` (no GUI) | Windows NT 3.1 i386, Windows NT 3.51 MIPS and PowerPC, Wine, Windows NT 3.1 Alpha |

Each application and the larger library ports (OpenSSL, SQLite, SDL 3,
Tcl, Tk) have a `README.md` with the state, the details and the limits.

## Windows NT 3.1 and FAT

Windows NT 3.1 takes only 8.3 names on a FAT drive (Windows NT 3.5 and
later have long names also there). Install the ports, and put the home
directory and `TEMP`/`TMP`, on an NTFS or HPFS drive. On FAT:

- Old Moon cannot make its profile; it shows a message and ends.
- Python cannot make temporary files (`tempfile`, `python -m venv`,
  `pip`).
- NSIS installers must not install files with long names there (see
  `apps/nsis/README.md`).

## Build

The ports are a CMake project for an installed toolchain (with the imported
Microsoft SDK), for one target:

```
git submodule update --init --depth 1 ports/libs/zlib/src ports/libs/openssl/src ports/apps/curl/src
cmake -G Ninja -S ports -B build-ports -DNT31_SDK=<prefix> -DNT31_TARGET=mipsel \
  "-DNT31_PORTS=curl"
cmake --build build-ports
```

| Option | Meaning |
| --- | --- |
| `NT31_SDK` | The directory of the toolchain. |
| `NT31_TARGET` | `i686`, `mipsel`, `powerpcle` or `alpha` (experimental). Every port builds for each target; the table above gives the systems that each port is tested on. |
| `NT31_PORTS` | The ports to build. What a port needs is added. The default is all applications but `nsis`; the applications add `nsis` for their installers. A library that `NT31_PORTS` names is built, also if the toolchain has it. |
| `CMAKE_C_COMPILER_LAUNCHER` | The usual CMake variable (or environment variable) for ccache: all ports then compile through it. |

Results in the build directory:

| Directory | Contents |
| --- | --- |
| `prefix/<library>` | Each library that the toolchain does not have (`<prefix>/ports/<triple>`), with its `include` and `lib`. The applications use the libraries of the toolchain. |
| `dist/<application>` | The files of each application, as they are installed. |
| `dist/installers` | An installer for each application, made with the NSIS port. |

The build host is Linux. In addition to CMake and Ninja it needs: perl and
make (OpenSSL, 7-Zip), Tcl (SQLite), Python 3 (icons of the installers),
a host C compiler and make (CPython), SCons and the zlib development files
(NSIS), and for `palemoon` autoconf 2.13, yasm, zip and a host C++
compiler. The build environment of `docker/Dockerfile` has all of them;
`CMakePresets.json` has a preset for each target (`NT31_SDK` and
`NT31_OPENTTD_HOST_ARGS` from the environment).

## Conventions

- **Sources are submodules** (`<port>/src`) of the upstream repository at
  the tested version. The changes for Windows NT 3.x are in the submodule;
  they are small and under one guard macro for each project. New files of a
  port that are not changes of upstream files (build definitions, additional
  sources, tests) are beside the submodule, in this repository.
- **One C runtime.** All ports use the DLL C runtime of the system
  (`crtdll.dll`, compiler option `-fms-runtime-lib=dll`). A program that
  uses a library of `prefix/` must do the same.
- **`port.cmake`** in each directory defines the build as an
  `ExternalProject` with the build system of the project (CMake, configure
  and make, SCons). A port without a usable build system for this target
  has a `CMakeLists.txt` beside the submodule (libffi, SQLite, OpenSSH,
  CPython, the target parts of NSIS).
- **A build system that writes into its source directory** gets a copy of
  the source in the build directory; a submodule is never changed by a
  build.
- **Installers.** `nt31_port_installer` (in `cmake/NT31Port.cmake`) makes
  an NSIS installer for an application: files, removal program, and a group
  of the Program Manager for programs with a window. The installers have
  the pages of the NSIS Modern UI.

## Add a port

1. Add the upstream repository as a submodule `ports/<kind>/<name>/src`
   at a release tag.
2. Write `ports/<kind>/<name>/port.cmake`; use `nt31_port_source`,
   `nt31_require_port` for the libraries that it needs, `NT31_CMAKE_ARGS`
   or `NT31_CC`, and install a library into `NT31_PREFIX_<name>` (add the
   name to `NT31_LIBRARY_PORTS` in `cmake/NT31Port.cmake`). Give each
   `ExternalProject_Add` `BUILD_ALWAYS ON`: its build system then finds
   the changed files; a build step must not rewrite unchanged files.
3. Add the name and the directory to `CMakeLists.txt`.
4. Make the changes in the submodule, under a guard macro, and describe
   them in a `README.md`.

## State of the submodules

The changes for Windows NT 3.x are commits on the upstream commit of each
changed submodule, on the default branch of its fork in the organization
<https://github.com/nt31toolchain>; the submodule entries of this
repository name these commits. An unchanged submodule points to the
upstream repository. `CHANGES.md` lists the changes of each port in
groups.
