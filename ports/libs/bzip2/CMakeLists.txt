# The library libbz2 (static) and the program bzip2 from the unchanged source
# (BZIP2_SOURCE).
cmake_minimum_required(VERSION 3.20)
project(bzip2 C)
set(BZIP2_SOURCE "" CACHE PATH "The source directory of bzip2")
set(S ${BZIP2_SOURCE})
add_library(bz2 STATIC ${S}/blocksort.c ${S}/huffman.c ${S}/crctable.c ${S}/randtable.c
            ${S}/compress.c ${S}/decompress.c ${S}/bzlib.c)
target_compile_options(bz2 PRIVATE -w)
target_include_directories(bz2 PUBLIC $<BUILD_INTERFACE:${S}>)
add_executable(bzip2 ${S}/bzip2.c)
target_compile_options(bzip2 PRIVATE -w)
target_link_libraries(bzip2 bz2)
install(TARGETS bz2 ARCHIVE DESTINATION lib)
install(TARGETS bzip2 RUNTIME DESTINATION bin)
install(FILES ${S}/bzlib.h DESTINATION include)
