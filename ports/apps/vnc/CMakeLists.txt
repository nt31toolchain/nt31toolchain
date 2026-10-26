# nt31vnc.exe: a VNC server for the desktop of Windows NT 3.x, with
# LibVNCServer (ports/libs/libvncserver).
cmake_minimum_required(VERSION 3.20)
project(nt31vnc C)

find_path(VNC_INCLUDE rfb/rfb.h REQUIRED)
find_library(VNC_LIBRARY vncserver REQUIRED)
# The libraries of the encodings of LibVNCServer (static, as it is).
find_path(ZLIB_INCLUDE zlib.h REQUIRED)
find_library(ZLIB_STATIC_LIBRARY zlibstatic REQUIRED)
find_library(JPEG_STATIC_LIBRARY jpeg-static REQUIRED)
find_library(PNG_STATIC_LIBRARY libpng16_static REQUIRED)

add_executable(nt31vnc nt31vnc.c)
target_include_directories(nt31vnc PRIVATE ${VNC_INCLUDE} ${ZLIB_INCLUDE})
target_link_libraries(nt31vnc PRIVATE ${VNC_LIBRARY} ${PNG_STATIC_LIBRARY} ${JPEG_STATIC_LIBRARY}
                      ${ZLIB_STATIC_LIBRARY} user32 gdi32 ws2_32)
install(TARGETS nt31vnc RUNTIME DESTINATION .)
