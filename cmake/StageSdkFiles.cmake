# Copies the files of the installation that are not built to the stage
# directory. Script for "cmake -P" with SOURCE, STAGE, TRIPLES, VERSION.
file(COPY ${SOURCE}/sdk/cfg/ DESTINATION ${STAGE}/bin FILES_MATCHING PATTERN "*.cfg")
file(REMOVE_RECURSE ${STAGE}/include/nt31/runtime)
file(COPY ${SOURCE}/runtime/include/ DESTINATION ${STAGE}/include/nt31/runtime)
file(COPY ${SOURCE}/sdk-import/ DESTINATION ${STAGE}/share/nt31/sdk-import
  PATTERN "__pycache__" EXCLUDE)
file(COPY ${SOURCE}/sdk/cmake/ DESTINATION ${STAGE}/share/nt31/cmake)
file(COPY ${SOURCE}/sdk/meson/ DESTINATION ${STAGE}/share/nt31/meson)
file(COPY ${SOURCE}/sdk/bin/ DESTINATION ${STAGE}/bin
  FILE_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)
file(WRITE ${STAGE}/share/nt31/VERSION "${VERSION}\n")
# clang takes the target from the name of its program.
if(NOT CMAKE_HOST_WIN32)
  foreach(triple ${TRIPLES})
    file(CREATE_LINK clang ${STAGE}/bin/${triple}-clang SYMBOLIC)
    file(CREATE_LINK clang++ ${STAGE}/bin/${triple}-clang++ SYMBOLIC)
  endforeach()
endif()
