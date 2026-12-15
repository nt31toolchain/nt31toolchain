# RHash (https://github.com/rhash/RHash), unchanged: the static library
# librhash, built with CMakeLists.txt of this directory (RHash has a
# configure script and makefiles for Unix only).
nt31_port_source(rhash_source libs/rhash)
ExternalProject_Add(rhash
  SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DCMAKE_INSTALL_PREFIX=${NT31_PREFIX_rhash}
             -DRHASH_SOURCE=${rhash_source}
  BUILD_ALWAYS ON)
