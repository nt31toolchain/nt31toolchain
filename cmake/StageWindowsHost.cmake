# Makes the directory of the toolchain for a Windows host (STAGE): the
# installed files of this build (BUILD), with the Windows programs of the
# cross build of LLVM (LLVM) in the place of the programs of this host.
# Script for "cmake -P".
file(REMOVE_RECURSE ${STAGE})
execute_process(COMMAND ${CMAKE_COMMAND} --install ${BUILD} --prefix ${STAGE} RESULT_VARIABLE result OUTPUT_QUIET)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "The files of the toolchain were not installed to ${STAGE}")
endif()

# bin: the configuration files stay; the programs and links of this host go.
file(GLOB entries ${STAGE}/bin/*)
foreach(entry ${entries})
  if(NOT entry MATCHES "\\.cfg$")
    file(REMOVE ${entry})
  endif()
endforeach()
file(GLOB programs ${LLVM}/bin/*.exe)
foreach(program ${programs})
  get_filename_component(name ${program} NAME)
  # One program for each purpose: the other names of clang and lld are
  # copies on Windows, and the toolchain does not use them. The same is
  # true for the tools of clang that are not part of a build.
  if(NOT name MATCHES "^(clang-cl|clang-cpp|ld64\\.lld|wasm-ld|lld|ld\\.lld)\\.exe$"
     AND NOT name MATCHES "^(amdgpu-arch|clang-format|clang-installapi|clang-linker-wrapper|clang-nvlink-wrapper|clang-offload-.*|clang-refactor|clang-rename|clang-repl|clang-scan-deps|diagtool|nvptx-arch)\\.exe$")
    # The installation on this host has links for the other names.
    get_filename_component(real ${program} REALPATH)
    file(COPY_FILE ${real} ${STAGE}/bin/${name})
  endif()
endforeach()
if(NOT EXISTS ${STAGE}/bin/clang.exe OR NOT EXISTS ${STAGE}/bin/lld-link.exe)
  message(FATAL_ERROR "The cross build of LLVM in ${LLVM} has no clang.exe or lld-link.exe")
endif()
file(COPY ${SOURCE}/sdk/windows/nt31-sdk-import.cmd DESTINATION ${STAGE}/bin)

# The embeddable Python for the import. Its ._pth file gives the module
# path; the directory of the import scripts is not in it otherwise.
file(ARCHIVE_EXTRACT INPUT ${PYTHON} DESTINATION ${STAGE}/python)
file(GLOB path_files ${STAGE}/python/*._pth)
if(NOT path_files)
  message(FATAL_ERROR "${PYTHON} is not an embeddable package of Python (no ._pth file)")
endif()
file(APPEND ${path_files} "..\\share\\nt31\\sdk-import\n")
