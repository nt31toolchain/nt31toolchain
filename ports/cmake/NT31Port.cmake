# Common settings and functions for the port files (ports/*/*/port.cmake).
#
# Variables for a port file:
#   NT31_TRIPLE, NT31_TARGET   the target
#   NT31_CC, NT31_CXX          the compiler commands, with the DLL C runtime
#   NT31_PORT_CRT              that C runtime (dll)
#   NT31_PREFIX_<port>         where a library port is installed (include,
#                              lib, bin); each has its own directory, so
#                              that a package can have it as a component.
#                              A library of the installed toolchain that
#                              NT31_PORTS does not name is used from there.
#   NT31_DIST                  where the applications put their results
#   NT31_CMAKE_ARGS            arguments for a port with a CMake build
#                              (without CMAKE_INSTALL_PREFIX); a port that
#                              needs winapi/ adds -DNT31_WINAPI=ON
#   NT31_WINAPI_INCLUDE        the headers of winapi/, for other builds
#   NT31_ENV                   "cmake -E env ..." with the tools of the SDK in
#                              PATH; put it before a command
#   NT31_JOBS                  number of parallel jobs for make
#   NT31_COMPILER_LAUNCHER     ccache, if CMAKE_C_COMPILER_LAUNCHER names it
#                              (it is in NT31_CC and NT31_CMAKE_ARGS already)
if(NOT EXISTS "${NT31_SDK}/bin/clang" OR NOT EXISTS "${NT31_SDK}/msdk/include/sdk/windows.h")
  message(FATAL_ERROR
    "NT31_SDK must be the directory of an installation of the NT 3.1 Toolchain with the imported Microsoft SDK "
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

# ccache: CMAKE_C_COMPILER_LAUNCHER (variable or environment variable),
# given to each port in the form that its build system takes.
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
set(NT31_LIBRARY_PORTS zlib bzip2 xz zstd libuv libarchive expat jsoncpp rhash libpng libjpeg tcl tk openssl sqlite libffi libvncserver sdl3 iniparser curl pcre2 freetype)
set(NT31_PREFIX_ROOT ${CMAKE_BINARY_DIR}/prefix)
set(find_roots)
foreach(port ${NT31_LIBRARY_PORTS})
  set(installed ${NT31_SDK}/ports/${NT31_TRIPLE}/${port})
  # Tk is installed with Tcl.
  if(port STREQUAL "tk")
    set(installed ${NT31_SDK}/ports/${NT31_TRIPLE}/tcl)
  endif()
  if(EXISTS ${installed}/lib AND NOT port IN_LIST NT31_PORTS)
    set(NT31_PREFIX_${port} ${installed})
    set(NT31_INSTALLED_${port} ON)
  else()
    set(NT31_PREFIX_${port} ${NT31_PREFIX_ROOT}/${port})
    list(APPEND find_roots ${NT31_PREFIX_${port}})
  endif()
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
  if(NT31_INSTALLED_${port})
    # For DEPENDS of the ports that need it.
    add_custom_target(${port})
    return()
  endif()
  include(${CMAKE_SOURCE_DIR}/${NT31_PORT_DIR_${port}}/port.cmake)
endfunction()

function(nt31_require_port)
  foreach(port ${ARGN})
    nt31_add_port(${port})
  endforeach()
endfunction()

# The CA certificates of Mozilla in the form of curl.se (MPL 2.0), for the
# ports that use TLS: Windows NT 3.x has no certificate store.
function(nt31_ca_bundle variable)
  set(bundle ${CMAKE_BINARY_DIR}/cacert-2026-09-25.pem)
  if(NOT EXISTS ${bundle})
    file(DOWNLOAD https://curl.se/ca/cacert-2026-09-25.pem ${bundle}
      EXPECTED_HASH SHA256=a41b5d356aea97a529fe27e0f7316d2f9d946d75927476cf9cf1b90637d00505)
  endif()
  set(${variable} ${bundle} PARENT_SCOPE)
endfunction()

# A build system that writes into its source directory gets a copy of the
# source: the submodule stays as it is. Use as DOWNLOAD_COMMAND of the
# ExternalProject <project>, with SOURCE_DIR in the build directory. The copy
# is made again after a commit or a change in the source.
function(nt31_copy_source_command variable source project)
  set(state ${CMAKE_BINARY_DIR}/${project}-source.state)
  add_custom_target(${project}-source-state
    COMMAND ${CMAKE_COMMAND} -DSOURCE=${source} -DSTATE=${state}
            -P ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/NT31SourceState.cmake
    BYPRODUCTS ${state} VERBATIM)
  cmake_language(EVAL CODE "cmake_language(DEFER CALL ExternalProject_Add_StepDependencies
    ${project} download ${project}-source-state [[${state}]])")
  set(${variable}
    ${CMAKE_COMMAND} -E rm -rf <SOURCE_DIR>
    COMMAND ${CMAKE_COMMAND} -DSOURCE=${source} -DDESTINATION=<SOURCE_DIR>
            -P ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/NT31CopySource.cmake
    PARENT_SCOPE)
endfunction()

# nt31_port_installer(<port> NAME <name> VERSION <version> STAGE <directory>
#                     MARKER <file> NT3_DIRECTORY <name>
#                     [LICENSE <file>] [ICON <file>] [UNINSTALL_ICON <file>]
#                     [ITEMS <item>...] [INCLUDE <file>] [PATH <directory>])
# Makes an NSIS installer of an application port, as the last step of its
# build: <build>/dist/installers/<port>-<version>-nt3-<target>-setup.exe.
#   NAME           the name for the user
#   STAGE          the directory with the files to install
#   MARKER         a file of STAGE; the removal program removes only a
#                  directory that has it
#   NT3_DIRECTORY  the default directory name on the system drive of Windows
#                  NT 3.x (8 characters); later systems: Program Files\<name>
#   ICON           the icon of the installer
#   UNINSTALL_ICON the icon of the removal program, if the project has one;
#                  else the removal program has the uninstall icon of NSIS.
#                  Both icons get the 16-colour images of Windows NT 3.x
#                  (nt3_icon.py).
#   ITEMS          programs for a group of the Program Manager, each
#                  "<title>|<file in STAGE>[|<arguments>[|<icon index>]]"
#   INCLUDE        a file of NSIS macros with the additions of the port; see
#                  installer.nsi.in
#   PATH           an optional part, selected by default, that adds this
#                  directory of STAGE (. or bin) to the PATH of the user
# The installer is for the same target as the port. It needs the port nsis.
function(nt31_port_installer port)
  cmake_parse_arguments(arg "" "NAME;VERSION;STAGE;MARKER;NT3_DIRECTORY;LICENSE;ICON;UNINSTALL_ICON;INCLUDE;PATH" "ITEMS" ${ARGN})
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
    string(APPEND INSTALLER_ICON_LINES "!define MUI_ICON \"${icon}\"\n")
    list(APPEND icon_command COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/cmake/nt3_icon.py ${arg_ICON} ${icon})
  endif()
  if(arg_UNINSTALL_ICON)
    set(icon ${CMAKE_BINARY_DIR}/installers/${port}-uninstall.ico)
    string(APPEND INSTALLER_ICON_LINES "!define MUI_UNICON \"${icon}\"\n")
    list(APPEND icon_command COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/cmake/nt3_icon.py ${arg_UNINSTALL_ICON}
         ${icon})
  endif()
  set(INSTALLER_LICENSE_LINES "")
  if(arg_LICENSE)
    set(INSTALLER_LICENSE_LINES "!insertmacro MUI_PAGE_LICENSE \"${arg_LICENSE}\"")
  endif()
  set(INSTALLER_INCLUDE_LINES "")
  if(arg_INCLUDE)
    set(INSTALLER_INCLUDE_LINES "!include \"${arg_INCLUDE}\"")
  endif()
  if(arg_PATH STREQUAL ".")
    string(APPEND INSTALLER_INCLUDE_LINES "\n!define PORT_PATH \"$INSTDIR\"")
  elseif(arg_PATH)
    string(APPEND INSTALLER_INCLUDE_LINES "\n!define PORT_PATH \"$INSTDIR\\${arg_PATH}\"")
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
    DEPENDS ${script} ${arg_INCLUDE} ${arg_ICON} ${arg_UNINSTALL_ICON}
    COMMENT "Making the installer of ${port}")
  ExternalProject_Add_StepDependencies(${port} installer nsis)
endfunction()
