# Libraries of ports/libs as optional parts of an installation: built for
# each target with the finished SDK, and installed as
# <prefix>/ports/<triple>/<name> (include, lib). The installer asks for each
# one. The toolchain does not need them; the CMake toolchain files of the
# SDK find them (find_library, find_path).
set(NT31_PACKAGE_LIBS "zlib;bzip2;xz;zstd;libpng;libjpeg;tcl;openssl;sqlite;libffi;sdl3" CACHE STRING
  "Library ports to build and to offer as optional parts of a package (empty: none)")
if(NOT NT31_PACKAGE_LIBS)
  return()
endif()

# Tk is a package of Tcl and is installed into the directory of Tcl: the
# part "tcl" has both.
set(library_ports ${NT31_PACKAGE_LIBS})
if("tcl" IN_LIST library_ports)
  list(APPEND library_ports tk)
endif()
string(REPLACE ";" "|" library_list "${library_ports}")
set(library_projects)
foreach(target ${NT31_TARGETS})
  ExternalProject_Add(libs-${target}
    DEPENDS ${NT31_SDK_COMPLETE}
    SOURCE_DIR ${CMAKE_SOURCE_DIR}/ports
    BINARY_DIR ${CMAKE_BINARY_DIR}/libs-${target}
    LIST_SEPARATOR |
    CMAKE_ARGS -DNT31_SDK=${NT31_STAGE} -DNT31_TARGET=${target} -DNT31_PORTS=${library_list}
    INSTALL_COMMAND ""
    BUILD_ALWAYS ON)
  list(APPEND library_projects libs-${target})
  foreach(library ${NT31_PACKAGE_LIBS})
    install(DIRECTORY ${CMAKE_BINARY_DIR}/libs-${target}/prefix/${library}/
      DESTINATION ports/${NT31_TRIPLE_${target}}/${library} USE_SOURCE_PERMISSIONS)
    install(CODE "set(DIRECTORY \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/ports/${NT31_TRIPLE_${target}}/${library}\")
      set(BUILD_PREFIX [[${CMAKE_BINARY_DIR}/libs-${target}/prefix/${library}]])
      include([[${CMAKE_CURRENT_LIST_DIR}/NT31RelocatePkgConfig.cmake]])")
    file(GLOB licences LIST_DIRECTORIES false ${CMAKE_SOURCE_DIR}/ports/libs/${library}/src/LICEN[CS]E*
                       ${CMAKE_SOURCE_DIR}/ports/libs/${library}/src/COPYING*
                       ${CMAKE_SOURCE_DIR}/ports/libs/${library}/src/license.terms)
    install(FILES ${licences} DESTINATION ports/${NT31_TRIPLE_${target}}/${library})
  endforeach()
endforeach()
add_custom_target(libs ALL DEPENDS ${library_projects})
# For the installer: the names, with spaces.
string(REPLACE ";" " " CPACK_NT31_LIBS "${NT31_PACKAGE_LIBS}")
