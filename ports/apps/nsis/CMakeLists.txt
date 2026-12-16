# The parts of NSIS that run on the target system: the installer stubs, the
# plug-ins and the dialogs. port.cmake builds makensis for the build host;
# see README.md.
# Variables: NSIS_SOURCE, NSIS_CONFIG (nsis-sconf.h and nsis-version.h of
# the makensis build), NSIS_ROOT (the directory to install into).
cmake_minimum_required(VERSION 3.20)
project(nt31-nsis C ASM RC)
include(NT31WinAPI)

set(NSIS_SOURCE "" CACHE PATH "The NSIS source")
set(NSIS_CONFIG "" CACHE PATH "The directory with nsis-sconf.h")
set(S ${NSIS_SOURCE})
set(NSIS_COMPRESSORS zlib bzip2 lzma CACHE STRING "The stubs to build: zlib, bzip2, lzma")
set(NSIS_CHARSETS unicode ansi CACHE STRING "The character sets of the stubs and plug-ins: unicode, ansi")
if(CMAKE_SYSTEM_PROCESSOR STREQUAL "mips")
  set(nsis_cpu mips)
elseif(CMAKE_SYSTEM_PROCESSOR STREQUAL "ppc")
  set(nsis_cpu ppc)
elseif(CMAKE_SYSTEM_PROCESSOR STREQUAL "alpha")
  set(nsis_cpu alpha)
else()
  set(nsis_cpu x86)
endif()

add_library(common_settings INTERFACE)
target_link_libraries(common_settings INTERFACE nt31::winapi)
target_compile_definitions(common_settings INTERFACE STRICT _WIN32_IE=0x0500 NSISCALL=__stdcall)
target_compile_options(common_settings INTERFACE -Os -fno-strict-aliasing -w)
target_include_directories(common_settings INTERFACE ${NSIS_CONFIG})
target_link_libraries(common_settings INTERFACE
  advapi32 shell32 ole32 comdlg32 comctl32 user32 gdi32 kernel32 uuid version winmm)
add_library(settings_unicode INTERFACE)
target_link_libraries(settings_unicode INTERFACE common_settings)
target_compile_definitions(settings_unicode INTERFACE _UNICODE UNICODE)
add_library(settings_ansi INTERFACE)
target_link_libraries(settings_ansi INTERFACE common_settings)

# The stubs. makensis changes the size of the section .ndata, which must be
# the last one before the resources: thus no separate sections for
# thread-local storage, no relocations, and no manifest of the build system
# (makensis writes the one of an installer).
set(stub_sources bgbg.c components.c exec.c fileform.c Main.c nt31ctl.c plugin.c Ui.c util.c
  resource.rc)
list(TRANSFORM stub_sources PREPEND ${S}/Source/exehead/)
foreach(charset ${NSIS_CHARSETS})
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
  set(stub stub-${compressor}-${charset})
  add_executable(${stub} WIN32 ${stub_sources} ${S}/Source/crc32.c ${extra})
  # A file name with the extension .C is a C file here.
  set_source_files_properties(${S}/Source/zlib/INFBLOCK.C PROPERTIES LANGUAGE C COMPILE_OPTIONS -xc)
  target_compile_definitions(${stub} PRIVATE EXEHEAD WIN32_LEAN_AND_MEAN ${definitions})
  target_include_directories(${stub} PRIVATE ${S}/Source/exehead)
  target_link_libraries(${stub} PRIVATE settings_${charset})
  target_link_options(${stub} PRIVATE -Wl,/entry:NSISWinMainNOCRT -Wl,/fixed
    -Wl,/merge:.tls=.rdata -Wl,/merge:.CRT=.rdata -Wl,/manifest:no)
  set_target_properties(${stub} PROPERTIES OUTPUT_NAME ${compressor}-${nsis_cpu}-${charset} SUFFIX "")
  install(TARGETS ${stub} RUNTIME DESTINATION Stubs)
endforeach()
endforeach()

# The library of the plug-in interface; the plug-ins include its headers as
# <nsis/...>.
set(api ${CMAKE_BINARY_DIR}/api)
file(COPY ${S}/Contrib/ExDLL/pluginapi.h ${S}/Contrib/ExDLL/nsis_tchar.h ${S}/Source/exehead/api.h
  DESTINATION ${api}/nsis)
# The plug-ins for each character set: Plugins/<cpu>-<charset>.
function(nsis_plugin name)
  add_library(plugin_${name}_${charset} MODULE ${ARGN})
  target_link_libraries(plugin_${name}_${charset} PRIVATE pluginapi_${charset})
  set_target_properties(plugin_${name}_${charset} PROPERTIES OUTPUT_NAME ${name} PREFIX "" SUFFIX .dll
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/${charset})
  install(TARGETS plugin_${name}_${charset} LIBRARY DESTINATION Plugins/${nsis_cpu}-${charset})
endfunction()

foreach(charset ${NSIS_CHARSETS})
  add_library(pluginapi_${charset} STATIC ${S}/Contrib/ExDLL/pluginapi.c)
  target_include_directories(pluginapi_${charset} PUBLIC ${api} PRIVATE ${api}/nsis)
  target_link_libraries(pluginapi_${charset} PUBLIC settings_${charset})

  set(P ${S}/Contrib/nsDialogs)
  nsis_plugin(nsDialogs ${P}/browse.c ${P}/input.c ${P}/nsDialogs.c ${P}/rtl.c ${P}/dialog.rc)
  target_include_directories(plugin_nsDialogs_${charset} PRIVATE ${P})
  target_link_options(plugin_nsDialogs_${charset} PRIVATE -Wl,/def:${P}/nsDialogs.def)

  nsis_plugin(nsExec ${S}/Contrib/nsExec/nsexec.c)

  # System: the calls are assembly for x86, and C code for MIPS, PowerPC and
  # Alpha (in the submodule), where callbacks are not available.
  set(P ${S}/Contrib/System)
  nsis_plugin(System ${P}/Source/Buffers.c ${P}/Source/Plugin.c ${P}/Source/System.c)
  # Without STRICT: its file asks <process.h> for the declaration of DllMain,
  # which has the handle type of the old headers.
  target_compile_definitions(plugin_System_${charset} PRIVATE SYSTEM_EXPORTS)
  target_compile_options(plugin_System_${charset} PRIVATE -USTRICT)
  if(NOT CMAKE_SYSTEM_PROCESSOR STREQUAL "x86")
    target_compile_definitions(plugin_System_${charset} PRIVATE SYSTEM_NOCALLBACKS)
  else()
    target_sources(plugin_System_${charset} PRIVATE ${CMAKE_BINARY_DIR}/Call.s)
    # The assembly calls the stack function with its MinGW name; the one of
    # this toolchain does the same.
    target_link_options(plugin_System_${charset} PRIVATE -Wl,/alternatename:__alloca=__chkstk)
  endif()

  # The plug-in of this port for groups of the Program Manager.
  nsis_plugin(ProgMan ${CMAKE_CURRENT_SOURCE_DIR}/progman/progman.c)
  # The plug-in of this port for second names of a file (links).
  nsis_plugin(Link ${CMAKE_CURRENT_SOURCE_DIR}/link/link.c)
endforeach()
install(FILES ${S}/Contrib/nsDialogs/nsDialogs.nsh DESTINATION Include)
install(FILES ${S}/Contrib/System/System.nsh ${S}/Contrib/System/SysFunc.nsh DESTINATION Include)
install(FILES progman/ProgMan.nsh link/Link.nsh DESTINATION Include)
if(CMAKE_SYSTEM_PROCESSOR STREQUAL "x86")
  # Without the directives .func and .endfunc (for debug information of
  # another format), which the assembler of clang does not have.
  set(P ${S}/Contrib/System)
  add_custom_command(OUTPUT ${CMAKE_BINARY_DIR}/Call.s
    COMMAND sh -c "'${CMAKE_C_COMPILER}' --target=${CMAKE_C_COMPILER_TARGET} -E -x assembler-with-cpp '${P}/Source/Call.S' | sed '/^[[:space:]]*\\.\\(end\\)\\{0,1\\}func/d' > '${CMAKE_BINARY_DIR}/Call.s'"
    DEPENDS ${P}/Source/Call.S
    VERBATIM)
endif()

# The dialogs of the user interfaces: programs that only carry resources for
# makensis. One set is sufficient for all targets: NSIS_UIS selects the
# build that makes it (port.cmake).
option(NSIS_UIS "Build the dialogs of the user interfaces (Contrib/UIs)" OFF)
if(NSIS_UIS)
  file(GLOB ui_resources ${S}/Contrib/UIs/*.rc)
  foreach(resource ${ui_resources})
    get_filename_component(name ${resource} NAME_WE)
    add_executable(ui_${name} WIN32 ${S}/Contrib/UIs/ui.c ${resource})
    target_include_directories(ui_${name} PRIVATE ${S}/Contrib/UIs)
    target_link_libraries(ui_${name} PRIVATE settings_unicode)
    set_target_properties(ui_${name} PROPERTIES OUTPUT_NAME ${name})
    install(TARGETS ui_${name} RUNTIME DESTINATION Contrib/UIs)
  endforeach()
endif()
