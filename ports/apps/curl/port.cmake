# curl (https://curl.se), unchanged: curl.exe and a static libcurl with the
# ports OpenSSL, zlib and zstd (content encodings gzip, deflate and zstd),
# with the CMake build of curl. The functions of later
# systems that curl uses (version query, console output, certificate store,
# random numbers) come from winapi/; without a certificate store in the
# system, curl takes the file curl-ca-bundle.crt beside the program: the
# CA certificates of Mozilla in the form of curl.se (downloaded with a
# fixed date and checksum, MPL 2.0), or the option --cacert.
#
# Options and why:
#   -D_WIN32_WINNT=0x0501  the build of curl stops for an older system
#   ENABLE_THREADED_RESOLVER=OFF
#                          name resolution in the calling thread
#   ENABLE_IPV6=OFF        Windows NT 3.x has IPv4 only
#   _CURL_PREFILL=OFF      CMake must test the features; the table of known
#                          results of curl is for current Windows versions
#   SSL_EAY, LIB_EAY       the variables of FindOpenSSL for the libraries
#   ZLIB_*, ZSTD_*         the static libraries of the ports
nt31_port_source(curl_source apps/curl)
nt31_require_port(openssl zlib zstd)
ExternalProject_Add(curl
  DEPENDS openssl zlib zstd
  SOURCE_DIR ${curl_source}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DCMAKE_INSTALL_PREFIX=${NT31_PREFIX_curl}
    # The build of curl stops for a system before Windows XP; the functions
    # that it then uses are in the libraries of the toolchain.
    "-DCMAKE_C_FLAGS=-D_WIN32_WINNT=0x0501 ${NT31_WINAPI_C_FLAGS}" ${NT31_WINAPI_CMAKE_ARGS}
    -D_CURL_PREFILL=OFF -DPICKY_COMPILER=OFF
    -DBUILD_SHARED_LIBS=OFF -DBUILD_STATIC_LIBS=ON -DBUILD_STATIC_CURL=ON
    -DENABLE_THREADED_RESOLVER=OFF -DENABLE_IPV6=OFF -DENABLE_UNICODE=OFF
    -DCURL_USE_OPENSSL=ON -DOPENSSL_INCLUDE_DIR=${NT31_PREFIX_openssl}/include
    -DSSL_EAY=${NT31_PREFIX_openssl}/lib/libssl.a -DLIB_EAY=${NT31_PREFIX_openssl}/lib/libcrypto.a
    -DCURL_USE_SCHANNEL=OFF -DCURL_WINDOWS_SSPI=OFF -DCURL_DISABLE_LDAP=ON
    -DCURL_DISABLE_NTLM=ON -DUSE_NGHTTP2=OFF -DUSE_LIBIDN2=OFF -DUSE_WIN32_IDN=OFF
    -DCURL_ZLIB=ON -DZLIB_INCLUDE_DIR=${NT31_PREFIX_zlib}/include
    -DZLIB_LIBRARY=${NT31_PREFIX_zlib}/lib/zlibstatic.lib
    -DCURL_ZSTD=ON -DZSTD_INCLUDE_DIR=${NT31_PREFIX_zstd}/include
    -DZSTD_LIBRARY=${NT31_PREFIX_zstd}/lib/zstd_static.lib
    -DCURL_BROTLI=OFF -DCURL_USE_LIBPSL=OFF
    -DCURL_USE_LIBSSH2=OFF -DCURL_USE_PKGCONFIG=OFF -DBUILD_LIBCURL_DOCS=OFF
    -DBUILD_MISC_DOCS=OFF -DENABLE_CURL_MANUAL=OFF -DBUILD_TESTING=OFF -DBUILD_EXAMPLES=OFF)
set(curl_ca_bundle ${CMAKE_BINARY_DIR}/cacert-2026-09-25.pem)
if(NOT EXISTS ${curl_ca_bundle})
  file(DOWNLOAD https://curl.se/ca/cacert-2026-09-25.pem ${curl_ca_bundle}
    EXPECTED_HASH SHA256=a41b5d356aea97a529fe27e0f7316d2f9d946d75927476cf9cf1b90637d00505)
endif()
ExternalProject_Add_Step(curl dist
  COMMAND ${CMAKE_COMMAND} -E make_directory ${NT31_DIST}/curl
  COMMAND ${CMAKE_COMMAND} -E copy ${NT31_PREFIX_curl}/bin/curl.exe ${NT31_DIST}/curl/
  COMMAND ${CMAKE_COMMAND} -E copy ${curl_ca_bundle} ${NT31_DIST}/curl/curl-ca-bundle.crt
  DEPENDEES install)
nt31_require_port(nsis)
nt31_port_installer(curl NAME "curl" VERSION 8.14.1 STAGE ${NT31_DIST}/curl
  MARKER curl.exe NT3_DIRECTORY CURL LICENSE ${curl_source}/COPYING)
