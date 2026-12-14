# Tcl (https://www.tcl-lang.org): tcl86.dll with its import library, the
# stub library, the extensions registry and dde, the program tclsh86.exe
# and the script library, with CMakeLists.txt in this directory (the build
# of Tcl for Windows is for GCC of MinGW or the Microsoft tools). Uses the
# zlib port.
nt31_port_source(tcl_source libs/tcl)
nt31_require_port(zlib)
ExternalProject_Add(tcl
  DEPENDS zlib
  SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DCMAKE_INSTALL_PREFIX=${NT31_PREFIX_tcl}
             -DTCL_SOURCE=${tcl_source} -DZLIB_PREFIX=${NT31_PREFIX_zlib}
             -DNT31_WINAPI_INCLUDE=${NT31_WINAPI_INCLUDE}
  BUILD_ALWAYS ON)
