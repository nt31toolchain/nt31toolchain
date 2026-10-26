# The examples of the NT 3.1 SDK toolchain. Each directory is a project of
# its own; this file builds them all:
#
#   cmake -G Ninja -S examples -B build-examples \
#     -DCMAKE_TOOLCHAIN_FILE=<prefix>/share/nt31/cmake/nt31-i686.cmake \
#     [-DNT31_MSTOOLS_DIR=<MSTOOLS of the SDK>]
#
# "generic" needs the samples of the Microsoft SDK and is built only with
# NT31_MSTOOLS_DIR.
cmake_minimum_required(VERSION 3.20)
project(nt31-examples C CXX RC)

set(NT31_MSTOOLS_DIR "" CACHE PATH "The directory MSTOOLS of the Microsoft Windows NT 3.1 SDK")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

add_subdirectory(hello)
add_subdirectory(cxx)
if(EXISTS "${NT31_MSTOOLS_DIR}/samples/generic/generic.c")
  add_subdirectory(generic)
else()
  message(STATUS "generic: not built (NT31_MSTOOLS_DIR is not set)")
endif()
