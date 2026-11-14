# PCRE2 (https://github.com/PCRE2Project/pcre2), unchanged: the 8-bit
# library and pcre2grep, with the CMake build of PCRE2. No JIT: its code
# generator has no MIPS or PowerPC back end for Windows, and its memory
# allocator needs functions of later systems.
nt31_port_source(pcre2_source libs/pcre2)
ExternalProject_Add(pcre2
  SOURCE_DIR ${pcre2_source}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DCMAKE_INSTALL_PREFIX=${NT31_PREFIX_pcre2}
             -DBUILD_SHARED_LIBS=OFF -DBUILD_STATIC_LIBS=ON -DPCRE2_BUILD_PCRE2_8=ON
             -DPCRE2_BUILD_PCRE2_16=OFF -DPCRE2_BUILD_PCRE2_32=OFF -DPCRE2_SUPPORT_JIT=OFF
             -DPCRE2_BUILD_TESTS=ON -DPCRE2_BUILD_PCRE2GREP=ON -DPCRE2_SUPPORT_LIBZ=OFF
             -DPCRE2_SUPPORT_LIBBZ2=OFF -DPCRE2_SUPPORT_LIBREADLINE=OFF -DPCRE2_SUPPORT_LIBEDIT=OFF
             "-DCMAKE_C_FLAGS=${NT31_WINAPI_C_FLAGS}" ${NT31_WINAPI_CMAKE_ARGS}
  INSTALL_COMMAND ${CMAKE_COMMAND} --build <BINARY_DIR> --target install
  COMMAND ${CMAKE_COMMAND} -E copy <BINARY_DIR>/pcre2test.exe <BINARY_DIR>/pcre2grep.exe
          ${NT31_PREFIX_pcre2}/bin/)
