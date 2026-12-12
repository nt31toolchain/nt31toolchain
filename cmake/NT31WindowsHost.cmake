# The toolchain for a Windows host (x86-64, Windows 10 and later): clang, lld
# and the LLVM tools as Windows programs, cross-built on this host with
# MinGW-w64, with the same libraries, headers and files as the package of
# this host, and an NSIS installer.
#
#   cmake ... -DNT31_HOST_WINDOWS=ON
#   cmake --build <build> --target package-windows
#
# The build host needs the MinGW-w64 compilers for x86-64 with POSIX threads
# (x86_64-w64-mingw32-gcc-posix, -g++-posix) and makensis. The package has
# the Python port for the import of the Microsoft SDK (nt31-sdk-import.cmd).
#
# The libraries of the targets are those that this build made with its own
# clang: they do not depend on the host. Only the programs are built again.
option(NT31_HOST_WINDOWS "Build the toolchain programs for a Windows host too (target package-windows)" OFF)
if(NOT NT31_HOST_WINDOWS)
  return()
endif()

find_program(NT31_MINGW_CC NAMES x86_64-w64-mingw32-gcc-posix x86_64-w64-mingw32-gcc REQUIRED
  DOC "The MinGW-w64 C compiler for the Windows host programs")
find_program(NT31_MINGW_CXX NAMES x86_64-w64-mingw32-g++-posix x86_64-w64-mingw32-g++ REQUIRED
  DOC "The MinGW-w64 C++ compiler for the Windows host programs")
find_program(NT31_MAKENSIS makensis REQUIRED DOC "makensis, for the installer of the Windows host package")

set(windows_llvm ${CMAKE_BINARY_DIR}/llvm-windows)
set(windows_stage ${CMAKE_BINARY_DIR}/sdk-windows)
ExternalProject_Add(llvm-windows
  SOURCE_DIR ${NT31_LLVM_SOURCE}/llvm
  BINARY_DIR ${windows_llvm}
  LIST_SEPARATOR |
  USES_TERMINAL_BUILD ON
  EXCLUDE_FROM_ALL ON
  CMAKE_ARGS
    -DCMAKE_BUILD_TYPE=Release
    -DCMAKE_SYSTEM_NAME=Windows
    -DCMAKE_SYSTEM_PROCESSOR=AMD64
    -DCMAKE_C_COMPILER=${NT31_MINGW_CC}
    -DCMAKE_CXX_COMPILER=${NT31_MINGW_CXX}
    -DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER
    # No DLL of the compiler beside the programs, and no symbol tables.
    "-DCMAKE_EXE_LINKER_FLAGS=-static -s"
    -DCMAKE_INSTALL_PREFIX=${windows_llvm}/install
    -DLLVM_HOST_TRIPLE=x86_64-w64-mingw32
    ${NT31_LLVM_PROGRAM_ARGS}
    ${NT31_NATIVE_TOOLS_ARGS}
    ${NT31_LAUNCHER_ARGS})
if(NT31_NATIVE_TOOLS_TARGET)
  ExternalProject_Add_StepDependencies(llvm-windows configure ${NT31_NATIVE_TOOLS_TARGET})
endif()

# The Python of the import: the CPython port for i686 with only the modules
# for sockets and TLS. Windows on x86-64 runs it as a 32-bit program.
if(NOT "i686" IN_LIST NT31_TARGETS)
  message(FATAL_ERROR "NT31_HOST_WINDOWS needs the target i686 for the Python of the SDK import")
endif()
set(windows_python ${CMAKE_BINARY_DIR}/python-windows)
ExternalProject_Add(python-windows
  DEPENDS ${NT31_SDK_COMPLETE}
  SOURCE_DIR ${CMAKE_SOURCE_DIR}/ports
  BINARY_DIR ${windows_python}
  CMAKE_ARGS -DNT31_SDK=${NT31_STAGE} -DNT31_TARGET=i686 -DNT31_PORTS=python -DNT31_PYTHON_MINIMAL=ON
  INSTALL_COMMAND ""
  EXCLUDE_FROM_ALL ON)

string(TOLOWER "${PROJECT_VERSION}" version)
set(windows_installer ${CMAKE_BINARY_DIR}/nt31-sdk-${version}-windows-x86_64-setup.exe)
nt31_host_installer_script(${CMAKE_BINARY_DIR}/installer-windows.nsi STAGE ${windows_stage}
  OUTPUT ${windows_installer} HOST_NAME "Windows x86-64" COMPRESSOR "/SOLID lzma")
add_custom_target(package-windows
  # The files of the package of this host, then the Windows programs in the
  # place of the programs of this host.
  COMMAND ${CMAKE_COMMAND} -DBUILD=${CMAKE_BINARY_DIR} -DSTAGE=${windows_stage}
          -DLLVM=${windows_llvm}/install -DSOURCE=${CMAKE_SOURCE_DIR} -DPYTHON=${windows_python}/dist/python
          -P ${CMAKE_CURRENT_LIST_DIR}/StageWindowsHost.cmake
  COMMAND ${NT31_MAKENSIS} -V2 ${CMAKE_BINARY_DIR}/installer-windows.nsi
  DEPENDS llvm-windows python-windows ${NT31_SDK_COMPLETE}
  COMMENT "Making ${windows_installer}"
  USES_TERMINAL VERBATIM)
if(TARGET libs)
  add_dependencies(package-windows libs)
endif()
