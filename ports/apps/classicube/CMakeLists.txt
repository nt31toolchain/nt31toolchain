# ClassiCube (https://www.classicube.net), a game with blocks, compatible
# with Minecraft Classic, for Windows NT 3.x. See README.md in this
# directory.
#
# The source list is that of misc/makefiles/windows.mk: all C files of src
# and of third_party/bearssl (each file has its own platform check). The
# 3D renderer is the software renderer of ClassiCube: Windows NT 3.x has
# no Direct3D, and OpenGL only from Windows NT 3.5 on.
cmake_minimum_required(VERSION 3.20)
project(classicube C RC)
include(NT31WinAPI)

set(CLASSICUBE_SOURCE "" CACHE PATH "The source of ClassiCube (submodule src)")
set(S ${CLASSICUBE_SOURCE})

file(GLOB classicube_sources ${S}/src/*.c ${S}/third_party/bearssl/*.c)
add_executable(ClassiCube ${classicube_sources} ${S}/misc/windows/CCicon.rc)
target_compile_definitions(ClassiCube PRIVATE UNICODE CC_GFX_BACKEND=CC_GFX_BACKEND_SOFTGPU
  # No SSE2 and AES-NI code in BearSSL: Windows NT 3.x does not keep the
  # SSE registers in a thread switch.
  BR_i386=0
  # ClassiCube looks functions of later systems up by name (RtlGenRandom
  # for the keys of TLS): also those of the Windows API layer.
  GetProcAddress=nt31_winapi_GetProcAddress)
target_compile_options(ClassiCube PRIVATE -w -fno-math-errno)
target_link_libraries(ClassiCube PRIVATE nt31::winapi winmm)
# A program with a window, and main() as its start (as -mwindows of MinGW).
target_link_options(ClassiCube PRIVATE -Wl,/subsystem:windows -Wl,/entry:mainCRTStartup)
install(TARGETS ClassiCube RUNTIME DESTINATION .)
install(FILES ${S}/license.txt ${S}/readme.md ${S}/credits.txt DESTINATION .)
