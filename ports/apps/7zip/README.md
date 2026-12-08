# 7-Zip for Windows NT 3.x

7-Zip 26.04 (<https://www.7-zip.org>, submodule `src` from
<https://github.com/ip7z/7zip>, with two changes; see
[../../CHANGES.md](../../CHANGES.md)): the console program and the File
Manager, with all archive formats of 7-Zip but RAR.

Build (see [../../README.md](../../README.md)):

```
cmake --build <ports build directory> --target 7zip
```

Results in `<build>/dist/7zip`, and an installer in
`<build>/dist/installers`:

| File | Subject |
| --- | --- |
| `7zz.exe` | The program (`7zz a archive.7z files`, `7zz x archive.zip`, `7zz b`; `7zz` alone shows the commands). `7zz` is the name of 7-Zip for the program with all formats in one file. |
| `7zFM.exe` | The 7-Zip File Manager: browse, pack, unpack and test archives in a window. The installer makes an item for it in the Program Manager. |
| `7zCon.sfx` | The module for self-extracting archives for the console: `7zz a -sfx7zCon.sfx archive.exe files`. |
| `License.txt`, `copying.txt`, `readme.txt` | The licence (GNU LGPL, parts under BSD licences) and notes of 7-Zip. |

State of `7zz.exe`: on Windows NT 3.51 for MIPS and under Wine (i386),
it makes, tests and extracts archives of the formats 7z and zip, extracts
tar archives and 7z archives with AES encryption from another system,
calculates SHA-256 of a file and runs the benchmark (`7zz b`). It also
runs on Windows NT 3.51 for PowerPC and on Windows NT 3.1 for Alpha.

State of the File Manager on Windows NT 3.51 for MIPS: the folder list,
the address bar, the toolbar with its pictures and texts, the menus, the
Options dialog and the Create Folder dialog show correctly; an archive
(an NSIS installer) opens in the list, and Copy To extracts it. Not
tested: Add (the dialog that makes an archive).

How it is done:

- The build uses the makefiles of 7-Zip for GNU make (`makefile.gcc`)
  with the Windows file lists.
  7-Zip has only an nmake file for the File Manager: `fm.mak` of this
  directory has its file lists for the rules of `7zip_gcc.mak`.
- No RAR code: `DISABLE_RAR=1`. The licence of that code has a
  restriction of its own.
- The functions and declarations of later systems come from the Windows
  API layer of the SDK ([winapi/README.md](../../../winapi/README.md)):
  the string and VARIANT functions of Automation (Windows NT 3.51 has
  `oleaut32.dll`; on a system without it the layer has own code), the
  policy functions for the "lock pages" privilege, file functions.

Limits on Windows NT 3.x:

- One processor and 2 GB of address space: use small dictionaries
  (`-md`) for a system with little memory.
- Symbolic links, hard links and alternate data streams of an archive
  are not restored.
- The File Manager uses the controls of `comctl32.dll` of Windows NT
  3.51 (list view, header, toolbar, status bar, property sheets), which
  have the look of Windows 95. The address bar (`ComboBoxEx32`) and the
  pictures of the toolbar come from the Windows API layer, because that
  DLL does not have them; the address bar is a combo box of Windows NT
  3.x without icons. On Windows NT 4.0 and later the File Manager uses
  the controls of the system.
- The list has no file icons: Windows NT 3.x has no image list of the
  shell.
- No help: the help of 7-Zip needs the HTML Help viewer of Internet
  Explorer.
- `7zG.exe` (the dialogs for the Explorer menu) is not built: Windows
  NT 3.x has no Explorer.
- Windows NT 3.1: the File Manager ends at its start without a window
  (exit code 0). `comctl32.dll` of that version has no list view
  (`SysListView32`), tree view, rebar and progress bar classes and no
  image list functions (`ImageList_Create` is not there), and the
  toolbar, status bar and header have other class names. The main
  window of the File Manager needs the list view (a virtual list,
  `LVS_OWNERDATA`) and image lists. The Windows API layer has
  replacements for the toolbar, the status bar and `ComboBoxEx32` only.
  The console program `7zz.exe` works.
