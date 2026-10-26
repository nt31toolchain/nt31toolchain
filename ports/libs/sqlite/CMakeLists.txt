# SQLite (https://sqlite.org) for Windows NT 3.x from the one-file form of
# SQLite (sqlite3.c and shell.c, which the build of SQLite makes on the
# build host; see port.cmake): the static library with the file system
# layer of SQLite for Windows (os_win.c), the program sqlite3.exe and a
# test program. The functions of later systems come from winapi/; a program
# with the library needs that library too.
cmake_minimum_required(VERSION 3.20)
project(nt31-sqlite C)
enable_testing()

set(SQLITE_AMALGAMATION "" CACHE PATH "The directory with sqlite3.c, sqlite3.h and shell.c")
if(NOT EXISTS ${SQLITE_AMALGAMATION}/sqlite3.c)
  message(FATAL_ERROR "SQLITE_AMALGAMATION: no sqlite3.c in \"${SQLITE_AMALGAMATION}\"")
endif()

add_library(sqlite3 STATIC ${SQLITE_AMALGAMATION}/sqlite3.c)
target_include_directories(sqlite3 PUBLIC ${SQLITE_AMALGAMATION})
# The options of the standard builds of SQLite for a general library.
target_compile_definitions(sqlite3 PUBLIC
  SQLITE_THREADSAFE=1 SQLITE_ENABLE_FTS4 SQLITE_ENABLE_FTS5 SQLITE_ENABLE_RTREE
  SQLITE_ENABLE_MATH_FUNCTIONS SQLITE_ENABLE_COLUMN_METADATA SQLITE_ENABLE_DBSTAT_VTAB)
target_compile_options(sqlite3 PRIVATE -w)

add_executable(sqlite3_shell ${SQLITE_AMALGAMATION}/shell.c)
set_target_properties(sqlite3_shell PROPERTIES OUTPUT_NAME sqlite3)
target_compile_options(sqlite3_shell PRIVATE -w)
target_link_libraries(sqlite3_shell PRIVATE sqlite3)

add_executable(sqltest sqltest.c)
target_link_libraries(sqltest PRIVATE sqlite3)
add_test(NAME sqltest COMMAND sqltest)

install(TARGETS sqlite3 ARCHIVE DESTINATION lib)
install(TARGETS sqlite3_shell RUNTIME DESTINATION bin)
install(FILES ${SQLITE_AMALGAMATION}/sqlite3.h ${SQLITE_AMALGAMATION}/sqlite3ext.h DESTINATION include)
install(TARGETS sqlite3_shell sqltest RUNTIME DESTINATION ${NT31_DIST_DIR})
