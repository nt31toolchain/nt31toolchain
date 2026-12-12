# nt31_host_installer_script(<script> STAGE <stage> OUTPUT <installer>
#   HOST_NAME <name> COMPRESSOR <compressor> [NSIS_TARGET <target>])
# Writes the NSIS script of the installer of a host package
# (installer-host.nsi.in) for the stage directory of StageWindowsHost.cmake,
# with one section for each optional library.
function(nt31_host_installer_script script)
  cmake_parse_arguments(arg "" "STAGE;OUTPUT;HOST_NAME;COMPRESSOR;NSIS_TARGET" "" ${ARGN})
  set(installer_stage ${arg_STAGE})
  set(installer_output ${arg_OUTPUT})
  set(installer_host_name ${arg_HOST_NAME})
  set(installer_compressor ${arg_COMPRESSOR})
  set(installer_target_line "")
  if(arg_NSIS_TARGET)
    set(installer_target_line "Target ${arg_NSIS_TARGET}")
  endif()
  set(installer_library_sections "")
  foreach(library ${NT31_PACKAGE_LIBS})
    string(APPEND installer_library_sections "  Section \"${library}\"\n")
    foreach(target ${NT31_TARGETS})
      set(triple ${NT31_TRIPLE_${target}})
      string(APPEND installer_library_sections
        "    SetOutPath \"$INSTDIR\\ports\\${triple}\\${library}\"\n"
        "    File /r \"${installer_stage}/ports/${triple}/${library}/*.*\"\n")
    endforeach()
    string(APPEND installer_library_sections "  SectionEnd\n")
  endforeach()
  configure_file(${CMAKE_SOURCE_DIR}/cmake/installer-host.nsi.in ${script} @ONLY)
endfunction()
