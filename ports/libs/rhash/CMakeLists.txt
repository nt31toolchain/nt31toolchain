# librhash of RHash as a static library, for the port file of this
# directory. RHASH_SOURCE is the source of RHash.
cmake_minimum_required(VERSION 3.20)
project(librhash C)
file(GLOB sources ${RHASH_SOURCE}/librhash/*.c)
list(FILTER sources EXCLUDE REGEX "/(test_[a-z_]+|plug_openssl)\\.c$")
add_library(rhash STATIC ${sources})
# The configure script of RHash gives the version as 0xMMmmpp00.
file(STRINGS ${RHASH_SOURCE}/version.h version REGEX "define VERSION")
string(REGEX MATCH "([0-9]+)\\.([0-9]+)\\.([0-9]+)" version "${version}")
math(EXPR xversion "(${CMAKE_MATCH_1} << 24) | (${CMAKE_MATCH_2} << 16) | (${CMAKE_MATCH_3} << 8)" OUTPUT_FORMAT HEXADECIMAL)
target_compile_definitions(rhash PRIVATE RHASH_XVERSION=${xversion})
install(TARGETS rhash ARCHIVE DESTINATION lib)
install(FILES ${RHASH_SOURCE}/librhash/rhash.h ${RHASH_SOURCE}/librhash/rhash_torrent.h DESTINATION include)
install(FILES ${RHASH_SOURCE}/COPYING DESTINATION share/doc/rhash)
