# The toolchain as programs for Windows NT 3.1 and later: clang, lld and
# the LLVM tools, built with this SDK for each processor of NT31_HOSTS_NT3,
# with the same libraries, headers and files as the package of this host,
# the Python port for the SDK import, and an installer of the NSIS port.
#
#   cmake ... "-DNT31_HOSTS_NT3=i686;mipsel"
#   cmake --build <build> --target package-nt3-i686
#
# The programs use the static C runtime, libc++ and the Windows API layer
# (winapi/). They can compile for all targets of the toolchain.
set(NT31_HOSTS_NT3 "" CACHE STRING
  "The processors to build the toolchain programs for Windows NT 3.x for: i686, mipsel, powerpcle, alpha (targets package-nt3-<processor>)")
if(NOT NT31_HOSTS_NT3)
  return()
endif()
foreach(host ${NT31_HOSTS_NT3})
  if(NOT host IN_LIST NT31_TARGETS)
    message(FATAL_ERROR "NT31_HOSTS_NT3: ${host} is not in NT31_TARGETS")
  endif()
endforeach()
if(NOT NT31_BUILD_WINAPI)
  message(FATAL_ERROR "NT31_HOSTS_NT3 needs the Windows API layer (NT31_BUILD_WINAPI)")
endif()

# The NSIS port: makensis for this host and the stubs for all targets.
set(nt3_nsis ${CMAKE_BINARY_DIR}/nsis-nt3)
ExternalProject_Add(nsis-nt3
  DEPENDS ${NT31_SDK_COMPLETE}
  SOURCE_DIR ${CMAKE_SOURCE_DIR}/ports
  BINARY_DIR ${nt3_nsis}
  CMAKE_ARGS -DNT31_SDK=${NT31_STAGE} -DNT31_TARGET=i686 -DNT31_PORTS=nsis
  INSTALL_COMMAND ""
  EXCLUDE_FROM_ALL ON)

string(TOLOWER "${PROJECT_VERSION}" version)
foreach(host ${NT31_HOSTS_NT3})
  set(llvm ${CMAKE_BINARY_DIR}/llvm-nt3-${host})
  set(python ${CMAKE_BINARY_DIR}/python-nt3-${host})
  set(stage ${CMAKE_BINARY_DIR}/sdk-nt3-${host})
  # -mcmodel=large on PowerPC: clang has more global symbols than the 64 KB
  # TOC of a PowerPC image can address.
  set(flags)
  if(host STREQUAL "powerpcle")
    set(flags -DCMAKE_C_FLAGS=-mcmodel=large -DCMAKE_CXX_FLAGS=-mcmodel=large)
  endif()
  ExternalProject_Add(llvm-nt3-${host}
    DEPENDS ${NT31_SDK_COMPLETE}
    SOURCE_DIR ${NT31_LLVM_SOURCE}/llvm
    BINARY_DIR ${llvm}
    LIST_SEPARATOR |
    USES_TERMINAL_BUILD ON
    EXCLUDE_FROM_ALL ON
    CMAKE_ARGS
      -DCMAKE_TOOLCHAIN_FILE=${NT31_STAGE}/share/nt31/cmake/nt31-${host}.cmake
      -DNT31_CRT=static
      -DNT31_WINAPI=ON
      -DCMAKE_BUILD_TYPE=Release
      -DCMAKE_INSTALL_PREFIX=${llvm}/install
      -DLLVM_HOST_TRIPLE=${NT31_TRIPLE_${host}}
      ${flags}
      ${NT31_LLVM_PROGRAM_ARGS}
      ${NT31_NATIVE_TOOLS_ARGS}
      ${NT31_LAUNCHER_ARGS})
  if(NT31_NATIVE_TOOLS_TARGET)
    ExternalProject_Add_StepDependencies(llvm-nt3-${host} configure ${NT31_NATIVE_TOOLS_TARGET})
  endif()

  # The Python of the import: the CPython port with only the modules for
  # sockets and TLS.
  ExternalProject_Add(python-nt3-${host}
    DEPENDS ${NT31_SDK_COMPLETE}
    SOURCE_DIR ${CMAKE_SOURCE_DIR}/ports
    BINARY_DIR ${python}
    CMAKE_ARGS -DNT31_SDK=${NT31_STAGE} -DNT31_TARGET=${host} -DNT31_PORTS=python -DNT31_PYTHON_MINIMAL=ON
    INSTALL_COMMAND ""
    EXCLUDE_FROM_ALL ON)

  if(host STREQUAL "i686")
    set(nsis_target x86-unicode)
    set(host_name "Windows NT, Intel 386")
  elseif(host STREQUAL "mipsel")
    set(nsis_target mips-unicode)
    set(host_name "Windows NT, MIPS")
  elseif(host STREQUAL "powerpcle")
    set(nsis_target ppc-unicode)
    set(host_name "Windows NT, PowerPC")
  else()
    set(nsis_target alpha-unicode)
    set(host_name "Windows NT, Alpha")
  endif()
  set(installer ${CMAKE_BINARY_DIR}/nt31-sdk-${version}-nt3-${NT31_SDK_ARCH_${host}}-setup.exe)
  set(script ${CMAKE_BINARY_DIR}/installer-nt3-${host}.nsi)
  # The stubs of the NSIS port have no solid compression.
  nt31_host_installer_script(${script} STAGE ${stage} OUTPUT ${installer}
    HOST_NAME "${host_name}" COMPRESSOR lzma NSIS_TARGET ${nsis_target})
  add_custom_target(package-nt3-${host}
    COMMAND ${CMAKE_COMMAND} -DBUILD=${CMAKE_BINARY_DIR} -DSTAGE=${stage}
            -DLLVM=${llvm}/install -DSOURCE=${CMAKE_SOURCE_DIR} -DPYTHON=${python}/dist/python
            -P ${CMAKE_CURRENT_LIST_DIR}/StageWindowsHost.cmake
    COMMAND ${CMAKE_COMMAND} -E env NSISDIR=${nt3_nsis}/dist/nsis ${nt3_nsis}/dist/nsis/makensis -V2 ${script}
    DEPENDS llvm-nt3-${host} python-nt3-${host} nsis-nt3 ${NT31_SDK_COMPLETE}
    COMMENT "Making ${installer}"
    USES_TERMINAL VERBATIM)
  if(TARGET libs)
    add_dependencies(package-nt3-${host} libs)
  endif()
endforeach()
