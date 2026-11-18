# libffi (https://sourceware.org/libffi/) as a static library for Windows NT
# 3.x, without the configure script of libffi: this file makes the headers
# that the script makes (ffi.h, fficonfig.h) and compiles the sources of
# the target.
#   i386   the x86 code of libffi
#   MIPS   the C code of libffi for the o32 ABI, with the assembly functions
#          of ffi_mips_o32.S: the ones of libffi are for ELF and position-
#          independent code
#   PowerPC the target of this port in ppc_nt/: the calling convention of
#          Windows NT differs from those that libffi has
#   Alpha  the target of this port in alpha_nt/ (32-bit pointers, the
#          calling convention of Windows NT; libffi has OSF/1 and Linux)
cmake_minimum_required(VERSION 3.20)
project(nt31-libffi C ASM)

set(LIBFFI_SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/src CACHE PATH "The libffi source")
set(S ${LIBFFI_SOURCE})
if(CMAKE_SYSTEM_PROCESSOR STREQUAL "mips")
  set(ffi_target MIPS)
  set(ffi_dir ${S}/src/mips)
  set(ffi_assembly ${CMAKE_CURRENT_SOURCE_DIR}/ffi_mips_o32.S)
elseif(CMAKE_SYSTEM_PROCESSOR STREQUAL "ppc")
  set(ffi_target POWERPC_NT)
  set(ffi_dir ${CMAKE_CURRENT_SOURCE_DIR}/ppc_nt)
  set(ffi_assembly ${ffi_dir}/ffi.S)
elseif(CMAKE_SYSTEM_PROCESSOR STREQUAL "alpha")
  set(ffi_target ALPHA_NT)
  set(ffi_dir ${CMAKE_CURRENT_SOURCE_DIR}/alpha_nt)
  set(ffi_assembly ${ffi_dir}/ffi.S)
else()
  set(ffi_target X86_WIN32)
  set(ffi_dir ${S}/src/x86)
  set(ffi_assembly ${S}/src/x86/sysv.S)
endif()

set(generated ${CMAKE_CURRENT_BINARY_DIR}/include)
file(READ ${S}/include/ffi.h.in text)
string(REPLACE "@VERSION@" "3.4.6" text "${text}")
string(REPLACE "@TARGET@" "${ffi_target}" text "${text}")
string(REPLACE "@HAVE_LONG_DOUBLE@" "0" text "${text}")
string(REPLACE "@HAVE_LONG_DOUBLE_VARIANT@" "0" text "${text}")
string(REPLACE "@FFI_EXEC_TRAMPOLINE_TABLE@" "0" text "${text}")
file(WRITE ${generated}/ffi.h "${text}")
file(COPY ${ffi_dir}/ffitarget.h DESTINATION ${generated})
file(WRITE ${generated}/fficonfig.h [=[
/* Made by ports/libs/libffi/CMakeLists.txt in place of the configure
   script of libffi. */
#define HAVE_ALLOCA 1
#define HAVE_MEMCPY 1
#define STDC_HEADERS 1
#define EH_FRAME_FLAGS "a"
#define SIZEOF_DOUBLE 8
#define SIZEOF_LONG_DOUBLE 8
#define SIZEOF_SIZE_T 4
#define HAVE_AS_X86_PCREL 1
#ifdef __ASSEMBLER__
#define FFI_HIDDEN(name)
#else
#define FFI_HIDDEN
#endif
]=])
# The MIPS header of libffi takes the ABI numbers from this system header.
file(WRITE ${generated}/sgidefs.h [=[
#define _MIPS_SIM_ABI32 1
#define _MIPS_SIM_NABI32 2
#define _MIPS_SIM_ABI64 3
typedef int __int32_t;
typedef unsigned int __uint32_t;
]=])

set(ffi_closures ${S}/src/closures.c ${S}/src/tramp.c)
if(CMAKE_SYSTEM_PROCESSOR STREQUAL "ppc" OR CMAKE_SYSTEM_PROCESSOR STREQUAL "alpha")
  # ppc_nt/ffi.c and alpha_nt/ffi.c have their own ffi_closure_alloc/free:
  # a closure on Windows NT for PowerPC is data (a descriptor), and on
  # Alpha a trampoline in memory of the heap.
  set(ffi_closures)
endif()

add_library(ffi STATIC ${S}/src/prep_cif.c ${S}/src/types.c ${ffi_dir}/ffi.c ${ffi_assembly} ${ffi_closures})
target_include_directories(ffi PRIVATE ${generated} ${S}/include ${ffi_dir})
target_compile_definitions(ffi PRIVATE FFI_STATIC_BUILD)
target_compile_options(ffi PRIVATE -w)
if(ffi_closures)
  # dlmalloc.c (bundled in closures.c) passes void* where its generic
  # spin lock expects the Win32 LONG that InterlockedCompareExchange
  # takes; safe on every 32-bit target this toolchain has (sizeof(LONG)
  # == sizeof(void*)), just stricter typing than this 2010s code expects.
  set_source_files_properties(${ffi_closures} PROPERTIES COMPILE_OPTIONS -Wno-int-conversion)
endif()
if(CMAKE_SYSTEM_PROCESSOR STREQUAL "x86")
  # The x86 assembly file of libffi is empty with _MSC_VER.
  set_source_files_properties(${ffi_assembly} PROPERTIES COMPILE_OPTIONS -U_MSC_VER)
endif()
if(CMAKE_SYSTEM_PROCESSOR STREQUAL "mips")
  # clang gives the cache flush of a new trampoline as a built-in.
  target_compile_definitions(ffi PRIVATE USE__BUILTIN___CLEAR_CACHE=1)
endif()

install(TARGETS ffi ARCHIVE DESTINATION lib)
install(FILES ${generated}/ffi.h ${ffi_dir}/ffitarget.h DESTINATION include)
if(CMAKE_SYSTEM_PROCESSOR STREQUAL "mips")
  install(FILES ${generated}/sgidefs.h DESTINATION include)
endif()

# A pkg-config file for applications that look for libffi with
# pkg-config. FFI_STATIC_BUILD: the library is static, not a DLL.
set(pc_text [=[
prefix=${pcfiledir}/../..
libdir=${prefix}/lib
includedir=${prefix}/include

Name: libffi
Description: Library supporting Foreign Function Interfaces
Version: 3.4.6
Libs: -L${libdir} -lffi
Cflags: -I${includedir} -DFFI_STATIC_BUILD
]=])
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/libffi.pc "${pc_text}")
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/libffi.pc DESTINATION lib/pkgconfig)
