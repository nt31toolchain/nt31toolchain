# The run-time libraries for each target and each C runtime: libc++, the
# libraries of runtime/, and the compiler-rt builtins for MIPS and PowerPC. They are
# built with the compiler in the stage directory.
#
# The builds do not use the clang configuration files of the installation
# (--no-default-config): each names its headers itself.
set(runtime_include ${CMAKE_SOURCE_DIR}/runtime/include)
set(libcxx_include ${NT31_STAGE}/include/nt31/c++/v1)

# Settings that all these projects share.
set(runtime_common_args
  -DCMAKE_C_COMPILER=${NT31_CLANG}
  -DCMAKE_CXX_COMPILER=${NT31_CLANGXX}
  -DCMAKE_ASM_COMPILER=${NT31_CLANG}
  -DCMAKE_AR=${NT31_AR}
  -DCMAKE_RANLIB=${NT31_RANLIB}
  -DCMAKE_NM=${NT31_NM}
  -DCMAKE_RC_COMPILER=${NT31_STAGE}/bin/llvm-rc
  -DCMAKE_SYSTEM_NAME=Windows
  -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY
  -DCMAKE_TRY_COMPILE_CONFIGURATION=Release
  -DCMAKE_BUILD_TYPE=Release)

set(NT31_RUNTIME_TARGETS)
set(libcxx_header_project "")
foreach(target ${NT31_TARGETS})
  set(triple ${NT31_TRIPLE_${target}})
  set(march ${NT31_MARCH_${target}})
  set(target_args
    -DCMAKE_C_COMPILER_TARGET=${triple}
    -DCMAKE_CXX_COMPILER_TARGET=${triple}
    -DCMAKE_ASM_COMPILER_TARGET=${triple}
    -DCMAKE_SYSTEM_PROCESSOR=${NT31_PROCESSOR_${target}})
  set(library_dir ${NT31_STAGE}/lib/nt31/${triple})

  foreach(crt ${NT31_CRTS_${target}})
    set(suffix ${NT31_CRT_SUFFIX_${crt}})
    set(crt_flags "")
    if(crt STREQUAL "dll")
      set(crt_flags "-D_DLL -include ${runtime_include}/nt31_sdk.h")
    endif()

    # libc++. _LIBCPP_NO_VCRUNTIME keeps the class layout and the name
    # mangling of the Microsoft ABI and takes std::exception from libc++
    # itself. CMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded stops the -D_DLL of
    # CMake, with which libc++ would expect std::terminate and the
    # exception_ptr functions from a DLL. _LIBCPP_DISABLE_VISIBILITY_
    # ANNOTATIONS does the same for the names that libc++ exports: all
    # libraries here are static.
    set(libcxx_flags "--no-default-config ${march} ${crt_flags} -include ${runtime_include}/nt31_runtime.h -I${runtime_include} -idirafter ${NT31_MSDK}/include/overlay -idirafter ${NT31_MSDK}/include/sdk -D_LIBCPP_NO_VCRUNTIME -D_LIBCPP_DISABLE_VISIBILITY_ANNOTATIONS")
    if(libcxx_header_project)
      set(libcxx_header_command "")
    else()
      set(libcxx_header_command
        COMMAND ${CMAKE_COMMAND} -E copy_directory <BINARY_DIR>/include/c++/v1 ${libcxx_include})
    endif()
    ExternalProject_Add(libcxx-${target}-${crt}
      DEPENDS llvm msdk sdk-files
      SOURCE_DIR ${NT31_LLVM_SOURCE}/runtimes
      BINARY_DIR ${CMAKE_BINARY_DIR}/libcxx-${target}-${crt}
      CMAKE_ARGS
        ${runtime_common_args} ${target_args}
        -DLLVM_ENABLE_RUNTIMES=libcxx
        "-DCMAKE_C_FLAGS=${libcxx_flags}"
        "-DCMAKE_CXX_FLAGS=${libcxx_flags}"
        -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded
        -DLIBCXX_ENABLE_EXCEPTIONS=${NT31_CXX_EXCEPTIONS_${target}}
        -DLIBCXX_ENABLE_RTTI=ON
        -DLIBCXX_ENABLE_THREADS=ON
        -DLIBCXX_HAS_WIN32_THREAD_API=ON
        -DLIBCXX_CXX_ABI=none
        -DLIBCXX_ENABLE_SHARED=OFF
        -DLIBCXX_ENABLE_STATIC=ON
        -DLIBCXX_ENABLE_FILESYSTEM=ON
        -DLIBCXX_ENABLE_LOCALIZATION=ON
        -DLIBCXX_ENABLE_RANDOM_DEVICE=ON
        -DLIBCXX_INCLUDE_TESTS=OFF
        -DLIBCXX_INCLUDE_BENCHMARKS=OFF
      BUILD_COMMAND ${CMAKE_COMMAND} --build <BINARY_DIR> --target cxx
      INSTALL_COMMAND ${CMAKE_COMMAND} -E make_directory ${library_dir}
      COMMAND ${CMAKE_COMMAND} -E copy <BINARY_DIR>/lib/libc++.lib ${library_dir}/libc++${suffix}.lib
      ${libcxx_header_command}
      # The build of libc++ follows the headers of the run-time library
      # (-include nt31_runtime.h); its own build files find the changes.
      BUILD_ALWAYS ON)
    # The headers are the same for all targets and runtimes: the first
    # build installs them.
    if(NOT libcxx_header_project)
      set(libcxx_header_project libcxx-${target}-${crt})
    endif()

    set(runtime_flags "--no-default-config ${march} -w")
    if(NOT NT31_CXX_EXCEPTIONS_${target})
      string(APPEND runtime_flags " -fno-exceptions")
    endif()
    # The default of the clang configuration for Alpha (IEEE results).
    if(target STREQUAL "alpha")
      string(APPEND runtime_flags " -mieee")
    endif()
    ExternalProject_Add(runtime-${target}-${crt}
      DEPENDS libcxx-${target}-${crt} ${libcxx_header_project}
      SOURCE_DIR ${CMAKE_SOURCE_DIR}/runtime
      BINARY_DIR ${CMAKE_BINARY_DIR}/runtime-${target}-${crt}
      CMAKE_ARGS
        ${runtime_common_args} ${target_args}
        -DCMAKE_INSTALL_PREFIX=${NT31_STAGE}
        "-DCMAKE_C_FLAGS=${runtime_flags}"
        "-DCMAKE_CXX_FLAGS=${runtime_flags}"
        "-DCMAKE_ASM_FLAGS=--no-default-config ${march}"
        -DCMAKE_C_FLAGS_RELEASE=-O2
        -DCMAKE_CXX_FLAGS_RELEASE=-O2
        -DCMAKE_MSVC_RUNTIME_LIBRARY=
        -DNT31_TRIPLE=${triple}
        -DNT31_CRT=${crt}
        -DNT31_MSDK=${NT31_MSDK}
        -DNT31_LIBCXX_INCLUDE=${libcxx_include}
        -DNT31_OPENLIBM_DIR=${CMAKE_SOURCE_DIR}/third_party/openlibm
        -DNT31_RYU_DIR=${CMAKE_SOURCE_DIR}/third_party/ryu
      BUILD_ALWAYS ON)
    list(APPEND NT31_RUNTIME_TARGETS runtime-${target}-${crt})
  endforeach()

  # clang calls functions of compiler-rt for 64-bit arithmetic on MIPS and
  # PowerPC, and for complex numbers on MIPS, PowerPC and Alpha; for i386
  # it uses the functions of the Microsoft ABI, which runtime/ has.
  if(target STREQUAL "mipsel" OR target STREQUAL "powerpcle" OR target STREQUAL "alpha")
    ExternalProject_Add(builtins-${target}
      DEPENDS llvm msdk
      SOURCE_DIR ${NT31_LLVM_SOURCE}/compiler-rt/lib/builtins
      BINARY_DIR ${CMAKE_BINARY_DIR}/builtins-${target}
      CMAKE_ARGS
        ${runtime_common_args} ${target_args}
        "-DCMAKE_C_FLAGS=--no-default-config -idirafter ${NT31_MSDK}/include/sdk"
        -DCMAKE_MSVC_RUNTIME_LIBRARY=
        -DCOMPILER_RT_DEFAULT_TARGET_ONLY=ON
        -DCOMPILER_RT_BAREMETAL_BUILD=ON
        -DCOMPILER_RT_BUILTINS_HIDE_SYMBOLS=OFF
        -DHAVE_UNWIND_H=0
        -DLLVM_CMAKE_DIR=${NT31_LLVM_CMAKE_DIR}
      INSTALL_COMMAND ${CMAKE_COMMAND} -E make_directory ${library_dir}
      COMMAND ${CMAKE_COMMAND} -E copy <BINARY_DIR>/lib/windows/clang_rt.builtins-${target}.lib ${library_dir}/
      BUILD_ALWAYS ON)
    list(APPEND NT31_RUNTIME_TARGETS builtins-${target})
  endif()
endforeach()

add_custom_target(runtime ALL DEPENDS ${NT31_RUNTIME_TARGETS})
