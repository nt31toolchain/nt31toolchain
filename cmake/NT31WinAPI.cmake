# The library winapi/ for each target, built with the finished SDK and
# installed into it. The library uses the DLL C runtime (crtdll.dll), as
# the ports do.
set(NT31_WINAPI_TARGETS)
set(previous)
foreach(target ${NT31_TARGETS})
  ExternalProject_Add(winapi-${target}
    DEPENDS runtime
    SOURCE_DIR ${CMAKE_SOURCE_DIR}/winapi
    BINARY_DIR ${CMAKE_BINARY_DIR}/winapi-${target}
    CMAKE_ARGS
      -DCMAKE_TOOLCHAIN_FILE=${NT31_STAGE}/share/nt31/cmake/nt31-${target}.cmake
      -DNT31_CRT=${NT31_DEFAULT_CRT_${target}}
      -DCMAKE_BUILD_TYPE=
      -DCMAKE_INSTALL_PREFIX=${NT31_STAGE}
    BUILD_ALWAYS ON)
  # Each target installs the same headers: one install after the other.
  if(previous)
    ExternalProject_Add_StepDependencies(winapi-${target} install ${previous})
  endif()
  set(previous winapi-${target})
  list(APPEND NT31_WINAPI_TARGETS winapi-${target})
endforeach()
add_custom_target(winapi ALL DEPENDS ${NT31_WINAPI_TARGETS})
