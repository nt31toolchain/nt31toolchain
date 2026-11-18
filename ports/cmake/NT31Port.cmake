# Common settings and functions for the port files (ports/*/*/port.cmake).
#
# Variables for a port file:
#   NT31_TRIPLE, NT31_TARGET   the target
#   NT31_CC, NT31_CXX          the compiler commands, with the DLL C runtime
#   NT31_PORT_CRT              that C runtime: dll or static
#   NT31_PREFIX_<port>         where a library port is installed (include,
#                              lib, bin); each has its own directory, so
#                              that a package can have it as a component
#   NT31_DIST                  where the applications put their results
#   NT31_CMAKE_ARGS            arguments for a port with a CMake build
#                              (without CMAKE_INSTALL_PREFIX)
#   NT31_WINAPI_C_FLAGS, NT31_WINAPI_CMAKE_ARGS
#                              for a CMake port that needs winapi/
#   NT31_ENV                   "cmake -E env ..." with the tools of the SDK in
#                              PATH; put it before a command
#   NT31_JOBS                  number of parallel jobs for make
#   NT31_COMPILER_LAUNCHER     ccache, if CMAKE_C_COMPILER_LAUNCHER names it
#                              (it is in NT31_CC and NT31_CMAKE_ARGS already)
if(NOT EXISTS "${NT31_SDK}/bin/clang" OR NOT EXISTS "${NT31_SDK}/msdk/include/sdk/windows.h")
  message(FATAL_ERROR
    "NT31_SDK must be the directory of an NT 3.1 SDK toolchain with the imported Microsoft SDK "
    "(bin/clang and msdk/); \"${NT31_SDK}\" is not one.")
endif()
if(NT31_TARGET STREQUAL "i686")
  set(NT31_TRIPLE i686-pc-windows-msvc)
  set(NT31_ARCH i386)
elseif(NT31_TARGET STREQUAL "mipsel")
  set(NT31_TRIPLE mipsel-windows-msvc)
  set(NT31_ARCH mips)
elseif(NT31_TARGET STREQUAL "powerpcle")
  set(NT31_TRIPLE powerpcle-windows-msvc)
  set(NT31_ARCH ppc)
elseif(NT31_TARGET STREQUAL "alpha")
  set(NT31_TRIPLE alpha-windows-msvc)
  set(NT31_ARCH alpha)
else()
  message(FATAL_ERROR "NT31_TARGET must be i686, mipsel, powerpcle or alpha")
endif()
set(NT31_PORT_CRT dll)

# A compiler launcher (ccache) is given in the usual way of CMake: the
# variable or the environment variable CMAKE_C_COMPILER_LAUNCHER. It is
# passed on to each port, in the form that its build system takes.
if(NOT CMAKE_C_COMPILER_LAUNCHER AND DEFINED ENV{CMAKE_C_COMPILER_LAUNCHER})
  set(CMAKE_C_COMPILER_LAUNCHER $ENV{CMAKE_C_COMPILER_LAUNCHER})
endif()
set(NT31_COMPILER_LAUNCHER "${CMAKE_C_COMPILER_LAUNCHER}")
set(launcher_prefix "")
if(NT31_COMPILER_LAUNCHER)
  set(launcher_prefix "${NT31_COMPILER_LAUNCHER} ")
endif()
set(NT31_CC "${launcher_prefix}${NT31_SDK}/bin/${NT31_TRIPLE}-clang -fms-runtime-lib=${NT31_PORT_CRT}")
set(NT31_CXX "${launcher_prefix}${NT31_SDK}/bin/${NT31_TRIPLE}-clang++ -fms-runtime-lib=${NT31_PORT_CRT}")
set(NT31_LIBRARY_PORTS zlib bzip2 xz zstd libpng libjpeg tcl tk openssl sqlite libffi libvncserver sdl3 iniparser curl pcre2 freetype)
set(NT31_PREFIX_ROOT ${CMAKE_BINARY_DIR}/prefix)
set(find_roots)
foreach(port ${NT31_LIBRARY_PORTS})
  set(NT31_PREFIX_${port} ${NT31_PREFIX_ROOT}/${port})
  list(APPEND find_roots ${NT31_PREFIX_${port}})
endforeach()
# A list as one argument of ExternalProject_Add.
string(REPLACE ";" "$<SEMICOLON>" find_roots "${find_roots}")
set(NT31_DIST ${CMAKE_BINARY_DIR}/dist)
set(NT31_WINAPI_INCLUDE ${NT31_SDK}/include/nt31/winapi)
ProcessorCount(NT31_JOBS)
if(NT31_JOBS EQUAL 0)
  set(NT31_JOBS 4)
endif()
set(NT31_ENV ${CMAKE_COMMAND} -E env "PATH=${NT31_SDK}/bin:$ENV{PATH}")
set(NT31_CMAKE_ARGS
  -DCMAKE_TOOLCHAIN_FILE=${NT31_SDK}/share/nt31/cmake/nt31-${NT31_TARGET}.cmake
  -DNT31_CRT=${NT31_PORT_CRT}
  -DCMAKE_BUILD_TYPE=Release
  -DNT31_FIND_ROOT_PATH=${find_roots}
  -DCMAKE_PREFIX_PATH=/)
if(NT31_COMPILER_LAUNCHER)
  list(APPEND NT31_CMAKE_ARGS
    -DCMAKE_C_COMPILER_LAUNCHER=${NT31_COMPILER_LAUNCHER}
    -DCMAKE_CXX_COMPILER_LAUNCHER=${NT31_COMPILER_LAUNCHER})
endif()

# For a port with a CMake build that uses functions of later systems without
# a change of its source: the headers and the library of winapi/ for all its
# files and programs. Append NT31_WINAPI_C_FLAGS to CMAKE_C_FLAGS.
set(NT31_WINAPI_C_FLAGS "-isystem ${NT31_WINAPI_INCLUDE}")
set(nt31_winapi_libraries "-L${NT31_SDK}/lib/nt31/${NT31_TRIPLE}/winapi -lnt31_winapi -ladvapi32 -luser32 -lgdi32 -lkernel32")
set(NT31_WINAPI_CMAKE_ARGS
  "-DCMAKE_RC_FLAGS=/C 1252 -I ${NT31_WINAPI_INCLUDE}"
  "-DCMAKE_C_STANDARD_LIBRARIES=${nt31_winapi_libraries}"
  "-DCMAKE_CXX_STANDARD_LIBRARIES=${nt31_winapi_libraries}")

# nt31_port_source(<variable> <port directory>): the directory of the
# submodule with the source of a port; stops if it is empty.
function(nt31_port_source variable directory)
  set(source ${CMAKE_CURRENT_SOURCE_DIR}/${directory}/src)
  file(GLOB entries ${source}/*)
  if(NOT entries)
    message(FATAL_ERROR
      "The source of the port ${directory} is not there. Run:\n"
      "  git submodule update --init --depth 1 ports/${directory}/src")
  endif()
  set(${variable} ${source} PARENT_SCOPE)
endfunction()

# nt31_add_port(<port>): reads the port file of a port, once.
# nt31_require_port(<port>...): the ports that the current port needs; their
# port files are read first, so that the targets exist for DEPENDS.
function(nt31_add_port port)
  get_property(added GLOBAL PROPERTY NT31_ADDED_PORTS)
  if(port IN_LIST added)
    return()
  endif()
  if(NOT DEFINED NT31_PORT_DIR_${port})
    message(FATAL_ERROR "Unknown port \"${port}\" (${NT31_ALL_PORTS})")
  endif()
  set_property(GLOBAL APPEND PROPERTY NT31_ADDED_PORTS ${port})
  include(${CMAKE_SOURCE_DIR}/${NT31_PORT_DIR_${port}}/port.cmake)
endfunction()

function(nt31_require_port)
  foreach(port ${ARGN})
    nt31_add_port(${port})
  endforeach()
endfunction()

# A build system that writes into its source directory gets a copy of the
# source: the submodule stays as it is. Use as DOWNLOAD_COMMAND of
# ExternalProject_Add with SOURCE_DIR in the build directory.
function(nt31_copy_source_command variable source)
  set(${variable}
    ${CMAKE_COMMAND} -E rm -rf <SOURCE_DIR>
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${source} <SOURCE_DIR>
    PARENT_SCOPE)
endfunction()

# nt31_port_installer(<port> NAME <name> VERSION <version> STAGE <directory>
#                     MARKER <file> NT3_DIRECTORY <name>
#                     [LICENSE <file>] [ICON <file>] [ITEMS <item>...]
#                     [INCLUDE <file>])
# Makes an NSIS installer of an application port, as the last step of its
# build: <build>/dist/installers/<port>-<version>-nt3-<target>-setup.exe.
#   NAME           the name for the user
#   STAGE          the directory with the files to install
#   MARKER         a file of STAGE; the removal program removes only a
#                  directory that has it
#   NT3_DIRECTORY  the default directory name on the system drive of Windows
#                  NT 3.x (8 characters); later systems: Program Files\<name>
#   ICON           the icon of the installer and of the removal program; it
#                  gets the 16-colour images of Windows NT 3.x (nt3_icon.py)
#   ITEMS          programs for a group of the Program Manager, each
#                  "<title>|<file in STAGE>[|<arguments>[|<icon index>]]"
#   INCLUDE        a file of NSIS macros with the additions of the port; see
#                  installer.nsi.in
# The installer is for the same target as the port. It needs the port nsis.
function(nt31_port_installer port)
  cmake_parse_arguments(arg "" "NAME;VERSION;STAGE;MARKER;NT3_DIRECTORY;LICENSE;ICON;INCLUDE" "ITEMS" ${ARGN})
  set(INSTALLER_NAME ${arg_NAME})
  set(INSTALLER_VERSION ${arg_VERSION})
  set(INSTALLER_STAGE ${arg_STAGE})
  set(INSTALLER_MARKER ${arg_MARKER})
  set(INSTALLER_NT3_DIRECTORY ${arg_NT3_DIRECTORY})
  if(NT31_TARGET STREQUAL "mipsel")
    set(INSTALLER_NSIS_TARGET mips-unicode)
    set(INSTALLER_ARCH_NAME "MIPS")
  elseif(NT31_TARGET STREQUAL "powerpcle")
    set(INSTALLER_NSIS_TARGET ppc-unicode)
    set(INSTALLER_ARCH_NAME "PowerPC")
  elseif(NT31_TARGET STREQUAL "alpha")
    set(INSTALLER_NSIS_TARGET alpha-unicode)
    set(INSTALLER_ARCH_NAME "Alpha")
  else()
    set(INSTALLER_NSIS_TARGET x86-unicode)
    set(INSTALLER_ARCH_NAME "x86")
  endif()
  set(INSTALLER_OUTPUT ${NT31_DIST}/installers/${port}-${arg_VERSION}-nt3-${NT31_ARCH}-setup.exe)
  set(INSTALLER_ICON_LINES "")
  set(icon_command "")
  if(arg_ICON)
    set(icon ${CMAKE_BINARY_DIR}/installers/${port}.ico)
    set(INSTALLER_ICON_LINES "!define MUI_ICON \"${icon}\"\n!define MUI_UNICON \"${icon}\"")
    set(icon_command COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/cmake/nt3_icon.py ${arg_ICON} ${icon})
  endif()
  set(INSTALLER_LICENSE_LINES "")
  if(arg_LICENSE)
    set(INSTALLER_LICENSE_LINES "!insertmacro MUI_PAGE_LICENSE \"${arg_LICENSE}\"")
  endif()
  set(INSTALLER_INCLUDE_LINES "")
  if(arg_INCLUDE)
    set(INSTALLER_INCLUDE_LINES "!include \"${arg_INCLUDE}\"")
  endif()
  set(INSTALLER_GROUP_LINES "")
  set(INSTALLER_UNGROUP_LINES "")
  if(arg_ITEMS)
    # The Program Manager takes a command without quotes: the short names.
    string(APPEND INSTALLER_GROUP_LINES "  ClearErrors\n  \${ProgManCreateGroup} \"\${NAME}\"\n")
    foreach(item ${arg_ITEMS})
      string(REPLACE "|" ";" fields "${item}")
      list(GET fields 0 title)
      list(GET fields 1 file)
      set(arguments "")
      set(icon_index 0)
      list(LENGTH fields field_count)
      if(field_count GREATER 2)
        list(GET fields 2 arguments)
        set(arguments " ${arguments}")
      endif()
      if(field_count GREATER 3)
        list(GET fields 3 icon_index)
      endif()
      string(REPLACE "/" "\\" file "${file}")
      string(APPEND INSTALLER_GROUP_LINES
        "  GetFullPathName /SHORT $1 \"$INSTDIR\\${file}\"\n"
        "  \${ProgManAddItem} \"\${NAME}\" \"${title}\" \"$1${arguments}\" \"$1\" ${icon_index}\n")
    endforeach()
    string(APPEND INSTALLER_GROUP_LINES
      "  GetFullPathName /SHORT $1 \"$INSTDIR\\uninstall.exe\"\n"
      "  \${ProgManAddItem} \"\${NAME}\" \"Remove \${NAME}\" \"$1\" \"$1\" 0\n"
      "  IfErrors 0 +2\n    DetailPrint \"No program group was made.\"")
    set(INSTALLER_UNGROUP_LINES "  \${ProgManDeleteGroup} \"\${NAME}\"")
  endif()
  set(script ${CMAKE_BINARY_DIR}/installers/${port}.nsi)
  configure_file(${CMAKE_SOURCE_DIR}/cmake/installer.nsi.in ${script} @ONLY)
  # The programs of a port link the run-time library: its notices go with
  # them (share/doc/nt31/runtime of the SDK).
  ExternalProject_Add_Step(${port} installer
    COMMAND ${CMAKE_COMMAND} -E copy ${NT31_SDK}/share/doc/nt31/runtime/THIRD-PARTY-NOTICES.txt ${arg_STAGE}/
    COMMAND ${CMAKE_COMMAND} -E make_directory ${NT31_DIST}/installers
    ${icon_command}
    COMMAND ${CMAKE_COMMAND} -E env NSISDIR=${NT31_DIST}/nsis ${NT31_DIST}/nsis/makensis -V2 ${script}
    DEPENDEES install
    DEPENDS ${script} ${arg_INCLUDE} ${arg_ICON}
    COMMENT "Making the installer of ${port}")
  ExternalProject_Add_StepDependencies(${port} installer nsis)
endfunction()
