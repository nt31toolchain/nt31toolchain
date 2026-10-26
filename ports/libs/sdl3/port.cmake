# SDL 3 (https://libsdl.org): the static library with the Windows video
# driver, the software renderer and a waveOut audio driver. Windows NT 3.x
# has no Direct3D, OpenGL drivers of today, DirectSound, WASAPI,
# DirectInput or XInput; joystick and haptic subsystems have the dummy
# drivers. The functions of later systems come from winapi/. See README.md
# in this directory and ../../CHANGES.md.
#
# Options and why:
#   SDL_WINMM=ON           the audio driver of the port (waveOut of winmm.dll)
#   SDL_DISABLE_WINDOWS_IME
#                          no Text Services Framework (Windows XP) and no IME
#   SDL_ASSEMBLY=OFF       Windows NT 3.x does not keep the SSE registers
#   SDL_GPU, SDL_OPENGL, SDL_OPENGLES, SDL_VULKAN, SDL_DIRECTX, SDL_WASAPI,
#   SDL_XINPUT, SDL_HIDAPI, SDL_CAMERA, SDL_SENSOR, SDL_DIALOG, SDL_TRAY=OFF
#                          the system has none of them
nt31_port_source(sdl3_source libs/sdl3)
set(sdl3_flags "-DSDL_DISABLE_WINDOWS_IME ${NT31_WINAPI_C_FLAGS}")
ExternalProject_Add(sdl3
  SOURCE_DIR ${sdl3_source}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DCMAKE_INSTALL_PREFIX=${NT31_PREFIX_sdl3}
    "-DCMAKE_C_FLAGS=${sdl3_flags}" "-DCMAKE_CXX_FLAGS=${sdl3_flags}" ${NT31_WINAPI_CMAKE_ARGS}
    -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST_LIBRARY=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF
    -DSDL_INSTALL_DOCS=OFF -DSDL_WINMM=ON -DSDL_ASSEMBLY=OFF
    -DSDL_GPU=OFF -DSDL_OPENGL=OFF -DSDL_OPENGLES=OFF -DSDL_VULKAN=OFF -DSDL_DIRECTX=OFF
    -DSDL_WASAPI=OFF -DSDL_XINPUT=OFF -DSDL_HIDAPI=OFF -DSDL_CAMERA=OFF -DSDL_SENSOR=OFF
    -DSDL_DIALOG=OFF -DSDL_TRAY=OFF -DSDL_RENDER_GPU=OFF -DSDL_OFFSCREEN=OFF)
