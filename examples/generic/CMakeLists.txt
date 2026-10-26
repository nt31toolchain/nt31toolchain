# "Generic", the sample application of the Microsoft Windows NT 3.1 SDK
# (window class, menu, accelerators, an About dialog that reads its own
# version resource), built with the NT 3.1 SDK toolchain.
#
# The sources are not in this repository: they are a part of the Microsoft
# SDK. The build takes them from NT31_MSTOOLS_DIR/samples/generic and writes
# changed copies of three files into the build directory (adapt.cmake); the
# C source is used as it is.
#
#   cmake -G Ninja -S . -B build -DNT31_MSTOOLS_DIR=<MSTOOLS of the SDK> \
#     -DCMAKE_TOOLCHAIN_FILE=<prefix>/share/nt31/cmake/nt31-i686.cmake
cmake_minimum_required(VERSION 3.20)
project(generic C RC)

set(NT31_MSTOOLS_DIR "" CACHE PATH "The directory MSTOOLS of the Microsoft Windows NT 3.1 SDK")
set(sample ${NT31_MSTOOLS_DIR}/samples/generic)
if(NOT EXISTS ${sample}/generic.c)
  message(FATAL_ERROR
    "The sample \"generic\" of the Microsoft SDK was not found in \"${sample}\". "
    "Set NT31_MSTOOLS_DIR to the directory MSTOOLS of the SDK.")
endif()

set(adapted ${CMAKE_CURRENT_BINARY_DIR}/adapted)
add_custom_command(
  OUTPUT ${adapted}/generic.rc ${adapted}/generic.dlg ${adapted}/generic.rcv
  COMMAND ${CMAKE_COMMAND} -DSAMPLE=${sample} -DOUTPUT=${adapted}
          -P ${CMAKE_CURRENT_SOURCE_DIR}/adapt.cmake
  DEPENDS adapt.cmake ${sample}/generic.rc ${sample}/generic.dlg ${sample}/generic.rcv
  VERBATIM)

add_executable(generic WIN32 ${sample}/generic.c ${adapted}/generic.rc)
set_source_files_properties(${adapted}/generic.rc PROPERTIES
  OBJECT_DEPENDS "${adapted}/generic.dlg;${adapted}/generic.rcv")
target_include_directories(generic PRIVATE ${sample} ${adapted})
target_compile_options(generic PRIVATE -w)
target_link_libraries(generic PRIVATE user32 gdi32 version)
