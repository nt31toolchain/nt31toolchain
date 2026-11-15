# MuPDF (https://mupdf.com): the viewer mupdf.exe (platform/x11/win_main.c)
# and mutool.exe, for PDF, XPS, EPUB, CBZ and images, built with the
# makefile of MuPDF on a copy of the source; the viewer is linked here,
# because only the Visual Studio project of MuPDF builds it. See README.md
# in this directory.
#
# Settings and why:
#   OS=nt31                no settings of a known system of the makefile
#   HAVE_X11=no ...        no X11, OpenGL viewer, curl and threads
#   USE_SYSTEM_ZLIB, USE_SYSTEM_LIBJPEG
#                          the ports zlib and libjpeg; the other libraries
#                          are those of MuPDF (submodules of thirdparty/)
#   ARCH_HAS_SSE=0         no SSE code: Windows NT 3.x does not keep the SSE
#                          registers in a thread switch
#   visualc/include        the strings.h of gumbo-parser for Visual C++
nt31_port_source(mupdf_source apps/mupdf)
nt31_require_port(zlib libjpeg)
set(mupdf_version 1.28.6)
nt31_copy_source_command(mupdf_copy ${mupdf_source})
set(mupdf_cc ${NT31_SDK}/bin/${NT31_TRIPLE}-clang)
set(mupdf_crt -fms-runtime-lib=${NT31_PORT_CRT})
set(mupdf_winapi_libs -L${NT31_SDK}/lib/nt31/${NT31_TRIPLE}/winapi -lnt31_winapi -luser32 -lgdi32 -ladvapi32
  -lcomdlg32 -lshell32)
set(mupdf_system_libs -L${NT31_PREFIX_zlib}/lib -lz -L${NT31_PREFIX_libjpeg}/lib -ljpeg-static)
string(JOIN " " mupdf_xlibs ${mupdf_crt} ${mupdf_winapi_libs})
string(JOIN " " mupdf_xcflags ${mupdf_crt} -isystem ${NT31_WINAPI_INCLUDE} -w -DARCH_HAS_SSE=0
  -I${NT31_PREFIX_zlib}/include -Ithirdparty/gumbo-parser/visualc/include)
set(mupdf_make ${NT31_ENV} make -j${NT31_JOBS} OS=nt31 build=release HAVE_X11=no HAVE_GLUT=no HAVE_CURL=no
  HAVE_PTHREAD=no CC=${mupdf_cc} CXX=${mupdf_cc}++ AR=${NT31_SDK}/bin/llvm-ar
  USE_SYSTEM_ZLIB=yes SYS_ZLIB_CFLAGS=-I${NT31_PREFIX_zlib}/include "SYS_ZLIB_LIBS=-L${NT31_PREFIX_zlib}/lib -lz"
  USE_SYSTEM_LIBJPEG=yes SYS_LIBJPEG_CFLAGS=-I${NT31_PREFIX_libjpeg}/include
  "SYS_LIBJPEG_LIBS=-L${NT31_PREFIX_libjpeg}/lib -ljpeg-static" "XCFLAGS=${mupdf_xcflags}" "XLIBS=${mupdf_xlibs}")
set(mupdf_stage ${NT31_DIST}/mupdf)
ExternalProject_Add(mupdf
  DEPENDS zlib libjpeg
  SOURCE_DIR ${CMAKE_BINARY_DIR}/src/mupdf
  DOWNLOAD_COMMAND ${mupdf_copy}
  BUILD_IN_SOURCE ON
  CONFIGURE_COMMAND ""
  BUILD_COMMAND ${mupdf_make} libs tools
  COMMAND ${mupdf_cc} ${mupdf_crt} -isystem ${NT31_WINAPI_INCLUDE} -O2 -w -Iinclude -c
          platform/x11/win_main.c platform/x11/pdfapp.c
  COMMAND ${NT31_SDK}/bin/llvm-rc /C 1252 -I ${NT31_WINAPI_INCLUDE} -I platform/x11 /fo win_res.res
          platform/x11/win_res.rc
  COMMAND ${mupdf_cc} ${mupdf_crt} win_main.o pdfapp.o win_res.res build/release/libmupdf.a
          build/release/libmupdf-third.a ${mupdf_system_libs} ${mupdf_winapi_libs} -Wl,/subsystem:windows
          -o mupdf.exe
  INSTALL_COMMAND ${CMAKE_COMMAND} -E rm -rf ${mupdf_stage}
  COMMAND ${CMAKE_COMMAND} -E make_directory ${mupdf_stage}
  COMMAND ${CMAKE_COMMAND} -E copy mupdf.exe ${mupdf_stage}/
  COMMAND ${CMAKE_COMMAND} -E copy build/release/mutool ${mupdf_stage}/mutool.exe
  COMMAND ${CMAKE_COMMAND} -E copy COPYING ${mupdf_stage}/COPYING.txt
  BUILD_ALWAYS ON)
nt31_require_port(nsis)
nt31_port_installer(mupdf NAME "MuPDF" VERSION ${mupdf_version} STAGE ${mupdf_stage}
  MARKER mupdf.exe NT3_DIRECTORY MUPDF LICENSE ${mupdf_source}/COPYING
  ICON ${mupdf_source}/platform/x11/mupdf.ico
  ITEMS "MuPDF|mupdf.exe")
