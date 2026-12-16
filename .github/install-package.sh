#!/bin/sh
# Installs the Linux package of the job toolchain (artifact in package/) to
# build/install with the SDKs of msdk-sources and all optional libraries,
# as docs/building.md describes for the parts hosts/ and ports/.
set -e
exec .github/build-env.sh sh -c 'sh package/nt31-sdk-*-linux-x86_64.sh --prefix=/src/build/install \
  --sdk=/src/msdk-sources/nt31sdk --sdk=/src/msdk-sources/nt31alpha --sdk=/src/msdk-sources/nt351sdk \
  --libs=all --skip-license'
