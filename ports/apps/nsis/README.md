# NSIS for Windows NT 3.51

NSIS (<https://nsis.sourceforge.io>) so that its installers run on
Windows NT 3.51 for i386, MIPS and PowerPC. Submodule `src`: NSIS 3.11 with the
changes below. The build host needs SCons, a host C++ compiler and the zlib
development files.

Build (see [../../README.md](../../README.md)):

```
cmake --build <ports build directory> --target nsis
```

The result is the NSIS directory `<build>/dist/nsis`:

```
NSISDIR=<build>/dist/nsis <build>/dist/nsis/makensis script.nsi
```

The other application ports make their installers with it
(`nt31_port_installer` in `ports/cmake/NT31Port.cmake`).

- The compiler `makensis` is a program for the build host (Linux). The
  submodule adds the targets `mips-unicode` and `ppc-unicode`; a script
  selects one with `Target` (the default is `x86-unicode`).
- The installer stub (zlib, Unicode) and the plug-ins `nsDialogs`,
  `nsExec` and `System` are built with this toolchain for each target of
  the SDK, with the headers and run-time lookups of `winapi/`. The stub
  has no import that Windows NT 3.1 does not have.
- `makensis` changes the size of the stub section `.ndata`, which must
  be the last one before the resources. clang does not put a variable
  without an initial value into a section of `#pragma bss_seg`: the
  submodule names the section for the variable. The link has no separate
  sections for thread-local storage and no relocations.
- **MIPS and PowerPC.** The installer data has values at addresses that
  are not aligned. The stub sets the error mode `SEM_NOALIGNMENTFAULTEXCEPT`,
  with which Windows NT does these accesses for the program. The
  `System` plug-in calls functions with C code there (the calling
  convention passes every integer argument as one word; a 64-bit value
  as two words at an even position); callbacks are not available, as
  for the 64-bit targets of NSIS. A function that gives a structure
  gets a pointer as its first argument on MIPS and PowerPC: a script
  must write such a call in that form (see `tests/plugins.nsi`).
- **Program Manager.** Windows NT 3.x has no Start menu and no shortcut
  files (`CreateShortCut` has no effect there). `progman/` is a plug-in
  of this port: `ProgMan::Execute` sends commands to the Program
  Manager over DDE, and `ProgMan.nsh` has macros for groups and items.
  The shells of later systems take the same commands and make Start
  menu folders.
  After a command, the installer window comes to the front again (the
  Program Manager shows the group).
- **Folder dialog.** Windows NT 3.x has no `SHBrowseForFolder`: the
  button "Browse..." of the directory page shows the folder dialog of
  `winapi/`.
- **Licence page.** Windows NT 3.x has the rich edit control 1.0, which
  takes plain text in the ANSI code page only. The stub of the submodule
  converts the licence text of a Unicode installer for it.
- **Modern UI.** The pages of `MUI2.nsh` work. `LoadImage` of Windows
  NT 3.x cannot load a bitmap file: the stub reads the file itself for the
  picture of the welcome and the finish page (`LoadAndSetImage`,
  `Source/exehead/exec.c`).
- Not built: the bzip2 and LZMA stubs (`CMakeLists.txt` has the settings
  for them: `NSIS_COMPRESSORS`), the ANSI stubs, the other plug-ins, and the
  tools for Windows (`makensisw`, `zip2exe`).

Tests: `tests/plugins.nsi` (stub functions, `System` with many
arguments, strings, 64-bit values, the error code, structures;
`nsExec`) gives the content of `tests/plugins-expected.txt` on Windows
NT 3.51 for MIPS and for PowerPC and, for i386, under Wine. `tests/progman.nsi` makes
and removes a group on the desktop of Windows NT 3.51. Installers
with the pages of the classic user interface
(`results/installer-nt351-mips.png`) and of the Modern UI (`MUI2.nsh`:
welcome, licence, components, directory, installation and finish page;
`results/mui2-nt351-mips.png`) were shown there. The i386 programs ran
under Wine only.
