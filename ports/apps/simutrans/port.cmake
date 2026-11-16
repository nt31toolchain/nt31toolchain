# Simutrans (https://www.simutrans.com): the transport simulation game, with
# the GDI backend of Simutrans for Windows, built with the CMake build of
# Simutrans on a copy of the source (it writes revision.h into its source).
# The same program runs a game server (simutrans -server). See README.md in
# this directory.
#
# Settings and why:
#   SIMUTRANS_BACKEND=gdi  windows of Windows, waveOut and MIDI of the system
#   MULTI_THREAD=OFF       the drawing threads need condition variables of
#                          later systems (pthreads emulation of Simutrans)
#   USE_UPNP, FLUIDSYNTH, FONTCONFIG OFF
#                          libraries that have no port here
#   USE_IP4_ONLY           the system has no IPv6
#   USE_XAUDIO2=OFF        sound through waveOut (an option of the change in
#                          the submodule); XAudio2 needs Windows 8
#   NOMINMAX, WIN32_LEAN_AND_MEAN
#                          as the build of Simutrans sets them for Visual C++
#   RGB555                 16-bit pixels with 5 bits for each colour: GDI of
#                          Windows NT 3.1 ignores the colour masks of a
#                          16-bit DIB (BI_BITFIELDS, 5-6-5 of Simutrans)
#   zstd, FreeType through pkg-config
#                          the build of Simutrans finds them only so
nt31_port_source(simutrans_source apps/simutrans)
nt31_require_port(zlib bzip2 libpng zstd freetype)
set(simutrans_version 125.0.1)
nt31_copy_source_command(simutrans_copy ${simutrans_source})
set(simutrans_stage ${NT31_DIST}/simutrans)
# pkg-config files for the static libraries of the ports: libpng installs
# none (freetype2.pc requires one), libzstd.pc names the library zstd.
set(simutrans_pkgconfig ${CMAKE_BINARY_DIR}/simutrans-pkgconfig)
file(WRITE ${simutrans_pkgconfig}/libpng.pc
  "Name: libpng\nDescription: the port libpng\nVersion: 1.6\n"
  "Libs: -L${NT31_PREFIX_libpng}/lib -llibpng16_static\nCflags: -I${NT31_PREFIX_libpng}/include\n")
file(WRITE ${simutrans_pkgconfig}/libzstd.pc
  "Name: libzstd\nDescription: the port zstd\nVersion: 1.5\n"
  "Libs: -L${NT31_PREFIX_zstd}/lib -lzstd_static\nCflags: -I${NT31_PREFIX_zstd}/include\n")
ExternalProject_Add(simutrans
  DEPENDS zlib bzip2 libpng zstd freetype
  SOURCE_DIR ${CMAKE_BINARY_DIR}/src/simutrans
  DOWNLOAD_COMMAND ${simutrans_copy}
  CONFIGURE_COMMAND ${CMAKE_COMMAND} -E env PKG_CONFIG_LIBDIR=${simutrans_pkgconfig}:${NT31_PREFIX_freetype}/lib/pkgconfig:${NT31_PREFIX_zlib}/share/pkgconfig
    ${CMAKE_COMMAND} -G Ninja -S <SOURCE_DIR> -B <BINARY_DIR> ${NT31_CMAKE_ARGS} ${NT31_WINAPI_CMAKE_ARGS}
    "-DCMAKE_C_FLAGS=${NT31_WINAPI_C_FLAGS}"
    "-DCMAKE_CXX_FLAGS=${NT31_WINAPI_C_FLAGS} -DNOMINMAX -DWIN32_LEAN_AND_MEAN -DRGB555"
    -DSIMUTRANS_BACKEND=gdi -DSIMUTRANS_MULTI_THREAD=OFF -DSIMUTRANS_USE_UPNP=OFF
    -DSIMUTRANS_USE_FLUIDSYNTH_MIDI=OFF -DSIMUTRANS_USE_FONTCONFIG=OFF -DSIMUTRANS_USE_IP4_ONLY=ON
    -DSIMUTRANS_USE_CCACHE=OFF -DSIMUTRANS_USE_XAUDIO2=OFF -DSIMUTRANS_USE_REVISION=11871
    -DZLIB_ROOT=${NT31_PREFIX_zlib} -DBZIP2_INCLUDE_DIR=${NT31_PREFIX_bzip2}/include
    -DBZIP2_LIBRARY=${NT31_PREFIX_bzip2}/lib/bz2.lib -DPNG_ROOT=${NT31_PREFIX_libpng}
  BUILD_COMMAND ${CMAKE_COMMAND} --build <BINARY_DIR> --target simutrans
  INSTALL_COMMAND ${CMAKE_COMMAND} -E rm -rf ${simutrans_stage}
  COMMAND ${CMAKE_COMMAND} -E copy_directory <SOURCE_DIR>/simutrans ${simutrans_stage}
  COMMAND ${CMAKE_COMMAND} -E copy <BINARY_DIR>/simutrans/simutrans.exe ${simutrans_stage}/
  COMMAND ${CMAKE_COMMAND} -E copy <SOURCE_DIR>/LICENSE.txt ${simutrans_stage}/
  BUILD_ALWAYS ON)
nt31_require_port(nsis)
nt31_port_installer(simutrans NAME "Simutrans" VERSION ${simutrans_version} STAGE ${simutrans_stage}
  MARKER simutrans.exe NT3_DIRECTORY SIMUTRAN LICENSE ${simutrans_source}/LICENSE.txt
  ICON ${simutrans_source}/src/Windows/simutrans.ico
  ITEMS "Simutrans|simutrans.exe")
