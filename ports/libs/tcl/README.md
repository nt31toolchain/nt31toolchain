# Tcl for Windows NT 3.x

Tcl 8.6.18 from the unchanged source (submodule `src`), with threads.
`CMakeLists.txt` in this directory has the files and definitions of
`win/Makefile.in`: the build of Tcl for Windows is for GCC of MinGW or the
Microsoft tools.

Result in `<build>/prefix/tcl`: `bin/tcl86.dll`, `bin/tclsh86.exe`,
`lib/tcl86.lib` (import library), `lib/tclstub86.lib`, the script library
`lib/tcl8.6` with the extensions `registry` and `dde`, and the headers
(the internal ones in `include/tcl-private`, for Tk). The Tk port installs
into the same directory.

What the port needed went into the libraries of the toolchain, not into
Tcl: the file status structures with the layout of later C runtimes,
`_snprintf` with the modifiers for 64-bit integers, the time and IPv6
address names (`runtime/`); `GetComputerNameEx`, the profile directory
functions and other declarations (`winapi/`).

Tested: a script with big numbers, `clock`, `regexp`, encodings, files,
`exec`, the event loop, TclOO, `zlib`, `registry` and `dde` on Windows
NT 3.51 for MIPS and under Wine; the test suite of Tcl under Wine and on
Windows NT 3.51 for MIPS.

Limits:

- Functions that Windows NT 3.x does not have give the error of the
  system: no symbolic links, no IPv6.
- `tcl_platform(user)` and the home directory come from the environment
  (`USERNAME`, `HOMEDRIVE`, `HOMEPATH`); the system has no profile
  directories.
