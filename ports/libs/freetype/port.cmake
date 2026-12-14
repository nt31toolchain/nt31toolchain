# FreeType (https://freetype.org), unchanged: the static library, with the
# CMake build of FreeType, with zlib, bzip2 and libpng of the ports and
# without HarfBuzz and Brotli. Without the Windows API layer: FreeType has
# its own GetFileSizeEx for the systems before Windows 2000.
nt31_port_source(freetype_source libs/freetype)
nt31_require_port(zlib bzip2 libpng)
ExternalProject_Add(freetype
  DEPENDS zlib bzip2 libpng
  SOURCE_DIR ${freetype_source}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DCMAKE_INSTALL_PREFIX=${NT31_PREFIX_freetype} -DBUILD_SHARED_LIBS=OFF
             -DFT_REQUIRE_ZLIB=ON -DFT_REQUIRE_BZIP2=ON -DFT_REQUIRE_PNG=ON -DFT_DISABLE_HARFBUZZ=ON
             -DFT_DISABLE_BROTLI=ON -DZLIB_ROOT=${NT31_PREFIX_zlib} -DPNG_ROOT=${NT31_PREFIX_libpng}
             -DBZIP2_INCLUDE_DIR=${NT31_PREFIX_bzip2}/include -DBZIP2_LIBRARY=${NT31_PREFIX_bzip2}/lib/bz2.lib
  BUILD_ALWAYS ON)
