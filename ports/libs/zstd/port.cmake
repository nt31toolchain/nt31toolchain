# Zstandard (https://facebook.github.io/zstd), unchanged: the library and
# the program zstd, with the CMake build of Zstandard. No threads: its
# thread layer for Windows needs condition variables of Windows Vista. The
# program uses declarations of later systems from winapi/.
nt31_port_source(zstd_source libs/zstd)
ExternalProject_Add(zstd
  SOURCE_DIR ${zstd_source}
  SOURCE_SUBDIR build/cmake
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DCMAKE_INSTALL_PREFIX=${NT31_PREFIX_zstd}
             -DZSTD_BUILD_SHARED=OFF -DZSTD_BUILD_STATIC=ON -DZSTD_MULTITHREAD_SUPPORT=OFF
             -DZSTD_BUILD_TESTS=OFF -DZSTD_PROGRAMS_LINK_SHARED=OFF
             "-DCMAKE_C_FLAGS=-w ${NT31_WINAPI_C_FLAGS}" ${NT31_WINAPI_CMAKE_ARGS})
