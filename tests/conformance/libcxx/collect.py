#!/usr/bin/env python3
"""The "executor" of the libc++ tests: does not run a test program, but
copies it into the stage directory and adds it to the list for
runtests.exe. A program that the configuration of the test suite starts to
examine the target system (not a test) gets the result "failed": the answer
then is "the target system does not have it".

With --replay, the program is not collected: the output and the exit code
that it had on the target system (the directory of runtests.exe after the
run) are the result, so that lit can examine them (tests that compare the
output of a program).

Usage: collect.py --stage <directory> [--replay <directory>] --execdir <directory>
                  [--env NAME=VALUE...] -- <program> [<arguments>]
"""
import argparse
import fcntl
import os
import re
import shutil
import stat
import sys


def redirected_to_file(stream):
    """True if lit gives the stream to a file that a later command reads."""
    return stat.S_ISREG(os.fstat(stream.fileno()).st_mode)


def replay(directory, relative):
    """Writes the output of the program of the test on the target system and
    gives its exit code."""
    with open(os.path.join(directory, 'names.txt')) as file:
        names = dict(line.rstrip('\n').split('\t')[::-1] for line in file if '\t' in line)
    name = names.get(relative)
    if name is None:
        return 1
    with open(os.path.join(directory, 'progress.txt'), newline=None) as file:
        results = dict(line.rstrip('\n').split('\t') for line in file if '\t' in line)
    output_name = os.path.join(directory, name + '.out')
    if os.path.isfile(output_name):
        with open(output_name, 'rb') as file:
            output = file.read()
        sys.stdout.buffer.write(re.sub(rb'exit [^\r\n]*\r?\n?$', b'', output))
    if os.path.isfile(os.path.join(directory, name + '.err')):
        with open(os.path.join(directory, name + '.err'), 'rb') as file:
            sys.stderr.buffer.write(file.read())
    result = results.get(name, '')
    return int(result) & 0xFF if re.fullmatch(r'-?\d+', result) else 1


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--stage', required=True)
    parser.add_argument('--replay')
    parser.add_argument('--execdir', required=True)
    parser.add_argument('--env', nargs='*', default=[])
    parser.add_argument('--prepend_env', nargs='*', default=[])
    parser.add_argument('--codesign_identity', default='')
    parser.add_argument('command', nargs=argparse.REMAINDER)
    arguments = parser.parse_args()
    command = arguments.command[1:] if arguments.command[:1] == ['--'] else arguments.command
    build = os.path.join(arguments.stage, 'build')
    program = os.path.abspath(command[0])
    relative = os.path.relpath(program, build)
    # The programs of the configuration are in directories that lit makes
    # with a name of its own, not below the directory of a test.
    if relative.startswith('..') or not relative.startswith(('std', 'libcxx')):
        return 1
    if not os.path.isfile(program):
        return 1
    if arguments.replay:
        return replay(arguments.replay, relative.replace('.dir' + os.sep + 't.tmp.exe', ''))
    target = os.path.join(arguments.stage, 'programs')
    os.makedirs(target, exist_ok=True)
    # The files that the test reads (FILE_DEPENDENCIES) are beside the
    # program. Tests of different directories have files with the same
    # name, so a test with files runs in a directory of its own.
    data = [entry for entry in os.listdir(arguments.execdir)
            if os.path.isfile(os.path.join(arguments.execdir, entry))
            and not entry.endswith(('.exe', '.o', '.obj', '.tmp', '.lib', '.pdb'))]
    # A short name for the program (the path of a test is too long for the
    # target); names.txt has the test of each name.
    with open(os.path.join(target, 'names.txt'), 'a+') as names:
        fcntl.flock(names, fcntl.LOCK_EX)
        names.seek(0)
        name = 't%05d' % (len(names.readlines()) + 1)
        names.write('%s\t%s\n' % (name, relative.replace('.dir' + os.sep + 't.tmp.exe', '')))
        shutil.copyfile(program, os.path.join(target, name + '.exe'))
        directory = name + '.d' if data else ''
        # A test that reads its standard input gets it from a file.
        standard_input = ''
        mode = os.fstat(sys.stdin.fileno()).st_mode
        if stat.S_ISREG(mode) or stat.S_ISFIFO(mode):
            content = sys.stdin.buffer.read()
            if content or stat.S_ISREG(mode):
                standard_input = name + '.in'
                with open(os.path.join(target, standard_input), 'wb') as file:
                    file.write(content)
        # stderr of its own if a later command of the test examines it.
        options = 's' if redirected_to_file(sys.stderr) else ''
        for entry in data:
            os.makedirs(os.path.join(target, directory), exist_ok=True)
            shutil.copyfile(os.path.join(arguments.execdir, entry), os.path.join(target, directory, entry))
        with open(os.path.join(target, 'list.txt'), 'a', newline='\r\n') as file:
            file.write('\t'.join((name, name + '.exe', ' '.join(command[1:]), standard_input, directory, options)) + '\n')
    return 0


if __name__ == '__main__':
    sys.exit(main())
