# The ports: current software for Windows NT 3.x, built with an installed
# NT 3.1 SDK toolchain for one target.
#
#   cmake -G Ninja -S ports -B build-ports -DNT31_SDK=<prefix> -DNT31_TARGET=mipsel
#   cmake --build build-ports                  # all ports of NT31_PORTS
#   cmake --build build-ports --target curl    # one port and what it needs
#
# The sources are submodules (ports/<kind>/<name>/src) with the changes for
# Windows NT 3.x; "git submodule update --init ports/<kind>/<name>/src" gets
# one. The applications of ports/apps use the libraries of the installed
# toolchain (<prefix>/ports/<triple>); a library that it does not have is
# built from ports/libs into its own directory, <build>/prefix/<name>.
# The results of the applications are in <build>/dist/<name>.
#
# All ports use the DLL C runtime of the system (crtdll.dll): the libraries
# are for programs that are built with -fms-runtime-lib=dll.
#
# The build host needs the tools that the build systems of the ports use
# (perl, make, autoconf 2.13, SCons, Tcl, yasm, zip, ...); see README.md in
# this directory. Linux hosts only.
cmake_minimum_required(VERSION 3.20)
project(nt31-ports LANGUAGES NONE)
include(ExternalProject)
include(ProcessorCount)
# The installers convert their icons with a script (cmake/nt3_icon.py).
find_package(Python3 REQUIRED COMPONENTS Interpreter)
list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)

set(NT31_SDK "" CACHE PATH "The installed NT 3.1 SDK toolchain (with the imported Microsoft SDK)")
set(NT31_TARGET "i686" CACHE STRING "The target processor: i686, mipsel, powerpcle or alpha")
set(NT31_ALL_PORTS zlib bzip2 xz zstd libuv libarchive expat jsoncpp rhash libpng libjpeg tcl tk openssl sqlite libffi libvncserver sdl3 iniparser curl python openssh vnc nsis 7zip winfile vim isle palemoon classicube putty pcre2 nginx mupdf simutrans freetype openttd ninja cmake)
set(NT31_PORTS "curl;python;openssh;vnc;7zip;winfile;vim;isle;palemoon;classicube;putty;nginx;mupdf;simutrans;openttd;ninja;cmake" CACHE STRING
  "The ports to build (all: ${NT31_ALL_PORTS}); what a port needs is added")

include(NT31Port)

set(NT31_PORT_DIR_zlib libs/zlib)
set(NT31_PORT_DIR_bzip2 libs/bzip2)
set(NT31_PORT_DIR_xz libs/xz)
set(NT31_PORT_DIR_zstd libs/zstd)
set(NT31_PORT_DIR_libpng libs/libpng)
set(NT31_PORT_DIR_libjpeg libs/libjpeg)
set(NT31_PORT_DIR_tcl libs/tcl)
set(NT31_PORT_DIR_tk libs/tk)
set(NT31_PORT_DIR_openssl libs/openssl)
set(NT31_PORT_DIR_sqlite libs/sqlite)
set(NT31_PORT_DIR_libffi libs/libffi)
set(NT31_PORT_DIR_libvncserver libs/libvncserver)
set(NT31_PORT_DIR_sdl3 libs/sdl3)
set(NT31_PORT_DIR_iniparser libs/iniparser)
set(NT31_PORT_DIR_pcre2 libs/pcre2)
set(NT31_PORT_DIR_freetype libs/freetype)
set(NT31_PORT_DIR_libuv libs/libuv)
set(NT31_PORT_DIR_libarchive libs/libarchive)
set(NT31_PORT_DIR_expat libs/expat)
set(NT31_PORT_DIR_jsoncpp libs/jsoncpp)
set(NT31_PORT_DIR_rhash libs/rhash)
set(NT31_PORT_DIR_curl apps/curl)
set(NT31_PORT_DIR_python apps/python)
set(NT31_PORT_DIR_openssh apps/openssh)
set(NT31_PORT_DIR_vnc apps/vnc)
set(NT31_PORT_DIR_nsis apps/nsis)
set(NT31_PORT_DIR_7zip apps/7zip)
set(NT31_PORT_DIR_winfile apps/winfile)
set(NT31_PORT_DIR_vim apps/vim)
set(NT31_PORT_DIR_isle apps/isle)
set(NT31_PORT_DIR_palemoon apps/palemoon)
set(NT31_PORT_DIR_classicube apps/classicube)
set(NT31_PORT_DIR_putty apps/putty)
set(NT31_PORT_DIR_nginx apps/nginx)
set(NT31_PORT_DIR_mupdf apps/mupdf)
set(NT31_PORT_DIR_simutrans apps/simutrans)
set(NT31_PORT_DIR_openttd apps/openttd)
set(NT31_PORT_DIR_ninja apps/ninja)
set(NT31_PORT_DIR_cmake apps/cmake)

# A port file can ask for another port with nt31_require_port().
foreach(port ${NT31_PORTS})
  nt31_add_port(${port})
endforeach()
get_property(NT31_ADDED_PORTS GLOBAL PROPERTY NT31_ADDED_PORTS)
message(STATUS "Ports for ${NT31_TRIPLE}: ${NT31_ADDED_PORTS}")
