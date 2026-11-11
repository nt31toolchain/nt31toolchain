# zlib (https://zlib.net), unchanged: a static library and zlib1.dll in the
# prefix, with the CMake build of zlib.
nt31_port_source(zlib_source libs/zlib)
# The CMake build of zlib renames a file of its source directory.
nt31_copy_source_command(zlib_copy ${zlib_source})
ExternalProject_Add(zlib
  SOURCE_DIR ${CMAKE_BINARY_DIR}/src/zlib
  DOWNLOAD_COMMAND ${zlib_copy}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DCMAKE_INSTALL_PREFIX=${NT31_PREFIX_zlib} -DZLIB_BUILD_EXAMPLES=OFF -DCMAKE_C_FLAGS=-w
  # zlib's own CMake build names the static archive zlibstatic.lib, not
  # the plain "z.lib" a consumer's -lz (AC_CHECK_LIB(z, ...)) looks for.
  INSTALL_COMMAND ${CMAKE_COMMAND} --build <BINARY_DIR> --target install
    COMMAND ${CMAKE_COMMAND} -E copy ${NT31_PREFIX_zlib}/lib/zlibstatic.lib ${NT31_PREFIX_zlib}/lib/z.lib)
