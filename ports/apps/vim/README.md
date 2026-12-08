# Vim and gVim for Windows NT 3.x

Vim 9.2.1178 (<https://www.vim.org>, submodule `src` from
<https://github.com/vim/vim>): the console program `vim.exe`, the program
with a window `gvim.exe`, `xxd.exe` and the runtime files, with all
features of the "huge" build that the system can support. The interfaces
to Python 3 and Tcl (`:py3`, `:tcl`) load `python313.dll` and `tcl86.dll`
of the ports Python and Tcl at run time, if they are in `PATH`; without
them Vim works too.

Build (see [../../README.md](../../README.md)):

```
cmake --build <ports build directory> --target vim
```

The result is `<build>/dist/vim/vim92` (the layout of an installation of
Vim: programs and runtime files in one directory) and an installer in
`<build>/dist/installers`. The installer makes the group "Vim" in the
Program Manager with the items "gVim" and "Vim".

State:

- Windows NT 3.51 for MIPS: `vim.exe` in script mode (`-es`) with text
  changes, expressions, 64-bit numbers, `strftime`, `sort` and the
  environment; `xxd.exe`; `gvim.exe` on the desktop with menu bar,
  toolbar, scroll bar, colours and the dialogs of the system
  (`results/gvim-nt351-mips.png`).
- Windows NT 3.51 for PowerPC: `vim.exe` and `gvim.exe` run.
- Windows NT 3.1 for i386: `vim.exe --version`, and `gvim.exe` on the
  desktop with menu bar and scroll bar, but without tab line and tool
  tips: `comctl32.dll` of Windows NT 3.1 has neither.
- Windows NT 3.1 for Alpha: `vim.exe` with `:py3`.
- Wine (i386): `vim.exe` in script mode.
- Not tested: work in the console window with the keyboard, the mouse,
  printing, the file dialogs.

How it is done:

- The build uses the makefile of Vim for MinGW (`src/Make_cyg_ming.mak`).
- One source change (see [../../CHANGES.md](../../CHANGES.md)): the
  toolbar control of Windows NT 3.51 does not know the message with which
  gVim asks for the padding of the buttons; gVim starts from the
  standard padding.
- The functions and declarations of later systems come from the run-time
  library and the Windows API layer of the SDK. The port adds to them:
  the 64-bit time type and `_wenviron`, `sprintf` with 64-bit length
  modifiers, `wcsftime` with a wide format, timer queue timers, working
  fallbacks for the menu item functions (Windows NT 3.51 exports them, but
  they fail there), console and toolbar declarations.

Not in this build, because the system does not have what they need:
channels and jobs (`+channel`), the terminal window (`+terminal`),
NetBeans, sound, DirectWrite, the input method interface, `iconv` and
translated messages (`gettext`).
