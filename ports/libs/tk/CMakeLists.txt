# Tk for Windows NT 3.x from the source of Tk (TK_SOURCE): the files and
# definitions of win/Makefile.in. Tk uses internal headers of Tcl
# (TCL_SOURCE) and the installed Tcl (TCL_PREFIX).
cmake_minimum_required(VERSION 3.20)
project(tk C RC)
include(NT31WinAPI)
set(TK_SOURCE "" CACHE PATH "The source directory of Tk")
set(TCL_SOURCE "" CACHE PATH "The source directory of Tcl")
set(TCL_PREFIX "" CACHE PATH "The installed Tcl port")
set(S ${TK_SOURCE})

file(STRINGS ${S}/generic/tk.h version_line REGEX "^#define TK_PATCH_LEVEL")
string(REGEX REPLACE ".*\"([0-9]+)\\.([0-9]+)\\.([0-9]+)\".*" "\\1;\\2;\\3" version "${version_line}")
list(GET version 0 major)
list(GET version 1 minor)
list(GET version 2 patch)
set(suffix ${major}${minor})

set(names
  xcolors xdraw xgc ximage xutil
  tkConsole tkUnixMenubu tkUnixScale tkWin3d tkWin32Dll tkWinButton tkWinClipboard tkWinColor
  tkWinConfig tkWinCursor tkWinDialog tkWinDraw tkWinEmbed tkWinFont tkWinImage tkWinInit
  tkWinKey tkWinMenu tkWinPixmap tkWinPointer tkWinRegion tkWinScrlbr tkWinSend tkWinSendCom
  tkWinWindow tkWinWm tkWinX stubs tk3d tkArgv tkAtom tkBind tkBitmap tkBusy tkButton
  tkCanvArc tkCanvBmap tkCanvImg tkCanvLine tkCanvPoly tkCanvPs tkCanvText tkCanvUtil
  tkCanvWind tkCanvas tkClipboard tkCmds tkColor tkConfig tkCursor tkEntry tkError tkEvent
  tkFileFilter tkFocus tkFont tkFrame tkGC tkGeometry tkGet tkGrab tkGrid tkImage tkImgBmap
  tkImgGIF tkImgPNG tkImgPPM tkImgPhoto tkImgPhInstance tkImgUtil tkListbox tkMacWinMenu
  tkMain tkMenu tkMenubutton tkMenuDraw tkMessage tkPanedWindow tkObj tkOldConfig tkOption
  tkPack tkPlace tkPointer tkRectOval tkScale tkScrollbar tkSelect tkStyle tkText
  tkTextBTree tkTextDisp tkTextImage tkTextIndex tkTextMark tkTextTag tkTextWind tkTrig
  tkUndo tkUtil tkVisual tkStubInit tkWindow
  ttkWinMonitor ttkWinTheme ttkWinXPTheme ttkBlink ttkButton ttkCache ttkClamTheme
  ttkClassicTheme ttkDefaultTheme ttkElements ttkEntry ttkFrame ttkImage ttkInit ttkLabel
  ttkLayout ttkManager ttkNotebook ttkPanedwindow ttkProgress ttkScale ttkScrollbar ttkScroll
  ttkSeparator ttkSquare ttkState ttkTagSet ttkTheme ttkTrace ttkTrack ttkTreeview ttkWidget
  ttkStubInit)
set(sources)
foreach(name ${names})
  set(found)
  foreach(directory generic win generic/ttk unix xlib)
    if(EXISTS ${S}/${directory}/${name}.c)
      set(found ${S}/${directory}/${name}.c)
      break()
    endif()
  endforeach()
  if(NOT found)
    message(FATAL_ERROR "${name}.c is not in the source of Tk")
  endif()
  list(APPEND sources ${found})
endforeach()

execute_process(COMMAND git -C ${S} rev-parse HEAD OUTPUT_VARIABLE uuid OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(NOT uuid)
  set(uuid unknown)
endif()
file(WRITE ${CMAKE_BINARY_DIR}/tkUuid.h "#define TK_VERSION_UUID \\\ngit-${uuid}\n")

# The resource scripts include the manifest for later systems and have
# characters of code page 1252.
set(TK_WIN_VERSION ${major}.${minor}.${patch}.0)
if(NT31_TARGET STREQUAL "mipsel")
  set(MACHINE MIPS)
else()
  set(MACHINE X86)
endif()
configure_file(${S}/win/wish.exe.manifest.in ${CMAKE_BINARY_DIR}/wish.exe.manifest @ONLY)
foreach(script tk wish)
  file(WRITE ${CMAKE_BINARY_DIR}/${script}-1252.rc
    "#pragma code_page(1252)\n#include \"${S}/win/rc/${script}.rc\"\n")
  set_source_files_properties(${CMAKE_BINARY_DIR}/${script}-1252.rc PROPERTIES
    COMPILE_OPTIONS "-I${S}/win/rc;-I${S}/generic;-I${TCL_SOURCE}/generic;-I${CMAKE_BINARY_DIR}")
endforeach()
string(REPLACE "/MANIFEST:EMBED" "/MANIFEST:NO" CMAKE_C_LINK_EXECUTABLE "${CMAKE_C_LINK_EXECUTABLE}")
string(REPLACE "/MANIFEST:EMBED" "/MANIFEST:NO" CMAKE_C_CREATE_SHARED_LIBRARY "${CMAKE_C_CREATE_SHARED_LIBRARY}")

add_library(tk_settings INTERFACE)
target_include_directories(tk_settings INTERFACE ${S}/generic ${S}/win ${S}/xlib ${S}/bitmaps
  ${S}/generic/ttk ${TCL_SOURCE}/generic ${TCL_SOURCE}/win ${CMAKE_BINARY_DIR})
target_compile_definitions(tk_settings INTERFACE
  USE_TCL_STUBS TCL_THREADS=1 USE_THREAD_ALLOC=1 TCL_CFG_OPTIMIZED=1 NDEBUG=1
  HAVE_CAST_TO_UNION=1 HAVE_STDBOOL_H=1 STRICT _CRT_SECURE_NO_DEPRECATE _CRT_NONSTDC_NO_DEPRECATE)
target_compile_options(tk_settings INTERFACE -w)
target_link_libraries(tk_settings INTERFACE nt31::winapi ${TCL_PREFIX}/lib/tclstub${suffix}.lib)

add_library(tk SHARED ${sources} ${CMAKE_BINARY_DIR}/tk-1252.rc)
set_target_properties(tk PROPERTIES OUTPUT_NAME tk${suffix} PREFIX "")
target_compile_definitions(tk PRIVATE BUILD_tk BUILD_ttk)
target_link_libraries(tk PRIVATE tk_settings
  kernel32 user32 advapi32 gdi32 comdlg32 comctl32 shell32 ole32 oleaut32 uuid winspool netapi32)

# Tk_Main for a program with wide characters is the same file with UNICODE.
add_library(tk_main_wide OBJECT ${S}/generic/tkMain.c)
target_compile_definitions(tk_main_wide PRIVATE BUILD_tk UNICODE=1 _UNICODE=1)
target_link_libraries(tk_main_wide PRIVATE tk_settings)
target_sources(tk PRIVATE $<TARGET_OBJECTS:tk_main_wide>)

add_library(tkstub STATIC ${S}/generic/tkStubLib.c ${S}/generic/ttk/ttkStubLib.c)
set_target_properties(tkstub PROPERTIES OUTPUT_NAME tkstub${suffix} PREFIX "")
target_link_libraries(tkstub PRIVATE tk_settings)

add_executable(wish WIN32 ${S}/win/winMain.c ${CMAKE_BINARY_DIR}/wish-1252.rc)
set_target_properties(wish PROPERTIES OUTPUT_NAME wish${suffix})
target_compile_definitions(wish PRIVATE UNICODE=1 _UNICODE=1)
target_link_libraries(wish PRIVATE tk_settings tk tkstub ${TCL_PREFIX}/lib/tcl${suffix}.lib)

install(TARGETS tk tkstub wish RUNTIME DESTINATION bin ARCHIVE DESTINATION lib)
install(FILES ${S}/generic/tk.h ${S}/generic/tkPlatDecls.h ${S}/generic/tkIntXlibDecls.h
  ${S}/generic/tkDecls.h DESTINATION include)
install(DIRECTORY ${S}/xlib/X11 DESTINATION include FILES_MATCHING PATTERN "*.h")

set(scripts lib/tk${major}.${minor})
file(GLOB library_files ${S}/library/*.tcl)
install(FILES ${library_files} ${S}/library/tclIndex DESTINATION ${scripts})
install(DIRECTORY ${S}/library/ttk ${S}/library/images ${S}/library/msgs ${S}/library/demos
  DESTINATION ${scripts})
file(WRITE ${CMAKE_BINARY_DIR}/pkgIndex.tcl
  "if {![package vsatisfies [package provide Tcl] ${major}.${minor}]} return\n"
  "package ifneeded Tk ${major}.${minor}.${patch} [list load [file normalize [file join $dir .. .. bin tk${suffix}.dll]]]\n")
install(FILES ${CMAKE_BINARY_DIR}/pkgIndex.tcl DESTINATION ${scripts})
