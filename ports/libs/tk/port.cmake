# Tk (https://www.tcl-lang.org): tk86.dll with its import library, the stub
# library, the program wish86.exe and the script library, with
# CMakeLists.txt in this directory (as for Tcl). Tk is installed into the
# directory of the Tcl port: Tcl finds it there as the package "Tk".
nt31_port_source(tk_source libs/tk)
nt31_port_source(tk_tcl_source libs/tcl)
nt31_require_port(tcl)
ExternalProject_Add(tk
  DEPENDS tcl
  SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DCMAKE_INSTALL_PREFIX=${NT31_PREFIX_tcl}
             -DTK_SOURCE=${tk_source} -DTCL_SOURCE=${tk_tcl_source} -DTCL_PREFIX=${NT31_PREFIX_tcl}
  BUILD_ALWAYS ON)
