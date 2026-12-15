# Expat (https://libexpat.github.io), unchanged: the static library, with
# the CMake build of Expat.
nt31_port_source(expat_source libs/expat)
ExternalProject_Add(expat
  SOURCE_DIR ${expat_source}
  SOURCE_SUBDIR expat
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DCMAKE_INSTALL_PREFIX=${NT31_PREFIX_expat}
             -DEXPAT_SHARED_LIBS=OFF -DEXPAT_BUILD_TOOLS=OFF -DEXPAT_BUILD_EXAMPLES=OFF
             -DEXPAT_BUILD_TESTS=OFF -DEXPAT_BUILD_DOCS=OFF -DEXPAT_BUILD_PKGCONFIG=OFF
  BUILD_ALWAYS ON)
