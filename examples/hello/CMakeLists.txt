# Hello world in C and C++ and with a window, for the NT 3.1 SDK toolchain.
#
#   cmake -G Ninja -S . -B build \
#     -DCMAKE_TOOLCHAIN_FILE=<prefix>/share/nt31/cmake/nt31-mipsel.cmake
#   cmake --build build
cmake_minimum_required(VERSION 3.20)
project(hello C CXX)

add_executable(hello_c hello.c)
add_executable(hello_cxx hello.cpp)
# WIN32: a program for the window subsystem, with WinMain.
add_executable(hello_gui WIN32 hello_gui.c)
target_link_libraries(hello_gui PRIVATE user32)
