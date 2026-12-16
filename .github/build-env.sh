#!/bin/sh
# Runs a command in the build environment of docker/Dockerfile (image
# nt31-build) with the checkout as /src, as docs/building.md describes;
# ccache keeps its files in .ccache of the checkout. NT31_DOCKER_ARGS gives
# more options of docker run.
set -e
mkdir -p build/home
exec docker run --rm --init --ulimit nofile=65536 -u "$(id -u):$(id -g)" \
  -e HOME=/src/build/home -e CCACHE_DIR=/src/.ccache -e CCACHE_MAXSIZE="${CCACHE_MAXSIZE:-2G}" \
  $NT31_DOCKER_ARGS -v "$PWD:/src" -w /src nt31-build "$@"
