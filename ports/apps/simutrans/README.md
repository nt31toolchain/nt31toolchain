# Simutrans for Windows NT 3.x

Simutrans (<https://www.simutrans.com>, version 125.0.1), the transport
simulation game, built for Windows NT 3.1 and later with the GDI backend of
Simutrans. The same program is the game server (`simutrans -server`). The
submodule `src` is the source of Simutrans with small changes for these
systems (see [../../CHANGES.md](../../CHANGES.md)).

Build (see [../../README.md](../../README.md)):

```
cmake --build <ports build directory> --target simutrans
```

The result is in `<build>/dist/simutrans`: `simutrans.exe` and the files
of the game without a pakset.

## Game data

Simutrans needs a pakset (the graphics and the objects of a game), for
example pak64 (<https://sourceforge.net/projects/simutrans/files/pak64/>).
The port has none: unzip the pakset into the directory of the program (the
directory `pak` beside `simutrans.exe`). The download function of
Simutrans for Windows uses PowerShell or `URLDownloadToFile`, which
Windows NT 3.x does not have.

## State

With pak64, the program loads the pakset and shows the demo map and the
main menu on Windows NT 3.1 for i386 (also at 640x480 with 16 colours;
`results/simutrans-nt31-i386.png`) and on Windows NT 3.51 for MIPS and
PowerPC (`results/simutrans-nt351-mips.png`,
`results/simutrans-nt351-ppc.png`). The load of the pakset takes some
minutes in QEMU. Not tested: a game, sound, the server mode.

## How it is done

- The CMake build of Simutrans on a copy of the source (it writes
  `revision.h` into its source), with zlib, bzip2, libpng, zstd and
  FreeType of the ports.
- One thread for the drawing; no UPnP, FluidSynth and fontconfig; IPv4
  only.
- MIPS and PowerPC: no 32-bit reads of pixels from addresses that are
  not aligned (Simutrans does them for all Visual C++ targets).
- 16-bit pixels with 5 bits for each colour (`RGB555`): GDI of Windows
  NT 3.1 ignores the colour masks of a 16-bit DIB, which the default
  format of Simutrans (5-6-5) needs.
- Sound through waveOut (the classic sound code of Simutrans), music
  through the MIDI functions of Windows.
- Functions of later systems from the run-time library and the Windows
  API layer: `CompareStringEx`, `SHCreateDirectory`, `_vsprintf_p` with
  positional arguments (the translations use them), `RegQueryInfoKey`
  with NULL arguments on Windows NT 3.x.
