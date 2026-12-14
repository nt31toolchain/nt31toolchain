# SDL 3 (https://libsdl.org): the static library with the Windows video
# driver, the software renderer and a waveOut audio driver (SDL_WINMM). Windows
# NT 3.x has no Direct3D, current OpenGL, DirectSound, WASAPI, DirectInput or
# XInput; joystick and haptic have the dummy drivers. winapi/ has the functions
# of later systems. See README.md in this directory and ../../CHANGES.md.
nt31_port_source(sdl3_source libs/sdl3)
# -Wno-error=incompatible-pointer-types: waveOutOpen of the SDK of 1993 takes
# an LPWAVEFORMAT, later ones a WAVEFORMATEX.
set(sdl3_flags "-DSDL_DISABLE_WINDOWS_IME -Wno-error=incompatible-pointer-types")
ExternalProject_Add(sdl3
  SOURCE_DIR ${sdl3_source}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DCMAKE_INSTALL_PREFIX=${NT31_PREFIX_sdl3}
    "-DCMAKE_C_FLAGS=${sdl3_flags}" "-DCMAKE_CXX_FLAGS=${sdl3_flags}" -DNT31_WINAPI=ON
    -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST_LIBRARY=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF
    # SDL_ASSEMBLY=OFF: Windows NT 3.x does not keep the SSE registers.
    -DSDL_INSTALL_DOCS=OFF -DSDL_WINMM=ON -DSDL_ASSEMBLY=OFF
    -DSDL_GPU=OFF -DSDL_OPENGL=OFF -DSDL_OPENGLES=OFF -DSDL_VULKAN=OFF -DSDL_DIRECTX=OFF
    -DSDL_WASAPI=OFF -DSDL_XINPUT=OFF -DSDL_HIDAPI=OFF -DSDL_CAMERA=OFF -DSDL_SENSOR=OFF
    -DSDL_DIALOG=OFF -DSDL_TRAY=OFF -DSDL_RENDER_GPU=OFF -DSDL_OFFSCREEN=OFF
  BUILD_ALWAYS ON)
