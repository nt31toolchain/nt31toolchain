# libffi: see CMakeLists.txt in this directory.
nt31_port_source(libffi_source libs/libffi)
ExternalProject_Add(libffi
  SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DCMAKE_INSTALL_PREFIX=${NT31_PREFIX_libffi} -DLIBFFI_SOURCE=${libffi_source}
  BUILD_ALWAYS ON)
