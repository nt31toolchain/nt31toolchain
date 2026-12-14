# The VNC server; see CMakeLists.txt in this directory.
nt31_require_port(libvncserver zlib libjpeg libpng)
ExternalProject_Add(vnc
  DEPENDS libvncserver zlib libjpeg libpng
  SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DCMAKE_INSTALL_PREFIX=${NT31_DIST}/vnc
  BUILD_ALWAYS ON)
nt31_require_port(nsis)
nt31_port_installer(vnc NAME "NT31 VNC server" VERSION 1.0 STAGE ${NT31_DIST}/vnc
  MARKER nt31vnc.exe NT3_DIRECTORY NT31VNC INCLUDE ${CMAKE_CURRENT_LIST_DIR}/installer.nsh)
