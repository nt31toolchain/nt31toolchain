# OpenSSH; see CMakeLists.txt in this directory.
nt31_port_source(openssh_source apps/openssh)
nt31_require_port(openssl zlib)
ExternalProject_Add(openssh
  DEPENDS openssl zlib
  SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DOPENSSH_SOURCE=${openssh_source}
             -DCMAKE_INSTALL_PREFIX=${NT31_DIST}/openssh -DCMAKE_BUILD_TYPE=
  BUILD_ALWAYS ON)
nt31_require_port(nsis)
nt31_port_installer(openssh NAME "OpenSSH" VERSION 9.8.3.0 STAGE ${NT31_DIST}/openssh
  MARKER sshd.exe NT3_DIRECTORY OPENSSH LICENSE ${openssh_source}/LICENCE
  INCLUDE ${CMAKE_CURRENT_LIST_DIR}/installer.nsh)
