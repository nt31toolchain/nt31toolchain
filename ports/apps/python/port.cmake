# CPython; see CMakeLists.txt in this directory.
nt31_port_source(python_source apps/python)
nt31_require_port(openssl zlib libffi bzip2 xz sqlite tcl tk)
ExternalProject_Add(python
  DEPENDS openssl zlib libffi bzip2 xz sqlite tcl tk
  SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DPYTHON_SOURCE=${python_source}
             -DCMAKE_INSTALL_PREFIX=${NT31_DIST}/python -DCMAKE_BUILD_TYPE=)
nt31_require_port(nsis)
nt31_port_installer(python NAME "Python" VERSION 3.13.7 STAGE ${NT31_DIST}/python
  MARKER python.exe NT3_DIRECTORY PYTHON LICENSE ${python_source}/LICENSE
  ITEMS "Python|python.exe" "IDLE|pythonw.exe|-m idlelib|1")
