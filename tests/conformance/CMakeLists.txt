# The single-file programs of the LLVM test-suite (third_party/llvm-test-suite,
# directory SingleSource: unit tests, regression tests with the C torture
# tests of GCC, small benchmarks) for a target of the NT 3.1 SDK toolchain.
#
#   cmake -G Ninja -S tests/conformance -B build-conformance \
#     -DCMAKE_TOOLCHAIN_FILE=<prefix>/share/nt31/cmake/nt31-mipsel.cmake \
#     -DCMAKE_BUILD_TYPE=Release
#   cmake --build build-conformance -- -k 0
#
# This file is in the place of the top-level CMakeLists.txt of the
# test-suite, which is for a compiler with the options of the Microsoft
# compiler or for a POSIX system; it uses the modules and the directory
# lists of the test-suite as they are. Each program gets a file
# <program>.exe.test with its command and its check; conformance.py reads
# them. See README.md.
cmake_minimum_required(VERSION 3.20)
# Before project(): it would make the default Debug, as for the Microsoft
# compiler.
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "The build type")
endif()
project(nt31-conformance C CXX)
include(CheckSymbolExists)

get_filename_component(default_suite ${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/llvm-test-suite ABSOLUTE)
set(NT31_TEST_SUITE ${default_suite} CACHE PATH "The LLVM test-suite (with the directory SingleSource)")
if(NOT EXISTS ${NT31_TEST_SUITE}/SingleSource/CMakeLists.txt)
  message(FATAL_ERROR "NT31_TEST_SUITE: ${NT31_TEST_SUITE} has no directory SingleSource. Run:\n"
    "  git submodule update --init --depth 1 third_party/llvm-test-suite")
endif()

# The settings that the top-level file of the test-suite makes.
add_definitions(-DNDEBUG -w)
list(APPEND CMAKE_MODULE_PATH ${NT31_TEST_SUITE}/cmake ${NT31_TEST_SUITE}/cmake/modules)
set(TEST_SUITE_RUN_TYPE train)
set(TEST_SUITE_COLLECT_CODE_SIZE OFF)
set(TARGET_OS Windows)
set(ENDIAN little)
set(FP_IGNOREWHITESPACE ON)
set(FPCMP fpcmp-target)
if(NT31_TARGET STREQUAL "mipsel")
  set(ARCH Mips)
  set(MIPS_IS_MIPS16_ENABLED OFF)
  set(MIPS_IS_MIPS64_ENABLED OFF)
elseif(NT31_TARGET STREQUAL "powerpcle")
  # Not "PowerPC": that adds the AltiVec programs, and the processors of
  # Windows NT (601 to 604) have no AltiVec.
  set(ARCH PowerPC-NT)
elseif(NT31_TARGET STREQUAL "alpha")
  # The test-suite has no lists for Alpha; the C torture tests are added
  # below, as for PowerPC.
  set(ARCH Alpha-NT)
else()
  set(ARCH x86)
  set(X86CPU_ARCH unknown)
endif()
# The programs that the test-suite runs beside a test are host tools of
# conformance.py here.
foreach(tool HashProgramOutput.sh timeit timeit-target fpcmp fpcmp-target litsupport)
  add_custom_target(build-${tool})
endforeach()
include(TestSuite)
include(SingleMultiSource)

add_subdirectory(${NT31_TEST_SUITE}/SingleSource SingleSource)
# The test-suite has the C torture tests of GCC only for the processors in
# SingleSource/Regression/C/CMakeLists.txt.
if(ARCH STREQUAL "PowerPC-NT" OR ARCH STREQUAL "Alpha-NT")
  add_subdirectory(${NT31_TEST_SUITE}/SingleSource/Regression/C/gcc-c-torture
                   SingleSource/Regression/C/gcc-c-torture)
endif()

# The program that runs the tests on the target system.
add_executable(runtests runtests.c)
