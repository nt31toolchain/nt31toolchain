# The tests of the Windows API layer. A part of the test project of the
# toolchain (tests/CMakeLists.txt), which has the function nt31_test. See
# README.md in this directory.
#
#   winapi_tables     generated (gen_shims.py --tests): each function of the
#                     tables with a mock of the system function, and each
#                     fallback that is a constant result
#   winapi_fallbacks  the fallbacks that do work, without the system function
#   winapi_functions  the functions with own code
#   winapi_dll_search LoadLibraryEx with LOAD_WITH_ALTERED_SEARCH_PATH
#   winapi_coverage   each fallback that does work has a test (on the build
#                     host)
include(NT31WinAPI)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(winapi ${CMAKE_CURRENT_SOURCE_DIR}/..)
include(${winapi}/api/tables.cmake)

set(generated_dir ${CMAKE_CURRENT_BINARY_DIR}/generated)
file(MAKE_DIRECTORY ${generated_dir})
set(generated_tests)
set(table_names)
foreach(entry ${NT31_WINAPI_TABLES})
  string(REPLACE ":" ";" fields "${entry}")
  list(GET fields 0 table)
  list(GET fields 2 types)
  add_custom_command(
    OUTPUT ${generated_dir}/table_${table}.c
    COMMAND Python3::Interpreter ${winapi}/gen_shims.py --tests ${winapi}/api/${table}.txt
            ${generated_dir}/table_${table}.c ${table} ${types}
    DEPENDS ${winapi}/gen_shims.py ${winapi}/api/${table}.txt
    VERBATIM)
  list(APPEND generated_tests ${generated_dir}/table_${table}.c)
  list(APPEND table_names ${table})
endforeach()
# The list of the tables for the test program.
string(REPLACE ";" ") TABLE(" table_list "TABLE(${table_names})")
file(WRITE ${generated_dir}/tables.h "${table_list}\n")

function(winapi_test name)
  nt31_test(${name} ${ARGN} MUNIT LIBRARIES nt31::winapi)
  foreach(level ${optimization_levels})
    # nt31_winapi_lookup.h: the replacement of the system look-up.
    target_include_directories(${name}_${level} PRIVATE ${winapi}/src ${generated_dir})
    target_compile_definitions(${name}_${level} PRIVATE STRICT)
  endforeach()
endfunction()
winapi_test(winapi_tables tables.c ${generated_tests})
winapi_test(winapi_fallbacks fallbacks.c)
winapi_test(winapi_functions functions.c lean_windows.c windows_in_extern_c.cpp)

# Two DLLs, DLLSRCHA.DLL needs DLLSRCHB.DLL, for the search of the DLLs that
# a DLL needs (LOAD_WITH_ALTERED_SEARCH_PATH).
add_library(dll_search_b SHARED dll_search_b.c)
set_target_properties(dll_search_b PROPERTIES OUTPUT_NAME DLLSRCHB PREFIX "" SUFFIX .DLL)
add_library(dll_search_a SHARED dll_search_a.c)
target_link_libraries(dll_search_a PRIVATE dll_search_b)
set_target_properties(dll_search_a PROPERTIES OUTPUT_NAME DLLSRCHA PREFIX "" SUFFIX .DLL)
winapi_test(winapi_dll_search dll_search.c)
foreach(level ${optimization_levels})
  add_dependencies(winapi_dll_search_${level} dll_search_a)
endforeach()

add_test(NAME winapi_coverage
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/check_coverage.py ${winapi}/api
          ${CMAKE_CURRENT_SOURCE_DIR}/fallbacks.c)
