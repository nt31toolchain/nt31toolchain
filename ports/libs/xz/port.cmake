# XZ Utils (https://tukaani.org/xz), unchanged: the library liblzma and the
# program xz, with the CMake build of XZ Utils. The threads are those of the
# first Windows versions (XZ_THREADS=win95); the functions of later systems
# come from winapi/, and a program with liblzma needs that library too.
nt31_port_source(xz_source libs/xz)
ExternalProject_Add(xz
  SOURCE_DIR ${xz_source}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DCMAKE_INSTALL_PREFIX=${NT31_PREFIX_xz}
             -DBUILD_SHARED_LIBS=OFF -DXZ_THREADS=win95 -DXZ_NLS=OFF -DXZ_DOC=OFF
             -DXZ_ASM_I386=OFF -DXZ_TOOL_SCRIPTS=OFF -DXZ_TOOL_SYMLINKS=OFF
             -DXZ_TOOL_LZMAINFO=OFF -DXZ_TOOL_LZMADEC=OFF -DXZ_TOOL_XZDEC=OFF
             -DBUILD_TESTING=OFF "-DCMAKE_C_FLAGS=-w ${NT31_WINAPI_C_FLAGS}"
             ${NT31_WINAPI_CMAKE_ARGS})
