# The targets of the toolchain: for each processor name of NT31_TARGETS the
# triple, the library directory of the Microsoft SDK and the processor
# option.
set(NT31_TRIPLES)
foreach(target ${NT31_TARGETS})
  if(target STREQUAL "i686")
    set(NT31_TRIPLE_i686 i686-pc-windows-msvc)
    set(NT31_SDK_ARCH_i686 i386)
    set(NT31_PROCESSOR_i686 x86)
    # clang's default processor for this target is a Pentium 4. Windows NT
    # 3.x does not enable SSE, and it runs on older processors.
    set(NT31_MARCH_i686 -march=i486)
    set(NT31_CXX_EXCEPTIONS_i686 ON)
  elseif(target STREQUAL "mipsel")
    set(NT31_TRIPLE_mipsel mipsel-windows-msvc)
    set(NT31_SDK_ARCH_mipsel mips)
    set(NT31_PROCESSOR_mipsel mips)
    set(NT31_MARCH_mipsel "")
    set(NT31_CXX_EXCEPTIONS_mipsel ON)
  elseif(target STREQUAL "powerpcle")
    # Windows NT 3.51 and later for PowerPC; see the SDK import for the
    # sources of its libraries.
    set(NT31_TRIPLE_powerpcle powerpcle-windows-msvc)
    set(NT31_SDK_ARCH_powerpcle ppc)
    set(NT31_PROCESSOR_powerpcle ppc)
    set(NT31_MARCH_powerpcle "")
    set(NT31_CXX_EXCEPTIONS_powerpcle ON)
  elseif(target STREQUAL "alpha")
    # Windows NT 3.1 and later for Alpha (21064 and later processors); the
    # import libraries come from the function lists for MIPS.
    set(NT31_TRIPLE_alpha alpha-windows-msvc)
    set(NT31_SDK_ARCH_alpha alpha)
    set(NT31_PROCESSOR_alpha alpha)
    set(NT31_MARCH_alpha "")
    set(NT31_CXX_EXCEPTIONS_alpha ON)
  else()
    message(FATAL_ERROR "NT31_TARGETS: unknown target \"${target}\" (i686, mipsel, powerpcle, alpha)")
  endif()
  list(APPEND NT31_TRIPLES ${NT31_TRIPLE_${target}})
endforeach()
# The C runtimes: the static one (libcmt.lib) and the DLL of the system
# (crtdll.dll). The library names of the second have the suffix _dll.
set(NT31_CRTS static dll)
set(NT31_CRT_SUFFIX_static "")
set(NT31_CRT_SUFFIX_dll "_dll")
# The C runtimes of each target, and the one of the libraries that are
# built for one runtime (winapi).
foreach(target ${NT31_TARGETS})
  # A target without a static C runtime in the SDK import (Alpha) has only
  # the DLL one.
  if(target IN_LIST NT31_STATIC_CRT_TARGETS)
    set(NT31_CRTS_${target} ${NT31_CRTS})
  else()
    set(NT31_CRTS_${target} dll)
  endif()
  set(NT31_DEFAULT_CRT_${target} dll)
endforeach()
