# NSIS for Windows NT 3.x

NSIS (<https://nsis.sourceforge.io>) so that its installers run on
Windows NT 3.1 and later for i386, MIPS and Alpha, and on Windows NT
3.51 for PowerPC. Submodule `src`: NSIS 3.11 with the changes below. The
build host needs SCons, a host C++ compiler and the zlib development
files.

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
  submodule adds the targets `mips-unicode`, `mips-ansi`, `ppc-unicode`,
  `ppc-ansi`, `alpha-unicode` and `alpha-ansi`; a script selects one with
  `Target` (the default is `x86-unicode`, or the first target that has a
  stub), and `Unicode false` selects the ANSI target of the same
  processor. The dialogs of the user interfaces (`Contrib/UIs`) carry
  only resources; the first target of the SDK makes them.
- The installer stubs (zlib, bzip2 and LZMA, each for Unicode and ANSI;
  no solid compression) and the plug-ins `nsDialogs`,
  `nsExec` and `System` are built with this toolchain for each target of
  the SDK, with the headers and run-time lookups of `winapi/`. The stub
  has no import that Windows NT 3.1 does not have.
- `makensis` changes the size of the stub section `.ndata`, which must
  be the last one before the resources. clang does not put a variable
  without an initial value into a section of `#pragma bss_seg`: the
  submodule names the section for the variable. The link has no separate
  sections for thread-local storage and no relocations.
- **MIPS, PowerPC and Alpha.** The installer data has values at
  addresses that are not aligned. The stub sets the error mode
  `SEM_NOALIGNMENTFAULTEXCEPT`, with which Windows NT does these accesses
  for the program. The `System` plug-in calls functions with C code there
  (the calling convention passes every integer argument as one word; a
  64-bit value as two words at an even position; on Alpha each argument
  takes one 64-bit slot); callbacks are not available, as for the 64-bit
  targets of NSIS. A function that gives a structure gets a pointer as
  its first argument on MIPS and PowerPC: a script must write such a
  call in that form (see `tests/plugins.nsi`).
- **Program Manager.** Windows NT 3.x has no Start menu and no shortcut
  files (`CreateShortCut` has no effect there). `progman/` is a plug-in
  of this port: `ProgMan::Execute` sends commands to the Program
  Manager over DDE, and `ProgMan.nsh` has macros for groups and items.
  The shells of later systems take the same commands and make Start
  menu folders.
  After a command, the installer window comes to the front again (the
  Program Manager shows the group).
- **Links.** `link/` is a plug-in of this port: `Link::Make` gives a file
  a second name in its directory, and `Link.nsh` has the macro. It makes
  a symbolic link where the system and the rights allow it (Windows Vista
  and later), else a hard link (NTFS, also on Windows NT 3.x), else a
  copy.
- **Folder dialog.** Windows NT 3.x has no `SHBrowseForFolder`: the
  button "Browse..." of the directory page shows the folder dialog of
  `winapi/`.
- **Licence page.** Windows NT 3.51 has the rich edit control 1.0, which
  takes plain text in the ANSI code page only. The stub of the submodule
  converts the licence text of a Unicode installer for it. Windows NT 3.1
  has no rich edit control: an edit control shows the licence as plain
  text (an RTF licence shows its RTF source).
- **Modern UI.** The pages of `MUI2.nsh` work. Their pictures come from
  `LoadImage` of `winapi/`, which reads bitmap files on Windows NT 3.x;
  the `System` plug-in finds the functions of `winapi/` by name.
  On Windows NT 3.1 the pages work, but without the picture of the
  welcome page. `comctl32.dll` of Windows NT 3.1 has no tree view, list
  view and progress bar: the stub has replacements
  (`Source/exehead/nt31ctl.c`). The components are a flat list with
  check marks in the text (`[X]`, `[ ]`, `[-]` for a part of a group,
  `<X>` for a component that cannot be changed); the colours of
  `InstallColors` do not apply to the list of details.
- **FAT file system.** Windows NT 3.1 takes only 8.3 names on a FAT
  drive. The files in `$PLUGINSDIR` (in the temporary directory) have
  such names: `makensis` gives each plug-in DLL one (`nsDialogs.dll`
  becomes `nsDial~1.dll`), and the Modern UI bitmaps are `mheader.bmp`
  and `mwizard.bmp`. An installer for Windows NT 3.1 must not install
  files with long names to a FAT drive.
- **OLE.** Windows NT 3.1 has no OLE 2 (`ole32.dll`): plug-ins work
  there, `RegDLL` fails.
- Not built: the stubs for solid compression (`SetCompressor /SOLID`),
  the other plug-ins, and the tools for Windows (`makensisw`, `zip2exe`).
  `NSIS_COMPRESSORS` and `NSIS_CHARSETS` of `CMakeLists.txt` select the
  stubs.

State:

- `tests/plugins.nsi` (stub functions, `System` with many arguments,
  strings, 64-bit values, the error code, structures; `nsExec`) gives the
  content of `tests/plugins-expected.txt` on Windows NT 3.51 for MIPS
  and for PowerPC and, for i386, under Wine.
- `tests/progman.nsi` makes and removes a group on the desktop of
  Windows NT 3.51.
- Windows NT 3.51 for MIPS shows installers with the pages of the
  classic user interface (`results/installer-nt351-mips.png`) and of the
  Modern UI (`MUI2.nsh`: welcome, licence, components, directory,
  installation and finish page; `results/mui2-nt351-mips.png`).
- The installers of the ports run on Windows NT 3.1 for i386 and on
  Windows NT 3.51 for PowerPC.
- On Windows NT 3.1 for Alpha, a silent installer (`/S`) works; the
  Modern UI and the plug-ins are not tested there.
