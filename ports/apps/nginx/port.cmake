# nginx (https://nginx.org): the web server and reverse proxy, with HTTP/2,
# TLS (the OpenSSL port), regular expressions (the PCRE2 port), gzip (the
# zlib port) and the stream module, built with the configure script of
# nginx on a copy of the source, and nginx-service.exe
# (nt31_nginx_service.c), which runs it as a service. See README.md in this
# directory.
#
# Settings and why:
#   --crossbuild=win32     the code of nginx for Windows (select events)
#   FD_SETSIZE=1024        the default of 64 sockets is too small for a server
#   PCRE2_STATIC           the PCRE2 port has a static library
#   _CRT_DECLARE_NONSTDC_NAMES=0, nt31_nginx.h
#                          nginx has its own 64-bit off_t on Windows; the
#                          run-time library declares none, and the prefix
#                          header gives it also to the configure tests
#   -Wno-macro-redefined   nginx defines _WIN32_WINNT, which the header of
#                          the toolchain that clang reads first defines
#   -Wno-ignored-attributes
#                          MIPS, PowerPC: nginx names __stdcall, which these
#                          targets do not have (nginx builds with -Werror)
#   ssl.lib, crypto.lib    the names that -lssl -lcrypto find for lld-link
nt31_port_source(nginx_source apps/nginx)
nt31_require_port(pcre2 openssl zlib)
set(nginx_version 1.31.8)
nt31_copy_source_command(nginx_copy ${nginx_source})
set(nginx_libs ${CMAKE_BINARY_DIR}/nginx-libs)
set(nginx_cc_opt "-fms-runtime-lib=${NT31_PORT_CRT} -isystem ${NT31_WINAPI_INCLUDE}"
  "-I${NT31_PREFIX_pcre2}/include -I${NT31_PREFIX_zlib}/include -I${NT31_PREFIX_openssl}/include"
  "-DFD_SETSIZE=1024 -DPCRE2_STATIC -D_CRT_DECLARE_NONSTDC_NAMES=0"
  "-include ${CMAKE_CURRENT_LIST_DIR}/nt31_nginx.h -Wno-macro-redefined -Wno-ignored-attributes")
string(JOIN " " nginx_cc_opt ${nginx_cc_opt})
set(nginx_ld_opt "-L${nginx_libs} -L${NT31_PREFIX_pcre2}/lib -L${NT31_PREFIX_zlib}/lib"
  "-L${NT31_SDK}/lib/nt31/${NT31_TRIPLE}/winapi -lnt31_winapi -luser32 -lgdi32 -ladvapi32 -lcrypt32 -lws2_32")
string(JOIN " " nginx_ld_opt ${nginx_ld_opt})
set(nginx_stage ${NT31_DIST}/nginx)
ExternalProject_Add(nginx
  DEPENDS pcre2 openssl zlib
  SOURCE_DIR ${CMAKE_BINARY_DIR}/src/nginx
  DOWNLOAD_COMMAND ${nginx_copy}
  BUILD_IN_SOURCE ON
  CONFIGURE_COMMAND ${CMAKE_COMMAND} -E make_directory ${nginx_libs}
  COMMAND ${CMAKE_COMMAND} -E copy ${NT31_PREFIX_openssl}/lib/libssl.a ${nginx_libs}/ssl.lib
  COMMAND ${CMAKE_COMMAND} -E copy ${NT31_PREFIX_openssl}/lib/libcrypto.a ${nginx_libs}/crypto.lib
  COMMAND ${NT31_ENV} sh auto/configure --crossbuild=win32
    --with-cc=${NT31_SDK}/bin/${NT31_TRIPLE}-clang "--with-cc-opt=${nginx_cc_opt}" "--with-ld-opt=${nginx_ld_opt}"
    --prefix= --sbin-path=nginx.exe --conf-path=conf/nginx.conf --pid-path=logs/nginx.pid
    --http-log-path=logs/access.log --error-log-path=logs/error.log
    --http-client-body-temp-path=temp/client_body_temp --http-proxy-temp-path=temp/proxy_temp
    --http-fastcgi-temp-path=temp/fastcgi_temp --http-uwsgi-temp-path=temp/uwsgi_temp
    --http-scgi-temp-path=temp/scgi_temp
    --with-http_ssl_module --with-http_v2_module --with-http_realip_module --with-http_sub_module
    --with-http_gzip_static_module --with-http_gunzip_module --with-http_stub_status_module
    --with-http_auth_request_module --with-http_secure_link_module --with-http_slice_module
    --with-stream --with-stream_ssl_module --with-stream_ssl_preread_module --with-mail --with-mail_ssl_module
  BUILD_COMMAND ${NT31_ENV} make -f objs/Makefile -j${NT31_JOBS}
  INSTALL_COMMAND ${CMAKE_COMMAND} -E rm -rf ${nginx_stage}
  COMMAND ${CMAKE_COMMAND} -E make_directory ${nginx_stage}/logs ${nginx_stage}/temp
  COMMAND ${CMAKE_COMMAND} -E copy <SOURCE_DIR>/objs/nginx.exe ${nginx_stage}/
  COMMAND ${CMAKE_COMMAND} -E copy_directory <SOURCE_DIR>/conf ${nginx_stage}/conf
  COMMAND ${CMAKE_COMMAND} -E copy_directory <SOURCE_DIR>/docs/html ${nginx_stage}/html
  COMMAND ${CMAKE_COMMAND} -E copy <SOURCE_DIR>/LICENSE ${nginx_stage}/LICENSE.txt
  COMMAND ${NT31_SDK}/bin/${NT31_TRIPLE}-clang -fms-runtime-lib=${NT31_PORT_CRT} -O2
          ${CMAKE_CURRENT_LIST_DIR}/nt31_nginx_service.c -o ${nginx_stage}/nginx-service.exe -ladvapi32
  BUILD_ALWAYS ON)
nt31_require_port(nsis)
nt31_port_installer(nginx NAME "nginx" VERSION ${nginx_version} STAGE ${nginx_stage}
  MARKER nginx.exe NT3_DIRECTORY NGINX LICENSE ${nginx_source}/LICENSE
  INCLUDE ${CMAKE_CURRENT_LIST_DIR}/installer.nsh)
