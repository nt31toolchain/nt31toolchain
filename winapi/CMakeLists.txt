# The library with the functions of Windows 95 and later systems for
# programs on Windows NT 3.x (see README.md in this directory):
#   api/*.txt   one line for each function that is looked up in the system at
#               run time, with a fallback; gen_shims.py makes the code
#   src/        replacements with own code
#   include/    the headers
# A project for the finished SDK; the top-level build configures it for
# each target (NT31_BUILD_WINAPI) and installs the result into the SDK:
#   lib/nt31/<triple>/nt31_winapi.lib and, in the directory winapi beside it,
#   import libraries without imports (shlwapi.lib, userenv.lib, imm32.lib,
#   bcrypt.lib, crypt32.lib, setupapi.lib, cfgmgr32.lib, iphlpapi.lib)
#   include/nt31/winapi (the headers and the generated declarations)
cmake_minimum_required(VERSION 3.20)
project(nt31-winapi C CXX)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

if(NOT NT31_TRIPLE)
  set(NT31_TRIPLE ${CMAKE_C_COMPILER_TARGET})
endif()

include(api/tables.cmake)

set(generated_dir ${CMAKE_CURRENT_BINARY_DIR}/generated)
file(MAKE_DIRECTORY ${generated_dir})
set(generated_sources)
set(generated_headers)
foreach(entry ${NT31_WINAPI_TABLES})
  string(REPLACE ":" ";" fields "${entry}")
  list(GET fields 0 table)
  list(GET fields 1 suffix)
  list(GET fields 2 types)
  set(name nt31_winapi_shims${suffix})
  add_custom_command(
    OUTPUT ${generated_dir}/${name}.h ${generated_dir}/${name}.c
    COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/gen_shims.py
            ${CMAKE_CURRENT_SOURCE_DIR}/api/${table}.txt
            ${generated_dir}/${name}.h ${generated_dir}/${name}.c ${types}
    DEPENDS gen_shims.py api/${table}.txt
    VERBATIM)
  list(APPEND generated_sources ${generated_dir}/${name}.c)
  list(APPEND generated_headers ${generated_dir}/${name}.h)
endforeach()
# All generated headers before the first compilation: <windows.h> of this
# directory includes some of them.
add_custom_target(generated_headers DEPENDS ${generated_headers})

add_library(nt31_winapi STATIC
  src/nt31_winapi.c src/nt31_winapi_gui.c src/nt31_winapi_random.c src/nt31_winapi_font.c
  src/nt31_winapi_bstr.c src/nt31_winapi_lookup.c src/nt31_winapi_pathcch.c src/nt31_winapi_browse.c
  src/nt31_winapi_shell.cpp src/nt31_winapi_guids.c src/nt31_winapi_comctl.c ${generated_sources})
add_dependencies(nt31_winapi generated_headers)
target_include_directories(nt31_winapi PRIVATE include src ${generated_dir})
# -Wno-ignored-attributes: on MIPS each __stdcall gives a warning.
target_compile_definitions(nt31_winapi PRIVATE STRICT)
target_compile_options(nt31_winapi PRIVATE -O2 -Wno-ignored-attributes
  $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions -fno-rtti>)
set_target_properties(nt31_winapi PROPERTIES PREFIX "" SUFFIX .lib)

# Windows NT 3.x does not have these libraries of later systems, and the
# functions are in nt31_winapi.lib: import libraries without imports, for
# build definitions and sources ("#pragma comment(lib, ...)") that name them.
if(CMAKE_SYSTEM_PROCESSOR STREQUAL "mips")
  set(machine mips)
else()
  set(machine i386)
endif()
get_filename_component(tool_dir ${CMAKE_C_COMPILER} DIRECTORY)
set(empty_libraries)
foreach(name shlwapi userenv imm32 bcrypt crypt32 setupapi cfgmgr32)
  file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/${name}.def "LIBRARY ${name}.dll\nEXPORTS\n")
  add_custom_command(OUTPUT ${name}.lib
    COMMAND ${tool_dir}/llvm-dlltool -m ${machine} -d ${CMAKE_CURRENT_BINARY_DIR}/${name}.def
            -l ${CMAKE_CURRENT_BINARY_DIR}/${name}.lib
    VERBATIM)
  list(APPEND empty_libraries ${CMAKE_CURRENT_BINARY_DIR}/${name}.lib)
endforeach()
add_custom_target(empty_libraries ALL DEPENDS ${empty_libraries})

install(TARGETS nt31_winapi ARCHIVE DESTINATION lib/nt31/${NT31_TRIPLE})
install(FILES ${empty_libraries} DESTINATION lib/nt31/${NT31_TRIPLE}/winapi)
install(DIRECTORY include/ DESTINATION include/nt31/winapi)
install(FILES ${generated_headers} DESTINATION include/nt31/winapi)

