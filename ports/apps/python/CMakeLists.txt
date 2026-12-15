# CPython for Windows NT 3.x in the layout of the Windows build (python.exe,
# python<XY>.dll, extension modules); see README.md. The file list comes from
# PCbuild/pythoncore.vcxproj. NT31_HOST_PYTHON, a build host interpreter of
# the same source (port.cmake), makes the frozen modules and the compiled
# standard library.
cmake_minimum_required(VERSION 3.20)
project(nt31-python C ASM RC)

set(PYTHON_SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/src CACHE PATH "The CPython source")
option(NT31_PYTHON_MINIMAL "Only the modules for sockets, TLS and ctypes (the Python of the SDK import)" OFF)
set(NT31_CA_BUNDLE "" CACHE FILEPATH "The CA certificates of the installation (nt31_ca_bundle)")
if(NOT EXISTS "${NT31_CA_BUNDLE}")
  message(FATAL_ERROR "NT31_CA_BUNDLE must name the file of CA certificates")
endif()
set(NT31_HOST_PYTHON "" CACHE FILEPATH "The _bootstrap_python of PYTHON_SOURCE for the build host")
if(NOT EXISTS "${NT31_HOST_PYTHON}")
  message(FATAL_ERROR "NT31_HOST_PYTHON must name the _bootstrap_python of the source")
endif()
# -B: no __pycache__ in the source directory.
set(host_python ${NT31_HOST_PYTHON} -B)
set(SRC ${PYTHON_SOURCE})
set(HERE ${CMAKE_CURRENT_SOURCE_DIR})

file(STRINGS ${SRC}/Include/patchlevel.h version_lines REGEX "^#define PY_(MAJOR|MINOR)_VERSION")
string(REGEX REPLACE ".*PY_MAJOR_VERSION +([0-9]+).*PY_MINOR_VERSION +([0-9]+).*" "\\1;\\2" version "${version_lines}")
list(GET version 0 py_major)
list(GET version 1 py_minor)
set(PY_XY ${py_major}${py_minor})

find_path(ZLIB_INCLUDE zlib.h REQUIRED)
find_library(ZLIB_LIBRARY zlibstatic REQUIRED)
find_path(OPENSSL_INCLUDE openssl/ssl.h REQUIRED)
find_library(SSL_LIBRARY NAMES ssl libssl.a REQUIRED)
find_library(CRYPTO_LIBRARY NAMES crypto libcrypto.a REQUIRED)
find_path(FFI_INCLUDE ffi.h REQUIRED)
find_library(FFI_LIBRARY ffi REQUIRED)
if(NOT NT31_PYTHON_MINIMAL)
  find_path(BZ2_INCLUDE bzlib.h REQUIRED)
  find_library(BZ2_LIBRARY bz2 REQUIRED)
  find_path(LZMA_INCLUDE lzma.h REQUIRED)
  find_library(LZMA_LIBRARY NAMES lzma liblzma REQUIRED)
  find_path(SQLITE_INCLUDE sqlite3.h REQUIRED)
  find_library(SQLITE_LIBRARY sqlite3 REQUIRED)
  find_path(TCL_INCLUDE tcl.h REQUIRED)
  find_library(TCL_LIBRARY tcl86 REQUIRED)
  find_library(TK_LIBRARY tk86 REQUIRED)
  get_filename_component(TCL_PREFIX ${TCL_INCLUDE} DIRECTORY)
endif()
# The names of later systems come from winapi/ (headers and library) and
# from the run-time library; nt31_python.h has what only CPython needs.
set(WINAPI_LIBRARY ${NT31_PREFIX}/lib/nt31/${NT31_TRIPLE}/nt31_winapi.lib)
set(WINAPI_INCLUDE ${NT31_PREFIX}/include/nt31/winapi)

# pyconfig.h: the Windows template, without mimalloc (it needs Windows
# Vista), with the 32-bit time_t of the C runtime, and with the constants
# that the Visual Studio project gives on the command line.
file(READ ${SRC}/PC/pyconfig.h.in text)
string(REPLACE "#define WITH_MIMALLOC 1" "" text "${text}")
string(REPLACE "#       define SIZEOF_TIME_T 8" "#       define SIZEOF_TIME_T 4" text "${text}")
string(APPEND text [=[

#define VPATH ""
#define PYDEBUGEXT ""
#define PLATLIBDIR "DLLs"
#define PY3_DLLNAME L"python3"
#define MS_DLL_ID Py_STRINGIFY(PY_MAJOR_VERSION) "." Py_STRINGIFY(PY_MINOR_VERSION)
]=])
# Written only when it changes: a new time would rebuild all objects.
file(WRITE ${CMAKE_BINARY_DIR}/pyconfig.h.new "${text}")
configure_file(${CMAKE_BINARY_DIR}/pyconfig.h.new ${CMAKE_BINARY_DIR}/pyconfig.h COPYONLY)

# Frozen modules; the list is in the makefile template of CPython.
file(STRINGS ${SRC}/Makefile.pre.in freeze_lines REGEX "^[ \t]+\\$\\(FREEZE_MODULE(_BOOTSTRAP)?\\) ")
set(frozen_headers)
foreach(line ${freeze_lines})
  string(REGEX REPLACE "^[ \t]+[^ ]+ +([^ ]+) +([^ ]+) +([^ ]+).*" "\\1;\\2;\\3" fields "${line}")
  list(GET fields 0 name)
  list(GET fields 1 input)
  list(GET fields 2 output)
  string(REPLACE "$(srcdir)/" "" input "${input}")
  add_custom_command(OUTPUT ${CMAKE_BINARY_DIR}/${output}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/Python/frozen_modules
    COMMAND ${host_python} ${SRC}/Programs/_freeze_module.py ${name} ${SRC}/${input}
            ${CMAKE_BINARY_DIR}/${output}
    DEPENDS ${SRC}/${input}
    VERBATIM)
  list(APPEND frozen_headers ${CMAKE_BINARY_DIR}/${output})
endforeach()
add_custom_target(frozen_modules DEPENDS ${frozen_headers})

# The source files of the core: those of the Visual Studio project, without
# the files for mimalloc and the zlib sources (zlib is a library here).
file(STRINGS ${SRC}/PCbuild/pythoncore.vcxproj lines REGEX "ClCompile Include=\"[^\"]*\"")
set(core_sources)
foreach(line ${lines})
  string(REGEX REPLACE ".*Include=\"([^\"]*)\".*" "\\1" file "${line}")
  string(REPLACE "\\" "/" file "${file}")
  string(REGEX REPLACE "^\\.\\./" "" file "${file}")
  if(file MATCHES "zlibDir|getpath_noop|mimalloc")
    continue()
  endif()
  list(APPEND core_sources ${SRC}/${file})
endforeach()

add_library(settings INTERFACE)
# -Wno-error=incompatible-pointer-types: int for DWORD in some calls.
target_compile_options(settings INTERFACE -O2 -w --include=${HERE}/nt31_python.h
  -Wno-error=incompatible-pointer-types)
target_include_directories(settings INTERFACE
  ${WINAPI_INCLUDE} ${CMAKE_BINARY_DIR} ${CMAKE_BINARY_DIR}/Python ${SRC}/Include ${SRC}/Include/internal
  ${SRC}/PC ${SRC}/Python ${SRC}/Modules/_hacl/include ${SRC}/Modules/expat
  ${ZLIB_INCLUDE} ${FFI_INCLUDE} ${OPENSSL_INCLUDE} ${BZ2_INCLUDE} ${LZMA_INCLUDE} ${SQLITE_INCLUDE}
  ${TCL_INCLUDE})
target_compile_definitions(settings INTERFACE
  _Py_USE_GCC_BUILTIN_ATOMICS=1 _Py_HAVE_ZLIB XML_STATIC
  NT31_PYTHON_FFI FFI_STATIC_BUILD USING_MALLOC_CLOSURE_DOT_C=1)
# Each program and module uses winapi/ (nt31_python.h includes its headers).
target_link_libraries(settings INTERFACE ${WINAPI_LIBRARY} advapi32 user32 gdi32)
if(NOT CMAKE_SYSTEM_PROCESSOR STREQUAL "x86")
  # One calling convention on MIPS and PowerPC; _ctypes names the x86 one.
  # clang gives the cache flush of a new trampoline as a built-in.
  target_compile_definitions(settings INTERFACE FFI_STDCALL=FFI_DEFAULT_ABI USE__BUILTIN___CLEAR_CACHE=1)
endif()
set(system_libraries advapi32 user32 ws2_32 version)

# The DLL with the core. Each DLL has its own place in the address space,
# as in the standard build: the system does not have to move one.
add_library(python SHARED ${core_sources} nt31_python.c)
add_dependencies(python frozen_modules)
target_link_libraries(python PRIVATE settings ${ZLIB_LIBRARY} ${system_libraries})
target_compile_definitions(python PRIVATE Py_BUILD_CORE)
# Only getpath.c may see these names, as in the Visual Studio project.
set_source_files_properties(${SRC}/Modules/getpath.c PROPERTIES
  COMPILE_DEFINITIONS "PREFIX=NULL;EXEC_PREFIX=NULL;VERSION=NULL")
target_link_options(python PRIVATE -Wl,/base:0x1E000000)
set_target_properties(python PROPERTIES OUTPUT_NAME python${PY_XY} PREFIX "" SUFFIX .dll
  IMPORT_PREFIX "" IMPORT_SUFFIX .lib)

# The icons of CPython; the port adds to them the 16-colour images of
# earlier CPython versions, which the Program Manager of Windows NT 3.x
# shows.
set_source_files_properties(python.rc pythonw.rc PROPERTIES
  INCLUDE_DIRECTORIES "${SRC}/PC/icons;${SRC}/Lib/idlelib/Icons")

add_executable(python_exe nt31_main.c python.rc)
target_compile_definitions(python_exe PRIVATE NT31_PYTHON_SHARED)
target_link_libraries(python_exe PRIVATE settings python)
# The stack reserve of the standard build; the interpreter recurses.
target_link_options(python_exe PRIVATE -Wl,/stack:2000000)
set_target_properties(python_exe PROPERTIES OUTPUT_NAME python)
# pythonw.exe: the same program without a console (IDLE, .pyw files).
add_executable(pythonw_exe nt31_main.c pythonw.rc)
target_compile_definitions(pythonw_exe PRIVATE NT31_PYTHON_SHARED)
target_link_libraries(pythonw_exe PRIVATE settings python)
target_link_options(pythonw_exe PRIVATE -Wl,/stack:2000000 -Wl,/subsystem:windows -Wl,/entry:mainCRTStartup)
set_target_properties(pythonw_exe PROPERTIES OUTPUT_NAME pythonw)

# The extension modules: <name>:<sources>:<libraries>.
set(modules
  "_socket:Modules/socketmodule.c:"
  "select:Modules/selectmodule.c:"
  "_overlapped:Modules/overlapped.c:${WINAPI_LIBRARY}"
  "_asyncio:Modules/_asynciomodule.c:"
  "unicodedata:Modules/unicodedata.c:"
  "_queue:Modules/_queuemodule.c:"
  "pyexpat:Modules/pyexpat.c,Modules/expat/xmlparse.c,Modules/expat/xmlrole.c,Modules/expat/xmltok.c:"
  "_ctypes:Modules/_ctypes/_ctypes.c,Modules/_ctypes/callbacks.c,Modules/_ctypes/callproc.c,Modules/_ctypes/cfield.c,Modules/_ctypes/malloc_closure.c,Modules/_ctypes/stgdict.c:${FFI_LIBRARY}"
  "_ssl:Modules/_ssl.c:${SSL_LIBRARY},${CRYPTO_LIBRARY}"
  "_hashlib:Modules/_hashopenssl.c:${CRYPTO_LIBRARY}"
  "_elementtree:Modules/_elementtree.c,Modules/expat/xmlparse.c,Modules/expat/xmlrole.c,Modules/expat/xmltok.c:"
  "_bz2:Modules/_bz2module.c:${BZ2_LIBRARY}"
  "_lzma:Modules/_lzmamodule.c:${LZMA_LIBRARY},${WINAPI_LIBRARY}"
  "_sqlite3:Modules/_sqlite/connection.c,Modules/_sqlite/cursor.c,Modules/_sqlite/microprotocols.c,Modules/_sqlite/module.c,Modules/_sqlite/prepare_protocol.c,Modules/_sqlite/row.c,Modules/_sqlite/statement.c,Modules/_sqlite/util.c,Modules/_sqlite/blob.c:${SQLITE_LIBRARY},${WINAPI_LIBRARY},gdi32"
  "_decimal:Modules/_decimal/_decimal.c,Modules/_decimal/libmpdec/basearith.c,Modules/_decimal/libmpdec/constants.c,Modules/_decimal/libmpdec/context.c,Modules/_decimal/libmpdec/convolute.c,Modules/_decimal/libmpdec/crt.c,Modules/_decimal/libmpdec/difradix2.c,Modules/_decimal/libmpdec/fnt.c,Modules/_decimal/libmpdec/fourstep.c,Modules/_decimal/libmpdec/io.c,Modules/_decimal/libmpdec/mpalloc.c,Modules/_decimal/libmpdec/mpdecimal.c,Modules/_decimal/libmpdec/numbertheory.c,Modules/_decimal/libmpdec/sixstep.c,Modules/_decimal/libmpdec/transpose.c:"
  "_zoneinfo:Modules/_zoneinfo.c:"
  "_multiprocessing:Modules/_multiprocessing/multiprocessing.c,Modules/_multiprocessing/semaphore.c:"
  "winsound:PC/winsound.c:winmm"
  "_tkinter:Modules/_tkinter.c,Modules/tkappinit.c:${TK_LIBRARY},${TCL_LIBRARY}")
if(NT31_PYTHON_MINIMAL)
  list(FILTER modules INCLUDE REGEX "^(_socket|select|_queue|_ssl|_hashlib|unicodedata|_ctypes):")
endif()
# Definitions of single modules, as in their Visual Studio projects.
set(definitions__lzma LZMA_API_STATIC)
set(definitions__sqlite3 PY_SQLITE_HAVE_SERIALIZE)
set(definitions__decimal BUILD_LIBMPDEC CONFIG_32 ANSI)
set(definitions__tkinter WITH_APPINIT)
# libmpdec has a header with the name of a system header (io.h): its
# directory is for the module only, behind the system directories.
set(includes__decimal ${SRC}/Modules/_decimal ${SRC}/Modules/_decimal/libmpdec)
set(module_base 38)
set(module_targets)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/DLLs)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_MODULES ${CMAKE_BINARY_DIR}/DLLs)
foreach(entry ${modules})
  string(REGEX MATCH "^([^:]*):([^:]*):(.*)$" unused "${entry}")
  set(name ${CMAKE_MATCH_1})
  string(REPLACE "," ";" sources "${CMAKE_MATCH_2}")
  string(REPLACE "," ";" libraries "${CMAKE_MATCH_3}")
  list(TRANSFORM sources PREPEND ${SRC}/)
  # The port functions are small: each module has a copy.
  add_library(module_${name} MODULE ${sources} nt31_python.c)
  target_compile_definitions(module_${name} PRIVATE Py_BUILD_CORE_MODULE NT31_PYTHON_MODULE ${definitions_${name}})
  foreach(directory ${includes_${name}})
    target_compile_options(module_${name} PRIVATE "SHELL:-idirafter ${directory}")
  endforeach()
  target_link_libraries(module_${name} PRIVATE settings python ${libraries} ${system_libraries})
  target_link_options(module_${name} PRIVATE -Wl,/base:0x${module_base}000000)
  set_target_properties(module_${name} PROPERTIES OUTPUT_NAME ${name} PREFIX "" SUFFIX .pyd
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/DLLs LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/DLLs)
  list(APPEND module_targets module_${name})
  math(EXPR module_base "${module_base} + 1")
endforeach()

# The programs that venv copies into an environment as python.exe and
# pythonw.exe.
add_executable(venvlauncher nt31_venvlauncher.c)
target_compile_options(venvlauncher PRIVATE -O2)

# The launchers of distlib (submodule launcher: t32.exe, w32.exe), which
# pip copies as <name>.exe into Scripts for the programs of a package.
# nt31_launchers.py gives them to distlib in place of its x86 programs.
foreach(kind t w)
  add_executable(distlib_${kind}32 launcher/launcher.c)
  target_include_directories(distlib_${kind}32 PRIVATE ${WINAPI_INCLUDE})
  target_compile_definitions(distlib_${kind}32 PRIVATE UNICODE _UNICODE)
  target_compile_options(distlib_${kind}32 PRIVATE -O2 -w)
  target_link_libraries(distlib_${kind}32 PRIVATE ${WINAPI_LIBRARY} advapi32 user32 gdi32)
  target_link_directories(distlib_${kind}32 PRIVATE ${NT31_PREFIX}/lib/nt31/${NT31_TRIPLE}/winapi)
endforeach()
target_compile_definitions(distlib_t32 PRIVATE _CONSOLE)
target_link_options(distlib_w32 PRIVATE -Wl,/subsystem:windows)

# The standard library as python<XY>.zip beside python.exe. CMake packs it:
# _bootstrap_python has no zlib.
set(stdlib ${CMAKE_BINARY_DIR}/python${PY_XY}.zip)
set(stdlib_files ${CMAKE_BINARY_DIR}/stdlib)
file(GLOB_RECURSE stdlib_sources CONFIGURE_DEPENDS ${SRC}/Lib/*.py)
add_custom_command(OUTPUT ${stdlib}
  COMMAND ${host_python} ${HERE}/compile_stdlib.py ${SRC}/Lib ${stdlib_files} ${stdlib_files}.txt
  COMMAND ${CMAKE_COMMAND} -E rm -f ${stdlib}
  COMMAND ${CMAKE_COMMAND} -E chdir ${stdlib_files}
          ${CMAKE_COMMAND} -E tar cf ${stdlib} --format=zip --files-from=${stdlib_files}.txt
  DEPENDS compile_stdlib.py ${stdlib_sources}
  COMMENT "Compiling and packing the standard library"
  VERBATIM)
add_custom_target(stdlib ALL DEPENDS ${stdlib})

# The installation, in the layout of the standard Windows build.
install(TARGETS python_exe pythonw_exe RUNTIME DESTINATION .)
install(FILES $<TARGET_FILE:python> ${stdlib} DESTINATION .)
# The CA certificates that ssl.py loads beside those of the system.
install(FILES ${NT31_CA_BUNDLE} DESTINATION . RENAME cacert.pem)
install(FILES $<TARGET_LINKER_FILE:python> DESTINATION libs)
foreach(module ${module_targets})
  install(FILES $<TARGET_FILE:${module}> DESTINATION DLLs)
endforeach()
if(NT31_PYTHON_MINIMAL)
  return()
endif()
# Tcl and Tk for tkinter, in the layout of the standard build: the DLLs
# beside _tkinter.pyd, the script libraries in tcl/.
install(FILES ${TCL_PREFIX}/bin/tcl86.dll ${TCL_PREFIX}/bin/tk86.dll DESTINATION DLLs)
install(DIRECTORY ${TCL_PREFIX}/lib/tcl8.6 ${TCL_PREFIX}/lib/tk8.6 ${TCL_PREFIX}/lib/tcl8 DESTINATION tcl
  PATTERN "demos" EXCLUDE)
# ensurepip, venv and idlelib (IDLE) are directories: they use their data
# files by path.
install(DIRECTORY ${SRC}/Lib/ensurepip ${SRC}/Lib/venv ${SRC}/Lib/idlelib DESTINATION Lib
  PATTERN "__pycache__" EXCLUDE PATTERN "idle_test" EXCLUDE)
install(FILES nt31_launchers.py DESTINATION Lib)
install(PROGRAMS $<TARGET_FILE:distlib_t32> DESTINATION Lib/nt31 RENAME t32.exe)
install(PROGRAMS $<TARGET_FILE:distlib_w32> DESTINATION Lib/nt31 RENAME w32.exe)
install(PROGRAMS $<TARGET_FILE:venvlauncher> DESTINATION Lib/venv/scripts/nt RENAME venvlauncher.exe)
install(PROGRAMS $<TARGET_FILE:venvlauncher> DESTINATION Lib/venv/scripts/nt RENAME venvwlauncher.exe)
install(DIRECTORY DESTINATION Lib/site-packages)
# The configuration of pip for all environments of this Python; see the file.
install(FILES pip.ini DESTINATION CommonAppData/pip)
install(DIRECTORY ${SRC}/Include/ DESTINATION include)
install(FILES ${CMAKE_BINARY_DIR}/pyconfig.h DESTINATION include)
