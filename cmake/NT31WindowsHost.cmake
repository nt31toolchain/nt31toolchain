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
# the embeddable Python of python.org for the import of the Microsoft SDK
# (nt31-sdk-import.cmd): the configuration downloads it and checks its
# SHA-256 checksum; NT31_WINDOWS_PYTHON_ZIP names a local copy instead.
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
string(REPLACE ";" "|" llvm_tools "${NT31_LLVM_TOOLS}")
# The table generators run on this host: those of the build of this host, if
# it has one; LLVM builds them itself if not.
set(native_tools)
if(NT31_LLVM_ROOT AND EXISTS ${NT31_LLVM_ROOT}/bin/llvm-tblgen)
  set(native_tools -DLLVM_NATIVE_TOOL_DIR=${NT31_LLVM_ROOT}/bin)
elseif(EXISTS ${CMAKE_BINARY_DIR}/llvm/bin/llvm-tblgen)
  set(native_tools -DLLVM_NATIVE_TOOL_DIR=${CMAKE_BINARY_DIR}/llvm/bin)
endif()
set(windows_launcher)
if(CMAKE_C_COMPILER_LAUNCHER)
  set(windows_launcher
    -DCMAKE_C_COMPILER_LAUNCHER=${CMAKE_C_COMPILER_LAUNCHER}
    -DCMAKE_CXX_COMPILER_LAUNCHER=${CMAKE_C_COMPILER_LAUNCHER})
endif()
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
    -DLLVM_ENABLE_PROJECTS=clang|lld
    -DLLVM_TARGETS_TO_BUILD=X86|Mips|PowerPC
    -DLLVM_EXPERIMENTAL_TARGETS_TO_BUILD=Alpha
    -DLLVM_DEFAULT_TARGET_TRIPLE=i686-pc-windows-msvc
    -DLLVM_INSTALL_TOOLCHAIN_ONLY=ON
    -DLLVM_TOOLCHAIN_TOOLS=${llvm_tools}
    -DLLVM_ENABLE_ASSERTIONS=OFF
    -DLLVM_INCLUDE_EXAMPLES=OFF
    -DLLVM_INCLUDE_TESTS=OFF
    -DLLVM_INCLUDE_BENCHMARKS=OFF
    -DLLVM_ENABLE_BINDINGS=OFF
    -DLLVM_ENABLE_ZLIB=OFF
    -DLLVM_ENABLE_ZSTD=OFF
    -DLLVM_ENABLE_LIBXML2=OFF
    -DCLANG_ENABLE_ARCMT=OFF
    -DCLANG_ENABLE_STATIC_ANALYZER=OFF
    -DCLANG_INCLUDE_TESTS=OFF
    ${native_tools}
    ${windows_launcher})

set(NT31_WINDOWS_PYTHON_URL "https://www.python.org/ftp/python/3.13.7/python-3.13.7-embed-amd64.zip"
  CACHE STRING "The embeddable package of Python (x86-64) for the import on a Windows host")
set(NT31_WINDOWS_PYTHON_SHA256 "f6cca216a359be84797cabb54149ce5e062afb16cc7567eb7fc51cacb2d86b65"
  CACHE STRING "The SHA-256 checksum of NT31_WINDOWS_PYTHON_URL")
set(NT31_WINDOWS_PYTHON_ZIP "" CACHE FILEPATH "A local copy of the embeddable package of Python (optional)")
set(windows_python ${NT31_WINDOWS_PYTHON_ZIP})
if(NOT windows_python)
  set(windows_python ${CMAKE_BINARY_DIR}/python-embed-amd64.zip)
  if(NOT EXISTS ${windows_python})
    file(DOWNLOAD ${NT31_WINDOWS_PYTHON_URL} ${windows_python}
      EXPECTED_HASH SHA256=${NT31_WINDOWS_PYTHON_SHA256} STATUS download_status)
    list(GET download_status 0 download_code)
    if(NOT download_code EQUAL 0)
      file(REMOVE ${windows_python})
      message(FATAL_ERROR "The embeddable Python was not downloaded (${download_status}): "
        "set NT31_WINDOWS_PYTHON_ZIP to a local copy of ${NT31_WINDOWS_PYTHON_URL}")
    endif()
  endif()
endif()
file(SHA256 ${windows_python} python_checksum)
if(NOT python_checksum STREQUAL NT31_WINDOWS_PYTHON_SHA256)
  message(FATAL_ERROR "${windows_python} does not have the checksum NT31_WINDOWS_PYTHON_SHA256")
endif()

# One section of the installer for each optional library.
set(windows_library_sections "")
foreach(library ${NT31_PACKAGE_LIBS})
  string(APPEND windows_library_sections "  Section \"${library}\"\n")
  foreach(target ${NT31_TARGETS})
    set(triple ${NT31_TRIPLE_${target}})
    string(APPEND windows_library_sections
      "    SetOutPath \"$INSTDIR\\ports\\${triple}\\${library}\"\n"
      "    File /r \"${windows_stage}/ports/${triple}/${library}/*.*\"\n")
  endforeach()
  string(APPEND windows_library_sections "  SectionEnd\n")
endforeach()
string(TOLOWER "${PROJECT_VERSION}" version)
set(windows_installer ${CMAKE_BINARY_DIR}/nt31-sdk-${version}-windows-x86_64-setup.exe)
configure_file(${CMAKE_CURRENT_LIST_DIR}/installer-windows.nsi.in ${CMAKE_BINARY_DIR}/installer-windows.nsi @ONLY)
add_custom_target(package-windows
  # The files of the package of this host, then the Windows programs in the
  # place of the programs of this host.
  COMMAND ${CMAKE_COMMAND} -DBUILD=${CMAKE_BINARY_DIR} -DSTAGE=${windows_stage}
          -DLLVM=${windows_llvm}/install -DSOURCE=${CMAKE_SOURCE_DIR} -DPYTHON=${windows_python}
          -P ${CMAKE_CURRENT_LIST_DIR}/StageWindowsHost.cmake
  COMMAND ${NT31_MAKENSIS} -V2 ${CMAKE_BINARY_DIR}/installer-windows.nsi
  DEPENDS llvm-windows ${NT31_SDK_COMPLETE}
  COMMENT "Making ${windows_installer}"
  USES_TERMINAL VERBATIM)
if(TARGET libs)
  add_dependencies(package-windows libs)
endif()
