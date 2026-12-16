# The tests of the NT 3.1 Toolchain: programs for the target system that
# examine the compiler, the linker and the C++ library. The tests of the
# run-time library and of the Windows API layer are in runtime/tests and
# winapi/tests; this project builds them too. It is a project for the
# finished SDK, as a user of the SDK writes one:
#
#   cmake -G Ninja -S tests -B build-tests \
#     -DCMAKE_TOOLCHAIN_FILE=<prefix>/share/nt31/cmake/nt31-mipsel.cmake \
#     -DNT31_CRT=dll -DNT31_TEST_LAUNCHER=<program that runs a test>
#   cmake --build build-tests && ctest --test-dir build-tests
#
# The top-level build does this for each target and C runtime
# (NT31_BUILD_TESTS, target "check"). See README.md in this directory.
#
# Each test is built without and with optimization (<name>_O0, <name>_O2).
# A test program gives the exit code 42 if it passed; the launcher changes
# that to the result that CTest expects.
cmake_minimum_required(VERSION 3.20)
project(nt31-tests C CXX RC)
enable_language(ASM)
enable_testing()

set(NT31_TEST_LAUNCHER "" CACHE STRING
  "Program (with arguments, as a list) that runs a test program on a target system; see tools/")
if(NT31_TEST_LAUNCHER)
  set(CMAKE_CROSSCOMPILING_EMULATOR ${NT31_TEST_LAUNCHER})
endif()

# No options of a build type: each test sets its optimization level.
set(CMAKE_BUILD_TYPE "")
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_compile_options(-w)
# All programs and DLLs in one directory: a launcher copies it to the target
# system.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

set(optimization_levels O0 O2)

# nt31_munit.h, for the test programs of all directories.
set(NT31_TEST_SUPPORT_DIR ${CMAKE_CURRENT_SOURCE_DIR})

# The test framework µnit, for the test programs with many checks.
set(NT31_MUNIT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/munit CACHE PATH "The source of µnit")
if(NOT EXISTS ${NT31_MUNIT_DIR}/munit.c)
  message(FATAL_ERROR
    "µnit was not found in ${NT31_MUNIT_DIR}: run \"git submodule update --init third_party/munit\"")
endif()

# The libraries of the SDK, which the compiler gives to each link: a test
# program is linked again when one of them changes.
file(GLOB NT31_SDK_LIBRARIES ${NT31_PREFIX}/lib/nt31/${NT31_TRIPLE}/*.lib
     ${NT31_PREFIX}/lib/nt31/${NT31_TRIPLE}/winapi/*.lib)

# nt31_test(<name> <source>... [LEVELS <level>...] [LIBRARIES <library>...]
#           [LINK_OPTIONS <option>...]
#           [OPTIONS <option for the compiler and the link>...] [WIN32] [MUNIT])
# MUNIT: the program uses µnit (nt31_munit.h).
function(nt31_test name)
  cmake_parse_arguments(arg "WIN32;MUNIT" "" "LEVELS;LIBRARIES;OPTIONS;LINK_OPTIONS" ${ARGN})
  if(arg_MUNIT)
    list(APPEND arg_UNPARSED_ARGUMENTS ${NT31_MUNIT_DIR}/munit.c)
  endif()
  if(NOT arg_LEVELS)
    set(arg_LEVELS ${optimization_levels})
  endif()
  set(kind "")
  if(arg_WIN32)
    set(kind WIN32)
  endif()
  foreach(level ${arg_LEVELS})
    set(target ${name}_${level})
    add_executable(${target} ${kind} ${arg_UNPARSED_ARGUMENTS})
    target_compile_options(${target} PRIVATE -${level} ${arg_OPTIONS})
    target_link_options(${target} PRIVATE ${arg_OPTIONS} ${arg_LINK_OPTIONS})
    target_link_libraries(${target} PRIVATE ${arg_LIBRARIES})
    set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS ${NT31_SDK_LIBRARIES})
    if(arg_MUNIT)
      target_include_directories(${target} PRIVATE ${NT31_MUNIT_DIR} ${NT31_TEST_SUPPORT_DIR})
    endif()
    add_test(NAME ${target} COMMAND ${target})
    set_tests_properties(${target} PROPERTIES TIMEOUT 300)
  endforeach()
endfunction()

# check_function_exists declares the function itself: the prefix headers of
# the runtime must not give a second declaration.
include(CheckFunctionExists)
foreach(function vprintf wmemcmp)
  check_function_exists(${function} NT31_HAVE_${function})
  if(NOT NT31_HAVE_${function})
    message(SEND_ERROR "check_function_exists does not find ${function}")
  endif()
endforeach()

# The C runtime and the compiler.
nt31_test(ieee_results ieee_results.c)
foreach(name setjmp sigsegv unhandled_filter jump_table alloca int64 complex seh stack_overflow destructor_attribute)
  nt31_test(${name} ${name}.c)
endforeach()
# Wine's crtdll.dll does not call the SIGSEGV handler (docs/internals.md,
# "Known limits").
if(NT31_CRT STREQUAL "dll" AND NT31_TEST_LAUNCHER MATCHES "wine")
  set_tests_properties(sigsegv_O0 sigsegv_O2 PROPERTIES DISABLED ON)
endif()

# C++: the Microsoft ABI, exceptions, RTTI, libc++. Without C++ exceptions
# (-fno-exceptions), the tests of exceptions are not built; the others
# leave out their checks of exceptions (__cpp_exceptions).
include(CheckCXXSourceCompiles)
check_cxx_source_compiles("int main() { try { throw 1; } catch (int) {} return 0; }" NT31_HAVE_CXX_EXCEPTIONS)
set(exception_tests eh_basic eh_libcxx eh_edge eh_nested_catch eh_uncaught operator_new operator_new_replace)
foreach(name msabi_vtable msabi_layout cxx20 cxx23 hypot rtti rtti_vbase rtti_ambiguous ${exception_tests}
             iostream filesystem threads thread_local static_init setjmp_cxx vcall_thunk)
  if(name IN_LIST exception_tests AND NOT NT31_HAVE_CXX_EXCEPTIONS)
    continue()
  endif()
  nt31_test(${name} ${name}.cpp)
endforeach()
# C++ exceptions with LTO: the bitcode names the personality
# __CxxFrameHandler3, also on the processors whose code names another
# handler.
if(NT31_HAVE_CXX_EXCEPTIONS)
  nt31_test(eh_lto eh_basic.cpp LEVELS O2 OPTIONS -flto=thin)
endif()

# C++ exceptions between the code of clang and of Visual C++ 4.x: with the
# object of vc4/eh_vc4_part.cpp that its compiler made for the processor.
set(NT31_VC4_OBJECT "" CACHE FILEPATH
  "eh_vc4_part.obj, compiled by Visual C++ 4.x (cl /c /GX) for the processor of the target; empty: no test eh_vc4")
if(NT31_VC4_OBJECT)
  nt31_test(eh_vc4 eh_vc4.cpp ${NT31_VC4_OBJECT})
endif()

# COFF symbols and line numbers for the debuggers of the system.
nt31_test(debuginfo debuginfo.c OPTIONS -g)

# Resources, with the resource compiler support of CMake.
nt31_test(resource resource.c resource.rc LEVELS O2 LIBRARIES user32 version)

# Two DLLs with the same preferred base address, and the program that loads
# them.
foreach(number 1 2)
  add_library(reloc${number} SHARED reloc_dll.c)
  target_compile_options(reloc${number} PRIVATE -O2)
  set_target_properties(reloc${number} PROPERTIES OUTPUT_NAME RELOC${number} PREFIX "" SUFFIX .DLL
                        LINK_DEPENDS "${NT31_SDK_LIBRARIES}")
endforeach()
nt31_test(reloc reloc.c LEVELS O2)
# The object files of the SDK, which the linker finds in the library
# directories.
nt31_test(setargv setargv.c LEVELS O2 LINK_OPTIONS -Wl,setargv.obj)
nt31_test(binmode binmode.c LEVELS O2 LINK_OPTIONS -Wl,binmode.obj)
add_dependencies(reloc_O2 reloc1 reloc2)

# A DLL with atexit functions and a static object with a destructor: they
# run when the program frees the DLL.
add_library(atexit_dll SHARED dll_atexit_dll.cpp)
target_compile_options(atexit_dll PRIVATE -O2)
set_target_properties(atexit_dll PROPERTIES OUTPUT_NAME ATEXIT PREFIX "" SUFFIX .DLL
                      LINK_DEPENDS "${NT31_SDK_LIBRARIES}")
nt31_test(dll_atexit dll_atexit.c LEVELS O2)
add_dependencies(dll_atexit_O2 atexit_dll)

# A DLL that starts a thread of the run-time library stays loaded after
# FreeLibrary.
add_library(pin_dll SHARED dll_pin_dll.c)
target_compile_options(pin_dll PRIVATE -O2)
set_target_properties(pin_dll PROPERTIES OUTPUT_NAME PIN PREFIX "" SUFFIX .DLL
                      LINK_DEPENDS "${NT31_SDK_LIBRARIES}")
nt31_test(dll_pin dll_pin.c LEVELS O2)
add_dependencies(dll_pin_O2 pin_dll)

# A DLL with its import library, and a program that imports from it.
add_library(import_dll SHARED import_dll.c)
target_compile_options(import_dll PRIVATE -O2)
set_target_properties(import_dll PROPERTIES OUTPUT_NAME IMPORT PREFIX "" SUFFIX .DLL
                      LINK_DEPENDS "${NT31_SDK_LIBRARIES}")
nt31_test(import import.c LIBRARIES import_dll)

get_filename_component(tool_dir ${CMAKE_C_COMPILER} DIRECTORY)
if(CMAKE_SYSTEM_PROCESSOR STREQUAL "mips" OR CMAKE_SYSTEM_PROCESSOR STREQUAL "ppc")
  # Uses the function table interface of the system for MIPS and PowerPC.
  add_custom_command(OUTPUT ntdll.lib
    COMMAND ${tool_dir}/llvm-dlltool -m ${CMAKE_SYSTEM_PROCESSOR} -d ${CMAKE_CURRENT_SOURCE_DIR}/ntdll.def
            -l ${CMAKE_CURRENT_BINARY_DIR}/ntdll.lib
    DEPENDS ntdll.def
    VERBATIM)
  add_custom_target(ntdll_lib DEPENDS ntdll.lib)
  if(CMAKE_SYSTEM_PROCESSOR STREQUAL "mips")
    set(unwind_source unwind_walk.c)
  else()
    set(unwind_source unwind_walk_ppc.c)
  endif()
  nt31_test(unwind_walk ${unwind_source} LIBRARIES ${CMAKE_CURRENT_BINARY_DIR}/ntdll.lib)
  add_dependencies(unwind_walk_O0 ntdll_lib)
  add_dependencies(unwind_walk_O2 ntdll_lib)
endif()

# The large code model (PowerPC only): a module whose own globals and
# taken function addresses do not fit the 64 KB TOC. See the comment at
# the top of large_code_model.c and large_code_model_gen.py.
if(CMAKE_SYSTEM_PROCESSOR STREQUAL "ppc")
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  set(lcm_globals ${CMAKE_CURRENT_BINARY_DIR}/lcm_globals.c)
  add_custom_command(OUTPUT ${lcm_globals}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/large_code_model_gen.py ${lcm_globals}
    DEPENDS large_code_model_gen.py
    VERBATIM)
  nt31_test(large_code_model large_code_model.c ${lcm_globals} OPTIONS -mcmodel=large)
  # thread_local.cpp and static_init.cpp with the large code model: Windows
  # TLS (_tls_index) has its own path past the small-model TOC.
  nt31_test(thread_local_large thread_local.cpp OPTIONS -mcmodel=large)
  nt31_test(static_init_large static_init.cpp OPTIONS -mcmodel=large)
  # The reloc test with large code model DLLs: their REFHI/REFLO
  # addresses need base relocations when the system moves a DLL.
  foreach(number 1 2)
    add_library(relocl${number} SHARED reloc_dll.c)
    target_compile_options(relocl${number} PRIVATE -O2 -mcmodel=large)
    target_compile_definitions(relocl${number} PRIVATE RELOC_DLL="RELOCL")
    set_target_properties(relocl${number} PROPERTIES OUTPUT_NAME RELOCL${number} PREFIX "" SUFFIX .DLL
                          LINK_DEPENDS "${NT31_SDK_LIBRARIES}")
  endforeach()
  nt31_test(reloc_large reloc.c LEVELS O2 OPTIONS -mcmodel=large)
  target_compile_definitions(reloc_large_O2 PRIVATE RELOC_DLL="RELOCL")
  add_dependencies(reloc_large_O2 relocl1 relocl2)

  # The invoke mechanism of xptcall for PowerPC (xptcppc_nt.h of the
  # palemoon port) without XPCOM. Needs the palemoon submodule.
  set(xptc_ppc_dir ${CMAKE_CURRENT_SOURCE_DIR}/../ports/apps/palemoon/src/platform/xpcom/reflect/xptcall/md/win32)
  if(EXISTS ${xptc_ppc_dir}/xptcinvoke_asm_ppc_nt.s)
    nt31_test(xptc_ppc_invoke xptc_ppc_invoke.cpp
              ${xptc_ppc_dir}/xptcinvoke_asm_ppc_nt.s
              OPTIONS -I${xptc_ppc_dir})
    nt31_test(xptc_ppc_stubs xptc_ppc_stubs.cpp
              ${xptc_ppc_dir}/xptcstubs_asm_ppc_nt.s
              OPTIONS -I${xptc_ppc_dir})
  else()
    message(STATUS "xptc_ppc_invoke/xptc_ppc_stubs tests skipped: palemoon submodule not initialized")
  endif()
endif()

# ffi_call and ffi_closure of ports/libs/libffi on all targets. Needs the
# libffi submodule.
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/../ports/libs/libffi/src/configure.ac)
  add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../ports/libs/libffi libffi-build)
  nt31_test(libffi libffi.c LIBRARIES ffi
            OPTIONS -I${CMAKE_CURRENT_BINARY_DIR}/libffi-build/include -DFFI_STATIC_BUILD)
else()
  message(STATUS "libffi test skipped: ports/libs/libffi/src submodule not initialized")
endif()

# The tests of the libraries of the toolchain are in the directories of the
# libraries. The Windows API layer is for the DLL C runtime.
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../runtime/tests runtime-tests)
if(NOT NT31_CRT STREQUAL "static")
  add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../winapi/tests winapi-tests)
endif()
