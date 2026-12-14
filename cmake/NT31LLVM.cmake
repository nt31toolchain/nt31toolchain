# clang, lld and the LLVM tools in the stage directory: built from
# llvm-project, or copied from NT31_LLVM_ROOT.

include(NT31LLVMOptions)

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
      -DLLVM_DEFAULT_TARGET_TRIPLE=i686-pc-windows-msvc
      ${NT31_LLVM_PROGRAM_ARGS}
      ${NT31_LAUNCHER_ARGS}
      ${NT31_LLVM_EXTRA_ARGS})
  set(NT31_LLVM_CMAKE_DIR ${CMAKE_BINARY_DIR}/llvm/lib/cmake/llvm)
endif()

set(NT31_CLANG ${NT31_STAGE}/bin/clang)
set(NT31_CLANGXX ${NT31_STAGE}/bin/clang++)
set(NT31_AR ${NT31_STAGE}/bin/llvm-ar)
set(NT31_RANLIB ${NT31_STAGE}/bin/llvm-ranlib)
set(NT31_NM ${NT31_STAGE}/bin/llvm-nm)
