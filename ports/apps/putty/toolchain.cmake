# The toolchain file of the SDK, with llvm-windres as the resource
# compiler: the build of PuTTY gives the resource compiler options of
# windres (-c1252) when the compiler is not MSVC-like, and CMake passes the
# options of llvm-rc also to the preprocessor, which does not know them.
include(${NT31_SDK_TOOLCHAIN})
# Also for the test projects of the configuration.
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES NT31_SDK_TOOLCHAIN)
set(CMAKE_RC_COMPILER ${NT31_PREFIX}/bin/llvm-windres)
