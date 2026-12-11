# CMake toolchain file of the NT 3.1 SDK toolchain.
#
#   cmake -DCMAKE_TOOLCHAIN_FILE=<prefix>/share/nt31/cmake/nt31-mipsel.cmake ...
#
# Use nt31-i686.cmake, nt31-mipsel.cmake, nt31-powerpcle.cmake or
# nt31-alpha.cmake, which set NT31_TARGET and include this file. Variables
# that a project or the command line can set:
#   NT31_CRT   "static" or "dll" (the default of CMake for Windows targets:
#              the DLL C runtime, crtdll.dll).
#   NT31_FIND_ROOT_PATH
#              directories with include/ and lib/ of libraries for the target
#   NT31_WINAPI
#              ON: the Windows API layer for all targets of the project (its
#              headers before those of the SDK, and its libraries)
#
# The file is not necessary for a simple project: CC=<triple>-clang is
# sufficient (see docs/using.md). It gives the Windows conventions (.exe,
# .lib, WIN32), the resource compiler and the search paths.
if(NOT NT31_TARGET)
  set(NT31_TARGET i686)
endif()
get_filename_component(NT31_PREFIX "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
if(NT31_TARGET STREQUAL "mipsel")
  set(NT31_TRIPLE mipsel-windows-msvc)
  set(CMAKE_SYSTEM_PROCESSOR mips)
elseif(NT31_TARGET STREQUAL "powerpcle")
  set(NT31_TRIPLE powerpcle-windows-msvc)
  set(CMAKE_SYSTEM_PROCESSOR ppc)
elseif(NT31_TARGET STREQUAL "alpha")
  set(NT31_TRIPLE alpha-windows-msvc)
  set(CMAKE_SYSTEM_PROCESSOR alpha)
else()
  set(NT31_TRIPLE i686-pc-windows-msvc)
  set(CMAKE_SYSTEM_PROCESSOR x86)
endif()

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_VERSION 3.51)
if(CMAKE_HOST_WIN32)
  set(_nt31_exe .exe)
else()
  set(_nt31_exe "")
endif()
set(CMAKE_C_COMPILER ${NT31_PREFIX}/bin/clang${_nt31_exe})
set(CMAKE_CXX_COMPILER ${NT31_PREFIX}/bin/clang++${_nt31_exe})
set(CMAKE_ASM_COMPILER ${NT31_PREFIX}/bin/clang${_nt31_exe})
set(CMAKE_C_COMPILER_TARGET ${NT31_TRIPLE})
set(CMAKE_CXX_COMPILER_TARGET ${NT31_TRIPLE})
set(CMAKE_ASM_COMPILER_TARGET ${NT31_TRIPLE})
set(CMAKE_RC_COMPILER ${NT31_PREFIX}/bin/llvm-rc${_nt31_exe})
# Strings of a resource script in the ANSI code page of Western Windows
# systems, as the resource compiler of Microsoft reads them there.
set(CMAKE_RC_FLAGS_INIT "/C 1252")
set(CMAKE_AR ${NT31_PREFIX}/bin/llvm-ar${_nt31_exe} CACHE FILEPATH "")
set(CMAKE_RANLIB ${NT31_PREFIX}/bin/llvm-ranlib${_nt31_exe} CACHE FILEPATH "")
set(CMAKE_NM ${NT31_PREFIX}/bin/llvm-nm${_nt31_exe} CACHE FILEPATH "")
set(CMAKE_MT ${NT31_PREFIX}/bin/llvm-mt${_nt31_exe} CACHE FILEPATH "")

if(NT31_CRT STREQUAL "static")
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
elseif(NT31_CRT STREQUAL "dll")
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
endif()
if(NT31_WINAPI)
  foreach(lang C CXX RC)
    set(CMAKE_${lang}_STANDARD_INCLUDE_DIRECTORIES ${NT31_PREFIX}/include/nt31/winapi)
  endforeach()
  if(NT31_CRT STREQUAL "static")
    set(_nt31_winapi nt31_winapi_static)
  else()
    set(_nt31_winapi nt31_winapi)
  endif()
  if(NOT CMAKE_EXE_LINKER_FLAGS_INIT MATCHES "nt31_winapi")
    foreach(kind EXE SHARED MODULE)
      string(APPEND CMAKE_${kind}_LINKER_FLAGS_INIT
        " -L${NT31_PREFIX}/lib/nt31/${NT31_TRIPLE}/winapi -l${_nt31_winapi} -ladvapi32 -luser32 -lgdi32")
    endforeach()
  endif()
endif()
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES NT31_TARGET NT31_CRT NT31_FIND_ROOT_PATH NT31_WINAPI)
set(NT31_PREFIX ${NT31_PREFIX} CACHE INTERNAL "The directory of the NT 3.1 SDK toolchain")
set(NT31_TRIPLE ${NT31_TRIPLE} CACHE INTERNAL "The target triple")

# include(NT31WinAPI) and other modules of the SDK.
list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_LIST_DIR})

# Where find_library and find_path look: the directories of
# NT31_FIND_ROOT_PATH (a list; for libraries that a project built for the
# target), then the libraries that are installed with the SDK
# (<prefix>/ports/<triple>/<name>, each with include and lib).
file(GLOB _nt31_libraries LIST_DIRECTORIES true ${NT31_PREFIX}/ports/${NT31_TRIPLE}/*)
set(CMAKE_FIND_ROOT_PATH ${NT31_FIND_ROOT_PATH} ${_nt31_libraries})
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
