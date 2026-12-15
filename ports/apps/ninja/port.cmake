# Ninja (https://ninja-build.org): ninja.exe, built with the CMake build of
# Ninja. See README.md in this directory.
nt31_port_source(ninja_source apps/ninja)
set(ninja_version 1.13.2)
ExternalProject_Add(ninja
  SOURCE_DIR ${ninja_source}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DNT31_WINAPI=ON -DBUILD_TESTING=OFF
  INSTALL_COMMAND ${CMAKE_COMMAND} -E make_directory ${NT31_DIST}/ninja
  COMMAND ${CMAKE_COMMAND} -E copy <BINARY_DIR>/ninja.exe ${NT31_DIST}/ninja/
  COMMAND ${CMAKE_COMMAND} -E copy ${ninja_source}/COPYING ${NT31_DIST}/ninja/COPYING.txt
  BUILD_ALWAYS ON)
nt31_require_port(nsis)
nt31_port_installer(ninja NAME "Ninja" VERSION ${ninja_version} STAGE ${NT31_DIST}/ninja
  MARKER ninja.exe NT3_DIRECTORY NINJA LICENSE ${ninja_source}/COPYING PATH .)
