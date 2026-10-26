# Tk for Windows NT 3.x

Tk 8.6.18 (submodule `src`) with the look of Windows NT 3.x; see
[../../CHANGES.md](../../CHANGES.md) for the changes. `CMakeLists.txt` in
this directory has the files and definitions of `win/Makefile.in`. Tk uses
internal headers of Tcl and is installed into the directory of the Tcl
port (`<build>/prefix/tcl`): `bin/tk86.dll`, `bin/wish86.exe`,
`lib/tk86.lib`, `lib/tkstub86.lib` and the script library `lib/tk8.6`.
`package require Tk` in `tclsh86.exe` loads it.

On a Windows system before version 4, Tk follows the look of that system:

- Classic widgets: `library/winnt3.tcl` sets defaults in the option
  database (window colour as background, fields and lists with a frame of
  one line, buttons with a black frame). Check boxes and radio buttons
  are the bitmaps of the system. Menus and scroll bars are controls of
  the system.
- Themed widgets: the theme `winnt3` (`library/ttk/winnt3Theme.tcl`) is
  the default theme.

An application can set other options or select another theme. On later
systems Tk is as the original.

The declarations of Windows 95 and later that Tk uses are in `winapi/`
(dialog notifications, character set information, the C forms of some COM
interfaces); a function that Windows NT 3.x does not have fails there, and
Tk takes its other way: the file dialogs are those of the system, windows
have no transparency.

State: windows with a menu, the classic widgets, a canvas, a photo
image and themed (`ttk`) widgets work on Windows NT 3.51 for MIPS
(`results/widgets-nt351-mips.png`) and, with the look of later systems,
under Wine without a display.

Limits:

- The other themes are `winnative`, `clam`, `alt`, `default` and
  `classic`; the system has no visual styles.
- `send` is not available (it is off in the Windows build of Tk).
