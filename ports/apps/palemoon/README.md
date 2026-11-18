# Pale Moon ("Old Moon") and UXP for Windows NT 3.51

A port in steps of UXP
(<https://repo.palemoon.org/MoonchildProductions/UXP>), the platform of
the Pale Moon browser, to Windows NT 3.51. UXP is a fork of the Firefox
52 sources without Rust. The submodule `src` is the Pale Moon
application (tag `35.0.2_Release`); its submodule `src/platform` is UXP
at the commit that this tag names. Both have the changes for Windows
NT 3.x as one commit each ([../../CHANGES.md](../../CHANGES.md)).

State: the four steps give a browser that starts; see step 4 for the limits.

1. The JavaScript engine (SpiderMonkey) with its shell, ICU 78 and
   NSPR build for i386 and MIPS with the build system of UXP and run on
   Windows NT 3.51 for MIPS.
2. The whole platform (project `xulrunner`: `xul.dll`, `mozjs.dll`,
   NSS, the media libraries, `xpcshell.exe`, `xulrunner.exe`) builds
   for i386 and MIPS. `xpcshell.exe` passes the 20 checks of
   `xpcshell_check.js` on Windows NT 3.51 for MIPS and, for i386, under
   Wine: files, preferences, SQLite storage, NSS hash, character sets,
   XML, `Intl`, timers, HTTP over the loopback interface, and `ctypes`
   calls with a callback and the error code of the system.
3. Graphics and layout work without a window: `render_check.js` lets
   `xpcshell.exe` lay out a page and draw it into a PNG file. On Windows
   NT 3.51 for MIPS the result has the text (Arial and Times New Roman
   with bold, italic and underline), colours, a gradient and a rounded
   border (`results/render_check-nt351-mips.png`); under Wine for i386
   too. Text has no smoothing: the GDI of the system draws one-bit
   glyphs.
4. Windows and the browser front end: the browser application of
   Pale Moon 35.0.2 builds on this platform for i386 and MIPS and runs
   on Windows NT 3.51 for MIPS: menu bar, toolbars, tabs, a page loaded over HTTP,
   a modal dialog (`results/browser-nt351-mips.png`). Its name is "Old
   Moon" (`branding/`): the name Pale Moon is not permitted for builds
   that are not official. Before that, `xulrunner.exe` showed a small
   XUL application (`results/window-nt351-mips.png`). On Windows NT 3.x
   the browser has the look of the programs of that time
   (`results/style-nt351-mips.png`: a page with form controls and the
   preferences window): menu bar and dialogs in the window colour;
   buttons with a black frame; check boxes, radio buttons, scroll arrows
   and the button of a drop-down list from the bitmaps of the system;
   fields, lists and groups with a frame of one line.
   The installer for MIPS installs and removes the browser on that
   system (silent mode).
   The i386 build runs under Wine without a display (it makes its
   profile and stays in operation; no picture was examined).
   On Windows NT 3.1 for Alpha (QEMU, 128 MB of RAM, 2026-11-19) the
   installer installs the browser; it runs scripts and shows a page with
   form controls and a modal dialog in the look of Windows NT 3.x
   (`results/browser-nt31-alpha.png`).
   Not done: tests of input, menus, the file dialog, printing and
   downloads. The widget code has these
   parts off or empty: visual styles, window manager composition, text
   services, taskbar and jump list functions, ink input, audio
   sessions. The file dialog is the common dialog of the system
   (`nsFilePickerNT3.cpp`). The browser needs much memory: the test
   system has 191 MB of RAM and needed a larger page file; the start
   takes some minutes on the emulated R4000.
   Large pages are slow: there is no JIT compiler, so all scripts run in
   the interpreter. The main script of youtube.com runs longer than the
   limit for scripts (20 seconds); the browser then asks whether the
   script may continue. If it stops the script, only the page frame is
   drawn. On Windows NT 3.51 for MIPS (192 MB of RAM, 2026-11-11) the
   start page of youtube.com is complete after about 50 minutes and 38
   answers "Continue"; the commit charge has a peak of 432 MB. The check
   box "Don't ask me again" removes the limit. Memory is not the
   limit: on Windows NT 3.1 (i386, 64 MB of RAM) the commit charge stays
   near 220 MB of 578 MB. On the PowerPC test system (192 MB of RAM,
   commit limit 390 MB) the system stops about 3 minutes into the load
   of youtube.com (2 of 2 runs, commit charge 275 MB at the last sample):
   the kernel repeats a page fault on its processor control region
   (`DAR` 0xffffd4a8). A program cannot change that mapping, so the cause
   is probably in the system or in the emulator under memory pressure
   (not confirmed; a larger page file was not tested). At the first
   start the question for the default browser waits until it is
   answered.

Build (see [../../README.md](../../README.md)):

```
git -C ports/apps/palemoon/src submodule update --init --depth 1 platform
cmake --build <ports build directory> --target palemoon
```

The results:

- `<build>/dist/palemoon`: the files as they are installed. Copy the
  directory to the target system and start
  `palemoon.exe -profile <directory>`.
- `<build>/dist/installers/oldmoon-<version>-nt3-<target>-setup.exe`
  (`installer/oldmoon.nsi`): it copies the files, makes a group of the
  Program Manager and a removal program. On Windows NT 3.x the default
  directory is `\OLDMOON` on the system drive.
- `<build>/palemoon-prefix/src/palemoon-build/dist/bin`: all programs of
  the build, also `js.exe` (the shell of the JavaScript engine) and
  `xpcshell.exe`. `xpcshell.exe xpcshell_check.js` and
  `xpcshell.exe render_check.js` run the checks of steps 2 and 3 there.

The build host needs Python 3, GNU make, a host C and C++ compiler, m4,
autoconf 2.13 (the build system of UXP uses this version;
`-DNT31_AUTOCONF213=<program>`), yasm, zip and rsync.
`-DCMAKE_C_COMPILER_LAUNCHER=ccache` uses ccache.

How the port works:

- **Build system.** UXP knows two Windows compilers: the Microsoft
  one with its option syntax, and MinGW with the GNU C++ ABI. This
  toolchain is a third kind: clang with the Microsoft ABI, options in
  the GNU style, and the SDK paths in its configuration files. The
  port adds it as `MOZ_NT3_SDK` (detected by a macro of the prefix
  header): no search for Visual Studio and a Windows 10 SDK, link
  commands through the compiler driver, `llvm-windres` for resources,
  no delay-load. The target name for `configure` is the one of the
  build system (`i686-mingw32`, `mipsel-mingw32`); the compilers
  get the triple of this toolchain.
- **Functions of later systems.** These parts are in `winapi/`
  (see [winapi/README.md](../../../winapi/README.md)), which other ports
  use too. `include/windows.h` adds
  `nt31_winapi_win.h` to the SDK header: constants, structures and
  replacements (`nt31_winapi.c`). A function that Windows NT 3.51 has but
  the Windows NT 3.1 SDK does not import (`IsDebuggerPresent`,
  `FreeEnvironmentStrings`, `GetSystemTimeAdjustment`, ...) is looked
  up at run time, with a fallback: the programs have no import that
  Windows NT 3.1 does not have. Such a function is one line in a
  table `api/*.txt`; `gen_shims.py` makes the code. Windows NT
  3.51 has most of the window functions of Windows 95 (`LoadImage`,
  `DrawEdge`, `SetScrollInfo`, `RegisterClassEx`, ...), which the SDK
  headers do not declare: `nt31_winapi_user.h` and the table for
  `user32`/`gdi32` supply them. Functions of still later systems
  (themes, window manager, Uniscribe, input methods, device setup) are
  in tables too; they give their fallback on Windows NT 3.51.
- **MIPS.** The platform has processor code in three places, and the
  patch adds each for MIPS with the Microsoft ABI: the calls between
  XPCOM and JavaScript (`xptcinvoke_mips_nt.cpp`, in C++ only: after the
  object pointer the o32 rules pass all arguments as integer words;
  `xptcstubs_mips_nt.cpp` with one shared assembly entry), and the stack
  and byte order sections of step 1. `ctypes` uses the libffi port of
  `ports/libs/libffi`, also zlib and bzip2 come from `ports/libs/`.
  The media libraries use their portable C code.
- **Fonts.** The font code of the platform works with glyph indices.
  Windows NT 3.51 has only the GDI functions that take characters, and
  `GetFontData`. `nt31_winapi_font.c` supplies the glyph index forms
  (`GetGlyphIndices`, `GetGlyphOutline` and `ExtTextOut` with a glyph
  index, `GetCharWidthI`): it reads the character map of the font and
  changes a glyph index back to a character for the system function. A
  glyph that no character maps to (some ligatures) is not drawn. The
  font list uses `EnumFontFamilies`; the default font is Arial.
- **Profile.** Windows NT 3.51 has no shell folder for application
  data and no profile directory of a user (`%SystemRoot%\Profiles` and
  `USERPROFILE` came with Windows NT 4.0; the profile of Windows NT 3.x
  is a registry file). The profiles of the browser are in the home
  directory of the user (`HOMEDRIVE` and `HOMEPATH`, which the logon
  process sets from the home directory of the account), or in the
  Windows directory if there is none. An account without a home
  directory gets `\users\default`: such accounts share one directory.
  The profile needs long file names: on a drive without them (FAT of
  Windows NT 3.1) the browser shows a message and ends
  (`toolkit/xre/nsXREDirProvider.cpp`). NTFS and HPFS have long names.
- **Fonts of the user interface.** The user interface of Windows NT
  3.x has the System font (menus, titles, message boxes). The table of
  fonts of later systems (`SPI_GETNONCLIENTMETRICS`) gives values there
  that the system does not use ("MS Shell Dlg", height 8), thus the
  port takes the stock fonts: the System font, and the variable-pitch
  font (MS Sans Serif) for lists, fields and the status bar. These are
  bitmap fonts, and the text code of the platform draws outline fonts
  only (its shaper reads the tables of a TrueType font): Arial with
  the same character height and weight is in their place. The picture
  is near to the one of the system, not the same.
- **Scroll bars.** The theme code draws the scroll bars of Windows 95
  (`DrawFrameControl`). On Windows NT 3.x the port draws them as the
  system does: the arrow bitmaps of the system, a framed thumb, a track
  of one colour.
- **Alignment on MIPS.** Code of the platform reads values at addresses
  that are not aligned (the decoder of the script cache, for example),
  and a MIPS processor gives a fault. `mozglue.dll` sets the error mode
  `SEM_NOALIGNMENTFAULTEXCEPT` at the start of each program: Windows NT
  then does such an access. The place that was found is corrected.
- **Thread-local storage.** Windows before Vista gives thread-local
  storage only to the DLLs that are loaded with the program, and
  `xul.dll` needs it. The programs `xulrunner.exe` and `palemoon.exe`
  thus import `xul.dll` (the one change of the application sources).
- **Branding.** The directory `palemoon/branding/oldmoon` of the
  submodule is the unofficial branding of Pale Moon with another name
  and other image files. `branding/make_icons.py` made these from `branding/oldmoon-icon-source.png`: the program icon
  has 16, 32 and 48 pixels with 16 and with 256 colours.
- **Error code and `errno`.** The C runtime of Windows NT 3.51 clears
  the error code of the system (`GetLastError`) when a program reads
  `errno`. `ctypes` reads the error code first.
- **Exports that do not work.** Windows NT 3.51 exports some functions
  of later systems that fail there (`EnumDisplayDevices` jumps to a
  null address, `EnumFontFamiliesEx` gives no fonts). A table entry
  with `@4` after the DLL name uses the function of the system only
  from version 4.
- **Parts that the system cannot support** are out of the build, by
  conditions on `MOZ_NT3_SDK` in the build definitions: Direct3D,
  Direct2D, DirectWrite, ANGLE, Media Foundation. Graphics use the GDI
  surfaces and GDI fonts (`gfxWindowsPlatformNT3.cpp`); media use the
  portable C code of ffvpx.
- **No SSE.** Windows NT 3.x does not keep the SSE registers of a
  thread. The libraries with a processor check at run time must not
  select SSE code: `nt31_SystemKeepsSSE` tests if the system permits an
  SSE instruction (mozglue, libvpx); Skia, NSS and ffvpx use their
  portable C code, and so does libjpeg-turbo. This is not done yet
  for pixman and libyuv; Wine does not show the defect.
- **Source changes** are under `#ifdef __NT31_SDK__`:
  ICU without the date and number formats of Windows (the locale names
  come from the Windows API layer), no stack
  walker, MIPS sections in NSPR and in the engine (stack base, byte
  order, address range for code memory), atomic operations of the
  compiler in place of the ones of the JIT.
- **No JIT compiler** (`--disable-ion`). The x86 JIT needs SSE2, which
  Windows NT 3.x does not enable; the MIPS JIT needs MIPS32
  instructions that the R4000 does not have. The interpreter runs all
  code. WebAssembly is not available without the JIT.
- **C runtime.** All modules use `crtdll.dll` (`-fms-runtime-lib=dll`).

Tests: the test suite of the engine (`js/src/tests`, 3524 tests
without the slow and skipped ones) was compared with a Linux shell of
the same sources, both without JIT.

- i386 under Wine, all tests: 3519 have the same result. Of the 5
  others, 4 are not defects of the port (the reference fails or does
  not end, or only a path in a message is different).
- MIPS on Windows NT 3.51, each sixth test (588): 586 have the same
  result. One of the 2 others needs more memory than the test system
  has.
- The one real difference on i386 and MIPS is a limit:
  `Date.prototype.toLocaleFormat`, an old extension of Mozilla, uses
  `strftime` of the C runtime, and the runtime of 1993 has no C99
  conversions such as `%C` and `%V`.

Limits:

- PowerPC. On Windows NT 3.51 for PowerPC (QEMU) `xpcshell.exe` with
  `ctypes` ran, and the browser starts and loads a local page and
  https://example.org/ (2026-11-11). `xpcshell_check.js` and
  `render_check.js` did not run there yet.
- The i386 programs ran on Windows NT 3.1 and under Wine.
- Windows NT 3.x has no random number generator. `nt31_winapi_random.c`
  supplies `RtlGenRandom`, from which NSS, `Math.random` and the hash
  seeds get their values. Its seed comes from 1024 readings of the
  performance counter with short waits (on the test system the counter
  has 50 MHz and the readings gave 81 different intervals), the
  counters of the system, and a registry value that each start
  replaces (`HKEY_CURRENT_USER\Software\NT31 Toolchain\RandomSeed`); the
  output is SHA-256 of a key and a counter. The system has no hardware
  source and the entropy is an estimate, not a measured value, as for
  the OpenSSL example (`rand_nt31.c`): do not use keys that were made
  on Windows NT 3.x where the quality of the random numbers is
  critical. On Windows NT 4.0 and later the generator of the system is
  used. `tests/random_check.c` checks the hash function and the
  output. With it, HTTPS works on Windows NT 3.51 for MIPS: `xpcshell`
  loaded two pages with TLS 1.3 and AES-GCM, certificates examined.
- The time zone for `Intl` comes from the name of the current zone
  (Windows NT 3.51 gives the key name of the registry key
  `Time Zones`, for example "W. Europe Standard Time"), which ICU maps
  to a zone of its database. If the system gives another name, the
  zone is UTC.
- Memory that the garbage collector no longer needs stays committed
  (`MEM_RESET` is not available).

Open:

- PowerPC: `getTOCEntry` of LLVM uses the large form for each TOC
  access on Windows NT; the small form is a decision of the user.
