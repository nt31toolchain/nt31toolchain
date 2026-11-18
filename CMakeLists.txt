# The NT 3.1 SDK toolchain: clang and lld for i686-pc-windows-msvc and
# mipsel-windows-msvc with the Microsoft Windows NT 3.1 SDK, the run-time
# libraries, and an installation that programs can be built with.
#
#   cmake -G Ninja -S . -B build "-DNT31_SDK_DIRS=<MSTOOLS of the SDK>[;<more>]"
#   cmake --build build                 # the SDK in build/sdk
#   cmake --build build --target check  # the tests (see tests/README.md)
#   cmake --build build --target package
#
# See docs/building.md for the options and docs/using.md for the result.
cmake_minimum_required(VERSION 3.20)
project(nt31-toolchain VERSION 0.1.0 LANGUAGES NONE
  DESCRIPTION "clang/lld toolchain for the Microsoft Windows NT 3.1 SDK"
  HOMEPAGE_URL "")

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)
include(ExternalProject)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(NT31_SDK_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/mstools" CACHE STRING
  "The SDK and compiler directories for the SDK import (not a part of this repository): the Windows NT 3.1 SDK (MSTOOLS, necessary), optional the Windows NT 3.1 SDK for Alpha AXP (MSTOOLS), the Win32 SDK for Windows NT 3.51 (MSTOOLS) and Visual C++ (MSDEV); see sdk-import/nt31_sdk_import.py")
set(NT31_LLVM_ROOT "" CACHE PATH
  "A build or an installation of the LLVM of this repository; empty: build llvm-project")
set(NT31_SDK_DOWNLOAD "" CACHE STRING
  "Images of SDKs to take from archive.org in addition to NT31_SDK_DIRS: recommended or a list of nt31sdk, nt31alpha, nt351sdk (see nt31-sdk-import --help); empty: none")
option(NT31_VERIFY_SDK "Compare the SDK files with the lists of known files (other files: a warning)" ON)
option(NT31_BUILD_WINAPI "Build the library with the functions of later Windows versions" ON)
option(NT31_BUILD_EXAMPLES "Build the examples with the finished SDK" OFF)
option(NT31_BUILD_TESTS "Build the tests with the finished SDK; the target check runs them" OFF)

# The Microsoft SDK is necessary and is not distributed with the toolchain.
# The import program examines the directories (names in upper or lower
# case, and the checksums of the files with NT31_VERIFY_SDK) and tells
# which targets and C runtimes they give.
# NT31_SDK_SOURCES: the arguments of the SDK import (also for
# NT31SdkFiles.cmake). The default directory counts only if it is there.
set(NT31_SDK_SOURCES)
foreach(directory ${NT31_SDK_DIRS})
  if(EXISTS "${directory}" OR NOT NT31_SDK_DOWNLOAD)
    list(APPEND NT31_SDK_SOURCES "${directory}")
  endif()
endforeach()
if(NT31_SDK_DOWNLOAD)
  string(REPLACE ";" "," download "${NT31_SDK_DOWNLOAD}")
  list(PREPEND NT31_SDK_SOURCES --download ${download} --sources ${CMAKE_BINARY_DIR}/msdk-sources)
endif()
set(sdk_check ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/sdk-import/nt31_sdk_import.py
  --check --quiet --cmake-summary)
if(NOT NT31_VERIFY_SDK)
  list(APPEND sdk_check --no-verify)
endif()
execute_process(COMMAND ${sdk_check} ${NT31_SDK_SOURCES}
  RESULT_VARIABLE sdk_result OUTPUT_VARIABLE sdk_report ERROR_VARIABLE sdk_error)
if(NOT sdk_result EQUAL 0)
  message(FATAL_ERROR
    "The Microsoft SDK was not found in \"${NT31_SDK_DIRS}\":\n"
    "${sdk_error}\n"
    "The toolchain is built with the headers and libraries of the Windows NT 3.1 SDK, and the SDK "
    "is not a part of this repository. Set NT31_SDK_DIRS to the directory MSTOOLS of the SDK "
    "CD-ROM (the one with the directories H and LIB), and optional more SDK or compiler "
    "directories, for example:\n"
    "  cmake \"-DNT31_SDK_DIRS=/media/cdrom/MSTOOLS;/media/sdk351/MSTOOLS\" ...\n"
    "or take the images from archive.org: cmake -DNT31_SDK_DOWNLOAD=recommended ...")
elseif(sdk_error)
  message(WARNING "${sdk_error}")
endif()
string(REGEX MATCH "NT31_AVAILABLE_TARGETS=([^\n]*)" _ "${sdk_report}")
set(NT31_AVAILABLE_TARGETS "${CMAKE_MATCH_1}")
string(REGEX MATCH "NT31_STATIC_CRT_TARGETS=([^\n]*)" _ "${sdk_report}")
set(NT31_STATIC_CRT_TARGETS "${CMAKE_MATCH_1}")
string(REGEX REPLACE "\nNT31_[A-Z_]+=[^\n]*" "" sdk_report "${sdk_report}")
message(STATUS "SDK import:\n${sdk_report}")
set(NT31_TARGETS "${NT31_AVAILABLE_TARGETS}" CACHE STRING "The target processors: i686, mipsel, powerpcle, alpha")
foreach(target ${NT31_TARGETS})
  if(NOT target IN_LIST NT31_AVAILABLE_TARGETS)
    message(FATAL_ERROR "NT31_TARGETS: the SDK import has nothing for ${target} (see the report above)")
  endif()
endforeach()

# The installation is put together in this directory during the build;
# "install" and "package" copy it.
set(NT31_STAGE ${CMAKE_BINARY_DIR}/sdk)
set(NT31_LLVM_SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/llvm-project)
if(NOT EXISTS ${NT31_LLVM_SOURCE}/llvm/CMakeLists.txt)
  message(FATAL_ERROR "llvm-project is empty: run \"git submodule update --init llvm-project\"")
endif()
if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/third_party/openlibm/src/s_rint.c)
  message(FATAL_ERROR "third_party/openlibm is empty: run \"git submodule update --init third_party/openlibm\"")
endif()

include(NT31Targets)
include(NT31LLVM)
include(NT31SdkFiles)
include(NT31Runtime)
if(NT31_BUILD_WINAPI)
  include(NT31WinAPI)
  set(sdk_libraries winapi)
else()
  set(sdk_libraries runtime)
endif()
# The list of the header names, with the headers that the steps above
# installed after the import of the Microsoft SDK.
add_custom_target(header-map ALL
  COMMAND ${Python3_EXECUTABLE} ${NT31_STAGE}/share/nt31/sdk-import/nt31_sdk_import.py
          --prefix ${NT31_STAGE} --header-map
  DEPENDS ${sdk_libraries}
  VERBATIM)
set(NT31_SDK_COMPLETE header-map)
include(NT31Libs)

# docs/api-coverage.md: the functions of the Windows API that the SDK has,
# compared with later Windows versions. NT31_WIN32JSON_DIR is a copy of
# https://github.com/marlersoft/win32json.
set(NT31_WIN32JSON_DIR "" CACHE PATH "The win32json data, for the target api-coverage")
if(NT31_WIN32JSON_DIR)
  add_custom_target(api-coverage
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/api_coverage.py --sdk ${NT31_STAGE}
            --metadata ${NT31_WIN32JSON_DIR}/api --winapi ${CMAKE_SOURCE_DIR}/winapi/api
            --output ${CMAKE_SOURCE_DIR}/docs/api-coverage.md
    DEPENDS ${NT31_SDK_COMPLETE}
    VERBATIM)
endif()
include(NT31Check)
include(NT31Install)
include(NT31WindowsHost)
