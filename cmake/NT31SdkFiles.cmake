# The files of the installation that are not built: the clang configuration
# files, the headers of the runtime, the SDK import program, and the files
# for CMake and Meson. Then the import of the Microsoft SDK into the stage
# directory, which the build of the run-time libraries needs.
set(sdk_file_stamp ${CMAKE_BINARY_DIR}/sdk-files.stamp)
file(GLOB_RECURSE sdk_file_sources CONFIGURE_DEPENDS
  ${CMAKE_SOURCE_DIR}/sdk/* ${CMAKE_SOURCE_DIR}/sdk-import/* ${CMAKE_SOURCE_DIR}/runtime/include/*)
add_custom_command(OUTPUT ${sdk_file_stamp}
  COMMAND ${CMAKE_COMMAND} -DSOURCE=${CMAKE_SOURCE_DIR} -DSTAGE=${NT31_STAGE}
          "-DTRIPLES=${NT31_TRIPLES}" -DVERSION=${PROJECT_VERSION}
          -P ${CMAKE_CURRENT_LIST_DIR}/StageSdkFiles.cmake
  COMMAND ${CMAKE_COMMAND} -E touch ${sdk_file_stamp}
  DEPENDS llvm ${sdk_file_sources} ${CMAKE_CURRENT_LIST_DIR}/StageSdkFiles.cmake
  COMMENT "Copying the configuration files, headers and the SDK import program"
  VERBATIM)
add_custom_target(sdk-files DEPENDS ${sdk_file_stamp})

# <stage>/msdk: the same step that a user of the installation does with
# nt31-sdk-import.
set(msdk_stamp ${CMAKE_BINARY_DIR}/msdk.stamp)
set(import_options)
if(NOT NT31_VERIFY_SDK)
  set(import_options --no-verify)
endif()
add_custom_command(OUTPUT ${msdk_stamp}
  COMMAND ${Python3_EXECUTABLE} ${NT31_STAGE}/share/nt31/sdk-import/nt31_sdk_import.py
          --prefix ${NT31_STAGE} --quiet ${import_options} ${NT31_SDK_SOURCES}
  COMMAND ${CMAKE_COMMAND} -E touch ${msdk_stamp}
  DEPENDS ${sdk_file_stamp}
  COMMENT "Importing the Microsoft SDK: ${NT31_SDK_SOURCES}"
  VERBATIM)
add_custom_target(msdk DEPENDS ${msdk_stamp})
set(NT31_MSDK ${NT31_STAGE}/msdk)
