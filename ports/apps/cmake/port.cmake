# CMake (https://cmake.org): cmake.exe, ctest.exe and cpack.exe, built with
# the CMake build of CMake. The libraries that CMake has copies of come from
# the ports: curl, zlib, bzip2, xz, zstd, libuv, libarchive, expat, jsoncpp
# and RHash. See README.md in this directory.
nt31_port_source(cmake_source apps/cmake)
set(cmake_libraries curl zlib bzip2 xz zstd libuv libarchive expat jsoncpp rhash)
nt31_require_port(${cmake_libraries})
set(cmake_version 4.5.1)
# The libraries are static: each program also links the libraries that
# libarchive needs.
set(cmake_static_libraries ${CMAKE_BINARY_DIR}/cmake-static-libraries.cmake)
file(WRITE ${cmake_static_libraries} "link_libraries(
  ${NT31_PREFIX_zstd}/lib/zstd_static.lib ${NT31_PREFIX_xz}/lib/lzma.lib
  ${NT31_PREFIX_bzip2}/lib/bz2.lib ${NT31_PREFIX_zlib}/lib/zlibstatic.lib)\n")
# -mcmodel=large on PowerPC: the programs have more global symbols than the
# 64 KB TOC of a PowerPC image can address.
set(cmake_model_flags "")
if(NT31_TARGET STREQUAL "powerpcle")
  set(cmake_model_flags " -mcmodel=large")
endif()
ExternalProject_Add(cmake
  DEPENDS ${cmake_libraries}
  SOURCE_DIR ${cmake_source}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DNT31_WINAPI=ON
    -DCMAKE_INSTALL_PREFIX=${NT31_DIST}/cmake
    -DBUILD_TESTING=OFF -DBUILD_CursesDialog=OFF -DBUILD_QtDialog=OFF -DCMake_ENABLE_DEBUGGER=OFF
    -DCMAKE_USE_SYSTEM_LIBRARIES=ON -DCMAKE_USE_SYSTEM_LIBRARY_FORM=OFF -DCMAKE_USE_SYSTEM_LIBRARY_CPPDAP=OFF
    "-DCMAKE_C_FLAGS=-DLZMA_API_STATIC -DLIBARCHIVE_STATIC -DCURL_STATICLIB -DXML_STATIC${cmake_model_flags}"
    "-DCMAKE_CXX_FLAGS=-DLIBARCHIVE_STATIC -DCURL_STATICLIB -DXML_STATIC${cmake_model_flags}"
    -DCMAKE_PROJECT_INCLUDE=${cmake_static_libraries}
  INSTALL_COMMAND ${CMAKE_COMMAND} --build <BINARY_DIR> --target install
  BUILD_ALWAYS ON)
nt31_require_port(nsis)
nt31_port_installer(cmake NAME "CMake" VERSION ${cmake_version} STAGE ${NT31_DIST}/cmake
  MARKER bin/cmake.exe NT3_DIRECTORY CMAKE LICENSE ${cmake_source}/LICENSE.rst PATH bin)
