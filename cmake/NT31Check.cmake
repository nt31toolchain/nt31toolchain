# The tests and the examples: projects for the finished SDK, built with its
# CMake toolchain files.
#   NT31_BUILD_TESTS     tests/ for each target and C runtime; the target
#                        "check" runs them with CTest
#   NT31_BUILD_EXAMPLES  examples/
# The target "conformance" (not part of "all") builds tests/conformance, the
# programs of the LLVM test-suite with the C torture tests of GCC, for each
# target in conformance-<target>/stage, ready for runtests.exe on a target
# system (see tests/conformance/README.md). It needs the submodule
# third_party/llvm-test-suite.
# A test runs on a target system. NT31_TEST_LAUNCHER_<target> is the program
# that does this (see tools/test-launcher-*.sh); without it the tests of
# that target are built and not run.
find_program(NT31_WINE wine)
if(NT31_WINE)
  set(default_launcher_i686 ${CMAKE_SOURCE_DIR}/tools/test-launcher-wine.sh)
else()
  set(default_launcher_i686 "")
endif()
set(NT31_TEST_LAUNCHER_i686 "${default_launcher_i686}" CACHE STRING
  "Program that runs an i386 test program (default: Wine, if it is installed)")
set(NT31_TEST_LAUNCHER_mipsel "" CACHE STRING
  "Program that runs a MIPS test program, for example tools/test-launcher-ssh.sh")
set(NT31_TEST_LAUNCHER_powerpcle "" CACHE STRING
  "Program that runs a PowerPC test program, for example tools/test-launcher-ssh.sh")
set(NT31_TEST_LAUNCHER_alpha "" CACHE STRING
  "Program that runs an Alpha test program, for example tools/test-launcher-ssh.sh")


if(NT31_BUILD_TESTS)
  set(check_commands)
  set(test_projects)
  foreach(target ${NT31_TARGETS})
    foreach(crt ${NT31_CRTS_${target}})
      # A target without a static C runtime in the SDK import.
      if(crt STREQUAL "static" AND NOT target IN_LIST NT31_STATIC_CRT_TARGETS)
        continue()
      endif()
      set(name tests-${target}-${crt})
      ExternalProject_Add(${name}
        DEPENDS ${NT31_SDK_COMPLETE}
        SOURCE_DIR ${CMAKE_SOURCE_DIR}/tests
        BINARY_DIR ${CMAKE_BINARY_DIR}/${name}
        CMAKE_ARGS
          -DCMAKE_TOOLCHAIN_FILE=${NT31_STAGE}/share/nt31/cmake/nt31-${target}.cmake
          -DNT31_CRT=${crt}
          "-DNT31_TEST_LAUNCHER=${NT31_TEST_LAUNCHER_${target}}"
        INSTALL_COMMAND ""
        BUILD_ALWAYS ON)
      list(APPEND test_projects ${name})
      if(NT31_TEST_LAUNCHER_${target})
        list(APPEND check_commands
          COMMAND ${CMAKE_COMMAND} -E echo "== ${target}, C runtime: ${crt}"
          COMMAND ${CMAKE_CTEST_COMMAND} --test-dir ${CMAKE_BINARY_DIR}/${name} --output-on-failure)
      else()
        list(APPEND check_commands
          COMMAND ${CMAKE_COMMAND} -E echo
                  "== ${target}, C runtime: ${crt}: not run, NT31_TEST_LAUNCHER_${target} is not set")
      endif()
    endforeach()
  endforeach()
  # One after the other: a target system runs one test at a time.
  add_custom_target(check ${check_commands} DEPENDS ${test_projects} USES_TERMINAL VERBATIM)
endif()

set(NT31_TEST_SUITE_DIR "${CMAKE_SOURCE_DIR}/third_party/llvm-test-suite" CACHE PATH
  "The LLVM test-suite (with the directory SingleSource), for the target conformance")
if(EXISTS ${NT31_TEST_SUITE_DIR}/SingleSource)
  set(conformance_projects)
  foreach(target ${NT31_TARGETS})
    set(crt dll)
    if(target IN_LIST NT31_STATIC_CRT_TARGETS)
      set(crt static)
    endif()
    ExternalProject_Add(conformance-${target}
      DEPENDS ${NT31_SDK_COMPLETE}
      SOURCE_DIR ${CMAKE_SOURCE_DIR}/tests/conformance
      BINARY_DIR ${CMAKE_BINARY_DIR}/conformance-${target}
      CMAKE_ARGS
        -DCMAKE_TOOLCHAIN_FILE=${NT31_STAGE}/share/nt31/cmake/nt31-${target}.cmake
        -DNT31_CRT=${crt}
        -DNT31_TEST_SUITE=${NT31_TEST_SUITE_DIR}
      BUILD_COMMAND ${CMAKE_COMMAND} -DBUILD=<BINARY_DIR> -DPYTHON=${Python3_EXECUTABLE}
                    -DSCRIPT=${CMAKE_SOURCE_DIR}/tests/conformance/conformance.py
                    -P ${CMAKE_SOURCE_DIR}/cmake/NT31Conformance.cmake
      INSTALL_COMMAND ""
      EXCLUDE_FROM_ALL ON
      BUILD_ALWAYS ON)
    list(APPEND conformance_projects conformance-${target})
  endforeach()
  add_custom_target(conformance DEPENDS ${conformance_projects})
endif()

if(NT31_BUILD_EXAMPLES)
  # The sample of the Windows NT 3.1 SDK: in the first SDK directory (the
  # files from an image do not have it).
  list(GET NT31_SDK_DIRS 0 example_mstools)
  set(example_projects)
  foreach(target ${NT31_TARGETS})
    ExternalProject_Add(examples-${target}
      DEPENDS ${NT31_SDK_COMPLETE}
      SOURCE_DIR ${CMAKE_SOURCE_DIR}/examples
      BINARY_DIR ${CMAKE_BINARY_DIR}/examples-${target}
      CMAKE_ARGS
        -DCMAKE_TOOLCHAIN_FILE=${NT31_STAGE}/share/nt31/cmake/nt31-${target}.cmake
        -DNT31_MSTOOLS_DIR=${example_mstools}
      INSTALL_COMMAND ""
      BUILD_ALWAYS ON)
    list(APPEND example_projects examples-${target})
  endforeach()
  add_custom_target(examples ALL DEPENDS ${example_projects})
endif()
