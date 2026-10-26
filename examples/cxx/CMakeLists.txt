# A C++23 program with libc++ and C++ exceptions for the NT 3.1 SDK
# toolchain: language and library features that need the exception runtime.
# The exit code is 0 if all checks passed.
cmake_minimum_required(VERSION 3.20)
project(cxx CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(cxx cxx.cpp)
