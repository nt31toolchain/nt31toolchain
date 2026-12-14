# The build environment of the toolchain and of the ports: Debian 11, so
# that the Linux programs of the package run on systems with glibc 2.31 and
# later. It contains no source and builds nothing; see docs/building.md.
#
#   docker build -t nt31-build docker
#   docker run --rm --init --ulimit nofile=65536 -u "$(id -u):$(id -g)" -e HOME=/src/build/home \
#     -v "$PWD:/src" -w /src nt31-build cmake --workflow --preset release
#
# The home directory (Wine, ccache) must belong to the user of the build.
# The MinGW-w64 linker keeps all archives of a link open: 1024 files are
# not sufficient for the LLVM tools.
FROM debian/eol:bullseye

# The headers and the C runtime of MinGW-w64 from Debian 12: LLVM needs
# afunix.h, which version 8 of Debian 11 does not have.
# Wine 7.0 (backports) for the tests of i686 programs.
# clang 16 with libc++ for the host tools of OpenTTD, which need C++20
# library parts that GCC 10 does not have.
RUN echo 'deb http://archive.debian.org/debian bullseye-backports main' > /etc/apt/sources.list.d/backports.list \
    && echo 'deb http://deb.debian.org/debian bookworm main' > /etc/apt/sources.list.d/bookworm.list \
    && printf 'Package: *\nPin: release n=bookworm\nPin-Priority: 1\n\nPackage: mingw-w64-common mingw-w64-x86-64-dev\nPin: release n=bookworm\nPin-Priority: 990\n' \
         > /etc/apt/preferences.d/mingw-w64 \
    && dpkg --add-architecture i386 \
    && apt-get update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
         g++ g++-mingw-w64-x86-64 make ninja-build python3 git ca-certificates perl \
         patch tcl zlib1g-dev scons autoconf2.13 autoconf m4 yasm zip unzip rsync pkg-config \
         clang-16 libc++-16-dev libc++abi-16-dev xvfb xauth xz-utils ccache \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends -t bullseye-backports \
         wine wine32 wine64 \
    && rm -rf /var/lib/apt/lists/*
# Debian 11 has CMake 3.18 (3.25 in backports); the libc++ of LLVM 23 needs a
# CMake that puts its -std option before the standard of a dependency.
ADD --checksum=sha256:5a1133ff103c71eb5120e2cc3de922733e7d8a26a98ae716397e8676adb367bf \
    https://github.com/Kitware/CMake/releases/download/v3.31.6/cmake-3.31.6-linux-x86_64.tar.gz /tmp/cmake.tar.gz
RUN tar -xzf /tmp/cmake.tar.gz -C /usr/local --strip-components=1 && rm /tmp/cmake.tar.gz
ENV LANG=C.UTF-8 \
    NT31_OPENTTD_HOST_ARGS="-DCMAKE_CXX_COMPILER=clang++-16;-DCMAKE_CXX_FLAGS=-stdlib=libc++;-DCMAKE_EXE_LINKER_FLAGS=-lc++abi"
