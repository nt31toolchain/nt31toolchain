# SQLite, unchanged: the build of SQLite makes sqlite3.c and shell.c on the
# build host (it needs Tcl), then CMakeLists.txt in this directory builds
# the library and the program sqlite3.exe for the target.
nt31_port_source(sqlite_source libs/sqlite)
ExternalProject_Add(sqlite-amalgamation
  SOURCE_DIR ${sqlite_source}
  CONFIGURE_COMMAND <SOURCE_DIR>/configure
  BUILD_COMMAND make sqlite3.c shell.c
  INSTALL_COMMAND "")
ExternalProject_Get_Property(sqlite-amalgamation BINARY_DIR)
ExternalProject_Add(sqlite
  DEPENDS sqlite-amalgamation
  SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DCMAKE_INSTALL_PREFIX=${NT31_PREFIX_sqlite}
             -DSQLITE_AMALGAMATION=${BINARY_DIR}
             "-DCMAKE_C_FLAGS=${NT31_WINAPI_C_FLAGS}" ${NT31_WINAPI_CMAKE_ARGS}
             -DNT31_DIST_DIR=${NT31_DIST}/sqlite)
