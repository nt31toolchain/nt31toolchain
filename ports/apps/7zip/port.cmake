# 7-Zip (https://www.7-zip.org): the console program 7zz.exe and the File
# Manager 7zFM.exe with all archive formats of 7-Zip but RAR, and the module
# for self-extracting archives of the console kind. The submodule is the
# source of 7-Zip with two changes (see ../../CHANGES.md); the build uses its
# makefiles for GNU make, and fm.mak of this directory for the File Manager
# (7-Zip has only an nmake file for it). See README.md in this directory.
#
# Settings and why:
#   IS_MINGW=1 MSYSTEM=1   the Windows file lists of the makefiles, with the
#                          commands of a POSIX shell
#   STRICT                 the window procedure types of later SDK versions,
#                          which 7-Zip expects
#   DISABLE_RAR=1          no RAR code (the licence of that code has a
#                          restriction of its own)
#   CFLAGS_BASE            the default has -fPIC, which the target does not
#                          have, and -Werror
#   LDFLAGS_STATIC_2=      the default is -static, an option for MinGW
#   LIB2                   the libraries; the functions of later systems are
#                          in the Windows API layer of the SDK
nt31_port_source(sevenzip_source apps/7zip)
set(sevenzip_version 26.04)
set(sevenzip_flags "-DSTRICT -isystem ${NT31_WINAPI_INCLUDE}")
set(sevenzip_objects ${CMAKE_BINARY_DIR}/7zip-objects)
# make -C <bundle> for one program of 7-Zip; the object files are in the
# build directory. MAKEFILE: another makefile than makefile.gcc of the bundle;
# LINK: settings of the link.
function(sevenzip_make variable bundle)
  cmake_parse_arguments(PARSE_ARGV 2 arg "" "MAKEFILE;LINK" "")
  if(NOT arg_MAKEFILE)
    set(arg_MAKEFILE makefile.gcc)
  endif()
  set(${variable}
    ${NT31_ENV} make -C ${sevenzip_source}/CPP/7zip/${bundle} -f ${arg_MAKEFILE} -j${NT31_JOBS}
      IS_MINGW=1 MSYSTEM=1 DISABLE_RAR=1 O=${sevenzip_objects}/${bundle}
      "CC=${NT31_CC} ${sevenzip_flags}" "CXX=${NT31_CXX} ${sevenzip_flags}"
      "RC=llvm-windres --target=${NT31_TRIPLE} -I ${NT31_WINAPI_INCLUDE}"
      "CFLAGS_BASE=-O2 -c -w -DNDEBUG" LDFLAGS_STATIC_2=
      "LIB2=-lnt31_winapi -ladvapi32 -luser32 -lgdi32 -lcomdlg32 -lshell32 -lole32 -loleaut32 -lmpr"
      "LDFLAGS_STATIC_3=${arg_LINK}"
    PARENT_SCOPE)
endfunction()
sevenzip_make(sevenzip_console Bundles/Alone2)
sevenzip_make(sevenzip_sfx Bundles/SFXCon)
sevenzip_make(sevenzip_fm Bundles/Fm MAKEFILE ${CMAKE_CURRENT_LIST_DIR}/fm.mak
  LINK "-Wl,/subsystem:windows -Wl,/entry:WinMainCRTStartup")
ExternalProject_Add(7zip
  SOURCE_DIR ${sevenzip_source}
  CONFIGURE_COMMAND ""
  BUILD_COMMAND ${sevenzip_console}
  COMMAND ${sevenzip_sfx}
  COMMAND ${sevenzip_fm}
  INSTALL_COMMAND ${CMAKE_COMMAND} -E make_directory ${NT31_DIST}/7zip
  COMMAND ${CMAKE_COMMAND} -E copy ${sevenzip_objects}/Bundles/Alone2/7zz.exe ${NT31_DIST}/7zip/
  COMMAND ${CMAKE_COMMAND} -E copy ${sevenzip_objects}/Bundles/Fm/7zFM.exe ${NT31_DIST}/7zip/
  COMMAND ${CMAKE_COMMAND} -E copy ${sevenzip_objects}/Bundles/SFXCon/7zCon.exe ${NT31_DIST}/7zip/7zCon.sfx
  COMMAND ${CMAKE_COMMAND} -E copy ${sevenzip_source}/DOC/License.txt ${sevenzip_source}/DOC/readme.txt
          ${sevenzip_source}/DOC/copying.txt ${NT31_DIST}/7zip/
  BUILD_ALWAYS ON)
nt31_require_port(nsis)
nt31_port_installer(7zip NAME "7-Zip" VERSION ${sevenzip_version} STAGE ${NT31_DIST}/7zip
  MARKER 7zz.exe NT3_DIRECTORY 7ZIP LICENSE ${sevenzip_source}/DOC/License.txt
  ITEMS "7-Zip File Manager|7zFM.exe")
