# isle-portable (https://github.com/isledecomp/isle-portable): LEGO Island
# (version 1.1, English) on SDL 3, with the software renderer only. The game
# data comes from an original copy of LEGO Island (CD-ROM). The submodule
# has four changes of the build (see ../../CHANGES.md). See README.md in
# this directory.
#
# Options and why:
#   DOWNLOAD_DEPENDENCIES=OFF  SDL 3 and iniparser from the library ports;
#                              miniaudio and libsmacker from the submodules
#                              of isle-portable
#   ISLE_RENDERER_SOFTWARE=ON  the only renderer: the system has no Direct3D,
#                              no SDL GPU and no OpenGL driver of today
#   ISLE_EXTENSIONS=OFF        the extensions need libweaver and, for the
#                              network game, libwebsockets
#   ISLE_BUILD_CONFIG=OFF      the configuration program needs Qt
#   BUILD_SHARED_LIBS=OFF      one program, with lego1 in it
nt31_port_source(isle_source apps/isle)
nt31_require_port(sdl3 iniparser)
set(isle_version 0.1)
set(isle_build ${CMAKE_BINARY_DIR}/isle-prefix/src/isle-build)
ExternalProject_Add(isle
  DEPENDS sdl3 iniparser
  SOURCE_DIR ${isle_source}
  CMAKE_ARGS ${NT31_CMAKE_ARGS}
    "-DCMAKE_C_FLAGS=${NT31_WINAPI_C_FLAGS}" "-DCMAKE_CXX_FLAGS=${NT31_WINAPI_C_FLAGS}" ${NT31_WINAPI_CMAKE_ARGS}
    -DSDL3_DIR=${NT31_PREFIX_sdl3}/cmake
    -Diniparser_DIR=${NT31_PREFIX_iniparser}/lib/cmake/iniparser
    -DDOWNLOAD_DEPENDENCIES=OFF -DISLE_USE_DX5=OFF -DISLE_MINIWIN=ON -DISLE_EXTENSIONS=OFF
    -DISLE_BUILD_CONFIG=OFF -DISLE_BUILD_ASSETS=OFF -DISLE_RENDERER_SOFTWARE=ON
    -DISLE_RENDERER_SDLGPU=OFF -DISLE_RENDERER_DIRECTX9=OFF -DCMAKE_DISABLE_FIND_PACKAGE_OpenGL=ON
    -DBUILD_SHARED_LIBS=OFF -DISLE_WERROR=OFF
  INSTALL_COMMAND ${CMAKE_COMMAND} -E make_directory ${NT31_DIST}/isle
  COMMAND ${CMAKE_COMMAND} -E copy ${isle_build}/isle.exe ${NT31_DIST}/isle/
  COMMAND ${CMAKE_COMMAND} -E copy ${isle_source}/LICENSE ${NT31_DIST}/isle/LICENSE.txt
  COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_LIST_DIR}/README.txt ${NT31_DIST}/isle/
  BUILD_ALWAYS ON)
nt31_require_port(nsis)
nt31_port_installer(isle NAME "isle-portable" VERSION ${isle_version} STAGE ${NT31_DIST}/isle
  MARKER isle.exe NT3_DIRECTORY ISLE LICENSE ${isle_source}/LICENSE
  ITEMS "LEGO Island|isle.exe")
