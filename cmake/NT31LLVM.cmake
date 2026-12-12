# clang, lld and the LLVM tools in the stage directory: built from
# llvm-project, or copied from NT31_LLVM_ROOT.

# The programs of the installation. Programs build with these; the whole
# LLVM tool set is not installed.
set(NT31_LLVM_TOOLS
  llvm-ar llvm-ranlib llvm-lib llvm-dlltool llvm-nm llvm-objdump llvm-objcopy llvm-strip
  llvm-readobj llvm-readelf llvm-rc llvm-windres llvm-cvtres llvm-mt llvm-size llvm-strings
  llvm-symbolizer llvm-pdbutil llvm-cxxfilt llvm-undname)

# The options of each build of the programs, also for other hosts
# (LIST_SEPARATOR |).
string(REPLACE ";" "|" llvm_tools "${NT31_LLVM_TOOLS}")
set(NT31_LLVM_PROGRAM_ARGS
  -DLLVM_ENABLE_PROJECTS=clang|lld
  -DLLVM_TARGETS_TO_BUILD=X86|Mips|PowerPC
  -DLLVM_EXPERIMENTAL_TARGETS_TO_BUILD=Alpha
  -DLLVM_DEFAULT_TARGET_TRIPLE=i686-pc-windows-msvc
  -DLLVM_INSTALL_TOOLCHAIN_ONLY=ON
  -DLLVM_TOOLCHAIN_TOOLS=${llvm_tools}
  -DLLVM_ENABLE_ASSERTIONS=OFF
  -DLLVM_INCLUDE_EXAMPLES=OFF
  -DLLVM_INCLUDE_TESTS=OFF
  -DLLVM_INCLUDE_BENCHMARKS=OFF
  -DLLVM_ENABLE_BINDINGS=OFF
  -DLLVM_ENABLE_TERMINFO=OFF
  -DLLVM_ENABLE_ZLIB=OFF
  -DLLVM_ENABLE_ZSTD=OFF
  -DLLVM_ENABLE_LIBXML2=OFF
  -DCLANG_ENABLE_ARCMT=OFF
  -DCLANG_ENABLE_STATIC_ANALYZER=OFF
  -DCLANG_INCLUDE_TESTS=OFF)

# The compiler launcher (ccache) also for the builds of LLVM.
if(NOT CMAKE_C_COMPILER_LAUNCHER AND DEFINED ENV{CMAKE_C_COMPILER_LAUNCHER})
  set(CMAKE_C_COMPILER_LAUNCHER $ENV{CMAKE_C_COMPILER_LAUNCHER})
endif()
set(NT31_LAUNCHER_ARGS)
if(CMAKE_C_COMPILER_LAUNCHER)
  set(NT31_LAUNCHER_ARGS
    -DCMAKE_C_COMPILER_LAUNCHER=${CMAKE_C_COMPILER_LAUNCHER}
    -DCMAKE_CXX_COMPILER_LAUNCHER=${CMAKE_C_COMPILER_LAUNCHER})
endif()

if(NT31_LLVM_ROOT)
  add_custom_command(OUTPUT ${CMAKE_BINARY_DIR}/llvm.stamp
    COMMAND ${CMAKE_COMMAND} -DROOT=${NT31_LLVM_ROOT} -DSTAGE=${NT31_STAGE}
            "-DTOOLS=${NT31_LLVM_TOOLS}" -P ${CMAKE_CURRENT_LIST_DIR}/StageLLVM.cmake
    COMMAND ${CMAKE_COMMAND} -E touch ${CMAKE_BINARY_DIR}/llvm.stamp
    # A new build of clang or lld there is copied again.
    DEPENDS ${NT31_LLVM_ROOT}/bin/clang${CMAKE_EXECUTABLE_SUFFIX} ${NT31_LLVM_ROOT}/bin/lld${CMAKE_EXECUTABLE_SUFFIX}
    COMMENT "Copying clang, lld and the LLVM tools from ${NT31_LLVM_ROOT}"
    VERBATIM)
  add_custom_target(llvm DEPENDS ${CMAKE_BINARY_DIR}/llvm.stamp)
  set(NT31_LLVM_CMAKE_DIR ${NT31_LLVM_ROOT}/lib/cmake/llvm)
else()
  ExternalProject_Add(llvm
    SOURCE_DIR ${NT31_LLVM_SOURCE}/llvm
    BINARY_DIR ${CMAKE_BINARY_DIR}/llvm
    LIST_SEPARATOR |
    USES_TERMINAL_BUILD ON
    CMAKE_ARGS
      -DCMAKE_BUILD_TYPE=Release
      -DCMAKE_INSTALL_PREFIX=${NT31_STAGE}
      ${NT31_LLVM_PROGRAM_ARGS}
      ${NT31_LAUNCHER_ARGS}
      ${NT31_LLVM_EXTRA_ARGS})
  set(NT31_LLVM_CMAKE_DIR ${CMAKE_BINARY_DIR}/llvm/lib/cmake/llvm)
endif()

# The table generators for the builds of LLVM for other hosts: those of
# the build of this host.
if(NT31_LLVM_ROOT)
  set(NT31_NATIVE_TOOLS_ARGS -DLLVM_NATIVE_TOOL_DIR=${NT31_LLVM_ROOT}/bin)
  set(NT31_NATIVE_TOOLS_TARGET "")
else()
  set(NT31_NATIVE_TOOLS_ARGS -DLLVM_NATIVE_TOOL_DIR=${CMAKE_BINARY_DIR}/llvm/bin)
  set(NT31_NATIVE_TOOLS_TARGET llvm)
endif()
set(NT31_CLANG ${NT31_STAGE}/bin/clang)
set(NT31_CLANGXX ${NT31_STAGE}/bin/clang++)
set(NT31_AR ${NT31_STAGE}/bin/llvm-ar)
set(NT31_RANLIB ${NT31_STAGE}/bin/llvm-ranlib)
set(NT31_NM ${NT31_STAGE}/bin/llvm-nm)
