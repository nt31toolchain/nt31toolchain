# LibVNCServer (https://libvnc.github.io), unchanged: the server library
# with the ports zlib, libjpeg and libpng (the encodings Zlib, ZRLE, Tight
# and TightPNG) and without the other optional parts, with the CMake build
# of LibVNCServer.
nt31_port_source(libvncserver_source libs/libvncserver)
set(libvncserver_options)
foreach(option LZO SDL GTK QT LIBSSHTUNNEL THREADS GNUTLS OPENSSL SYSTEMD GCRYPT
               FFMPEG TIGHTVNC_FILETRANSFER IPv6 WEBSOCKETS SASL XCB EXAMPLES TESTS)
  list(APPEND libvncserver_options -DWITH_${option}=OFF)
endforeach()
# The CMake build of LibVNCServer writes a file into its source directory.
nt31_copy_source_command(libvncserver_copy ${libvncserver_source} libvncserver)
nt31_require_port(zlib libjpeg libpng)
ExternalProject_Add(libvncserver
  DEPENDS zlib libjpeg libpng
  SOURCE_DIR ${CMAKE_BINARY_DIR}/src/libvncserver
  DOWNLOAD_COMMAND ${libvncserver_copy}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DCMAKE_INSTALL_PREFIX=${NT31_PREFIX_libvncserver}
             ${libvncserver_options} -DBUILD_SHARED_LIBS=OFF -DCMAKE_C_FLAGS=-w
             -DWITH_ZLIB=ON -DZLIB_INCLUDE_DIR=${NT31_PREFIX_zlib}/include
             -DZLIB_LIBRARY=${NT31_PREFIX_zlib}/lib/zlibstatic.lib
             -DWITH_JPEG=ON -DJPEG_INCLUDE_DIR=${NT31_PREFIX_libjpeg}/include
             -DJPEG_LIBRARY=${NT31_PREFIX_libjpeg}/lib/jpeg-static.lib
             -DWITH_PNG=ON -DPNG_PNG_INCLUDE_DIR=${NT31_PREFIX_libpng}/include
             -DPNG_LIBRARY=${NT31_PREFIX_libpng}/lib/libpng16_static.lib
  BUILD_ALWAYS ON)
