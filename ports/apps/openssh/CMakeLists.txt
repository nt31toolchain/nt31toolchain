# The OpenSSH client and server of openssh-portable for Windows NT 3.x; see
# README.md. The file lists come from contrib/win32/openssh/*.vcxproj; the
# build works on a copy of the source.
cmake_minimum_required(VERSION 3.20)
project(nt31-openssh C)

set(OPENSSH_SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/src CACHE PATH "The source of the Windows port of OpenSSH")
find_path(OPENSSL_INCLUDE openssl/ssl.h REQUIRED)
find_library(CRYPTO_LIBRARY NAMES crypto libcrypto.a REQUIRED)
find_path(ZLIB_INCLUDE zlib.h REQUIRED)
find_library(ZLIB_LIBRARY zlibstatic REQUIRED)

set(W ${CMAKE_BINARY_DIR}/source)
set(compat contrib/win32/win32compat)
set(HERE ${CMAKE_CURRENT_SOURCE_DIR})

# The copy of the source. A source file that changes later is copied again:
# the build runs CMake again when one of them changes.
file(GLOB_RECURSE sources RELATIVE ${OPENSSH_SOURCE}
  ${OPENSSH_SOURCE}/*.c ${OPENSSH_SOURCE}/*.h ${OPENSSH_SOURCE}/contrib/win32/openssh/config.h.vs)
if(EXISTS ${W}/.prepared)
  foreach(file ${sources})
    if(${OPENSSH_SOURCE}/${file} IS_NEWER_THAN ${W}/.prepared)
      configure_file(${OPENSSH_SOURCE}/${file} ${W}/${file} COPYONLY)
      if(file MATCHES "config[.]h[.]vs$")
        file(REMOVE ${W}/.prepared)
        break()
      endif()
      if(file MATCHES "[.][ch]$")
        execute_process(COMMAND sed -i "/#include/s|\\\\|/|g" ${W}/${file} COMMAND_ERROR_IS_FATAL ANY)
      endif()
    endif()
  endforeach()
  if(EXISTS ${W}/.prepared)
    file(TOUCH ${W}/.prepared)
  endif()
endif()
list(TRANSFORM sources PREPEND ${OPENSSH_SOURCE}/ OUTPUT_VARIABLE source_paths)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${source_paths})
if(NOT EXISTS ${W}/.prepared)
  file(REMOVE_RECURSE ${W})
  file(COPY ${OPENSSH_SOURCE}/ DESTINATION ${W} PATTERN ".git" EXCLUDE)
  # Include directives with backslashes.
  execute_process(COMMAND sh -c "find . -name '*.[ch]' -exec sed -i '/#include/s|\\\\|/|g' {} +"
    WORKING_DIRECTORY ${W} COMMAND_ERROR_IS_FATAL ANY)
  execute_process(COMMAND sed
    -e "/^#define GSSAPI\\(_SSPI\\)\\? 1$/d"
    -e "/^#define ENABLE_PKCS11 1$/d" -e "/^#define ENABLE_SK\\(_INTERNAL\\)\\?$/d"
    -e "s/^#define HAVE_EVP_CIPHER_CTX_GET_IV 1$/#define HAVE_EVP_CIPHER_CTX_IV 1/"
    -e "s/^#define HAVE_EVP_CIPHER_CTX_SET_IV 1$/#define HAVE_EVP_CIPHER_CTX_IV_NOCONST 1/"
    ${W}/contrib/win32/openssh/config.h.vs
    OUTPUT_FILE ${W}/config.h COMMAND_ERROR_IS_FATAL ANY)
  # The headers of the POSIX layer include the headers of the C runtime by
  # path. The last file that the compiler opens for a name is the one of
  # the SDK (the files before it are wrappers that include the next one).
  # The wrapper of sys/stat.h in the run-time library of the toolchain has
  # struct _stat64: for this header the path is a file that includes the
  # SDK header and the wrapper. The wrapper finds no next header from
  # there, because the header of the POSIX layer with that name is open.
  set(crtheaders "")
  foreach(header stdio.h string.h sys/types.h ctype.h stdlib.h sys/stat.h fcntl.h time.h)
    file(WRITE ${CMAKE_BINARY_DIR}/probe.c "#include <${header}>\n")
    execute_process(
      COMMAND ${CMAKE_C_COMPILER} --target=${CMAKE_C_COMPILER_TARGET} -fms-runtime-lib=dll -E ${CMAKE_BINARY_DIR}/probe.c
      OUTPUT_VARIABLE preprocessed COMMAND_ERROR_IS_FATAL ANY)
    get_filename_component(name ${header} NAME)
    string(REGEX MATCHALL "# 1 \"[^\"\n]*[/\\\\]${name}\" 1" markers "${preprocessed}")
    list(GET markers 0 first)
    list(POP_BACK markers marker)
    string(REGEX REPLACE "^# 1 \"(.*)\" 1$" "\\1" path "${marker}")
    string(REGEX REPLACE "^# 1 \"(.*)\" 1$" "\\1" wrapper "${first}")
    if(NOT path)
      message(FATAL_ERROR "cannot find <${header}> of the C runtime")
    endif()
    string(TOUPPER "${header}" macro)
    string(REGEX REPLACE "[./]" "_" macro "${macro}")
    if(header STREQUAL "sys/stat.h" AND NOT wrapper STREQUAL path)
      file(WRITE ${W}/${compat}/inc/nt31_${macro}.h "#include \"${path}\"\n#include \"${wrapper}\"\n")
      set(path ${W}/${compat}/inc/nt31_${macro}.h)
    endif()
    string(APPEND crtheaders "#define ${macro} \"${path}\"\n")
  endforeach()
  file(WRITE ${W}/${compat}/inc/crtheaders.h "${crtheaders}")
  file(TOUCH ${W}/.prepared)
endif()

# The source files of a Visual Studio project, relative to the source root.
function(project_files variable project)
  file(STRINGS ${W}/contrib/win32/openssh/${project}.vcxproj lines REGEX "ClCompile Include=\"[^\"]*\"")
  set(files)
  foreach(line ${lines})
    string(REGEX REPLACE ".*Include=\"([^\"]*)\".*" "\\1" file "${line}")
    string(REPLACE "\\" "/" file "${file}")
    string(REGEX REPLACE "^\\$\\(OpenSSH-Src-Path\\)/*" "" file "${file}")
    string(REGEX REPLACE "^\\.\\./\\.\\./\\.\\./" "" file "${file}")
    string(REGEX REPLACE "^\\.\\./win32compat" "${compat}" file "${file}")
    # Replaced by files of this directory, or not for this system.
    if(file MATCHES "win32_usertoken_utils\\.c|gss-sspi\\.c|sshTelemetry\\.c|shell-host\\.c")
      continue()
    endif()
    list(APPEND files ${W}/${file})
  endforeach()
  list(REMOVE_DUPLICATES files)
  set(${variable} ${files} PARENT_SCOPE)
endfunction()

# The functions and headers of later Windows versions: the Windows API
# layer of the toolchain.
include(NT31WinAPI)
add_library(settings INTERFACE)
target_link_libraries(settings INTERFACE nt31::winapi)
target_compile_options(settings INTERFACE
  -O2 -w -fcommon --include=${HERE}/nt31_openssh.h
  -Wno-error=implicit-function-declaration -Wno-error=implicit-int
  -Wno-error=int-conversion -Wno-error=incompatible-function-pointer-types)
target_include_directories(settings INTERFACE
  ${HERE}/include ${W} ${W}/${compat}/inc ${W}/${compat} ${W}/contrib/win32/openssh
  ${W}/openbsd-compat ${OPENSSL_INCLUDE} ${ZLIB_INCLUDE})
target_compile_definitions(settings INTERFACE _CRT_DECLARE_NONSTDC_NAMES=0)

add_library(upstream_settings INTERFACE)
target_link_libraries(upstream_settings INTERFACE settings)
target_compile_definitions(upstream_settings INTERFACE main=nt31_openssh_main WIN32 _LIB USE_MSCNG)

foreach(library libssh openbsd_compat win32iocompat)
  project_files(files ${library})
  add_library(${library} STATIC ${files})
  target_link_libraries(${library} PRIVATE upstream_settings)
endforeach()

add_library(port STATIC nt31_openssh.c nt31_usertoken.c nt31_createtoken.c nt31_main.c)
target_link_libraries(port PRIVATE settings)

# The libraries need each other: they are named two times.
set(archives win32iocompat libssh openbsd_compat win32iocompat libssh openbsd_compat port)
set(programs "ssh:ssh" "keygen:ssh-keygen" "ssh-add:ssh-add" "ssh-keyscan:ssh-keyscan" "sftp:sftp"
             "scp:scp" "sftp-server:sftp-server" "sshd:sshd" "sshd-session:sshd-session")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/dist)
foreach(entry ${programs})
  string(REPLACE ":" ";" fields ${entry})
  list(GET fields 0 project)
  list(GET fields 1 name)
  project_files(files ${project})
  add_executable(${name} ${files})
  target_link_libraries(${name} PRIVATE upstream_settings ${archives} ${CRYPTO_LIBRARY} ${ZLIB_LIBRARY}
    advapi32 user32 ws2_32 netapi32)
  # A map file: the crash log of the programs has code addresses.
  target_link_options(${name} PRIVATE -Wl,/map:${CMAKE_BINARY_DIR}/${name}.map)
  install(TARGETS ${name} RUNTIME DESTINATION .)
endforeach()

add_executable(ssh-shellhost nt31_shellhost.c)
target_compile_options(ssh-shellhost PRIVATE -O2 -Wall -Wno-unused-parameter -Wno-ignored-attributes)
target_link_libraries(ssh-shellhost PRIVATE user32)
install(TARGETS ssh-shellhost RUNTIME DESTINATION .)

add_executable(sshd-service nt31_service.c)
target_link_libraries(sshd-service PRIVATE advapi32)
install(TARGETS sshd-service RUNTIME DESTINATION .)

# The default configuration of the server, with the line ends of the system.
file(READ ${W}/contrib/win32/openssh/sshd_config config)
string(REPLACE "\r\n" "\n" config "${config}")
string(REPLACE "\n" "\r\n" config "${config}")
file(WRITE ${CMAKE_BINARY_DIR}/sshd_config_default "${config}")
install(FILES ${CMAKE_BINARY_DIR}/sshd_config_default DESTINATION .)
