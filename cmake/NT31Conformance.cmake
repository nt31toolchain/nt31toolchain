# Builds the conformance tests of one target and stages them for
# runtests.exe: some programs of the test-suite do not build for Windows
# NT (POSIX headers, processor extensions), so the build goes on after a
# failure, and conformance.py stages the programs that were built.
# Variables: BUILD (the build directory), SCRIPT (conformance.py), PYTHON.
execute_process(COMMAND ${CMAKE_COMMAND} --build ${BUILD} -- -k 0)
execute_process(COMMAND ${PYTHON} ${SCRIPT} stage ${BUILD} ${BUILD}/stage RESULT_VARIABLE result)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "conformance.py stage failed")
endif()
