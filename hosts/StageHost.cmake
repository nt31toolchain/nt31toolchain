# Makes the directory of the toolchain for a Windows host (STAGE): the files
# of the installed Linux package (SDK) without the imported Microsoft SDK,
# with the Windows programs of the build of LLVM (LLVM) in the place of the
# Linux programs. Script for "cmake -P".
file(REMOVE_RECURSE ${STAGE})
file(COPY ${SDK}/ DESTINATION ${STAGE} USE_SOURCE_PERMISSIONS
  PATTERN "msdk" EXCLUDE
  PATTERN "msdk-sources" EXCLUDE
  PATTERN "__pycache__" EXCLUDE
  # The shared libraries of LLVM for Linux, with their headers, scripts and
  # CMake files.
  PATTERN "*.so*" EXCLUDE
  REGEX "/lib/cmake$" EXCLUDE
  PATTERN "clang-c" EXCLUDE
  PATTERN "llvm-c" EXCLUDE
  PATTERN "opt-viewer" EXCLUDE
  REGEX "/share/clang$" EXCLUDE)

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
  # copies on Windows; the installer makes clang++.exe as a link. The
  # toolchain does not use the tools of the second list.
  if(NOT name MATCHES "^(clang\\+\\+|clang-cl|clang-cpp|ld64\\.lld|wasm-ld|lld|ld\\.lld)\\.exe$"
     AND NOT name MATCHES "^(amdgpu-arch|clang-format|clang-installapi|clang-linker-wrapper|clang-nvlink-wrapper|clang-offload-.*|clang-refactor|clang-rename|clang-repl|clang-scan-deps|clang-ssaf-.*|clang-sycl-linker|diagtool|nvptx-arch|offload-arch)\\.exe$")
    # The installation on this host has links for the other names.
    get_filename_component(real ${program} REALPATH)
    file(COPY_FILE ${real} ${STAGE}/bin/${name})
  endif()
endforeach()
if(NOT EXISTS ${STAGE}/bin/clang.exe OR NOT EXISTS ${STAGE}/bin/lld-link.exe)
  message(FATAL_ERROR "The cross build of LLVM in ${LLVM} has no clang.exe or lld-link.exe")
endif()
file(COPY ${SOURCE}/sdk/windows/nt31-sdk-import.cmd DESTINATION ${STAGE}/bin)
file(COPY ${SOURCE}/sdk/windows/nt31_prompt.py DESTINATION ${STAGE}/share/nt31)

# The Python of the import.
file(COPY ${PYTHON}/ DESTINATION ${STAGE}/python)
configure_file(${SOURCE}/ports/apps/python/src/LICENSE ${STAGE}/python/LICENSE.txt COPYONLY)
configure_file(${SOURCE}/ports/libs/openssl/src/LICENSE.txt ${STAGE}/python/LICENSE-OpenSSL.txt COPYONLY)
