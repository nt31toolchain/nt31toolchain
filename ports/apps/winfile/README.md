# Windows File Manager (WinFile) for Windows NT 3.x

The current source of the File Manager of Windows NT 3.x and 4.0
(<https://github.com/microsoft/winfile>, version 10.4.0.0), built for
Windows NT 3.1 and later. The submodule `src` is the source with small
changes for these systems (see [../../CHANGES.md](../../CHANGES.md)).

Build (see [../../README.md](../../README.md)):

```
cmake --build <ports build directory> --target winfile
```

The result is `<build>/dist/winfile/winfile.exe` and an installer in
`<build>/dist/installers`. The installer makes an item in a group of the
Program Manager.

State: the program starts on Windows NT 3.51 for MIPS and shows the
drive bar, the toolbar, the directory tree and the file list
(`results/winfile-nt351-mips.png`; the texts are in the language of the
system, here German). On Windows NT 3.1 for i386 it works with the
limits below. Not tested: copy and move, drag and drop, the dialogs,
search, the "Goto Directory" list.

How it is done:

- `CMakeLists.txt` has the source list and the definitions of the Visual
  Studio project.
- The functions and declarations of later systems come from the Windows
  API layer of the SDK ([winapi/README.md](../../../winapi/README.md)):
  the common controls of Windows 95 (`comctl32.dll` of Windows NT 3.51 has
  them), the shell and `shlwapi` functions, the drag and drop interfaces
  for C, `strsafe.h`.
- The resource script needs two things that `llvm-rc` of LLVM does not
  have and that the fork of this toolchain adds: creation data of a
  dialog control (`CONTROL ... { data }`) and `#pragma code_page`.

Limits on Windows NT 3.x:

- Functions that the system does not have fail and the program reports
  that: symbolic links, hard links, junctions.
- "Format Drive" uses `SHFormatDrive` of the system.
- The dialogs for Hebrew use a window style for a layout from right to
  left, which the system does not know.
- Windows NT 3.1: WinFile works with toolbar and status bar (the
  controls of `comctl32.dll` of that version, through the Windows API
  layer), without drag and drop and OLE clipboard (no OLE 2), and with
  network names as the provider gives them.
