# The run-time libraries of the NT 3.1 SDK toolchain for one target and one
# C runtime:
#   nt31_crt[_dll].lib      the C level: start-up and exception support, the
#                           functions that the C runtime of 1993 does not
#                           have, the math functions from OpenLibm
#   nt31_runtime[_dll].lib  the C++ level: exceptions, RTTI, operator new,
#                           the support functions of libc++; always linked
#                           together with nt31_crt[_dll].lib (nt31_sdk.h)
# The top-level build configures this project once for each combination
# (cmake/Runtime.cmake); it is not for direct use.
#
# Variables:
#   NT31_TRIPLE          i686-pc-windows-msvc, mipsel-windows-msvc,
#                        powerpcle-windows-msvc or alpha-windows-msvc
#   NT31_CRT             static (libcmt.lib) or dll (crtdll.dll)
#   NT31_MSDK            the imported Microsoft SDK (<prefix>/msdk)
#   NT31_LIBCXX_INCLUDE  the libc++ headers (include/c++/v1)
#   NT31_OPENLIBM_DIR    the OpenLibm source
#   NT31_RYU_DIR         the Ryu source
cmake_minimum_required(VERSION 3.20)
project(nt31-runtime C CXX ASM)

foreach(variable NT31_TRIPLE NT31_CRT NT31_MSDK NT31_LIBCXX_INCLUDE NT31_OPENLIBM_DIR NT31_RYU_DIR)
  if(NOT ${variable})
    message(FATAL_ERROR "${variable} is not set; see the head of this file")
  endif()
endforeach()

if(NT31_CRT STREQUAL "dll")
  set(suffix "_dll")
else()
  set(suffix "")
endif()
if(NT31_TRIPLE MATCHES "^i686")
  set(processor i386)
  set(openlibm_arch i387)
elseif(NT31_TRIPLE MATCHES "^powerpc")
  set(processor ppc)
  set(openlibm_arch powerpc)
elseif(NT31_TRIPLE MATCHES "^alpha")
  set(processor alpha)
  # OpenLibm has no Alpha directory: the floating-point environment comes
  # from the runtime (nt31_openlibm_config.h), and the other files need no
  # processor header.
  set(openlibm_arch mips)
else()
  set(processor mips)
  set(openlibm_arch mips)
endif()

# NT31_CRT_WEAK marks the functions that the C runtime of Visual C++ 4.0 or
# the libraries of Windows NT 3.51 (PowerPC) have as well: there the
# definition of such a library replaces the one of this library, when the
# linker takes its object file.
if(processor STREQUAL "ppc")
  add_compile_definitions("NT31_CRT_WEAK=__attribute__((weak))")
else()
  add_compile_definitions(NT31_CRT_WEAK=)
endif()

set(S ${CMAKE_CURRENT_SOURCE_DIR}/src)
set(sdk_includes
  -I${CMAKE_CURRENT_SOURCE_DIR}/include -I${S}
  -idirafter${NT31_MSDK}/include/overlay -idirafter${NT31_MSDK}/include/sdk)
# The translation units of the DLL runtime see _DLL and the prefix header,
# as the programs that are linked with them.
set(crt_options)
if(NT31_CRT STREQUAL "dll")
  set(crt_options -D_DLL --include=${CMAKE_CURRENT_SOURCE_DIR}/include/nt31_sdk.h)
endif()

# The C level: in both libraries.
add_library(c_level OBJECT
  ${S}/nt31_runtime.c ${S}/nt31_locale.c ${S}/nt31_locale_names.c ${S}/nt31_win32_compat.c ${S}/nt31_threads.c
  ${S}/nt31_errno.c ${S}/nt31_printf.c ${S}/nt31_positional.c ${S}/nt31_tls.c ${S}/nt31_winsock2.c ${S}/nt31_in6addr.c
  ${S}/nt31_file64.c ${S}/nt31_math.c ${S}/nt31_atomic.c ${S}/nt31_secure.c
  ${S}/nt31_utf8.c ${S}/nt31_apc.c ${S}/nt31_wide.c ${S}/nt31_wargv.c ${S}/nt31_strtod.c ${S}/nt31_strftime.c ${S}/nt31_scanf.c
  ${S}/nt31_security.c ${S}/nt31_process.c ${S}/nt31_resource_languages.c ${S}/nt31_signal.c
  ${S}/nt31_plain_paths.c)
# Start-up code for wmain and wWinMain. The static C runtime of Visual C++
# 4.0 (PowerPC) has its own; there these functions are weak.
target_sources(c_level PRIVATE ${S}/nt31_wmain.c ${S}/nt31_wwinmain.c)
target_compile_options(c_level PRIVATE ${crt_options} ${sdk_includes})

# Start-up and structured exception handling: only in the C library.
if(processor STREQUAL "i386")
  add_library(crt_only OBJECT ${S}/nt31_crt_i386.c ${S}/nt31_crt_i386_asm.s ${S}/nt31_seh_i386.c)
elseif(processor STREQUAL "ppc")
  add_library(crt_only OBJECT ${S}/nt31_seh_mips.c ${S}/nt31_seh_ppc_asm.s ${S}/nt31_millicode_ppc.s)
else()
  add_library(crt_only OBJECT ${S}/nt31_seh_mips.c)
endif()
set_source_files_properties(${S}/nt31_crt_i386.c ${S}/nt31_seh_i386.c ${S}/nt31_seh_mips.c
  PROPERTIES COMPILE_OPTIONS "${crt_options};${sdk_includes}")
# nt31_crtdll_startup.lib (PowerPC, Alpha): the start-up code of programs
# for crtdll.dll and (PowerPC) the stack probe, for an SDK import without
# them (the Windows NT 3.1 SDK has no PowerPC or Alpha part); nt31_sdk.h
# names the library then. One object file for each entry point. Alpha needs
# no stack probe routine: the compiler writes the probes into the code.
if((processor STREQUAL "ppc" OR processor STREQUAL "alpha") AND NT31_CRT STREQUAL "dll")
  set(startup_objects)
  foreach(part 1 2 3)
    add_library(startup_${part} OBJECT ${S}/nt31_crtdll_startup.c)
    target_compile_options(startup_${part} PRIVATE ${crt_options} ${sdk_includes} -DNT31_STARTUP_PART=${part})
    list(APPEND startup_objects $<TARGET_OBJECTS:startup_${part}>)
  endforeach()
  if(processor STREQUAL "ppc")
    list(APPEND startup_objects ${S}/nt31_chkstk_ppc.s)
  endif()
  add_library(nt31_crtdll_startup STATIC ${startup_objects})
  set_target_properties(nt31_crtdll_startup PROPERTIES LINKER_LANGUAGE C PREFIX "" SUFFIX ".lib")
  install(TARGETS nt31_crtdll_startup ARCHIVE DESTINATION lib/nt31/${NT31_TRIPLE})
  # binmode.obj, commode.obj and setargv.obj for an SDK import without them;
  # the configuration file searches this directory after those of the SDK.
  set(part 1)
  foreach(object binmode commode setargv)
    add_library(fallback_${object} OBJECT ${S}/nt31_fallback_objects.c)
    target_compile_options(fallback_${object} PRIVATE ${crt_options} ${sdk_includes} -DNT31_FALLBACK_PART=${part})
    install(FILES $<TARGET_OBJECTS:fallback_${object}> DESTINATION lib/nt31/${NT31_TRIPLE}/fallback
      RENAME ${object}.obj)
    math(EXPR part "${part} + 1")
  endforeach()
endif()
# nt31_dll_startup.lib (all processors): the start-up code of DLLs for
# crtdll.dll, with a list of atexit functions for each DLL. nt31_sdk.h names
# it before crtdll.lib, whose start-up code of DLLs it replaces.
if(NT31_CRT STREQUAL "dll")
  set(dll_startup_objects)
  foreach(part 4 5 6)
    add_library(dll_startup_${part} OBJECT ${S}/nt31_crtdll_startup.c)
    target_compile_options(dll_startup_${part} PRIVATE ${crt_options} ${sdk_includes} -DNT31_STARTUP_PART=${part})
    list(APPEND dll_startup_objects $<TARGET_OBJECTS:dll_startup_${part}>)
  endforeach()
  add_library(nt31_dll_startup STATIC ${dll_startup_objects})
  set_target_properties(nt31_dll_startup PROPERTIES LINKER_LANGUAGE C PREFIX "" SUFFIX ".lib")
  install(TARGETS nt31_dll_startup ARCHIVE DESTINATION lib/nt31/${NT31_TRIPLE})
endif()

# The C++ level: only in the C++ library.
add_library(cxx_level OBJECT
  ${S}/nt31_cxxeh.c ${S}/nt31_rtti.c ${S}/nt31_runtime_cxx.cpp
  ${S}/nt31_exception_ptr.cpp ${S}/nt31_rtti_throw.cpp)
if(processor STREQUAL "i386")
  target_sources(cxx_level PRIVATE ${S}/nt31_cxxeh_asm.s)
elseif(processor STREQUAL "ppc")
  target_sources(cxx_level PRIVATE ${S}/nt31_cxxeh_mips.c ${S}/nt31_cxxeh_ppc_asm.s)
elseif(processor STREQUAL "alpha")
  target_sources(cxx_level PRIVATE ${S}/nt31_cxxeh_mips.c ${S}/nt31_cxxeh_alpha_asm.s)
  target_sources(c_level PRIVATE ${S}/nt31_ieee_alpha.c)
else()
  target_sources(cxx_level PRIVATE ${S}/nt31_cxxeh_mips.c ${S}/nt31_cxxeh_mips_asm.s)
endif()
# operator new and operator delete: one object file for each function, so
# that a program can replace single ones (nt31_new.cpp).
set(NT31_NEW_PARTS 20)
set(new_objects)
foreach(part RANGE 1 ${NT31_NEW_PARTS})
  add_library(new_${part} OBJECT ${S}/nt31_new.cpp)
  target_compile_options(new_${part} PRIVATE ${crt_options} ${sdk_includes} -DNT31_NEW_PART=${part})
  list(APPEND new_objects $<TARGET_OBJECTS:new_${part}>)
endforeach()

set_source_files_properties(
  ${S}/nt31_cxxeh.c ${S}/nt31_rtti.c ${S}/nt31_cxxeh_mips.c ${S}/nt31_runtime_cxx.cpp
  PROPERTIES COMPILE_OPTIONS "${crt_options};${sdk_includes}")
set_source_files_properties(${S}/nt31_exception_ptr.cpp
  PROPERTIES COMPILE_OPTIONS "${crt_options};-D_LIBCPP_NO_VCRUNTIME;${sdk_includes}")
# This file uses <typeinfo> of libc++.
set_source_files_properties(${S}/nt31_rtti_throw.cpp PROPERTIES COMPILE_OPTIONS
  "${crt_options};-std=c++20;-D_LIBCPP_NO_VCRUNTIME;--include=${CMAKE_CURRENT_SOURCE_DIR}/include/nt31_runtime.h;-nostdinc++;-I${NT31_LIBCXX_INCLUDE};${sdk_includes}")

# OpenLibm: the C99 math functions that the runtime of 1993 does not have,
# and atan2, hypot and pow, whose results differ from C99 for special values.
# long double is double: each function gets its long double name as an
# alias (nt31_openlibm_config.h).
set(openlibm_double
  s_round s_trunc s_fma s_log1p s_expm1 e_log2 s_exp2 s_cbrt s_asinh e_acosh e_atanh s_erf
  s_rint s_nearbyint s_lrint s_llrint s_lround s_llround s_ilogb s_fmin s_fmax s_fdim
  e_remainder s_remquo e_lgamma e_lgamma_r s_signgam k_cos k_sin s_isfinite s_isnormal e_atan2 e_hypot
  e_pow)
set(openlibm_float
  s_roundf s_truncf s_nextafterf s_fmaf s_log1pf s_expm1f e_log2f s_exp2f s_cbrtf s_asinhf
  e_acoshf e_atanhf s_erff s_rintf s_lrintf s_llrintf s_lroundf s_llroundf s_ilogbf s_fminf
  s_fmaxf e_remainderf s_remquof e_lgammaf e_lgammaf_r s_tgammaf k_cosf k_sinf)
set(openlibm_bsd b_exp b_log b_tgamma)
set(openlibm_sources ${S}/nt31_openlibm_glue.c)
foreach(name ${openlibm_double} ${openlibm_float})
  list(APPEND openlibm_sources ${NT31_OPENLIBM_DIR}/src/${name}.c)
endforeach()
foreach(name ${openlibm_bsd})
  list(APPEND openlibm_sources ${NT31_OPENLIBM_DIR}/bsdsrc/${name}.c)
endforeach()
add_library(openlibm OBJECT ${openlibm_sources})
set(openlibm_options -fno-builtin --include=${S}/nt31_openlibm_config.h
  -I${NT31_OPENLIBM_DIR}/include -I${NT31_OPENLIBM_DIR}/src -I${NT31_OPENLIBM_DIR}/${openlibm_arch}
  -I${NT31_OPENLIBM_DIR} -I${NT31_OPENLIBM_DIR}/bsdsrc ${sdk_includes})
if(NT31_CRT STREQUAL "dll")
  list(PREPEND openlibm_options -D_DLL)
endif()
target_compile_options(openlibm PRIVATE ${openlibm_options})
# nt31_runtime.h gives atan2 and hypot these names.
set_source_files_properties(${NT31_OPENLIBM_DIR}/src/e_atan2.c PROPERTIES COMPILE_DEFINITIONS atan2=__nt31_atan2)
set_source_files_properties(${NT31_OPENLIBM_DIR}/src/e_hypot.c PROPERTIES COMPILE_DEFINITIONS hypot=__nt31_hypot)
# pow of OpenLibm only for the results that pow of crtdll.dll on MIPS gives
# as 0 (nt31_math.c); _scalb of the runtime is not used for them.
set_source_files_properties(${NT31_OPENLIBM_DIR}/src/e_pow.c PROPERTIES COMPILE_DEFINITIONS
  "pow=__nt31_openlibm_pow;powl=__nt31_openlibm_powl;scalbn=ldexp")

# Ryu: the decimal digits of floating-point numbers for the printf family
# (nt31_printf.c) and the conversion of decimal text for strtod
# (nt31_strtod.c). Its functions get names of this library, so that a
# program can have its own Ryu.
add_library(ryu OBJECT ${NT31_RYU_DIR}/ryu/d2fixed.c ${NT31_RYU_DIR}/ryu/s2d.c)
set(ryu_options -w -DNDEBUG --include=${S}/nt31_ryu_config.h -I${NT31_RYU_DIR} ${sdk_includes})
foreach(name d2fixed_buffered_n d2fixed_buffered d2fixed d2exp_buffered_n d2exp_buffered d2exp s2d_n s2d)
  list(APPEND ryu_options -D${name}=__nt31_ryu_${name})
endforeach()
if(NT31_CRT STREQUAL "dll")
  list(PREPEND ryu_options -D_DLL)
endif()
target_compile_options(ryu PRIVATE ${ryu_options})

add_library(nt31_crt${suffix} STATIC
  $<TARGET_OBJECTS:crt_only> $<TARGET_OBJECTS:c_level> $<TARGET_OBJECTS:openlibm> $<TARGET_OBJECTS:ryu>)
# Without c_level: a C++ link always has nt31_crt[_dll].lib too, and a
# second copy of its objects gives duplicate symbols.
add_library(nt31_runtime${suffix} STATIC
  $<TARGET_OBJECTS:cxx_level> ${new_objects} $<TARGET_OBJECTS:openlibm>
  $<TARGET_OBJECTS:ryu>)
set_target_properties(nt31_crt${suffix} nt31_runtime${suffix} PROPERTIES LINKER_LANGUAGE C PREFIX "" SUFFIX ".lib")

install(TARGETS nt31_crt${suffix} nt31_runtime${suffix} ARCHIVE DESTINATION lib/nt31/${NT31_TRIPLE})
# The notices that a program which links these libraries carries; also in
# the SDK of the build tree, for the installers of the ports.
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/THIRD-PARTY-NOTICES.txt DESTINATION share/doc/nt31/runtime)

# The math functions are in the C runtime and in nt31_runtime: a library
# without content for build definitions that name the math library of POSIX
# systems ("-lm").
if(NOT TARGET m)
  file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/empty_m.c "/* The math library of this toolchain is the C runtime. */\nint __nt31_empty_m;\n")
  add_library(m STATIC ${CMAKE_CURRENT_BINARY_DIR}/empty_m.c)
  set_target_properties(m PROPERTIES PREFIX "" SUFFIX .lib)
  install(TARGETS m ARCHIVE DESTINATION lib/nt31/${NT31_TRIPLE})
endif()
