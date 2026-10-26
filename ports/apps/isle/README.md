# isle-portable for Windows NT 3.x

isle-portable (<https://github.com/isledecomp/isle-portable>, submodule
`src`): LEGO Island (version 1.1, English) on SDL 3. It uses the library
ports SDL 3 ([../../libs/sdl3](../../libs/sdl3/README.md)) and iniparser,
and the software renderer of isle-portable only.

The game data comes from an original LEGO Island CD-ROM; it is not part of
the port or of its installer. `README.txt` (installed beside `isle.exe`)
tells the user where it goes.

Build (see [../../README.md](../../README.md)):

```
cmake --build <ports build directory> --target isle
```

Results in `<build>/dist/isle` (`isle.exe`, `LICENSE.txt`, `README.txt`)
and an installer in `<build>/dist/installers`.

State on Windows NT 3.51 for MIPS: with the game data in `LEGO` beside
`isle.exe`, the game starts and shows the Information Center in a window
of 640×480, drawn by the software renderer. Not tested: play (walking,
driving, the videos) and sound.

How it is done:

- No download of dependencies, the software renderer only (the system
  has no Direct3D, SDL GPU or current OpenGL), no extensions, no
  configuration program (it needs Qt), one static program.
- The submodule has four changes of the build (see
  [../../CHANGES.md](../../CHANGES.md)): libweaver only for extensions or
  assets, an option for the Direct3D 9 renderer, a static `lego1`
  library for Windows, and the copy of the DLLs only for a program with
  DLLs.
- The functions of later systems come from the Windows API layer of the
  SDK and from SDL 3.

Limits on Windows NT 3.x:

- No hardware acceleration: the software renderer draws each frame.
- Sound needs a sound card with a waveOut driver; the MIPS virtual machine
  of the tests has none.
- No gamepads (SDL 3 has its dummy joystick driver here).
