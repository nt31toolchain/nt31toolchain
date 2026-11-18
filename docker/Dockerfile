# syntax=docker/dockerfile:1
#
# Release build of the NT 3.1 SDK toolchain in a container. It is not
# necessary for a normal build (see docs/building.md); it gives packages
# whose programs run on old and new Linux distributions.
#
#   docker build -f docker/Dockerfile --build-context mstools=<MSTOOLS> \
#     --build-context sdk351=<sdk351> --build-context sdkalpha=<sdkalpha> \
#     --target packages -o out .
#
# <MSTOOLS> is the directory MSTOOLS of the Microsoft Windows NT 3.1 SDK. It
# is mounted for the build steps only: no layer and no result has files of
# the SDK. For PowerPC, add the directory MSTOOLS of the Win32 SDK for
# Windows NT 3.51 with --build-context sdk351=<MSTOOLS of the NT 3.51 SDK>,
# and for the static C runtime of Alpha the directory MSTOOLS of the CD-ROM
# of Windows NT 3.1 for Alpha AXP with --build-context sdkalpha=<MSTOOLS>
# (without them, the empty stages below take their places).
#
# Targets:
#   packages   (default) the installer nt31-sdk-<version>-linux-x86_64.sh
#   ports      the installers of the applications for each target of the
#              package (<target>/installers/*-setup.exe), built with the installed
#              package on a current distribution; also a test of the
#              installer and of the toolchain:
#              docker build -f docker/Dockerfile --build-context mstools=<MSTOOLS> \
#                --target ports -o out-ports .

# The optional SDK directories; --build-context sdk351=<directory> and
# sdkalpha=<directory> replace them.
FROM scratch AS sdk351
FROM scratch AS sdkalpha

# --- The toolchain, on a distribution with an old C library (glibc 2.28).
# The C++ library of the compiler is linked statically into the programs.
FROM almalinux:8 AS build

RUN dnf install -y dnf-plugins-core epel-release && dnf config-manager --set-enabled powertools \
    && dnf install -y gcc-toolset-13-gcc-c++ cmake ninja-build python3.11 git make perl tcl \
         zlib-devel patch findutils which diffutils \
    && dnf clean all
ENV PATH=/opt/rh/gcc-toolset-13/root/usr/bin:$PATH

WORKDIR /src
COPY CMakeLists.txt LICENSE THIRD-PARTY-NOTICES.md README.md CHANGELOG.md ./
COPY cmake cmake
COPY docs docs
COPY sdk sdk
COPY sdk-import sdk-import
COPY runtime runtime
COPY winapi winapi
COPY examples examples
COPY tests tests
COPY tools tools
COPY third_party third_party
COPY llvm-project/cmake llvm-project/cmake
COPY llvm-project/third-party llvm-project/third-party
COPY llvm-project/llvm llvm-project/llvm
COPY llvm-project/clang llvm-project/clang
COPY llvm-project/lld llvm-project/lld
# lld builds all its linker flavors together; the Mach-O one needs these
# headers.
COPY llvm-project/libunwind/include llvm-project/libunwind/include
COPY llvm-project/runtimes llvm-project/runtimes
COPY llvm-project/libcxx llvm-project/libcxx
COPY llvm-project/libc llvm-project/libc
COPY llvm-project/compiler-rt llvm-project/compiler-rt
COPY llvm-project/LICENSE.TXT llvm-project/LICENSE.TXT
# The optional libraries of the package.
COPY ports/CMakeLists.txt ports/CMakeLists.txt
COPY ports/cmake ports/cmake
COPY ports/libs ports/libs

ARG NT31_PACKAGE_LIBS="zlib;bzip2;xz;zstd;libpng;libjpeg;tcl;openssl;sqlite;libffi;sdl3"
# The build of LLVM is kept in a cache between builds. ninja compares file
# times, and the copied sources have the times of the build context: an
# object file of an earlier build can be newer than a changed source. A
# release build takes a cache of its own (--build-arg NT31_LLVM_CACHE=<name>).
ARG NT31_LLVM_CACHE=llvm
RUN --mount=type=bind,from=mstools,target=/mstools \
    --mount=type=bind,from=sdk351,target=/sdk351 \
    --mount=type=bind,from=sdkalpha,target=/sdkalpha \
    --mount=type=cache,id=nt31-${NT31_LLVM_CACHE},target=/build/llvm \
    sdks=/mstools; if [ -n "$(ls -A /sdk351)" ]; then sdks="$sdks;/sdk351"; fi \
    && if [ -n "$(ls -A /sdkalpha)" ]; then sdks="$sdks;/sdkalpha"; fi \
    && cmake -G Ninja -S /src -B /build "-DNT31_SDK_DIRS=$sdks" \
      "-DNT31_PACKAGE_LIBS=${NT31_PACKAGE_LIBS}" \
      "-DNT31_LLVM_EXTRA_ARGS=-DCMAKE_EXE_LINKER_FLAGS=-static-libstdc++ -static-libgcc" \
    && cmake --build /build \
    && cmake --build /build --target package \
    && mkdir /out && cp /build/nt31-sdk-*.sh /out/

FROM scratch AS packages
COPY --from=build /out/ /

# --- The ports, built with the installed package on a current distribution.
FROM debian:13 AS ports-build

RUN apt-get update && apt-get install --no-install-recommends -y \
      cmake ninja-build make perl patch python3 git ca-certificates gcc g++ \
      tcl scons zlib1g-dev yasm zip unzip rsync m4 autoconf \
    && rm -rf /var/lib/apt/lists/*
# autoconf 2.13 for the build system of UXP (Pale Moon); Debian no longer has
# it.
ADD --checksum=sha256:f0611136bee505811e9ca11ca7ac188ef5323a8e2ef19cffd3edb3cf08fd791e \
    https://ftp.gnu.org/gnu/autoconf/autoconf-2.13.tar.gz /tmp/autoconf-2.13.tar.gz
RUN cd /tmp && tar xzf autoconf-2.13.tar.gz && cd autoconf-2.13 \
    && ./configure --prefix=/opt/autoconf213 --program-suffix=2.13 > /dev/null \
    && make > /dev/null && make install > /dev/null \
    && cd / && rm -rf /tmp/autoconf-2.13 /tmp/autoconf-2.13.tar.gz
COPY --from=build /out/ /tmp/package/
RUN --mount=type=bind,from=mstools,target=/mstools \
    --mount=type=bind,from=sdk351,target=/sdk351 \
    --mount=type=bind,from=sdkalpha,target=/sdkalpha \
    sdks=--sdk=/mstools; if [ -n "$(ls -A /sdk351)" ]; then sdks="$sdks --sdk=/sdk351"; fi \
    && if [ -n "$(ls -A /sdkalpha)" ]; then sdks="$sdks --sdk=/sdkalpha"; fi \
    && sh /tmp/package/nt31-sdk-*.sh --prefix=/opt/nt31-sdk $sdks --skip-license --libs=none \
    && rm -rf /tmp/package
COPY ports /src/ports
ARG NT31_PORTS="zlib;bzip2;xz;zstd;libpng;libjpeg;tcl;tk;openssl;sqlite;libffi;libvncserver;sdl3;iniparser;curl;python;openssh;vnc;nsis;7zip;winfile;vim;isle;palemoon"
RUN for target in i686 mipsel powerpcle; do \
      [ -f /opt/nt31-sdk/share/nt31/cmake/nt31-$target.cmake ] || continue; \
      cmake -G Ninja -S /src/ports -B /build/ports-$target -DNT31_SDK=/opt/nt31-sdk \
        -DNT31_TARGET=$target "-DNT31_PORTS=${NT31_PORTS}" \
      && cmake --build /build/ports-$target \
      && mkdir -p /out/$target && cp -r /build/ports-$target/dist/installers /out/$target/ || exit 1; \
    done

FROM scratch AS ports
COPY --from=ports-build /out/ /

FROM packages
