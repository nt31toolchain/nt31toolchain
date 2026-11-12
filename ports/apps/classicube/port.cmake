# ClassiCube; see CMakeLists.txt in this directory.
nt31_port_source(classicube_source apps/classicube)
ExternalProject_Add(classicube
  SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DCLASSICUBE_SOURCE=${classicube_source}
             -DCMAKE_INSTALL_PREFIX=${NT31_DIST}/classicube
  BUILD_ALWAYS ON)
nt31_require_port(nsis)
nt31_port_installer(classicube NAME "ClassiCube" VERSION 1.3.9 STAGE ${NT31_DIST}/classicube
  MARKER ClassiCube.exe NT3_DIRECTORY CLASSICUB LICENSE ${classicube_source}/license.txt
  ICON ${classicube_source}/misc/CCicon.ico
  ITEMS "ClassiCube|ClassiCube.exe")
