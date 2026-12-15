# Changes in the port submodules

The changes for Windows NT 3.x are commits on the upstream commit of each
changed submodule, on the default branch of its fork in
<https://github.com/nt31toolchain>. This list groups them.
`git -C ports/<kind>/<name>/src show --stat` shows the files.

## No changes

`apps/curl` (curl 8.14.1) and the libraries `libs/zlib`, `libs/bzip2`,
`libs/xz`, `libs/zstd`, `libs/libpng`, `libs/libjpeg`, `libs/tcl`,
`libs/sqlite`, `libs/libffi`, `libs/libvncserver`, `libs/iniparser`,
`libs/pcre2`, `libs/freetype`, `libs/libuv`, `libs/expat`, `libs/jsoncpp`
and `libs/rhash` build from the unchanged source.

## apps/7zip (7-Zip 26.04)

1. **No help viewer** (`CPP/7zip/UI/FileManager/HelpUtils.cpp`): the help
   commands do nothing, as in the builds for MinGW and Windows CE. The
   help of 7-Zip needs the HTML Help viewer of Internet Explorer.
2. **Address bar without a rebar** (`CPP/7zip/UI/FileManager/Panel.cpp`):
   the toolbar of a panel clips its siblings, so that it does not paint
   over the address bar on it.

## apps/classicube (ClassiCube 1.3.9)

Local changes of this port. ClassiCube does not take contributions that
are made with generative AI: these changes are not for ClassiCube.

1. **Name of a type** (`misc/windows/min-winuser.h`,
   `src/Window_Win.c`): `_SIZE_T` is a macro of the `<stddef.h>` of
   clang; the type is `cc_SIZE_T`.
2. **Fonts of Windows NT 3.x** (`src/Platform_Windows.c`): the search
   for TrueType fonts looks in `C:/WINNT35/system` and in the `system`
   directory of the Windows directory.
3. **No warning for missing libraries** (`misc/windows/min-winsock2.h`,
   `misc/windows/min-wincrypt.h`): without `ws2_32.dll` the program uses
   `wsock32.dll`, and without `crypt32.dll` it continues, without a
   message box at each start.
4. **Rows wider than 640 pixels** (`src/Window_Win.c`): the drawing
   without DIB sections draws a row of the 854 pixels wide window in
   parts. The buffer of a row on the stack has 640 pixels.
5. **Register dump of MIPS** (`src/win32/Plat_Win32.inc`): two errors
   that stopped the compilation.
6. **Icon for Windows NT 3.x** (`misc/CCicon.ico`): 32x32 and 16x16
   images with the 16 standard colours, which the Program Manager of
   Windows NT 3.x shows; the images for later systems stay.

## apps/mupdf (MuPDF 1.28.6)

1. **C++ of HarfBuzz** (`Makelists`): `-std=gnu++14` in place of
   `-std=gnu++11`. clang in the mode of Visual C++ compiles the code of
   HarfBuzz for Visual C++, which needs C++14.
2. **Icon for Windows NT 3.x** (`platform/x11/mupdf.ico`): 32x32 and
   16x16 images with the 16 standard colours, which the Program Manager
   of Windows NT 3.x shows; the images for later systems stay.
3. **Submodule URLs** (`.gitmodules`): the submodules of `thirdparty/`
   have the URLs of the repositories of Artifex on GitHub, not URLs
   relative to the repository of MuPDF, which a fork does not have.
4. **Colours of any alignment** (`source/fitz/draw-paint.c`,
   `source/fitz/paint-glyph.h`): the painters copy the bytes of a colour
   into a word. The colour arrays on the stack are not always aligned,
   and MIPS stops at an unaligned read of a word.

## apps/simutrans (Simutrans 125.0.1)

1. **Sound without XAudio2** (`CMakeLists.txt`,
   `cmake/SimutransCompileOptions.cmake`): the option
   `SIMUTRANS_USE_XAUDIO2` (on by default); off, the GDI backend uses the
   waveOut sound code of Simutrans (`win32_sound.cc`) and does not link
   XAudio2, which needs Windows 8.
2. **Argument of swprintf** (`src/simutrans/sys/simsys.cc`): the text of a
   `U16View` object as `LPCWSTR`; clang does not pass an object with a
   destructor through `...`.
3. **Aligned pixel copy on RISC processors**
   (`src/simutrans/display/simgraph16.cc`): the 32-bit read of two
   pixels from an address that is not aligned is only for x86 Visual C++
   targets; MIPS and PowerPC get an alignment fault.
4. **Icons for Windows NT 3.x** (`src/Windows/stormoog.ico`,
   `src/Windows/simutrans.ico`): 32x32 images with 16 colours, which the
   Program Manager of Windows NT 3.x shows: `simutrans.ico` gets the one
   of its earlier version, `stormoog.ico` (the first icon of the program)
   one with the 16 standard colours. The images for later systems stay.
5. **Header of `std::atoi`** (`src/simutrans/tool/simtool.cc`): the
   source includes `<cstdlib>`; libc++ 23 does not include it through
   other headers.

## apps/nginx (nginx 1.31.8)

1. **Installed libraries for Windows** (`auto/lib/pcre/conf`,
   `auto/lib/openssl/conf`, `auto/lib/zlib/conf`): with gcc or clang,
   configure looks for installed PCRE2, OpenSSL and zlib also for
   Windows (`--crossbuild=win32`), as for other systems.

## apps/cmake (CMake 4.5.1)

1. **Wide file names of the stream buffer** (`Source/kwsys/FStream.hxx.in`):
   `open` takes the name as `c_str()`; the form with a `std::wstring` is an
   extension of the standard library of Visual C++.
2. **No `comdef.h`** (`Source/cmCallVisualStudioMacro.cxx`,
   `Source/Checks/cm_cxx17_check.cpp`): the toolchain has the compiler
   of Visual C++ but not its COM support classes. Without this change the
   check of C++17 fails, and CMake uses its own `optional`, which does not
   compile with libc++.
3. **Cycle counter only on x86, x64 and ARM64**
   (`Source/kwsys/SystemInformation.cxx`): `__rdtsc` does not exist for
   MIPS, PowerPC and Alpha.

## libs/libarchive (libarchive 3.8.11)

1. **Seconds of 64 bits** (`libarchive/archive_match.c`): the times of a
   find structure go into 64-bit variables; `time_t` of the C runtime of
   1993 has 32 bits.

## apps/ninja (Ninja 1.13.2)

1. **`<exception>` for `std::set_terminate`** (`src/ninja.cc`): the
   standard library of Visual C++ includes it through other headers,
   libc++ does not.
2. **No manifest for the toolchain** (`CMakeLists.txt`): with
   `NT31_TARGET` the program has no manifest. The linker of the toolchain
   has no libxml2 and cannot merge it with its own manifest.

## apps/openttd (OpenTTD 15.3)

Local changes of this port. OpenTTD does not take contributions that are
made with generative AI: these changes are not for OpenTTD.

1. **HTTP through curl on Windows** (`CMakeLists.txt`,
   `src/network/core/CMakeLists.txt`): the option
   `OPTION_WIN32_USE_CURL`; on, the content download uses libcurl in
   place of WinHttp, which Windows NT 3.x does not have.
2. **No DirectMusic** (`CMakeLists.txt`, `src/music/CMakeLists.txt`): the
   option `OPTION_WIN32_NO_DIRECTMUSIC`; on, the build has the MIDI
   driver of Windows only.
3. **Sprite font on Windows NT 3.x** (`src/os/windows/font_win32.cpp`):
   under `__NT31_SDK__`, a TrueType font that the system cannot render by
   glyph index (Windows NT 3.x) is not used, without a message; OpenTTD
   takes its sprite font.
4. **Video without DIB sections** (`src/video/win32_v.cpp`,
   `src/video/win32_v.h`): under `__NT31_SDK__`, the GDI driver keeps
   its picture in its own buffer and draws it with `SetDIBitsToDevice`
   when `CreateDIBSection` does not exist (Windows NT 3.1).
5. **Crash log on other processors** (`src/os/windows/crashlog_win.cpp`):
   the x86 inline assembly that records the stack pointer for the crash
   window is only for Intel 386; on MIPS and PowerPC OpenTTD writes the
   crash log without the crash window.
6. **Icon for Windows NT 3.x** (`os/windows/openttd.ico`): 32x32 and
   16x16 images with the 16 standard colours, which the Program Manager
   of Windows NT 3.x shows; the images for later systems stay.
7. **No bootstrap window with the sprite font only**
   (`src/bootstrap_gui.cpp`): without a set of base graphics, OpenTTD
   stops with its message that a graphics set is missing when it has no
   font other than the sprite font (Windows NT 3.x), in place of a
   window whose text it cannot draw.

## apps/putty (PuTTY 0.85)

1. **Version** (`version.h`): the version numbers of the release, as in
   the release archive of PuTTY (the source in git has none).
2. **No COM** (`windows/window.c`): under `__NT31_SDK__`, PuTTY starts
   when `CoInitialize` fails with `E_NOTIMPL` (Windows NT 3.1 has no
   32-bit COM); only the jump list needs COM.
3. **Tree view for Windows NT 3.1** (new file `windows/nt31tree.c`;
   `windows/controls.c`, `windows/platform.h`, `windows/CMakeLists.txt`):
   under `__NT31_SDK__`, a list box replaces the tree view of the
   settings dialog where `comctl32.dll` does not have one.

## libs/sdl3 (SDL 3.4.18)

Local changes of this port. SDL does not take contributions that are made
with generative AI: these changes are not for SDL.

1. **Audio driver for waveOut** (new files `src/audio/winmm/SDL_winmm.c`,
   `SDL_winmm.h`; `CMakeLists.txt` option `SDL_WINMM`,
   `include/build_config/SDL_build_config.h.cmake`,
   `src/audio/SDL_audio.c`, `src/audio/SDL_sysaudio.h`): playback through
   waveOut of `winmm.dll`, as SDL 2 had it. SDL 3 has DirectSound and
   WASAPI only.
2. **No Text Services header of the SDK**
   (`src/video/windows/SDL_windowsvideo.h`): under `__NT31_SDK__`, SDL's
   own declarations, as for MinGW.
3. **No Direct3D 9** (`src/video/windows/SDL_windowsvideo.c`,
   `src/video/SDL_video_unsupported.c`): under `__NT31_SDK__`,
   `SDL_GetDirect3D9AdapterIndex` reports "unsupported", as on Xbox.
4. **Joystick drivers of Windows only with DirectInput or XInput**
   (`CMakeLists.txt`): without both, the dummy joystick and haptic drivers.
5. **Window framebuffer without DIB sections**
   (`src/video/windows/SDL_windowsframebuffer.c`, `SDL_windowswindow.h`):
   under `__NT31_SDK__`, if `CreateDIBSection` fails (Windows NT 3.1),
   the pixels are in memory and `SetDIBitsToDevice` copies them to the
   window.

## apps/isle (isle-portable)

Changes of the build (`CMakeLists.txt`, `miniwin/CMakeLists.txt`):

1. libweaver only for the extensions or the assets: the program does not
   use it otherwise.
2. The option `ISLE_RENDERER_DIRECTX9` (default on) for the Direct3D 9
   renderer, as the other renderers have.
3. A static `lego1` library gets `LEGO1_STATIC` (Windows), and DirectDraw
   is linked only without miniwin.
4. The copy of the DLLs after the link only when the program has DLLs.

## libs/tk (Tk 8.6.18)

1. **Look of Windows NT 3.x, on a system before version 4**: defaults for
   the classic widgets (new file `library/winnt3.tcl`, read by
   `library/tk.tcl`); the theme `winnt3` as the default theme (new file
   `library/ttk/winnt3Theme.tcl`, read by `library/ttk/ttk.tcl`); check
   boxes and radio buttons from the bitmaps of the system
   (`win/tkWinButton.c`).

## apps/vim (Vim 9.2.1178)

1. **Toolbar padding** (`src/gui_w32.c`): the structure for
   `TB_GETMETRICS` starts with the standard padding, for a toolbar control
   that does not know the message.

## libs/openssl (OpenSSL 3.5.9)

1. **Build targets for the NT 3.1 SDK toolchain.** New file
   `Configurations/50-nt31.conf` (`nt31-i386`, `nt31-mips`, `nt31-ppc`,
   `nt31-alpha`);
   `apps/lib/build.info`: the Windows source file of the `openssl` program
   also for these targets.
2. **Entropy source for a system without one.** New file
   `providers/implementations/rands/seeding/rand_nt31.c`, its entry in
   `build.info`, and the guard in `rand_win.c`
   (`OPENSSL_RAND_SEED_NT31`). The seed comes from `RtlGenRandom` of
   the Windows API layer of the toolchain (`nt31_winapi`), not from the
   performance data of the registry: its libraries fail on Windows NT
   3.x (a double free of a heap block on 3.1, a division by zero on
   3.51).
3. **Thread support.** `include/internal/thread_arch.h`: the locks for old
   Windows versions from Windows NT 3.1 on.

## apps/python (CPython 3.13.7)

The C changes are under `MS_WINDOWS_NT3`.

1. **Sockets**: creation without the functions of Windows Sockets 2
   (`Modules/socketmodule.c`, `.h`).
2. **System interfaces**: file functions (`Python/fileutils.c`,
   `Modules/posixmodule.c`),
   `sys.winver` (`Python/sysmodule.c`).
3. **Certificate stores** (`Modules/_ssl.c`, `Lib/ssl.py`): an empty
   list on a system without them (Windows NT 3.x); `load_default_certs`
   also loads `cacert.pem` of the installation.
4. **ensurepip** (`Lib/ensurepip/__init__.py`).
5. **site.py**: imports `nt31_launchers` (a module of the port) on
   Windows, which gives distlib the launchers of the port.
6. **venv**: the scripts `activate.bat` and `deactivate.bat` for the
   command processor of Windows NT 3.x (new directory
   `Lib/venv/scripts/nt3`, selected in `Lib/venv/__init__.py`).
7. **asyncio** (`Modules/overlapped.c`, `Lib/asyncio/windows_events.py`):
   `_overlapped` starts without the extension functions that the system
   lacks (their methods fail), and the default event loop is the selector
   loop.
8. **Icons for Windows NT 3.x** (`PC/icons/python.ico`,
   `PC/icons/pythonw.ico`, `Lib/idlelib/Icons/idle.ico`): the 32x32 and
   16x16 images with 16 colours of the icons of earlier CPython versions
   (`PC/pycon.ico`, the earlier `idle.ico`), which the Program Manager
   of Windows NT 3.x shows; the images for later systems stay.
9. **IDLE waits longer for its execution server**
   (`Lib/idlelib/pyshell.py`): 120 seconds in place of 10. The server
   needs more than 30 seconds to start on an emulated R4000.
10. **Clocks without a performance counter** (`Python/pytime.c`): if
    `QueryPerformanceFrequency` fails (a HAL without a performance
    counter, for example of the MIPS Magnum), `time.monotonic` and
    `time.perf_counter` count the milliseconds of `GetTickCount`.

## apps/python/launcher (simple_launcher, the launchers of distlib)

1. **No job objects** (`launcher.c`, under `__NT31_SDK__`): Windows NT 3.x
   and 4.0 do not have them.
2. **Zip end record on MIPS** (`launcher.c`): read with `memcpy`, at any
   alignment.

## apps/winfile (WinFile 10.4.0.0)

1. **Language of the user interface on Windows NT 3.x** (`wfinit.c`,
   `wfinfo.c`, `wfdirrd.c`): the thread locale from the language of the
   system, also in the threads of the program.
2. **Network functions** (`wfinfo.c`): `WNetFormatNetworkNameW` and the
   restore of network connections come from the Windows API layer when
   `mpr.dll` does not have them (Windows NT 3.1).
3. **Without OLE 2 and toolbar** (`wfinit.c`, `winfile.c`): on Windows NT
   3.1 a failed `OleInitialize` (no drag and drop, no OLE clipboard) and a
   missing toolbar do not end WinFile.

## apps/openssh (Win32 port of OpenSSH, v9.8.3.0)

All under `__NT31_SDK__`, in the Windows layer
(`contrib/win32/win32compat/`) and `sshd-session.c`.

1. **Processes and logon**: `w32-doexec.c` (also: the job of a session
   is recorded for its end), `pwd.c`, `misc.c`, `wmain_sshd.c` (also: no
   connection to the service controller on Windows NT 3.1 for a start
   that is not one of a service), `sshd-session.c` (ends the session
   jobs), `inc/sys/types.h` (`dev_t` with 32 bits).
2. **File times** (`misc.c`, `misc_internal.h`): `time_t` has 32 bits;
   the file times go directly into the 64-bit fields of `struct _stat64`.
3. **Sockets and file descriptors**: `socketio.c`, `w32fd.c`, `fileio.c`
   (pipe names with a locally unique ID).
4. **Terminal, signals, log**: `win32_pty.c`, `signal.c`, `w32log.c`.

## apps/nsis (NSIS 3.11)

1. **makensis: targets `mips-unicode`, `mips-ansi`, `ppc-unicode`,
   `ppc-ansi`, `alpha-unicode` and `alpha-ansi`** (`Source/build.h`,
   `Source/build.cpp`; `Unicode false` in `Source/script.cpp` keeps the
   processor). Without the i386 stub, the first target that has a stub is
   the default at the start (`Source/build.cpp`).
2. **Stub with clang**: the section of the variables
   (`Source/exehead/util.c`).
3. **Stub on MIPS, PowerPC and Alpha**: the system corrects accesses that
   are not aligned (`Source/exehead/Main.c`).
4. **System plug-in on MIPS, PowerPC and Alpha**: calls in C, no
   callbacks (`Contrib/System/Source/System.c`, `System.h`).
5. **Licence page with RichEdit 1.0** (`Source/exehead/Ui.c`): a Unicode
   installer gives plain licence text in the ANSI code page to the control
   of Windows NT 3.x, which does not take Unicode text. Without a rich edit
   control (Windows NT 3.1), an edit control shows the licence as plain
   text.
6. **System plug-in: functions of the Windows API layer**
   (`Contrib/System/Source/System.c`): a call by name also finds the
   functions of `winapi/` for later systems, for example `LoadImage` of
   the Modern UI.
7. **8.3 names in `$PLUGINSDIR`** (`Source/build.cpp`, `build.h`,
   `script.cpp`, `Contrib/Modern UI*`): plug-in DLLs and the bitmaps of the
   Modern UI get names that the FAT file system of Windows NT 3.1 takes
   (`nsDialogs.dll` becomes `nsDial~1.dll`, `modern-header.bmp`
   `mheader.bmp`).
8. **Plug-in calls without OLE** (`Source/exehead/exec.c`): only
   `RegDLL` needs `OleInitialize`. Windows NT 3.1 has no OLE 2: without
   this change, the stub refuses each plug-in call there.
9. **Controls for Windows NT 3.1** (new file
   `Source/exehead/nt31ctl.c`, `Main.c`, `ui.h`): if the system has no
   tree view, list view or progress bar (`comctl32.dll` of Windows NT
   3.1), the stub registers own classes with these names. The tree view
   of the components page is a flat list box with check marks in the
   text, the list view of the details a list box (a click with the right
   mouse button opens the menu "Copy Details To Clipboard"), the progress
   bar a bar of one colour. They have only the messages that the stub and
   the Modern UI use.

## apps/palemoon (Pale Moon 35.0.2)

1. **The program imports `xul.dll`** (`palemoon/app/moz.build`):
   thread-local storage of systems before Windows Vista.
2. **Look of Windows NT 3.x** (`palemoon/themes/windows/browser.css`): the
   row of the menu bar has the menu colour of the system; toolbar buttons,
   address field and tabs have frames of one line and no round corners or
   colour gradients.
3. **Branding "Old Moon"**: new directory `palemoon/branding/oldmoon` (the
   unofficial branding with another name and the images of
   `ports/apps/palemoon/branding/make_icons.py`).
4. **Slow scripts** (`palemoon/branding/oldmoon/pref/palemoon-branding.js`):
   `dom.always_stop_slow_scripts` is false, so that the browser asks
   before it stops a long script. Without a JIT compiler and on slow
   machines, the scripts of large pages run longer than the limit.
5. **Submodule URL** (`.gitmodules`): `platform` points to the fork of
   UXP with the changes below.

## apps/palemoon/src/platform (UXP, the commit that Pale Moon 35.0.2 names)

About 180 files. The source changes are under `__NT31_SDK__`, the build
definitions under `MOZ_NT3_SDK`. What other programs can also use is in
the toolchain (`runtime/`, `winapi/`) and not here: for example `errno`
that keeps the error code of the system, the object namespaces
`Local\` and `Global\`, one-time initialization, `_tcscpy_s`.

1. **Build system: the compiler type "clang with the Microsoft ABI and
   GNU-style options".** `old-configure.in`, `moz.configure`,
   `build/moz.configure/*`, `js/moz.configure`, `js/ffi.configure`,
   `python/mozbuild/*`, `config/external/*`, `toolkit/library/*`,
   `toolkit/moz.build`, `security/moz.build` (NSS without assembly),
   `xulrunner/app/moz.build`. The NSIS check accepts the `makensis` of a
   build system that is not Windows. The resource compiler gets the
   target of the toolchain (`i686-pc-windows-msvc`,
   `mipsel-windows-msvc`). The programs with a window link with the
   subsystem `windows` (no console window). The AltiVec check of
   `old-configure.in` and the AltiVec code of `media/libjpeg/moz.build`
   are off under `MOZ_NT3_SDK`: no PowerPC processor of Windows NT has
   AltiVec.
2. **JavaScript engine** (`js/src`): MIPS sections (stack, byte order,
   code memory), atomic operations of the compiler, no stack walker,
   the script cache decoder on MIPS (`jsatom.cpp`). `ctypes` uses the
   shared libffi port (`--with-system-ffi` in `port.cmake`) on all
   processors; the libffi copy of the tree has no change.
3. **ICU and NSPR** (`intl/icu`, `intl/lwbrk`, `nsprpub/pr`): no
   date and number formats of Windows (they need the formatting functions
   of Windows Vista); MIPS. The locale name functions come from the
   Windows API layer.
4. **XPCOM** (`xpcom/reflect`, `xpcom/base`, `xpcom/build`, `mfbt`): the
   calls between XPCOM and JavaScript for MIPS
   (`xptcinvoke_mips_nt.cpp`, `xptcstubs_mips_nt.cpp`) and for PowerPC
   (`xptcinvoke_ppc_nt.cpp`, `xptcstubs_ppc_nt.cpp`, `xptcppc_nt.h`,
   `xptcinvoke_asm_ppc_nt.s`, `xptcstubs_asm_ppc_nt.s`). MIPS passes
   every argument as a plain integer word. PowerPC has a separate
   floating-point register file, so its files place each argument by
   hand, in hand-written assembly, instead of a typed function pointer.
5. **mozglue** (`mozglue/build`, `mozglue/misc`): SSE only if the system
   keeps the registers; alignment faults on MIPS; time stamps.
6. **Graphics without DirectX** (`gfx/*`, `widget/GfxInfoBase.cpp`,
   `layout/svg`, `layout/style`, `dom/canvas`): the platform
   `gfxWindowsPlatformNT3.cpp` with GDI surfaces and GDI fonts; no
   Direct3D, Direct2D, DirectWrite, ANGLE; Skia and the other libraries
   with portable C code. The YUV row filter (`gfx/ycbcr`) has no MMX
   version and the colour management (`gfx/qcms`) no SSE1 version: clang
   20 and later make the MMX intrinsics, which these versions use, of
   SSE2 instructions. pixman, libyuv and qcms select SSE code only if
   the system keeps the SSE registers.
7. **Media** (`dom/media`, `media/*`, `layout/media`): no Media
   Foundation; ffvpx, libvpx, libtheora, libwebp, libstagefright with
   portable C code; MIPS byte order; PowerPC in libstagefright's
   `ntohl`/`htons` compatibility header
   (`media/libstagefright/ports/win32/include/netinet/in.h`).
8. **Widget layer** (`widget/windows`): no visual styles, window manager
   composition, text services, taskbar, ink; the file dialog
   `nsFilePickerNT3.cpp`; the audio session `AudioSessionNT3.cpp`; fonts
   and scroll bars of Windows NT 3.x (`nsLookAndFeel.cpp`,
   `nsNativeThemeWin.cpp`).
9. **Look of Windows NT 3.x**: the theme name `nt3` for
   `-moz-windows-theme` (`layout/style/nsMediaFeatures.cpp`) and the rules
   for it in `toolkit/themes/windows/global` (window and dialog colour,
   menu bar, menus, text fields, pane selector of the preferences). The
   native theme (`widget/windows/nsNativeThemeWin.cpp`) draws buttons,
   check boxes, radio buttons, drop-down lists, fields, groups, tabs and
   menu items as that system does, in the chrome and in pages. It fills
   with `GetSysColorBrush`: `FillRect` of Windows NT 3.1 does not take a
   system colour index in place of a brush.
10. **Toolkit** (`toolkit/xre`, `toolkit/profile`, `toolkit/components`):
   profile directory (a message and end if its drive has no long file
   names), no data execution prevention check, parts that are off.
11. **Network and system services** (`netwerk/*`, `dom/system`,
    `dom/geolocation`, `hal`, `extensions/auth`, `security/manager`,
    `ipc/*`, `dom/ipc`, `dom/bindings`): interfaces of later systems off
    or replaced.
12. **Packaging** (`python/mozbuild/mozpack/mozjar.py`): the host tool
    name in a cross build.
13. **Drawing without DIB sections** (`gfx/cairo/cairo/src/cairo-win32-font.c`,
    `gfx/thebes/gfxWindowsNativeDrawing.cpp`,
    `widget/windows/nsWindowGfx.cpp`, `WinCompositorWidget.cpp`,
    `WinUtils.cpp`): Windows NT 3.1 has no
    `CreateDIBSection`. There the image of a glyph is its filled outline
    (`GetGlyphOutline`), text on a GDI surface goes through these images,
    a window is drawn into memory and copied to its DC
    (`SetDIBitsToDevice`), and the controls of the native theme are drawn
    into a compatible bitmap and read with `GetDIBits`.
14. **Alpha** (`build/moz.configure/init.configure`, `mfbt/EndianUtils.h`,
    `nsprpub/pr/include/md/_win95.cfg`, `_win95.h`,
    `toolkit/components/protobuf`, `js/src/jit/ProcessExecutableMemory.cpp`,
    `media/libstagefright/ports/win32/include/netinet/in.h`): Windows NT on
    Alpha is a 32-bit system, little endian. xptcall for its calling
    convention (`xpcom/reflect/xptcall/md/win32/xptcinvoke_alpha_nt.cpp`,
    `xptcstubs_alpha_nt.cpp`): six 64-bit argument slots in `a0`–`a5` or
    `f16`–`f21`, the others on the stack.
15. **`va_list` as a structure** (`ipc/chromium/src/base/string_util.h`,
    `widget/windows/WinUtils.cpp`): on Alpha `va_list` is a structure, so
    the calls of `vsnprintf` and `vswprintf` name `base::`
    (argument-dependent lookup also finds the C functions), and a
    `va_list` is not initialized with `nullptr`.
