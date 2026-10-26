#!/usr/bin/env python3
"""The result of a run of the libc++ tests on the target system: the
programs that failed, without the tests that libc++ itself expects to fail
on this target (XFAIL). lit cannot see a result of the target system, so it
reports these tests as "unexpectedly passed"; its output gives the list.

Usage: report.py <output of lit> <programs directory> [<expected failures>
                 [<output of lit with --param replay>]]

The file of expected failures has the tests (path below std/, one in each
line, "#" starts a comment) that fail for a known cause that is not a
defect of the toolchain: programs of the run, and tests that lit reports
as failed on the build host. The tests that compare the output of a program
(.sh.cpp) get their result from the second run of lit with the output of
the target system, if it is given. The result is 0 if no other program
failed that libc++ does not expect to fail.
"""
import os
import re
import sys


def main():
    lit_output, programs = sys.argv[1:3]
    known = set()
    if len(sys.argv) > 3:
        with open(sys.argv[3]) as file:
            known = {line.split('#')[0].strip() for line in file} - {''}
    with open(lit_output, errors='replace') as file:
        lit_text = file.read()
    expected = {match.group(1) for match in re.finditer(r'^XPASS: .*? :: (\S+)', lit_text, re.M)}
    lit_failed = {match.group(1) for match in re.finditer(r'^FAIL: .*? :: (\S+)', lit_text, re.M)}
    if len(sys.argv) > 4:
        with open(sys.argv[4], errors='replace') as file:
            replayed = {match.group(1) for match in re.finditer(r'^FAIL: .*? :: (\S+)', file.read(), re.M)}
        lit_failed = {test for test in lit_failed if not test.endswith('.sh.cpp')} | replayed
    lit_failed = sorted(lit_failed)
    with open(os.path.join(programs, 'names.txt')) as file:
        names = dict(line.rstrip('\n').split('\t') for line in file if '\t' in line)
    with open(os.path.join(programs, 'progress.txt'), newline=None) as file:
        results = dict(line.rstrip('\n').split('\t') for line in file if '\t' in line)
    finished = results.pop('finished', None)
    failed, expected_failed, passed_anyway, known_failed = [], [], [], []
    for name, result in sorted(results.items(), key=lambda item: names.get(item[0], '')):
        test = names.get(name, name).replace(os.sep + 'Output' + os.sep, os.sep)
        if result == '0':
            if test in expected:
                passed_anyway.append(test)
        elif test in expected:
            expected_failed.append('%s\t%s' % (result, test))
        elif test in known:
            known_failed.append('%s\t%s' % (result, test))
        else:
            failed.append('%s\t%s\t%s' % (result, name, test))
    print('%d programs, %d passed, %d failed, %d failed for a known cause, %d failed as libc++ expects, '
          '%d passed that libc++ expects to fail%s'
          % (len(results), len(results) - len(failed) - len(known_failed) - len(expected_failed), len(failed),
             len(known_failed), len(expected_failed), len(passed_anyway), '' if finished else ' (the run did not finish)'))
    for line in failed:
        print('FAIL\t' + line)
    for line in known_failed:
        print('KNOWN\t' + line)
    for line in expected_failed:
        print('XFAIL\t' + line)
    for test in passed_anyway:
        print('XPASS\t' + test)
    print('lit: %d tests failed on the build host, %d of them for a known cause'
          % (len(lit_failed), len([test for test in lit_failed if test in known])))
    for test in lit_failed:
        print('%s\t%s' % ('LIT-KNOWN' if test in known else 'LIT-FAIL', test))
    return 1 if failed or not finished else 0


if __name__ == '__main__':
    sys.exit(main())
