# The Windows File Manager (https://github.com/microsoft/winfile), the
# program of Windows NT 3.x and 4.0 in its form of today, for Windows NT
# 3.51. See README.md in this directory.
#
# The source list is that of the Visual Studio project (src/Winfile.vcxproj).
# The functions of later systems are in the Windows API layer of the SDK.
cmake_minimum_required(VERSION 3.20)
project(winfile C CXX RC)
include(NT31WinAPI)

set(WINFILE_SOURCE "" CACHE PATH "The source of WinFile (submodule src)")
set(S ${WINFILE_SOURCE}/src)

add_executable(winfile WIN32
  ${S}/dbg.c ${S}/lfn.c ${S}/lfnmisc.c ${S}/numfmt.c ${S}/Resize.c ${S}/suggest.c ${S}/tbar.c
  ${S}/treectl.c ${S}/wfassoc.c ${S}/wfchgnot.c ${S}/wfcomman.c ${S}/wfcopy.c ${S}/wfdir.c
  ${S}/wfdirrd.c ${S}/wfdirsrc.c ${S}/wfdlgs.c ${S}/wfdlgs2.c ${S}/wfdlgs3.c ${S}/wfdos.c
  ${S}/wfdrives.c ${S}/wfdrop.c ${S}/wfext.c ${S}/wffile.c ${S}/wfgoto.cpp ${S}/wfinfo.c
  ${S}/wfinit.c ${S}/wfloc.c ${S}/wfmem.c ${S}/wfprint.c ${S}/wfsearch.c ${S}/wftree.c
  ${S}/wfutil.c ${S}/winfile.c ${S}/wnetcaps.c ${S}/res.rc)
# res.rc names Resize.h with small letters; file names on the build host are
# case-sensitive.
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/include/resize.h "#include \"Resize.h\"\n")
target_include_directories(winfile PRIVATE ${S} ${WINFILE_SOURCE} ${CMAKE_CURRENT_BINARY_DIR}/include)
# The definitions of the Visual Studio project.
target_compile_definitions(winfile PRIVATE
  LFN FASTMOVE UNICODE _UNICODE USELASTDOT MEMDOUBLE STRSAFE_NO_DEPRECATE=1 WIN32_LEAN_AND_MEAN=1
  # Distinct handle and procedure types, as later SDK versions have them.
  STRICT)
# -Wno-implicit-int: the sources have declarations of the kind "static x = 0;".
# -Wno-error=incompatible-pointer-types: MenuHelp gets its IDs as LPDWORD.
target_compile_options(winfile PRIVATE -w
  $<$<COMPILE_LANGUAGE:C>:-Wno-implicit-int -Wno-error=incompatible-pointer-types>)
set_source_files_properties(${S}/res.rc PROPERTIES COMPILE_DEFINITIONS NOWINRES)
target_link_libraries(winfile PRIVATE nt31::winapi comctl32 comdlg32 shell32 version mpr)
install(TARGETS winfile RUNTIME DESTINATION .)
