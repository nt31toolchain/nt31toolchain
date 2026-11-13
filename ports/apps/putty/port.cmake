# PuTTY (https://www.chiark.greenend.org.uk/~sgtatham/putty/): putty,
# puttytel, pscp, psftp, plink, pageant and puttygen, built with the CMake
# build of PuTTY. See README.md in this directory.
nt31_port_source(putty_source apps/putty)
set(putty_version 0.85)
ExternalProject_Add(putty
  SOURCE_DIR ${putty_source}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} ${NT31_WINAPI_CMAKE_ARGS}
    -DCMAKE_TOOLCHAIN_FILE=${CMAKE_CURRENT_LIST_DIR}/toolchain.cmake
    -DNT31_SDK_TOOLCHAIN=${NT31_SDK}/share/nt31/cmake/nt31-${NT31_TARGET}.cmake
    "-DCMAKE_C_FLAGS=${NT31_WINAPI_C_FLAGS} -DGetProcAddress=nt31_winapi_GetProcAddress"
    "-DCMAKE_RC_FLAGS=--target=${NT31_TRIPLE} -O res -DNO_MANIFESTS -I ${NT31_WINAPI_INCLUDE}"
    # No SSE code: Windows NT 3.x does not keep the SSE registers.
    -DPUTTY_GSSAPI=OFF -DHAVE_AES_NI=0 -DHAVE_SHA_NI=0 -DHAVE_CLMUL=0 -DHAVE_SHAINTRIN_H=0
  INSTALL_COMMAND ${CMAKE_COMMAND} -E make_directory ${NT31_DIST}/putty
  COMMAND ${CMAKE_COMMAND} -E chdir <BINARY_DIR> ${CMAKE_COMMAND} -E copy
          putty.exe puttytel.exe pscp.exe psftp.exe plink.exe pageant.exe puttygen.exe ${NT31_DIST}/putty/
  COMMAND ${CMAKE_COMMAND} -E copy ${putty_source}/LICENCE ${NT31_DIST}/putty/LICENCE.txt
  BUILD_ALWAYS ON)
nt31_require_port(nsis)
nt31_port_installer(putty NAME "PuTTY" VERSION ${putty_version} STAGE ${NT31_DIST}/putty
  MARKER putty.exe NT3_DIRECTORY PUTTY LICENSE ${putty_source}/LICENCE
  ICON ${putty_source}/windows/putty.ico
  ITEMS "PuTTY|putty.exe" "PuTTYgen|puttygen.exe" "Pageant|pageant.exe" "PSFTP|psftp.exe")
