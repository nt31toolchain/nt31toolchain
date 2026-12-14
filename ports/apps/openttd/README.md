# OpenTTD for Windows NT 3.x

OpenTTD (<https://www.openttd.org>, version 15.3), the transport game,
built for Windows NT 3.1 and later: the game with the Win32 GDI video
driver, waveOut sound and the MIDI functions of Windows, and the dedicated
server (`openttd -D`). The submodule `src` is the source of OpenTTD with
small changes for these systems (see [../../CHANGES.md](../../CHANGES.md)).

Build (see [../../README.md](../../README.md)):

```
cmake --build <ports build directory> --target openttd
```

The build first makes the tools of OpenTTD for the build host (strgen,
settingsgen), then the program for the target. The tools need a C++20
compiler with `<source_location>` (GCC 11, or clang with libc++).
`NT31_OPENTTD_HOST_ARGS` gives CMake arguments for them, for example
`-DCMAKE_CXX_COMPILER=clang++-16;-DCMAKE_CXX_FLAGS=-stdlib=libc++;-DCMAKE_EXE_LINKER_FLAGS=-lc++abi`.

## Game data

OpenTTD needs a set of base graphics, for example OpenGFX (GPL 2,
<https://cdn.openttd.org/opengfx-releases/>): put the `.tar` file into
the directory `baseset` beside `openttd.exe`. OpenSFX and OpenMSX add
sounds and music. The port has none of them.

## State

With OpenGFX, the game shows the title game and the main menu on
Windows NT 3.1 for i386 (also at 640x480 with 16 colours;
`results/openttd-nt31-i386.png`) and on Windows NT 3.51 for MIPS and
PowerPC (`results/openttd-nt351-mips.png`,
`results/openttd-nt351-ppc.png`). On Windows NT 3.1 the dedicated server
makes its map and listens on TCP and UDP port 3979. Not tested: a game,
a client connection, sound, music, the content download, the dedicated
server on MIPS and PowerPC.

## How it is done

- The CMake build of OpenTTD with zlib, xz, libpng and curl of the ports;
  C++20 with the libc++ of the toolchain.
- HTTP (content download) through curl, no WinHttp; no DirectMusic, no
  OpenGL, no XAudio2.
- The procedure types of later SDK versions (`STRICT`).
- Windows NT 3.x has no glyph indices and no grey levels in
  `GetGlyphOutline`: OpenTTD uses its sprite font there.
- PowerPC: the large code model (`-mcmodel=large`), as the program has
  more global symbols than the 64 KB TOC can address.
- MIPS and PowerPC: the crash log has no crash window (its code changes
  the x86 stack pointer).
- Windows NT 3.1 has no DIB sections: the GDI driver draws its own
  buffer with `SetDIBitsToDevice` there.
- Functions of later systems from the run-time library and the Windows
  API layer: `SignalObjectAndWait` (two calls, not atomic), the Uniscribe
  functions (fail on Windows NT 3.x; OpenTTD then lays out the text
  itself), `waveOutOpen` with `WAVEFORMATEX`.
