#!/bin/sh
# Test launcher for CTest (NT31_TEST_LAUNCHER): runs an i386 test program
# under Wine. The result is 0 if the program gave the exit code 42, the
# "passed" code of the tests.
# Usage: test-launcher-wine.sh <program> [arguments]
#
# No crash dialog and no debugger for a test that ends with a fault, and no
# dialog for the installation of Mono and Gecko in a new Wine prefix.
WINEDEBUG=${WINEDEBUG:--all} WINEDLLOVERRIDES=${WINEDLLOVERRIDES:-winedbg.exe=d;mscoree=d;mshtml=d} \
  timeout "${NT31_TEST_TIMEOUT:-120}" wine "$@"
code=$?
[ $code = 42 ] && exit 0
echo "exit code $code (42 = passed)"
exit 1
