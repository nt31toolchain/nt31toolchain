# The Windows File Manager; see CMakeLists.txt in this directory.
nt31_port_source(winfile_source apps/winfile)
ExternalProject_Add(winfile
  SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DWINFILE_SOURCE=${winfile_source}
             -DCMAKE_INSTALL_PREFIX=${NT31_DIST}/winfile
  BUILD_ALWAYS ON)
nt31_require_port(nsis)
nt31_port_installer(winfile NAME "File Manager" VERSION 10.4.0.0 STAGE ${NT31_DIST}/winfile
  MARKER winfile.exe NT3_DIRECTORY WINFILE LICENSE ${winfile_source}/LICENSE
  ICON ${winfile_source}/src/winfile.ico
  ITEMS "File Manager (WinFile)|winfile.exe")
