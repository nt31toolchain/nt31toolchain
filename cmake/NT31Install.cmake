# "install" and "package": the stage directory without the imported
# Microsoft SDK (msdk), which a package must not contain. A user of the
# installation makes that part with nt31-sdk-import.
#
# Package formats: a self-extracting shell archive on Linux (it asks for
# the directory of the Microsoft SDK and imports it); see
# cmake/NT31WindowsHost.cmake for the installer of the Windows build.
install(DIRECTORY ${NT31_STAGE}/ DESTINATION . USE_SOURCE_PERMISSIONS
  PATTERN "msdk" EXCLUDE
  PATTERN "msdk-sources" EXCLUDE
  PATTERN "__pycache__" EXCLUDE)
install(FILES ${CMAKE_SOURCE_DIR}/LICENSE ${CMAKE_SOURCE_DIR}/THIRD-PARTY-NOTICES.md
  DESTINATION share/doc/nt31)
install(DIRECTORY ${CMAKE_SOURCE_DIR}/docs/ DESTINATION share/doc/nt31)
install(FILES ${CMAKE_SOURCE_DIR}/README.md ${CMAKE_SOURCE_DIR}/CHANGELOG.md DESTINATION share/doc/nt31)
install(FILES ${CMAKE_SOURCE_DIR}/winapi/README.md DESTINATION share/doc/nt31 RENAME winapi.md)
install(FILES ${NT31_LLVM_SOURCE}/LICENSE.TXT DESTINATION share/doc/nt31/licenses RENAME LLVM-LICENSE.txt)
# The Alpha backend comes from LLVM 2.9 (NCSA licence).
install(FILES ${NT31_LLVM_SOURCE}/llvm/lib/Target/Alpha/LICENSE.TXT DESTINATION share/doc/nt31/licenses
  RENAME LLVM-Alpha-LICENSE.txt)
install(FILES ${CMAKE_SOURCE_DIR}/third_party/openlibm/LICENSE.md
  DESTINATION share/doc/nt31/licenses RENAME OpenLibm-LICENSE.md)
install(FILES ${CMAKE_SOURCE_DIR}/third_party/ryu/LICENSE-Apache2
  DESTINATION share/doc/nt31/licenses RENAME Ryu-LICENSE-Apache2.txt)
install(FILES ${CMAKE_SOURCE_DIR}/third_party/ryu/LICENSE-Boost
  DESTINATION share/doc/nt31/licenses RENAME Ryu-LICENSE-Boost.txt)
install(DIRECTORY ${CMAKE_SOURCE_DIR}/examples DESTINATION share/nt31)

set(CPACK_PACKAGE_NAME "NT 3.1 SDK toolchain")
set(CPACK_PACKAGE_VENDOR "NT 3.1 Toolchain maintainers")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY ${PROJECT_DESCRIPTION})
set(CPACK_RESOURCE_FILE_LICENSE ${CMAKE_SOURCE_DIR}/LICENSE)
string(TOLOWER "${CMAKE_HOST_SYSTEM_NAME}-${CMAKE_HOST_SYSTEM_PROCESSOR}" host_name)
set(CPACK_PACKAGE_FILE_NAME nt31-sdk-${PROJECT_VERSION}-${host_name})
set(CPACK_GENERATOR STGZ)
# The names of the optional libraries, for the installer (NT31Libs.cmake).
if(NOT DEFINED CPACK_NT31_LIBS)
  set(CPACK_NT31_LIBS "")
endif()
set(CPACK_STGZ_HEADER_FILE ${CMAKE_SOURCE_DIR}/cmake/installer-header.sh.in)
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY OFF)
set(CPACK_STRIP_FILES OFF)
include(CPack)
