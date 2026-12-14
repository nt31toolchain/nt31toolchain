# The options of each build of clang, lld and the LLVM tools: for the
# Linux host (NT31LLVM.cmake) and for the Windows hosts (hosts/).

# The programs of the installation. Programs build with these; the whole
# LLVM tool set is not installed.
set(NT31_LLVM_TOOLS
  llvm-ar llvm-ranlib llvm-lib llvm-dlltool llvm-nm llvm-objdump llvm-objcopy llvm-strip
  llvm-readobj llvm-readelf llvm-rc llvm-windres llvm-cvtres llvm-mt llvm-size llvm-strings
  llvm-symbolizer llvm-pdbutil llvm-cxxfilt llvm-undname)

# The options, for ExternalProject_Add with LIST_SEPARATOR |.
string(REPLACE ";" "|" llvm_tools "${NT31_LLVM_TOOLS}")
set(NT31_LLVM_PROGRAM_ARGS
  -DLLVM_ENABLE_PROJECTS=clang|lld
  -DLLVM_TARGETS_TO_BUILD=X86|Mips|PowerPC
  -DLLVM_EXPERIMENTAL_TARGETS_TO_BUILD=Alpha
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
