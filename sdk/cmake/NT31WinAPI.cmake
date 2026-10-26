# The library with the functions of Windows 95 and later systems (winapi/)
# as a CMake target. With a toolchain file of the NT 3.1 SDK toolchain:
#
#   include(NT31WinAPI)
#   target_link_libraries(app PRIVATE nt31::winapi)
#
# The target gives the headers (before those of the Microsoft SDK) and the
# library. It needs the DLL C runtime
# (NT31_CRT=dll, the default of CMake).
if(NOT TARGET nt31::winapi)
  add_library(nt31::winapi INTERFACE IMPORTED)
  target_include_directories(nt31::winapi SYSTEM BEFORE INTERFACE ${NT31_PREFIX}/include/nt31/winapi)
  target_link_directories(nt31::winapi INTERFACE ${NT31_PREFIX}/lib/nt31/${NT31_TRIPLE}/winapi)
  target_link_libraries(nt31::winapi INTERFACE nt31_winapi advapi32 user32 gdi32)
endif()
