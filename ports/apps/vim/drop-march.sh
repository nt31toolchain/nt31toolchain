#!/bin/sh
# Runs the command of the arguments without the options -march=...: the
# makefile of Vim gives one for each processor, and clang has no such
# option for PowerPC and Alpha.
for argument; do
  shift
  case $argument in
    -march=*) ;;
    *) set -- "$@" "$argument" ;;
  esac
done
exec "$@"
