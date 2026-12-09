# Writes the state of a source tree to STATE: the commit and the changes of
# its git repository and of the submodules in it. STATE changes only when
# that state changes. cmake -DSOURCE=<dir> -DSTATE=<file> -P NT31SourceState.cmake
set(commands "git rev-parse HEAD && git status --porcelain --untracked-files=all && git diff HEAD")
execute_process(COMMAND sh -c "${commands}" WORKING_DIRECTORY ${SOURCE}
  OUTPUT_VARIABLE state ERROR_QUIET)
execute_process(COMMAND git submodule foreach --quiet --recursive "${commands}"
  WORKING_DIRECTORY ${SOURCE} OUTPUT_VARIABLE submodules ERROR_QUIET)
string(SHA256 hash "${state}${submodules}")
file(WRITE ${STATE}.new "${hash}\n")
execute_process(COMMAND ${CMAKE_COMMAND} -E copy_if_different ${STATE}.new ${STATE})
