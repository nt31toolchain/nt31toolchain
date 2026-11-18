# OpenSSL (https://www.openssl.org): static libcrypto and libssl and the
# openssl program, with the Configure and make build of OpenSSL. The
# submodule has the build targets nt31-i386, nt31-mips, nt31-ppc and
# nt31-alpha (Configurations/50-nt31.conf) and an entropy source for a
# system without one (rand_nt31.c); see README.md in this directory.
#
# Options and why:
#   no-asm                 no assembler modules (MIPS: the perlasm output is
#                          for other assemblers and ABIs)
#   threads                locks, for programs with threads
#   -DOPENSSL_USE_IPV6=0   socket BIOs on the Windows Sockets 2 layer of the
#                          toolchain, which has IPv4 only
#   no-shared no-dso no-module no-engine no-capieng no-uplink
#                          static libraries only, no loadable code
#   no-async no-quic       need features that the system does not have
nt31_port_source(openssl_source libs/openssl)
set(openssl_make ${NT31_ENV} make -j${NT31_JOBS})
ExternalProject_Add(openssl
  SOURCE_DIR ${openssl_source}
  CONFIGURE_COMMAND ${NT31_ENV} perl <SOURCE_DIR>/Configure nt31-${NT31_ARCH} --release
    "CC=${NT31_CC}" --prefix=${NT31_PREFIX_openssl} --libdir=lib --openssldir=${NT31_PREFIX_openssl}/ssl
    no-asm no-shared no-pie threads -DOPENSSL_USE_IPV6=0 no-dso no-engine no-async no-quic
    no-module no-uplink no-capieng no-tests no-docs
  # Not all generated headers are in build_generated; a parallel build can
  # compile a source file before its header exists.
  BUILD_COMMAND ${openssl_make} build_generated
  COMMAND ${openssl_make} providers/common/include/prov/der_dsa.h providers/common/include/prov/der_wrap.h
          providers/common/include/prov/der_rsa.h providers/common/include/prov/der_ecx.h
          providers/common/include/prov/der_sm2.h providers/common/include/prov/der_ec.h
          providers/common/include/prov/der_digests.h providers/common/include/prov/der_ml_dsa.h
          providers/common/include/prov/der_slh_dsa.h
  COMMAND ${openssl_make} build_libs build_programs
  INSTALL_COMMAND ${NT31_ENV} make install_sw)

# The self-test of the port: hashes, a cipher, random numbers, a signature
# and a TLS 1.3 connection in memory.
ExternalProject_Add_Step(openssl tlstest
  COMMAND ${CMAKE_COMMAND} -E make_directory ${NT31_DIST}/openssl
  COMMAND ${NT31_SDK}/bin/${NT31_TRIPLE}-clang -fms-runtime-lib=dll -O2 -I${NT31_PREFIX_openssl}/include
          ${CMAKE_CURRENT_LIST_DIR}/tlstest.c -o ${NT31_DIST}/openssl/tlstest.exe
          -L${NT31_PREFIX_openssl}/lib -lssl -lcrypto -lnt31_winapi -ladvapi32 -luser32 -lgdi32 -lws2_32
  COMMAND ${CMAKE_COMMAND} -E copy ${NT31_PREFIX_openssl}/bin/openssl.exe ${NT31_DIST}/openssl/
  DEPENDEES install)
