# Third-party components

The files of this repository are under the MIT licence (`LICENSE`), with
the exceptions below. A package of the toolchain contains programs and
libraries that are built from these components.

## In the toolchain and its run-time libraries

| Component | Where | Licence | In a package as |
| --- | --- | --- | --- |
| LLVM, clang, lld, libc++, compiler-rt | `llvm-project/` (submodule, with changes for this toolchain) | Apache License 2.0 with LLVM exceptions (`llvm-project/LICENSE.TXT`) | the programs in `bin/`, `lib/clang/`, `libc++*.lib`, `include/nt31/c++`, `clang_rt.builtins-*.lib` |
| The Alpha backend of LLVM | `llvm-project/llvm/lib/Target/Alpha/` (from LLVM 2.9, changed for Windows NT) | University of Illinois/NCSA Open Source License (`llvm-project/llvm/lib/Target/Alpha/LICENSE.TXT`); the new files of the backend: Apache License 2.0 with LLVM exceptions | the programs in `bin/` |
| OpenLibm 0.8.8 | `third_party/openlibm/` (submodule, unchanged) | MIT, BSD 2-clause, ISC and the Sun Microsystems permission notice (`third_party/openlibm/LICENSE.md`) | a part of `nt31_crt*.lib` and `nt31_runtime*.lib`: the C99 math functions that the C runtime of 1993 does not have |
| Ryu | `third_party/ryu/` (submodule, unchanged; the file `ryu/d2fixed.c` with its tables) | Apache License 2.0 or Boost Software License 1.0 (`third_party/ryu/LICENSE-Apache2`, `LICENSE-Boost`) | a part of `nt31_crt*.lib` and `nt31_runtime*.lib`: the decimal digits of floating-point numbers in the `printf` functions |
| LLVM test-suite | `third_party/llvm-test-suite/` (submodule, unchanged; the directory `SingleSource`) | Apache License 2.0 with LLVM exceptions; the programs of the suite have their own licences (`third_party/llvm-test-suite/LICENSE.TXT`) | the conformance tests of `tests/conformance` only; no part of the SDK |
| µnit | `third_party/munit/` (submodule, unchanged) | MIT (`third_party/munit/COPYING`) | the test programs of `tests/` only; no part of the SDK or of a program that the SDK builds |
| CPython 3.13.7 with OpenSSL and zlib (the Python port, minimal) | `ports/apps/python`, `ports/libs/openssl`, `ports/libs/zlib` (submodules, with changes for Windows NT 3.x) | Python Software Foundation License, Apache License 2.0 (OpenSSL), zlib License: `python/LICENSE.txt` and `python/LICENSE-OpenSSL.txt` of the package; the CA certificates of Mozilla in the form of curl.se (`python/cacert.pem`, Mozilla Public License 2.0, downloaded by the build) | `python\` of the Windows host package only: the Python of the SDK import (`nt31-sdk-import.cmd`); no part of a program that the SDK builds |

A package has the licence texts in `share/doc/nt31/licenses/`.
`share/doc/nt31/runtime/THIRD-PARTY-NOTICES.txt` (from
`runtime/THIRD-PARTY-NOTICES.txt`, made by `runtime/notices.py`) has the
notices that a program which links the run-time library must carry: those
of the OpenLibm files in `nt31_crt*.lib` and `nt31_runtime*.lib`. The
installers of the ports put it beside the programs.

## Not in the repository and not in a package

**Microsoft Windows NT 3.1 SDK.** The headers, libraries and samples of the
SDK are the property of Microsoft and are subject to the licence of the SDK.
This repository and the packages of the toolchain do not contain them. A
user supplies the SDK (the directory `MSTOOLS` of the SDK CD-ROM), and the
program `nt31-sdk-import` makes the forms that the toolchain reads on the
machine of the user (`msdk/` in the installation). The files in `msdk/` are
derived from the SDK; do not distribute them with the toolchain.

`sdk-import/mstools.sha256` has the names and SHA-256 values of the SDK
files, to identify the SDK that the toolchain was made for.

`runtime/include/` and `winapi/include/` have headers with the names of
headers of Microsoft SDKs. They are written for this toolchain: they declare
the interfaces of Windows functions and have no text of Microsoft headers.

## Ports

The programs in `ports/` are submodules of their upstream repositories, or
of forks of them with the changes for Windows NT 3.x. Each program has its
own licence, and the changes in a submodule are under the licence of that
project. The files beside a submodule (build definitions, additional
sources) are under the MIT licence of this repository, if a file does not
say another one.

| Port | Licence of the project |
| --- | --- |
| OpenSSL | Apache License 2.0 |
| bzip2 | bzip2 licence (BSD style) |
| XZ Utils | BSD Zero Clause License for liblzma and the program; see its `COPYING` for the other parts |
| Zstandard | BSD 3-Clause License or GNU General Public License 2 |
| libpng | PNG Reference Library License version 2 |
| libjpeg-turbo | IJG licence, modified BSD licence, zlib licence |
| Tcl and Tk | Tcl/Tk licence (BSD style, `license.terms`) |
| SQLite | public domain |
| curl | curl licence (MIT style); the installation has the CA certificates of Mozilla in the form of curl.se (`curl-ca-bundle.crt`, Mozilla Public License 2.0, downloaded by the build) |
| CPython | Python Software Foundation License; the installation has the CA certificates of Mozilla in the form of curl.se (`cacert.pem`, Mozilla Public License 2.0, downloaded by the build); the launchers `Lib\nt31\t32.exe` and `w32.exe` of the installation are built from simple_launcher (submodule `ports/apps/python/launcher`, BSD 2-Clause License, the notice at the head of `launcher.c`) |
| OpenSSH (Win32 port) | BSD style licences |
| UXP and Pale Moon | Mozilla Public License 2.0; the name and the logo of Pale Moon are not for builds that are not official (the build has the name "Old Moon") |
| NSIS | zlib/libpng licence, with parts under other licences (see its `COPYING`) |
| LibVNCServer | GNU General Public License 2 |
| SDL 3 | zlib licence (`LICENSE.txt`); the waveOut audio driver of the port is marked as an altered source version |
| iniparser | MIT licence |
| isle-portable | GNU Lesser General Public License 3.0; it contains miniaudio (public domain or MIT No Attribution) and libsmacker (GNU Lesser General Public License 2.1). The game data of LEGO Island is not part of the port |
| zlib | zlib licence |
| libffi | MIT licence |
| PCRE2 | BSD 3-Clause License with the PCRE2 exception for binary distributions (`LICENCE.md`) |
| FreeType | FreeType License or GNU General Public License 2 (`LICENSE.TXT`) |
| 7-Zip | GNU Lesser General Public License 2.1 or later, some files under BSD licences (`DOC/License.txt`); the port has no RAR code, which has the unRAR licence restriction |
| Vim | Vim licence (`LICENSE`) |
| WinFile | MIT licence |
| PuTTY | MIT licence (`LICENCE`) |
| nginx | BSD 2-Clause License |
| MuPDF | GNU Affero General Public License 3; the libraries in its `thirdparty/` have their own licences |
| Simutrans | Artistic License (`LICENSE.txt`); the pakset is not part of the port |
| OpenTTD | GNU General Public License 2, with the exceptions for third-party modules in its `README.md`; the base graphics are not part of the port |
| ClassiCube | BSD 3-Clause License (`license.txt`); its copy of BearSSL: MIT licence. The game data is not part of the port |
