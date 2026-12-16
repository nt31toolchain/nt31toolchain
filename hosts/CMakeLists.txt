# The toolchain for a Windows host: clang, lld and the LLVM tools as
# programs for NT31_HOST, with the files of an installed Linux package
# (NT31_SDK, with its libraries and the imported Microsoft SDK), the Python
# port for the SDK import and an installer of the NSIS port.
#
#   cmake -G Ninja -S hosts -B build/host-mipsel -DNT31_SDK=<prefix> -DNT31_HOST=mipsel
#   cmake --build build/host-mipsel    # nt31-sdk-<version>-nt3-mips-setup.exe
#
# NT31_HOST: windows-x86_64 (Windows 10 and later, built with MinGW-w64), or
# i686, mipsel, powerpcle, alpha (Windows NT 3.1 and later, PowerPC 3.51,
# built with the toolchain, its static C runtime and winapi/).
cmake_minimum_required(VERSION 3.20)
project(nt31-hosts LANGUAGES NONE)
include(ExternalProject)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(source ${CMAKE_CURRENT_SOURCE_DIR}/..)
list(APPEND CMAKE_MODULE_PATH ${source}/cmake)
include(NT31LLVMOptions)

set(NT31_SDK "" CACHE PATH
  "The installed Linux package of the toolchain, with its libraries and the imported Microsoft SDK")
set(NT31_HOST "" CACHE STRING "The host: windows-x86_64, i686, mipsel, powerpcle or alpha")
if(NOT EXISTS "${NT31_SDK}/share/nt31/VERSION" OR NOT EXISTS "${NT31_SDK}/msdk/include")
  message(FATAL_ERROR "NT31_SDK must be an installation of the Linux package with the imported "
    "Microsoft SDK; \"${NT31_SDK}\" is not one.")
endif()
file(STRINGS ${NT31_SDK}/share/nt31/VERSION version LIMIT_COUNT 1)

set(llvm_args)
if(NT31_HOST STREQUAL "windows-x86_64")
  set(host_name "Windows x86-64")
  set(package windows-x86_64)
  set(python_target i686)
  set(nsis_target "")
  find_program(NT31_MINGW_CC NAMES x86_64-w64-mingw32-gcc-posix x86_64-w64-mingw32-gcc REQUIRED)
  find_program(NT31_MINGW_CXX NAMES x86_64-w64-mingw32-g++-posix x86_64-w64-mingw32-g++ REQUIRED)
  list(APPEND llvm_args
    -DCMAKE_SYSTEM_NAME=Windows
    -DCMAKE_SYSTEM_PROCESSOR=AMD64
    -DCMAKE_C_COMPILER=${NT31_MINGW_CC}
    -DCMAKE_CXX_COMPILER=${NT31_MINGW_CXX}
    -DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER
    # No DLL of the compiler beside the programs, and no symbol tables.
    "-DCMAKE_EXE_LINKER_FLAGS=-static -s"
    -DLLVM_HOST_TRIPLE=x86_64-w64-mingw32
    -DLLVM_DEFAULT_TARGET_TRIPLE=i686-pc-windows-msvc)
else()
  if(NT31_HOST STREQUAL "i686")
    set(arch i386)
    set(triple i686-pc-windows-msvc)
    set(host_name "Windows NT, Intel 386")
  elseif(NT31_HOST STREQUAL "mipsel")
    set(arch mips)
    set(triple mipsel-windows-msvc)
    set(host_name "Windows NT, MIPS")
  elseif(NT31_HOST STREQUAL "powerpcle")
    set(arch ppc)
    set(triple powerpcle-windows-msvc)
    set(host_name "Windows NT, PowerPC")
    # clang has more global symbols than the 64 KB TOC of a PowerPC image
    # can address.
    list(APPEND llvm_args -DCMAKE_C_FLAGS=-mcmodel=large -DCMAKE_CXX_FLAGS=-mcmodel=large)
  elseif(NT31_HOST STREQUAL "alpha")
    set(arch alpha)
    set(triple alpha-windows-msvc)
    set(host_name "Windows NT, Alpha")
  else()
    message(FATAL_ERROR "NT31_HOST must be windows-x86_64, i686, mipsel, powerpcle or alpha")
  endif()
  if(NOT EXISTS ${NT31_SDK}/msdk/lib/${arch}/libcmt.lib)
    message(FATAL_ERROR "NT31_HOST ${NT31_HOST} needs the static C runtime of that processor in the SDK "
      "import (PowerPC: the Win32 SDK for Windows NT 3.51 or Visual C++ 4.0; Alpha: the SDK for Alpha AXP)")
  endif()
  set(package nt3-${arch})
  set(python_target ${NT31_HOST})
  set(nsis_target ${arch}-unicode)
  if(NT31_HOST STREQUAL "i686")
    set(nsis_target x86-unicode)
  endif()
  list(APPEND llvm_args
    -DCMAKE_TOOLCHAIN_FILE=${NT31_SDK}/share/nt31/cmake/nt31-${NT31_HOST}.cmake
    -DNT31_CRT=static
    -DNT31_WINAPI=ON
    -DLLVM_HOST_TRIPLE=${triple}
    # Without --target, clang makes programs for the processor it runs on.
    -DLLVM_DEFAULT_TARGET_TRIPLE=${triple})
endif()

# LLVM builds the table generators for the build machine itself.
set(llvm ${CMAKE_BINARY_DIR}/llvm)
ExternalProject_Add(llvm
  SOURCE_DIR ${source}/llvm-project/llvm
  BINARY_DIR ${llvm}
  LIST_SEPARATOR |
  USES_TERMINAL_BUILD ON
  CMAKE_ARGS
    -DCMAKE_BUILD_TYPE=Release
    -DCMAKE_INSTALL_PREFIX=${llvm}/install
    ${llvm_args}
    ${NT31_LLVM_PROGRAM_ARGS}
    ${NT31_LAUNCHER_ARGS})

# The Python of the import: the CPython port with only the modules for
# sockets, TLS and ctypes (i686 on x86-64 Windows). NSIS: makensis for this
# build host and the stubs for all targets.
foreach(port python nsis)
  set(target ${python_target})
  if(port STREQUAL "nsis")
    set(target i686)
  endif()
  ExternalProject_Add(${port}
    SOURCE_DIR ${source}/ports
    BINARY_DIR ${CMAKE_BINARY_DIR}/${port}
    CMAKE_ARGS -DNT31_SDK=${NT31_SDK} -DNT31_TARGET=${target} -DNT31_PORTS=${port}
               -DNT31_PYTHON_MINIMAL=ON
    INSTALL_COMMAND "")
endforeach()

# The installer script: one section for each library of the package.
set(stage ${CMAKE_BINARY_DIR}/stage)
set(installer ${CMAKE_BINARY_DIR}/nt31-sdk-${version}-${package}-setup.exe)
set(installer_target_line "")
if(nsis_target)
  set(installer_target_line "Target ${nsis_target}")
endif()
set(installer_library_sections "")
file(GLOB library_dirs LIST_DIRECTORIES true ${NT31_SDK}/ports/*/*)
set(libraries)
foreach(dir ${library_dirs})
  get_filename_component(name ${dir} NAME)
  list(APPEND libraries ${name})
endforeach()
list(REMOVE_DUPLICATES libraries)
list(SORT libraries)
foreach(library ${libraries})
  string(APPEND installer_library_sections "  Section \"${library}\"\n")
  file(GLOB triples LIST_DIRECTORIES true RELATIVE ${NT31_SDK}/ports ${NT31_SDK}/ports/*/${library})
  foreach(entry ${triples})
    get_filename_component(triple_dir ${entry} DIRECTORY)
    string(APPEND installer_library_sections
      "    SetOutPath \"$INSTDIR\\ports\\${triple_dir}\\${library}\"\n"
      "    File /r \"${stage}/ports/${triple_dir}/${library}/*.*\"\n")
  endforeach()
  string(APPEND installer_library_sections "  SectionEnd\n")
endforeach()
set(nsis ${CMAKE_BINARY_DIR}/nsis/dist/nsis)
set(uninstall_icon ${CMAKE_BINARY_DIR}/uninstall.ico)
# clang++ and the names <triple>-clang and <triple>-clang++ of the Linux
# package: links to clang.exe, by which clang selects the mode and target.
file(GLOB clang_names RELATIVE ${NT31_SDK}/bin ${NT31_SDK}/bin/*-clang ${NT31_SDK}/bin/*-clang++)
if(NOT clang_names)
  message(FATAL_ERROR "${NT31_SDK}/bin has no <triple>-clang programs")
endif()
list(APPEND clang_names clang++)
set(installer_link_lines "")
foreach(name ${clang_names})
  string(APPEND installer_link_lines "  \${LinkMake} \"$INSTDIR\\bin\" \"clang.exe\" \"${name}.exe\"\n")
endforeach()
# Windows NT 3.51 for PowerPC stops (bug check 0xC000021A) at the end of an
# installer whose icon has only 32-bit images.
set(installer_icon ${stage}/share/nt31/nt31.ico)
configure_file(installer.nsi.in installer.nsi @ONLY)

add_custom_target(installer ALL
  COMMAND ${CMAKE_COMMAND} -DSDK=${NT31_SDK} -DSTAGE=${stage} -DLLVM=${llvm}/install -DSOURCE=${source}
          -DPYTHON=${CMAKE_BINARY_DIR}/python/dist/python -P ${CMAKE_CURRENT_SOURCE_DIR}/StageHost.cmake
  # The icon of the installer and of the command prompt items, with the
  # 16-colour images of Windows NT 3.x.
  COMMAND ${Python3_EXECUTABLE} ${source}/ports/cmake/nt3_icon.py ${source}/cmake/nt31-toolchain.ico
          ${installer_icon}
  COMMAND ${Python3_EXECUTABLE} ${source}/ports/cmake/nt3_icon.py
          ${nsis}/Contrib/Graphics/Icons/modern-uninstall.ico ${uninstall_icon}
  COMMAND ${CMAKE_COMMAND} -E env NSISDIR=${nsis} ${nsis}/makensis -V2 ${CMAKE_BINARY_DIR}/installer.nsi
  DEPENDS llvm python nsis
  COMMENT "Making ${installer}"
  USES_TERMINAL VERBATIM)
