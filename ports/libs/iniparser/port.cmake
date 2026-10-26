# iniparser (https://gitlab.com/iniparser/iniparser), unchanged: the static
# library, for the configuration file of isle-portable.
nt31_port_source(iniparser_source libs/iniparser)
ExternalProject_Add(iniparser
  SOURCE_DIR ${iniparser_source}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DCMAKE_INSTALL_PREFIX=${NT31_PREFIX_iniparser}
    "-DCMAKE_C_FLAGS=${NT31_WINAPI_C_FLAGS}" ${NT31_WINAPI_CMAKE_ARGS}
    -DBUILD_SHARED_LIBS=OFF -DBUILD_TESTING=OFF -DBUILD_DOCS=OFF -DBUILD_EXAMPLES=OFF)
