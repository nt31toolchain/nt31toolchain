# The build environment of the toolchain and of the ports: Debian 10, so
# that the Linux programs of the package run on systems with glibc 2.28 and
# later. It contains no source and builds nothing; see docs/building.md.
#
#   docker build -t nt31-build docker
#   docker run --rm --init --ulimit nofile=65536 -u "$(id -u):$(id -g)" -e HOME=/src/build/home \
#     -v "$PWD:/src" -w /src nt31-build cmake --workflow --preset release
#
# The home directory (Wine, ccache) must belong to the user of the build.
# The linker of Debian 10 keeps all archives of a link open: 1024 files are
# not sufficient for the LLVM tools.
FROM debian/eol:buster

# Ninja 1.10 (backports): LLVM 23 has build steps with several outputs.
# The headers and the C runtime of MinGW-w64 from Debian 12, for GCC 8.3 of
# Debian 10: LLVM uses declarations that version 6 of Debian 10 does not have.
RUN echo 'deb http://archive.debian.org/debian buster-backports main' > /etc/apt/sources.list.d/backports.list \
    && echo 'deb http://deb.debian.org/debian bookworm main' > /etc/apt/sources.list.d/bookworm.list \
    && printf 'Package: *\nPin: release n=bookworm\nPin-Priority: 1\n\nPackage: mingw-w64-common mingw-w64-x86-64-dev\nPin: release n=bookworm\nPin-Priority: 990\n' \
         > /etc/apt/preferences.d/mingw-w64 \
    && apt-get update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
         g++ g++-mingw-w64-x86-64 make ninja-build/buster-backports python3 git ca-certificates perl \
         patch tcl zlib1g-dev scons autoconf2.13 autoconf m4 yasm zip unzip rsync \
         libwine xvfb xauth xz-utils ccache \
    && rm -rf /var/lib/apt/lists/*
# Debian 10 has CMake 3.13; LLVM 23 and the presets need 3.25.
ADD --checksum=sha256:5a1133ff103c71eb5120e2cc3de922733e7d8a26a98ae716397e8676adb367bf \
    https://github.com/Kitware/CMake/releases/download/v3.31.6/cmake-3.31.6-linux-x86_64.tar.gz /tmp/cmake.tar.gz
RUN tar -xzf /tmp/cmake.tar.gz -C /usr/local --strip-components=1 && rm /tmp/cmake.tar.gz
# Wine for the tests of i686 programs: a build of Kron4ek/Wine-Builds, as
# tests fail under Wine 4.0 of Debian 10. libwine gives its libraries.
ADD --checksum=sha256:9f5cda8a0f5f8ca0e08337fd133952ae49f0eddf9f63a6879ccec47cdfcc294d \
    https://github.com/Kron4ek/Wine-Builds/releases/download/11.23/wine-11.23-amd64-wow64.tar.xz /tmp/wine.tar.xz
RUN mkdir /opt/wine && tar -xJf /tmp/wine.tar.xz -C /opt/wine --strip-components=1 && rm /tmp/wine.tar.xz
ENV PATH=/opt/wine/bin:$PATH LANG=C.UTF-8
