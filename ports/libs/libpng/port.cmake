# libpng (http://www.libpng.org), unchanged: the static library, with the
# CMake build of libpng and the zlib port.
nt31_port_source(libpng_source libs/libpng)
nt31_require_port(zlib)
ExternalProject_Add(libpng
  DEPENDS zlib
  SOURCE_DIR ${libpng_source}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DCMAKE_INSTALL_PREFIX=${NT31_PREFIX_libpng}
             -DPNG_SHARED=OFF -DPNG_STATIC=ON -DPNG_TESTS=OFF -DPNG_TOOLS=OFF
             -DPNG_HARDWARE_OPTIMIZATIONS=OFF -DSKIP_INSTALL_FILES=ON
             -DSKIP_INSTALL_EXECUTABLES=ON -DCMAKE_C_FLAGS=-w
  BUILD_ALWAYS ON)
