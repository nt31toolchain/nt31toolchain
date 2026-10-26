# The parts of NSIS (https://nsis.sourceforge.io) that run on the target
# system, for one target: the installer stubs, the plug-ins nsDialogs,
# nsExec and System, the plug-in ProgMan of this port, and the programs with
# the dialogs of the user interfaces. port.cmake builds the compiler
# makensis for the build host and puts all parts together; see README.md.
#
# The submodule src has these changes: the targets mips-unicode and
# ppc-unicode in makensis; the section of the variables for clang in the
# stub; on MIPS and PowerPC the system corrects accesses that are not
# aligned; System::Call for MIPS and PowerPC in C, without callbacks.
#
# Variables: NSIS_SOURCE (the NSIS source), NSIS_CONFIG (the directory with
# nsis-sconf.h and nsis-version.h, which the build of makensis makes),
# NSIS_ROOT (the NSIS directory to install into).
cmake_minimum_required(VERSION 3.20)
project(nt31-nsis C ASM RC)
include(NT31WinAPI)

set(NSIS_SOURCE "" CACHE PATH "The NSIS source")
set(NSIS_CONFIG "" CACHE PATH "The directory with nsis-sconf.h")
set(S ${NSIS_SOURCE})
set(NSIS_COMPRESSORS zlib CACHE STRING "The stubs to build: zlib, bzip2, lzma")
if(CMAKE_SYSTEM_PROCESSOR STREQUAL "mips")
  set(nsis_target mips-unicode)
elseif(CMAKE_SYSTEM_PROCESSOR STREQUAL "ppc")
  set(nsis_target ppc-unicode)
else()
  set(nsis_target x86-unicode)
endif()

add_library(settings INTERFACE)
target_link_libraries(settings INTERFACE nt31::winapi)
target_compile_definitions(settings INTERFACE STRICT _UNICODE UNICODE _WIN32_IE=0x0500 NSISCALL=__stdcall)
target_compile_options(settings INTERFACE -Os -fno-strict-aliasing -w)
target_include_directories(settings INTERFACE ${NSIS_CONFIG})
target_link_libraries(settings INTERFACE
  advapi32 shell32 ole32 comdlg32 comctl32 user32 gdi32 kernel32 uuid version winmm)

# The stubs. makensis changes the size of the section .ndata, which must be
# the last one before the resources: thus no separate sections for
# thread-local storage, no relocations, and no manifest of the build system
# (makensis writes the one of an installer).
set(stub_sources bgbg.c components.c exec.c fileform.c Main.c plugin.c Ui.c util.c resource.rc)
list(TRANSFORM stub_sources PREPEND ${S}/Source/exehead/)
foreach(compressor ${NSIS_COMPRESSORS})
  if(compressor STREQUAL "zlib")
    set(definitions NSIS_COMPRESS_USE_ZLIB ZEXPORT=__stdcall)
    set(extra ${S}/Source/zlib/INFBLOCK.C)
  elseif(compressor STREQUAL "bzip2")
    set(definitions NSIS_COMPRESS_USE_BZIP2)
    set(extra ${S}/Source/bzip2/bzlib.c ${S}/Source/bzip2/decompress.c ${S}/Source/bzip2/huffman.c)
  elseif(compressor STREQUAL "lzma")
    set(definitions NSIS_COMPRESS_USE_LZMA LZMACALL=__fastcall)
    set(extra ${S}/Source/7zip/LZMADecode.c)
  else()
    message(FATAL_ERROR "NSIS_COMPRESSORS: unknown compressor \"${compressor}\"")
  endif()
  set(stub stub-${compressor})
  add_executable(${stub} WIN32 ${stub_sources} ${S}/Source/crc32.c ${extra})
  # A file name with the extension .C is a C file here.
  set_source_files_properties(${S}/Source/zlib/INFBLOCK.C PROPERTIES LANGUAGE C COMPILE_OPTIONS -xc)
  target_compile_definitions(${stub} PRIVATE EXEHEAD WIN32_LEAN_AND_MEAN ${definitions})
  target_include_directories(${stub} PRIVATE ${S}/Source/exehead)
  target_link_libraries(${stub} PRIVATE settings)
  target_link_options(${stub} PRIVATE -Wl,/entry:NSISWinMainNOCRT -Wl,/fixed
    -Wl,/merge:.tls=.rdata -Wl,/merge:.CRT=.rdata -Wl,/manifest:no)
  set_target_properties(${stub} PROPERTIES OUTPUT_NAME ${compressor}-${nsis_target} SUFFIX "")
  install(TARGETS ${stub} RUNTIME DESTINATION Stubs)
endforeach()

# The library of the plug-in interface; the plug-ins include its headers as
# <nsis/...>.
set(api ${CMAKE_BINARY_DIR}/api)
file(COPY ${S}/Contrib/ExDLL/pluginapi.h ${S}/Contrib/ExDLL/nsis_tchar.h ${S}/Source/exehead/api.h
  DESTINATION ${api}/nsis)
add_library(pluginapi STATIC ${S}/Contrib/ExDLL/pluginapi.c)
target_include_directories(pluginapi PUBLIC ${api} PRIVATE ${api}/nsis)
target_link_libraries(pluginapi PUBLIC settings)

function(nsis_plugin name)
  add_library(plugin_${name} MODULE ${ARGN})
  target_link_libraries(plugin_${name} PRIVATE pluginapi)
  set_target_properties(plugin_${name} PROPERTIES OUTPUT_NAME ${name} PREFIX "" SUFFIX .dll)
  install(TARGETS plugin_${name} LIBRARY DESTINATION Plugins/${nsis_target})
endfunction()

set(P ${S}/Contrib/nsDialogs)
nsis_plugin(nsDialogs ${P}/browse.c ${P}/input.c ${P}/nsDialogs.c ${P}/rtl.c ${P}/dialog.rc)
target_include_directories(plugin_nsDialogs PRIVATE ${P})
target_link_options(plugin_nsDialogs PRIVATE -Wl,/def:${P}/nsDialogs.def)
install(FILES ${P}/nsDialogs.nsh DESTINATION Include)

nsis_plugin(nsExec ${S}/Contrib/nsExec/nsexec.c)

# System: the calls are assembly for x86, and C code for MIPS and PowerPC
# (in the submodule), where callbacks are not available.
set(P ${S}/Contrib/System)
nsis_plugin(System ${P}/Source/Buffers.c ${P}/Source/Plugin.c ${P}/Source/System.c)
# Without STRICT: its file asks <process.h> for the declaration of DllMain,
# which has the handle type of the old headers.
target_compile_definitions(plugin_System PRIVATE SYSTEM_EXPORTS)
target_compile_options(plugin_System PRIVATE -USTRICT)
if(NOT CMAKE_SYSTEM_PROCESSOR STREQUAL "x86")
  target_compile_definitions(plugin_System PRIVATE SYSTEM_NOCALLBACKS)
else()
  # Without the directives .func and .endfunc (for debug information of
  # another format), which the assembler of clang does not have.
  add_custom_command(OUTPUT ${CMAKE_BINARY_DIR}/Call.s
    COMMAND sh -c "'${CMAKE_C_COMPILER}' --target=${CMAKE_C_COMPILER_TARGET} -E -x assembler-with-cpp '${P}/Source/Call.S' | sed '/^[[:space:]]*\\.\\(end\\)\\{0,1\\}func/d' > '${CMAKE_BINARY_DIR}/Call.s'"
    DEPENDS ${P}/Source/Call.S
    VERBATIM)
  target_sources(plugin_System PRIVATE ${CMAKE_BINARY_DIR}/Call.s)
  # The assembly calls the stack function with its MinGW name; the one of
  # this toolchain does the same.
  target_link_options(plugin_System PRIVATE -Wl,/alternatename:__alloca=__chkstk)
endif()
install(FILES ${P}/System.nsh ${P}/SysFunc.nsh DESTINATION Include)

# The plug-in of this port for groups of the Program Manager.
nsis_plugin(ProgMan ${CMAKE_CURRENT_SOURCE_DIR}/progman/progman.c)
install(FILES progman/ProgMan.nsh DESTINATION Include)

# The dialogs of the user interfaces: programs that only carry resources for
# makensis. One set is sufficient for all targets.
if(CMAKE_SYSTEM_PROCESSOR STREQUAL "x86")
  file(GLOB ui_resources ${S}/Contrib/UIs/*.rc)
  foreach(resource ${ui_resources})
    get_filename_component(name ${resource} NAME_WE)
    add_executable(ui_${name} WIN32 ${S}/Contrib/UIs/ui.c ${resource})
    target_include_directories(ui_${name} PRIVATE ${S}/Contrib/UIs)
    target_link_libraries(ui_${name} PRIVATE settings)
    set_target_properties(ui_${name} PROPERTIES OUTPUT_NAME ${name})
    install(TARGETS ui_${name} RUNTIME DESTINATION Contrib/UIs)
  endforeach()
endif()
