# ClassiCube for Windows NT 3.x

ClassiCube (<https://www.classicube.net>, version 1.3.9), a game with
blocks that is compatible with Minecraft Classic, built for Windows NT
3.1 and later. The submodule `src` is the source of ClassiCube with small
changes for these systems (see [../../CHANGES.md](../../CHANGES.md)).

Build (see [../../README.md](../../README.md)):

```
cmake --build <ports build directory> --target classicube
```

The result is `<build>/dist/classicube/ClassiCube.exe` and an installer
in `<build>/dist/installers`. The installer makes an item in a group of
the Program Manager.

## Game data

The installer has no game data. At the first start, ClassiCube asks to
download its resources (about 20 MB, textures and sounds from
minecraft.net and classicube.net) through HTTPS, and keeps them in the
directory of the program. The computer must have a connection to the
internet for this step.

## State

Tested 2026-11-12 in QEMU, each with the launcher, the download of the
resources through HTTPS, the update check and a world in single player
mode (walk, look):

| System | Display | Frames per second (854x480) |
| --- | --- | --- |
| Windows NT 3.1, i386 | 640x480, 16 colours | 9.3 to 9.4 |
| Windows NT 3.51, MIPS | 1280x1024, 16 colours | 9.9 |
| Windows NT 3.51, PowerPC | 1024x768, 16 colours | 9.6 |

Screens: `results/classicube-nt31-i386.png`,
`results/classicube-nt351-ppc.png`.

Not tested: sound (the virtual machines have no sound card), a game on a
server (needs an account of classicube.net), the full screen mode.

## How it is done

- `CMakeLists.txt` builds all C files of ClassiCube and of its copy of
  BearSSL, as the makefile of ClassiCube for Windows does.
- 3D drawing: the software renderer of ClassiCube. Windows NT 3.x has no
  Direct3D, and OpenGL only from Windows NT 3.5 on.
- Window: the Win32 backend of ClassiCube. Windows NT 3.1 has no DIB
  sections: there the program draws the picture row by row with
  `SetDIBitsToDevice` (the way of ClassiCube for Win32s).
- Sound: waveOut (`winmm.dll`).
- TLS: BearSSL of ClassiCube, without its SSE2 and AES-NI code, because
  Windows NT 3.x does not keep the SSE registers in a thread switch. The
  random numbers for TLS come from `RtlGenRandom` of the Windows API layer
  ([winapi/README.md](../../../winapi/README.md)): ClassiCube looks the
  function up by name, and `GetProcAddress` of the layer gives it.
- ClassiCube loads the libraries of later systems (`ws2_32.dll`,
  `crypt32.dll`, `imagehlp.dll`) at run time and uses `wsock32.dll` where
  `ws2_32.dll` is missing.

## Limits on Windows NT 3.x

- Without `crypt32.dll` there is no check of the certificates of the
  servers and no encrypted storage of the password of the account.
- With 16 colours, the system maps the colours of the picture to the
  nearest colour of its palette: the sky is white, and on Windows NT 3.1
  the buttons of the launcher have the colour of the background.
- No stack trace in the crash report (no `imagehlp.dll`).
