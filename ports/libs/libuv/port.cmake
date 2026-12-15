# libuv (https://libuv.org), unchanged: the static library, with the CMake
# build of libuv. The functions of later systems that it needs are in the
# Windows API layer.
nt31_port_source(libuv_source libs/libuv)
ExternalProject_Add(libuv
  SOURCE_DIR ${libuv_source}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DCMAKE_INSTALL_PREFIX=${NT31_PREFIX_libuv} -DNT31_WINAPI=ON
             -DLIBUV_BUILD_SHARED=OFF -DLIBUV_BUILD_TESTS=OFF -DLIBUV_BUILD_BENCH=OFF
  BUILD_ALWAYS ON)
