# NSIS: makensis for the build host (SCons build of NSIS), the parts for all
# target systems (CMakeLists.txt in this directory; makensis reads the i386
# stub at its start) and the data files, in one directory <build>/dist/nsis:
#   NSISDIR=<build>/dist/nsis <build>/dist/nsis/makensis script.nsi
nt31_port_source(nsis_source apps/nsis)
set(nsis_root ${NT31_DIST}/nsis)

# The build of makensis writes into its source directory: a copy. It also
# makes the configuration header of the stubs (nsis-sconf.h), on each run:
# so no BUILD_ALWAYS, the copy step follows the changes of the submodule.
nt31_copy_source_command(nsis_copy ${nsis_source} nsis-makensis)
ExternalProject_Add(nsis-makensis
  SOURCE_DIR ${CMAKE_BINARY_DIR}/src/nsis
  DOWNLOAD_COMMAND ${nsis_copy}
  CONFIGURE_COMMAND ""
  BUILD_IN_SOURCE ON
  BUILD_COMMAND scons -j${NT31_JOBS} SKIPSTUBS=all SKIPPLUGINS=all SKIPUTILS=all SKIPMISC=all
                NSIS_CONFIG_CONST_DATA_PATH=no makensis
  INSTALL_COMMAND ${CMAKE_COMMAND} -E make_directory ${nsis_root}
  COMMAND ${CMAKE_COMMAND} -E copy <SOURCE_DIR>/build/urelease/makensis/makensis ${nsis_root}/makensis)
set(nsis_work ${CMAKE_BINARY_DIR}/src/nsis)

set(nsis_parts)
# The dialogs of the user interfaces (Contrib/UIs) carry only resources:
# the first target of the SDK makes them.
set(nsis_uis ON)
foreach(target i686 mipsel powerpcle alpha)
  # Only the targets that the SDK was built for (its toolchain files are
  # there for all targets).
  set(triple ${target}-windows-msvc)
  if(target STREQUAL "i686")
    set(triple i686-pc-windows-msvc)
  endif()
  if(NOT EXISTS ${NT31_SDK}/lib/nt31/${triple})
    continue()
  endif()
  ExternalProject_Add(nsis-${target}
    DEPENDS nsis-makensis
    SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}
    CMAKE_ARGS
      -DCMAKE_TOOLCHAIN_FILE=${NT31_SDK}/share/nt31/cmake/nt31-${target}.cmake
      -DNT31_CRT=dll -DCMAKE_BUILD_TYPE= -DCMAKE_INSTALL_PREFIX=${nsis_root}
      -DNSIS_SOURCE=${nsis_work} -DNSIS_CONFIG=${nsis_work}/build/urelease/config
      -DNSIS_UIS=${nsis_uis}
    BUILD_ALWAYS ON)
  list(APPEND nsis_parts nsis-${target})
  set(nsis_uis OFF)
endforeach()

# The files for makensis that are not programs.
add_custom_target(nsis ALL
  COMMAND ${CMAKE_COMMAND} -E copy ${nsis_work}/Source/exehead/uninst.ico ${nsis_root}/Stubs/uninst
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${nsis_work}/Include ${nsis_root}/Include
  COMMAND ${CMAKE_COMMAND} -E copy_directory "${nsis_work}/Contrib/Language files" "${nsis_root}/Contrib/Language files"
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${nsis_work}/Contrib/Graphics ${nsis_root}/Contrib/Graphics
  COMMAND ${CMAKE_COMMAND} -E copy_directory "${nsis_work}/Contrib/Modern UI" "${nsis_root}/Contrib/Modern UI"
  COMMAND ${CMAKE_COMMAND} -E copy_directory "${nsis_work}/Contrib/Modern UI 2" "${nsis_root}/Contrib/Modern UI 2"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different ${nsis_work}/nsisconf.nsh ${nsis_root}/nsisconf.nsh
  DEPENDS ${nsis_parts}
  VERBATIM)
