# libarchive (https://libarchive.org): the static library, with the CMake
# build of libarchive, with zlib, bzip2, xz and zstd of the ports. The
# settings are those of the copy in CMake; no CNG (bcrypt.dll), which
# Windows Vista added.
nt31_port_source(libarchive_source libs/libarchive)
nt31_require_port(zlib bzip2 xz zstd)
ExternalProject_Add(libarchive
  DEPENDS zlib bzip2 xz zstd
  SOURCE_DIR ${libarchive_source}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DCMAKE_INSTALL_PREFIX=${NT31_PREFIX_libarchive} -DNT31_WINAPI=ON
             -DBUILD_SHARED_LIBS=OFF -DENABLE_CNG=OFF -DENABLE_OPENSSL=OFF -DENABLE_MBEDTLS=OFF
             -DENABLE_NETTLE=OFF -DENABLE_LIBB2=OFF -DENABLE_LZ4=OFF -DENABLE_LZO=OFF
             -DENABLE_LZMA=ON -DENABLE_ZSTD=ON -DENABLE_ZLIB=ON -DENABLE_BZip2=ON
             -DENABLE_LIBXML2=OFF -DENABLE_EXPAT=OFF -DENABLE_WIN32_XMLLITE=OFF
             -DENABLE_PCREPOSIX=OFF -DENABLE_PCRE2POSIX=OFF -DENABLE_LIBGCC=OFF
             -DENABLE_TAR=OFF -DENABLE_CPIO=OFF -DENABLE_CAT=OFF -DENABLE_UNZIP=OFF
             -DENABLE_XATTR=OFF -DENABLE_ACL=OFF -DENABLE_ICONV=OFF -DENABLE_TEST=OFF
             -DZLIB_ROOT=${NT31_PREFIX_zlib} -DLIBLZMA_ROOT=${NT31_PREFIX_xz} -DZSTD_ROOT=${NT31_PREFIX_zstd}
             -DBZIP2_INCLUDE_DIR=${NT31_PREFIX_bzip2}/include -DBZIP2_LIBRARIES=${NT31_PREFIX_bzip2}/lib/bz2.lib
             -DPOSIX_REGEX_LIB=NONE -DCMAKE_C_FLAGS=-DLZMA_API_STATIC
  BUILD_ALWAYS ON)
