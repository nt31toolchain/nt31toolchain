# Install script: the pkg-config files below DIRECTORY name their prefix
# BUILD_PREFIX in the build directory; they get ${pcfiledir}/../.. instead.
file(GLOB pc_files ${DIRECTORY}/*/pkgconfig/*.pc)
foreach(pc ${pc_files})
  file(READ ${pc} text)
  string(REPLACE "${BUILD_PREFIX}" "\${pcfiledir}/../.." text "${text}")
  file(WRITE ${pc} "${text}")
endforeach()
