#!/bin/sh
# Test launcher for CTest (NT31_TEST_LAUNCHER): copies a test program to a
# Windows NT system with an OpenSSH server (ports/apps/openssh) and runs it
# there. The result is 0 if the program gave the exit code 42, the "passed"
# code of the tests.
# Usage: test-launcher-ssh.sh <program> [arguments]
# Environment:
#   NT31_TEST_HOST     user@host of the target system (necessary)
#   NT31_TEST_DIR      directory on the target system, with / (necessary;
#                      for example c:/nt31test)
#   NT31_SSH_OPTIONS   options for ssh and scp, in the form that both accept
#                      ("-o Port=2222 -i keyfile")
# The DLLs in the directory of the program are copied with it.
: "${NT31_TEST_HOST:?set NT31_TEST_HOST to user@host of the target system}"
: "${NT31_TEST_DIR:?set NT31_TEST_DIR to a directory on the target system}"
REMOTE=$NT31_TEST_DIR
WINDOWS=$(echo "$REMOTE" | tr / '\\')
PROGRAM=$1
shift
NAME=$(basename "$PROGRAM")
DIRECTORY=$(dirname "$PROGRAM")

# shellcheck disable=SC2086
ssh $NT31_SSH_OPTIONS "$NT31_TEST_HOST" "if not exist $WINDOWS\\nul mkdir $WINDOWS" < /dev/null
set -- "$PROGRAM"
for dll in "$DIRECTORY"/*.DLL "$DIRECTORY"/*.dll; do
  [ ! -f "$dll" ] || set -- "$@" "$dll"
done
# shellcheck disable=SC2086
scp -q $NT31_SSH_OPTIONS "$@" "$NT31_TEST_HOST:$REMOTE/" || exit 2
# cmd.exe examines "errorlevel" when the command before it has ended.
# shellcheck disable=SC2086
OUTPUT=$(ssh $NT31_SSH_OPTIONS "$NT31_TEST_HOST" \
  "cd /d $WINDOWS & $NAME 2>&1 & if errorlevel 42 if not errorlevel 43 echo NT31-TEST-EXIT-42" < /dev/null | tr -d '\r')
echo "$OUTPUT" | grep -v '^NT31-TEST-EXIT-42$'
echo "$OUTPUT" | grep -q '^NT31-TEST-EXIT-42$' && exit 0
echo "the exit code was not 42 (42 = passed)"
exit 1
