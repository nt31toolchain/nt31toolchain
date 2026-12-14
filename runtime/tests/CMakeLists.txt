# The tests of the run-time library: the functions that it adds to the C
# runtime and the system of 1993. A part of the test project of the
# toolchain (tests/CMakeLists.txt), which has the function nt31_test.

# Functions of later C runtimes and systems for C programs.
nt31_test(compat compat.c MUNIT LIBRARIES ws2_32)
nt31_test(snprintf snprintf.c MUNIT)
nt31_test(c99math c99math.c MUNIT)
nt31_test(c99math_cxx c99math_cxx.cpp)
nt31_test(crt_names crt_names.c crt_old_names.c crt_stat.c crt_own_share.c MUNIT)
set_source_files_properties(crt_own_share.c PROPERTIES
  INCLUDE_DIRECTORIES ${CMAKE_CURRENT_SOURCE_DIR}/own_share)
nt31_test(system_names system_names.c MUNIT LIBRARIES advapi32)
nt31_test(widepath widepath.c)
nt31_test(signal_table signal_table.c)
# The entry points for wide characters.
nt31_test(wmain wmain.c)
nt31_test(wmain_cxx wmain_cxx.cpp)
nt31_test(wwinmain wwinmain.c WIN32)
nt31_test(winmain winmain.c WIN32)
nt31_test(resource_languages resource_languages.c resource_languages.rc LIBRARIES user32)

# On the build host: runtime/THIRD-PARTY-NOTICES.txt has the notices of the
# OpenLibm files that runtime/CMakeLists.txt compiles.
find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(NAME runtime_notices
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/../notices.py --check
          ${CMAKE_CURRENT_SOURCE_DIR}/../CMakeLists.txt ${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/openlibm
          ${CMAKE_CURRENT_SOURCE_DIR}/../THIRD-PARTY-NOTICES.txt)
