# JsonCpp (https://github.com/open-source-parsers/jsoncpp), unchanged: the
# static library, with the CMake build of JsonCpp.
nt31_port_source(jsoncpp_source libs/jsoncpp)
ExternalProject_Add(jsoncpp
  SOURCE_DIR ${jsoncpp_source}
  CMAKE_ARGS ${NT31_CMAKE_ARGS} -DCMAKE_INSTALL_PREFIX=${NT31_PREFIX_jsoncpp}
             -DBUILD_SHARED_LIBS=OFF -DBUILD_STATIC_LIBS=ON -DBUILD_OBJECT_LIBS=OFF
             -DJSONCPP_WITH_TESTS=OFF -DJSONCPP_WITH_POST_BUILD_UNITTEST=OFF
             -DJSONCPP_WITH_PKGCONFIG_SUPPORT=OFF
  BUILD_ALWAYS ON)
