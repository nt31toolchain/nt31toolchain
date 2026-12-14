# bzip2 (https://sourceware.org/bzip2), unchanged: the library and the
# program bzip2, with CMakeLists.txt in this directory (bzip2 1.0 has a
# makefile for the build host only).
nt31_port_source(bzip2_source libs/bzip2)
ExternalProject_Add(bzip2
  SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DCMAKE_INSTALL_PREFIX=${NT31_PREFIX_bzip2}
             -DBZIP2_SOURCE=${bzip2_source}
  BUILD_ALWAYS ON)
