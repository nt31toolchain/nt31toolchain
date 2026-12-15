# CPython; see CMakeLists.txt in this directory.
nt31_port_source(python_source apps/python)
if(NT31_PYTHON_MINIMAL)
  set(python_ports openssl zlib libffi)
else()
  set(python_ports openssl zlib libffi bzip2 xz sqlite tcl tk)
endif()
nt31_require_port(${python_ports})
nt31_ca_bundle(python_ca_bundle)
# The frozen modules and the .pyc files need the bytecode of this source:
# the build host interpreter of CPython's own build, made from it.
set(python_host ${CMAKE_BINARY_DIR}/python-host)
ExternalProject_Add(python-host
  SOURCE_DIR ${python_source}
  BINARY_DIR ${python_host}
  CONFIGURE_COMMAND <SOURCE_DIR>/configure --without-ensurepip --disable-test-modules
  BUILD_COMMAND make -j${NT31_JOBS} _bootstrap_python
  INSTALL_COMMAND ""
  BUILD_ALWAYS ON)
ExternalProject_Add(python
  DEPENDS python-host ${python_ports}
  SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DPYTHON_SOURCE=${python_source}
             -DNT31_HOST_PYTHON=${python_host}/_bootstrap_python
             -DNT31_PYTHON_MINIMAL=${NT31_PYTHON_MINIMAL} -DNT31_CA_BUNDLE=${python_ca_bundle}
             -DCMAKE_INSTALL_PREFIX=${NT31_DIST}/python -DCMAKE_BUILD_TYPE=
  BUILD_ALWAYS ON)
if(NOT NT31_PYTHON_MINIMAL)
  nt31_require_port(nsis)
  nt31_port_installer(python NAME "Python" VERSION 3.13.7 STAGE ${NT31_DIST}/python
    MARKER python.exe NT3_DIRECTORY PYTHON LICENSE ${python_source}/LICENSE
    ITEMS "Python|python.exe" "IDLE|pythonw.exe|-m idlelib|1")
endif()
