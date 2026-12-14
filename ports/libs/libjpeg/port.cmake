# libjpeg-turbo (https://libjpeg-turbo.org), unchanged: the static libraries
# jpeg and turbojpeg and the programs cjpeg, djpeg and jpegtran, with the
# CMake build of libjpeg-turbo. No SIMD code: Windows NT 3.x does not keep
# the SSE registers of a thread, and there is none for MIPS I. WITH_CRT_DLL:
# the static libraries with the DLL C runtime, as all ports have it.
nt31_port_source(libjpeg_source libs/libjpeg)
ExternalProject_Add(libjpeg
  SOURCE_DIR ${libjpeg_source}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DCMAKE_INSTALL_PREFIX=${NT31_PREFIX_libjpeg}
             -DENABLE_SHARED=OFF -DENABLE_STATIC=ON -DWITH_SIMD=OFF -DWITH_JAVA=OFF
             -DWITH_TESTS=OFF -DWITH_CRT_DLL=ON -DCMAKE_C_FLAGS=-w
  BUILD_ALWAYS ON)
