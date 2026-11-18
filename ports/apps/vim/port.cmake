# Vim (https://www.vim.org): the console program vim.exe, the program with a
# window gvim.exe, xxd.exe and the runtime files. The submodule is the source
# of Vim without changes; the build uses its makefile for MinGW
# (src/Make_cyg_ming.mak). See README.md in this directory.
#
# Settings and why:
#   CROSS=yes CROSS_COMPILE=   the commands of a POSIX shell, no tool prefix
#   ARCH                       the makefile makes "-march=<ARCH>" of it: the
#                              oldest processor of each target
#   CHANNEL, TERMINAL, NETBEANS=no
#                              need sockets of Windows Sockets 2 and the
#                              pseudo console of later systems
#   ICONV=no GETTEXT= IME=no DIRECTX=no XPM=no SOUND=no
#                              libraries and interfaces that are not there
#   USE_GC_SECTIONS=no STATIC_STDCPLUS=no
#                              options of the GNU linker
#   LIB                        the libraries; the functions of later systems
#                              are in the Windows API layer of the SDK
#   PYTHON3, TCL               the interfaces to the ports Python and Tcl, which
#                              Vim loads at run time (python313.dll,
#                              tcl86.dll): without them Vim works too
# The makefile writes its object files into the source directory: the build
# works on a copy.
nt31_port_source(vim_source apps/vim)
set(vim_version 9.2.1178)
# The directory name of the runtime files: "vim" and the version, as the
# installer of Vim makes it.
set(vim_directory vim92)
set(vim_compiler "")
if(NT31_TARGET STREQUAL "mipsel")
  set(vim_arch mips2)
elseif(NT31_TARGET STREQUAL "powerpcle")
  set(vim_arch ppc)
  set(vim_compiler "sh ${CMAKE_CURRENT_LIST_DIR}/drop-march.sh ")
elseif(NT31_TARGET STREQUAL "alpha")
  set(vim_arch alpha)
  set(vim_compiler "sh ${CMAKE_CURRENT_LIST_DIR}/drop-march.sh ")
else()
  set(vim_arch i486)
endif()
set(vim_flags "-isystem ${NT31_WINAPI_INCLUDE} -w")
set(vim_make
  ${NT31_ENV} make -f Make_cyg_ming.mak -j${NT31_JOBS}
    FEATURES=HUGE CROSS=yes CROSS_COMPILE= ARCH=${vim_arch}
    "CC=${vim_compiler}${NT31_CC} ${vim_flags}" "CXX=${vim_compiler}${NT31_CXX} ${vim_flags}"
    "WINDRES=llvm-windres --target=${NT31_TRIPLE} -I ${NT31_WINAPI_INCLUDE}"
    CHANNEL=no TERMINAL=no NETBEANS=no SOUND=no ICONV=no GETTEXT= IME=no DIRECTX=no XPM=no
    STATIC_STDCPLUS=no USE_GC_SECTIONS=no
    PYTHON3=${NT31_DIST}/python PYTHON3_VER=313 DYNAMIC_PYTHON3=yes DYNAMIC_PYTHON3_STABLE_ABI=no
    "PYTHON3INC=-I ${NT31_DIST}/python/include -DPy_NO_ENABLE_SHARED"
    TCL=${NT31_PREFIX_tcl} TCL_VER=86 TCL_VER_LONG=8.6 DYNAMIC_TCL=yes
    "LIB=-L${NT31_PREFIX_tcl}/lib -ltclstub86 -lnt31_winapi -luser32 -lgdi32 -ladvapi32 -lcomdlg32 -lshell32 -lnetapi32 -lversion")
nt31_require_port(python tcl)
nt31_copy_source_command(vim_copy ${vim_source})
set(vim_stage ${NT31_DIST}/vim)
ExternalProject_Add(vim
  DEPENDS python tcl
  SOURCE_DIR ${CMAKE_BINARY_DIR}/src/vim
  DOWNLOAD_COMMAND ${vim_copy}
  CONFIGURE_COMMAND ""
  BUILD_IN_SOURCE ON
  BUILD_COMMAND ${CMAKE_COMMAND} -E chdir <SOURCE_DIR>/src ${vim_make} GUI=no vim.exe
  COMMAND ${CMAKE_COMMAND} -E chdir <SOURCE_DIR>/src ${vim_make} GUI=yes gvim.exe
  COMMAND ${CMAKE_COMMAND} -E chdir <SOURCE_DIR>/src/xxd
          ${NT31_ENV} make -f Make_ming.mak "CC=${NT31_CC} ${vim_flags}" xxd.exe
  # The layout of an installation of Vim: the programs and the runtime files
  # in one directory.
  INSTALL_COMMAND ${CMAKE_COMMAND} -E rm -rf ${vim_stage}
  COMMAND ${CMAKE_COMMAND} -E copy_directory <SOURCE_DIR>/runtime ${vim_stage}/${vim_directory}
  COMMAND ${CMAKE_COMMAND} -E copy <SOURCE_DIR>/src/vim.exe <SOURCE_DIR>/src/gvim.exe
          <SOURCE_DIR>/src/xxd/xxd.exe <SOURCE_DIR>/LICENSE <SOURCE_DIR>/README.txt
          ${vim_stage}/${vim_directory}/)
nt31_require_port(nsis)
nt31_port_installer(vim NAME "Vim" VERSION ${vim_version} STAGE ${vim_stage}
  MARKER ${vim_directory}/gvim.exe NT3_DIRECTORY VIM LICENSE ${vim_source}/LICENSE
  ICON ${vim_source}/src/vim.ico
  ITEMS "gVim|${vim_directory}/gvim.exe" "Vim|${vim_directory}/vim.exe")
