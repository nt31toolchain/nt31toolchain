# Changes in the port submodules

The changes for Windows NT 3.x are commits on the upstream commit of each
changed submodule, on the default branch of its fork in
<https://github.com/nt31toolchain>. This list groups them.
`git -C ports/<kind>/<name>/src show --stat` shows the files.

## No changes

`apps/curl` (curl 8.14.1) and the libraries `libs/iniparser`, `libs/zlib`, `libs/bzip2`, `libs/xz`,
`libs/zstd`, `libs/libpng`, `libs/libjpeg`, `libs/tcl` and `libs/sqlite`
build from the unchanged source.

## apps/7zip (7-Zip 26.04)

1. **No help viewer** (`CPP/7zip/UI/FileManager/HelpUtils.cpp`): the help
   commands do nothing, as in the builds for MinGW and Windows CE. The
   help of 7-Zip needs the HTML Help viewer of Internet Explorer.
2. **Address bar without a rebar** (`CPP/7zip/UI/FileManager/Panel.cpp`):
   the toolbar of a panel clips its siblings, so that it does not paint
   over the address bar on it.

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
   `Configurations/50-nt31.conf` (`nt31-i386`, `nt31-mips`, `nt31-ppc`);
   `apps/lib/build.info`: the Windows source file of the `openssl` program
   also for these targets.
2. **Entropy source for a system without one.** New file
   `providers/implementations/rands/seeding/rand_nt31.c`, its entry in
   `build.info`, and the guard in `rand_win.c`
   (`OPENSSL_RAND_SEED_NT31`).
3. **Thread support.** `include/internal/thread_arch.h`: the locks for old
   Windows versions from Windows NT 3.1 on.

## apps/python (CPython 3.13.7)

The C changes are under `MS_WINDOWS_NT3`.

1. **Sockets**: creation without the functions of Windows Sockets 2
   (`Modules/socketmodule.c`, `.h`).
2. **System interfaces**: file functions (`Python/fileutils.c`,
   `Modules/posixmodule.c`),
   `sys.winver` (`Python/sysmodule.c`).
3. **No certificate store** (`Modules/_ssl.c`).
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

## apps/python/launcher (simple_launcher, the launchers of distlib)

1. **No job objects** (`launcher.c`, under `__NT31_SDK__`): Windows NT 3.x
   and 4.0 do not have them.
2. **Zip end record on MIPS** (`launcher.c`): read with `memcpy`, at any
   alignment.

## apps/winfile (WinFile 10.4.0.0)

1. **Language of the user interface on Windows NT 3.x** (`wfinit.c`,
   `wfinfo.c`, `wfdirrd.c`): the thread locale from the language of the
   system, also in the threads of the program.
2. **Network functions** (`wfinfo.c`): the restore of network connections
   is optional; Windows NT 3.x does not have it.

## apps/openssh (Win32 port of OpenSSH, v9.8.3.0)

All under `__NT31_SDK__`, in the Windows layer
(`contrib/win32/win32compat/`) and `sshd-session.c`.

1. **Processes and logon**: `w32-doexec.c` (also: the job of a session
   is recorded for its end), `pwd.c`, `misc.c`, `wmain_sshd.c` (also: no
   connection to the service controller on Windows NT 3.1 for a start
   that is not one of a service), `sshd-session.c` (ends the session
   jobs), `inc/sys/types.h` (`dev_t` with 32 bits).
2. **Sockets and file descriptors**: `socketio.c`, `w32fd.c`.
3. **Terminal, signals, log**: `win32_pty.c`, `signal.c`, `w32log.c`.

## apps/nsis (NSIS 3.11)

1. **makensis: targets `mips-unicode` and `ppc-unicode`**
   (`Source/build.h`, `Source/build.cpp`).
2. **Stub with clang**: the section of the variables
   (`Source/exehead/util.c`).
3. **Stub on MIPS and PowerPC**: the system corrects accesses that are
   not aligned (`Source/exehead/Main.c`).
4. **System plug-in on MIPS and PowerPC**: calls in C, no callbacks
   (`Contrib/System/Source/System.c`, `System.h`).
5. **Licence page with RichEdit 1.0** (`Source/exehead/Ui.c`): a Unicode
   installer gives plain licence text in the ANSI code page to the control
   of Windows NT 3.x, which does not take Unicode text.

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
4. **Submodule URL** (`.gitmodules`): `platform` points to the fork of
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
   subsystem `windows` (no console window).
2. **JavaScript engine** (`js/src`): MIPS sections (stack, byte order,
   code memory), atomic operations of the compiler, no stack walker,
   libffi for MIPS (`o32_nt.S`), the script
   cache decoder on MIPS (`jsatom.cpp`).
3. **ICU and NSPR** (`intl/icu`, `intl/lwbrk`, `nsprpub/pr`): no locale
   name functions of Windows Vista; MIPS.
4. **XPCOM** (`xpcom/reflect`, `xpcom/base`, `xpcom/build`, `mfbt`): the
   calls between XPCOM and JavaScript for MIPS
   (`xptcinvoke_mips_nt.cpp`, `xptcstubs_mips_nt.cpp`).
5. **mozglue** (`mozglue/build`, `mozglue/misc`): SSE only if the system
   keeps the registers; alignment faults on MIPS; time stamps.
6. **Graphics without DirectX** (`gfx/*`, `widget/GfxInfoBase.cpp`,
   `layout/svg`, `layout/style`, `dom/canvas`): the platform
   `gfxWindowsPlatformNT3.cpp` with GDI surfaces and GDI fonts; no
   Direct3D, Direct2D, DirectWrite, ANGLE; Skia and the other libraries
   with portable C code.
7. **Media** (`dom/media`, `media/*`, `layout/media`): no Media
   Foundation; ffvpx, libvpx, libtheora, libwebp, libstagefright with
   portable C code; MIPS byte order.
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
   menu items as that system does, in the chrome and in pages.
10. **Toolkit** (`toolkit/xre`, `toolkit/profile`, `toolkit/components`):
   profile directory, no data execution prevention check, parts that are
   off.
11. **Network and system services** (`netwerk/*`, `dom/system`,
    `dom/geolocation`, `hal`, `extensions/auth`, `security/manager`,
    `ipc/*`, `dom/ipc`, `dom/bindings`): interfaces of later systems off
    or replaced.
12. **Packaging** (`python/mozbuild/mozpack/mozjar.py`): the host tool
    name in a cross build.
