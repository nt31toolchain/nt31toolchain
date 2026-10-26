# Tcl for Windows NT 3.x from the source of Tcl (TCL_SOURCE): the files and
# definitions of win/Makefile.in for a build with threads.
cmake_minimum_required(VERSION 3.20)
project(tcl C RC)
include(NT31WinAPI)
set(TCL_SOURCE "" CACHE PATH "The source directory of Tcl")
set(ZLIB_PREFIX "" CACHE PATH "The installed zlib port")
set(S ${TCL_SOURCE})

file(STRINGS ${S}/generic/tcl.h version_line REGEX "^#define TCL_PATCH_LEVEL")
string(REGEX REPLACE ".*\"([0-9]+)\\.([0-9]+)\\.([0-9]+)\".*" "\\1;\\2;\\3" version "${version_line}")
list(GET version 0 major)
list(GET version 1 minor)
set(suffix ${major}${minor})

set(generic regcomp regexec regfree regerror tclAlloc tclAssembly tclAsync tclBasic tclBinary
  tclCkalloc tclClock tclCmdAH tclCmdIL tclCmdMZ tclCompCmds tclCompCmdsGR tclCompCmdsSZ
  tclCompExpr tclCompile tclConfig tclDate tclDictObj tclDisassemble tclEncoding tclEnsemble
  tclEnv tclEvent tclExecute tclFCmd tclFileName tclGet tclHash tclHistory tclIndexObj
  tclInterp tclIO tclIOCmd tclIOGT tclIORChan tclIORTrans tclIOSock tclIOUtil tclLink
  tclLiteral tclListObj tclLoad tclMain tclNamesp tclNotify tclOO tclOOBasic tclOOCall
  tclOODefineCmds tclOOInfo tclOOMethod tclOOStubInit tclObj tclOptimize tclPanic tclParse
  tclPathObj tclPipe tclPkg tclPkgConfig tclPosixStr tclPreserve tclProc tclRegexp tclResolve
  tclResult tclScan tclStringObj tclStrToD tclStubInit tclThread tclThreadAlloc tclThreadJoin
  tclThreadStorage tclTimer tclTomMathInterface tclTrace tclUtf tclUtil tclVar tclZlib)
set(windows tclWin32Dll tclWinChan tclWinConsole tclWinSerial tclWinError tclWinFCmd tclWinFile
  tclWinInit tclWinLoad tclWinNotify tclWinPipe tclWinSock tclWinThrd tclWinTime)
set(tommath mp_add mp_add_d mp_and mp_clamp mp_clear mp_clear_multi mp_cmp mp_cmp_d mp_cmp_mag
  mp_cnt_lsb mp_copy mp_count_bits mp_div mp_div_d mp_div_2 mp_div_2d s_mp_div_3 mp_exch
  mp_expt_n mp_grow mp_init mp_init_copy mp_init_multi mp_init_set mp_init_size mp_lshd mp_mod
  mp_mod_2d mp_mul mp_mul_2 mp_mul_2d mp_mul_d mp_neg mp_or mp_pack mp_pack_count mp_radix_size
  mp_radix_smap mp_read_radix mp_rshd mp_set mp_shrink mp_sqr mp_sqrt mp_sub mp_sub_d
  mp_signed_rsh mp_to_ubin mp_to_radix mp_ubin_size mp_unpack mp_xor mp_zero s_mp_add
  s_mp_balance_mul s_mp_karatsuba_mul s_mp_karatsuba_sqr s_mp_mul_digs s_mp_mul_digs_fast
  s_mp_reverse s_mp_sqr_fast s_mp_sqr s_mp_sub s_mp_toom_mul s_mp_toom_sqr)
set(sources)
foreach(name ${generic})
  list(APPEND sources ${S}/generic/${name}.c)
endforeach()
foreach(name ${windows})
  list(APPEND sources ${S}/win/${name}.c)
endforeach()
foreach(name ${tommath})
  list(APPEND sources ${S}/libtommath/bn_${name}.c)
endforeach()

# The version text that tclEvent.c gives ("info patchlevel" and the build
# information).
execute_process(COMMAND git -C ${S} rev-parse HEAD OUTPUT_VARIABLE uuid OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(NOT uuid)
  set(uuid unknown)
endif()
file(WRITE ${CMAKE_BINARY_DIR}/tclUuid.h "#define TCL_VERSION_UUID \\\ngit-${uuid}\n")

# The resource script of tclsh includes the manifest for later systems.
list(GET version 2 patch)
set(TCL_WIN_VERSION ${major}.${minor}.${patch}.0)
if(NT31_TARGET STREQUAL "mipsel")
  set(MACHINE MIPS)
else()
  set(MACHINE X86)
endif()
configure_file(${S}/win/tclsh.exe.manifest.in ${CMAKE_BINARY_DIR}/tclsh.exe.manifest @ONLY)

# The resource scripts have characters of code page 1252 and do not say so.
foreach(script tcl tclsh)
  file(WRITE ${CMAKE_BINARY_DIR}/${script}-1252.rc
    "#pragma code_page(1252)\n#include \"${S}/win/${script}.rc\"\n")
  set_source_files_properties(${CMAKE_BINARY_DIR}/${script}-1252.rc PROPERTIES
    COMPILE_OPTIONS "-I${S}/win;-I${S}/generic;-I${CMAKE_BINARY_DIR}")
endforeach()

add_library(tcl_settings INTERFACE)
target_include_directories(tcl_settings INTERFACE ${S}/generic ${S}/libtommath ${S}/win
  ${CMAKE_BINARY_DIR} ${ZLIB_PREFIX}/include)
target_compile_definitions(tcl_settings INTERFACE
  TCL_THREADS=1 USE_THREAD_ALLOC=1 TCL_CFGVAL_ENCODING="cp1252" TCL_CFG_OPTIMIZED=1 NDEBUG=1
  HAVE_ZLIB=1 HAVE_CAST_TO_UNION=1 HAVE_STDBOOL_H=1 MP_PREC=4 MP_FIXED_CUTOFFS
  _CRT_SECURE_NO_DEPRECATE _CRT_NONSTDC_NO_DEPRECATE)
# The files of libtommath use the types of <stdint.h> and do not include it
# in the configuration of Tcl.
target_compile_options(tcl_settings INTERFACE -w -include stdint.h)
target_link_libraries(tcl_settings INTERFACE nt31::winapi)

set(dll_name tcl${suffix}.dll)
add_library(tcl SHARED ${sources} ${CMAKE_BINARY_DIR}/tcl-1252.rc)
set_target_properties(tcl PROPERTIES OUTPUT_NAME tcl${suffix} PREFIX "")
target_compile_definitions(tcl PRIVATE BUILD_tcl
  CFG_INSTALL_LIBDIR="${CMAKE_INSTALL_PREFIX}/lib" CFG_INSTALL_BINDIR="${CMAKE_INSTALL_PREFIX}/bin"
  CFG_INSTALL_SCRDIR="${CMAKE_INSTALL_PREFIX}/lib/tcl${major}.${minor}"
  CFG_INSTALL_INCDIR="${CMAKE_INSTALL_PREFIX}/include" CFG_INSTALL_DOCDIR="${CMAKE_INSTALL_PREFIX}/man"
  CFG_RUNTIME_LIBDIR="${CMAKE_INSTALL_PREFIX}/lib" CFG_RUNTIME_BINDIR="${CMAKE_INSTALL_PREFIX}/bin"
  CFG_RUNTIME_SCRDIR="${CMAKE_INSTALL_PREFIX}/lib/tcl${major}.${minor}"
  CFG_RUNTIME_INCDIR="${CMAKE_INSTALL_PREFIX}/include" CFG_RUNTIME_DOCDIR="${CMAKE_INSTALL_PREFIX}/man"
  CFG_RUNTIME_DLLFILE="${dll_name}")
target_link_libraries(tcl PRIVATE tcl_settings ${ZLIB_PREFIX}/lib/zlibstatic.lib
  kernel32 user32 advapi32 wsock32 netapi32)

# Tcl_Main for a program with wide characters is the same file with UNICODE.
add_library(tcl_main_wide OBJECT ${S}/generic/tclMain.c)
target_compile_definitions(tcl_main_wide PRIVATE BUILD_tcl UNICODE _UNICODE)
target_link_libraries(tcl_main_wide PRIVATE tcl_settings)
target_sources(tcl PRIVATE $<TARGET_OBJECTS:tcl_main_wide>)

add_library(tclstub STATIC ${S}/generic/tclStubLib.c ${S}/generic/tclTomMathStubLib.c
  ${S}/generic/tclOOStubLib.c)
set_target_properties(tclstub PROPERTIES OUTPUT_NAME tclstub${major}${minor} PREFIX "")
target_compile_definitions(tclstub PRIVATE STATIC_BUILD)
target_link_libraries(tclstub PRIVATE tcl_settings)

# The resource script of tclsh has the manifest: none from the linker.
string(REPLACE "/MANIFEST:EMBED" "/MANIFEST:NO" CMAKE_C_LINK_EXECUTABLE "${CMAKE_C_LINK_EXECUTABLE}")
add_executable(tclsh ${S}/win/tclAppInit.c ${CMAKE_BINARY_DIR}/tclsh-1252.rc)
set_target_properties(tclsh PROPERTIES OUTPUT_NAME tclsh${suffix})
target_compile_definitions(tclsh PRIVATE UNICODE _UNICODE)
target_link_libraries(tclsh PRIVATE tcl_settings tcl tclstub)

# The extensions "registry" and "dde" of the script library.
foreach(extension reg:tclWinReg:13 dde:tclWinDde:14)
  string(REPLACE ":" ";" parts ${extension})
  list(GET parts 0 name)
  list(GET parts 1 file)
  list(GET parts 2 number)
  add_library(tcl${name} SHARED ${S}/win/${file}.c)
  set_target_properties(tcl${name} PROPERTIES OUTPUT_NAME tcl${name}${number} PREFIX "")
  target_compile_definitions(tcl${name} PRIVATE USE_TCL_STUBS)
  # The DDE handles of the Windows NT 3.1 SDK are integers of pointer size;
  # tclWinDde.c gives them NULL.
  target_compile_options(tcl${name} PRIVATE -Wno-int-conversion)
  target_link_libraries(tcl${name} PRIVATE tcl_settings tclstub kernel32 user32 advapi32)
  install(TARGETS tcl${name} RUNTIME DESTINATION lib/tcl${major}.${minor}/${name})
endforeach()

install(TARGETS tcl tclstub tclsh RUNTIME DESTINATION bin ARCHIVE DESTINATION lib)
install(FILES ${S}/generic/tcl.h ${S}/generic/tclDecls.h ${S}/generic/tclPlatDecls.h
  ${S}/generic/tclOO.h ${S}/generic/tclOODecls.h ${S}/generic/tclTomMath.h
  ${S}/generic/tclTomMathDecls.h ${S}/libtommath/tommath.h DESTINATION include)
# The directories of Tcl, for a program that builds parts of Tcl itself.
install(DIRECTORY ${S}/generic/ ${S}/win/ DESTINATION include/tcl-private
  FILES_MATCHING PATTERN "*.h")

set(scripts lib/tcl${major}.${minor})
set(modules lib/tcl${major})
file(GLOB library_files ${S}/library/*.tcl)
install(FILES ${library_files} ${S}/library/tclIndex DESTINATION ${scripts})
install(DIRECTORY ${S}/library/http1.0 ${S}/library/encoding ${S}/library/tzdata ${S}/library/msgs
  DESTINATION ${scripts})
install(DIRECTORY ${S}/library/opt/ DESTINATION ${scripts}/opt0.4)
install(FILES ${S}/library/reg/pkgIndex.tcl DESTINATION ${scripts}/reg)
install(FILES ${S}/library/dde/pkgIndex.tcl DESTINATION ${scripts}/dde)
# The packages that are installed as modules, with the version numbers of
# their "package provide" commands.
foreach(module http/http.tcl:8.6/http msgcat/msgcat.tcl:8.5/msgcat tcltest/tcltest.tcl:8.5/tcltest
               platform/platform.tcl:8.6/platform platform/shell.tcl:8.6/platform/shell)
  string(REPLACE ":" ";" parts ${module})
  list(GET parts 0 file)
  list(GET parts 1 target)
  file(STRINGS ${S}/library/${file} provide REGEX "^ *(package provide [A-Za-z:]+|variable Version) +[0-9.]+")
  list(GET provide 0 provide)
  string(REGEX REPLACE ".* ([0-9.]+).*" "\\1" module_version "${provide}")
  get_filename_component(directory ${target} DIRECTORY)
  get_filename_component(name ${target} NAME)
  install(FILES ${S}/library/${file} DESTINATION ${modules}/${directory} RENAME ${name}-${module_version}.tm)
endforeach()
