# OpenTTD (https://www.openttd.org): the transport game, with the Win32 GDI
# video driver, waveOut sound and the MIDI functions of Windows, and the
# dedicated server (openttd -D), built with the CMake build of OpenTTD. The
# tools that the build runs (strgen, settingsgen) are built first for the
# build host. See README.md in this directory.
#
# Settings and why:
#   OPTION_WIN32_USE_CURL  HTTP (content download) through the curl port: the
#                          system has no WinHttp (an option of the change in
#                          the submodule)
#   HOST_BINARY_DIR        the tools of the build host
#   no OpenGL              Windows NT 3.1 has none; the GDI driver draws
#   NO_DIRECTMUSIC         no DirectX on Windows NT 3.x (an option of the
#                          change in the submodule); MIDI of the system
#   shell32                the build of OpenTTD names it for MSVC only
#   STRICT                 the procedure types of later SDK versions, which
#                          the C++ code of OpenTTD expects
nt31_port_source(openttd_source apps/openttd)
nt31_require_port(zlib xz libpng curl)
set(openttd_version 15.3)
set(openttd_host ${CMAKE_BINARY_DIR}/openttd-host)
ExternalProject_Add(openttd-host-tools
  SOURCE_DIR ${openttd_source}
  BINARY_DIR ${openttd_host}
  CMAKE_ARGS -DOPTION_TOOLS_ONLY=ON -DCMAKE_BUILD_TYPE=Release
  BUILD_COMMAND ${CMAKE_COMMAND} --build <BINARY_DIR> --target tools
  INSTALL_COMMAND "")
set(openttd_stage ${NT31_DIST}/openttd)
# -mcmodel=large on PowerPC: openttd.exe has more global symbols than the
# 64 KB TOC of a PowerPC image can address.
set(openttd_cxx_flags "${NT31_WINAPI_C_FLAGS} -DSTRICT")
if(NT31_TARGET STREQUAL "powerpcle")
  set(openttd_cxx_flags "${openttd_cxx_flags} -mcmodel=large")
endif()
ExternalProject_Add(openttd
  DEPENDS openttd-host-tools zlib xz libpng curl
  SOURCE_DIR ${openttd_source}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} ${NT31_WINAPI_CMAKE_ARGS}
    "-DCMAKE_CXX_STANDARD_LIBRARIES=${nt31_winapi_libraries} -lshell32"
    "-DCMAKE_C_FLAGS=${NT31_WINAPI_C_FLAGS}" "-DCMAKE_CXX_FLAGS=${openttd_cxx_flags}"
    -DHOST_BINARY_DIR=${openttd_host} -DOPTION_WIN32_USE_CURL=ON -DOPTION_WIN32_NO_DIRECTMUSIC=ON
    -DCMAKE_DISABLE_FIND_PACKAGE_OpenGL=ON
    -DCMAKE_INSTALL_PREFIX=${openttd_stage}
  BUILD_COMMAND ${CMAKE_COMMAND} --build <BINARY_DIR> --target openttd
  INSTALL_COMMAND ${CMAKE_COMMAND} -E rm -rf ${openttd_stage}
  COMMAND ${CMAKE_COMMAND} -E make_directory ${openttd_stage}
  COMMAND ${CMAKE_COMMAND} -E copy <BINARY_DIR>/openttd.exe ${openttd_stage}/
  COMMAND ${CMAKE_COMMAND} -E copy_directory <BINARY_DIR>/ai ${openttd_stage}/ai
  COMMAND ${CMAKE_COMMAND} -E copy_directory <BINARY_DIR>/game ${openttd_stage}/game
  COMMAND ${CMAKE_COMMAND} -E copy_directory <BINARY_DIR>/lang ${openttd_stage}/lang
  COMMAND ${CMAKE_COMMAND} -E copy_directory <BINARY_DIR>/baseset ${openttd_stage}/baseset
  COMMAND ${CMAKE_COMMAND} -E copy ${openttd_source}/COPYING.md ${openttd_stage}/COPYING.txt
  BUILD_ALWAYS ON)
nt31_require_port(nsis)
nt31_port_installer(openttd NAME "OpenTTD" VERSION ${openttd_version} STAGE ${openttd_stage}
  MARKER openttd.exe NT3_DIRECTORY OPENTTD LICENSE ${openttd_source}/COPYING.md
  ICON ${openttd_source}/os/windows/openttd.ico
  ITEMS "OpenTTD|openttd.exe")
