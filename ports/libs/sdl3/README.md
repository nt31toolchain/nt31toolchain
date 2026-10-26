# SDL 3 for Windows NT 3.x

SDL 3.4.18 (<https://libsdl.org>, submodule `src`): the static library
`SDL3-static.lib` with its headers and the CMake package (`SDL3Config.cmake`
in `<prefix>/cmake`).

What it has on Windows NT 3.x:

| Part | Driver | Note |
| --- | --- | --- |
| Video | `windows` | Windows, events, keyboard and mouse of the system |
| Render | `software` | The only renderer; no Direct3D, no OpenGL driver of today, no SDL GPU |
| Audio | `winmm` | waveOut of `winmm.dll`; a driver of this port (SDL 3 has DirectSound and WASAPI only, which Windows NT 3.x does not have) |
| Joystick, haptic | dummy | No DirectInput, XInput or raw input |
| Threads, timers, files | `windows` | |

State on Windows NT 3.51 for MIPS: a window with the software renderer
(rectangles, debug text, animation, about 140 frames per second at
640×480 in the virtual machine). The audio driver is not tested with a
sound card yet: the virtual machine has none.

A program links `SDL3-static.lib` and the libraries of the CMake package
(`find_package(SDL3)`; `SDL3::SDL3-static`), and `nt31_winapi.lib`.

The changes of the submodule are in [../../CHANGES.md](../../CHANGES.md);
they are local changes of this port. SDL does not take contributions
made with generative AI: do not offer them to SDL.
