#!/usr/bin/env python3
"""The host part of the conformance tests (see README.md).

  conformance.py stage  <build directory> <stage directory>
  conformance.py verify <build directory> <stage directory> [--report <file>]
                        [--expected <file>]

"stage" copies the programs of the build with what they read into one
directory, with the list for runtests.exe. Run "runtests.exe list.txt" in a
copy of that directory on the target system, and copy the files *.out
back. "verify" compares each output with the reference output of the
test-suite and prints the totals; the result is 0 if no program fails that
the list of expected failures (one name in each line, "#" starts a comment)
does not have.
"""
import argparse
import hashlib
import os
import shlex
import shutil
import subprocess
import sys


def find_tests(build):
    """The test files of a build, each with the name of its program in the
    stage directory. Two names that differ only in the case of letters get
    different names: the file system of the target does not see the
    difference."""
    used = set()
    for directory, _, files in sorted(os.walk(build)):
        for name in sorted(files):
            if name.endswith(".exe.test"):
                stage_name = name[:-len(".exe.test")]
                while stage_name.lower() in used:
                    stage_name += "_"
                used.add(stage_name.lower())
                yield os.path.join(directory, name), stage_name


def parse(test_file):
    """The RUN and VERIFY lines of a test file; None if it has other ones."""
    run, verify = [], []
    with open(test_file) as file:
        for line in file:
            kind, _, text = line.strip().partition(": ")
            if kind == "RUN":
                run.append(text)
            elif kind == "VERIFY":
                verify.append(text)
            elif line.strip():
                return None
    return (run[0], verify) if len(run) == 1 else None


def stage(build, target):
    os.makedirs(target, exist_ok=True)
    lines, skipped = [], []
    for test_file, name in find_tests(build):
        directory = os.path.dirname(test_file)
        program = test_file[:-len(".test")]
        parsed = parse(test_file)
        if parsed is None:
            skipped.append((name, "test with more than one command"))
            continue
        if not os.path.exists(program):
            continue
        words = shlex.split(parsed[0].split(" ; ", 1)[-1].replace("%S", directory))
        standard_input = ""
        if "<" in words:
            position = words.index("<")
            standard_input = name + ".in"
            shutil.copyfile(os.path.realpath(words[position + 1]), os.path.join(target, standard_input))
            del words[position:position + 2]
        arguments = []
        for word in words[1:]:
            if word.startswith(directory + os.sep) and os.path.exists(word):
                copy = name + "." + os.path.basename(word)
                shutil.copyfile(os.path.realpath(word), os.path.join(target, copy))
                word = copy
            arguments.append(word)
        shutil.copyfile(program, os.path.join(target, name + ".exe"))
        lines.append("\t".join((name, name + ".exe", " ".join(arguments), standard_input)))
    runner = os.path.join(build, "runtests.exe")
    if os.path.exists(runner):
        shutil.copyfile(runner, os.path.join(target, "runtests.exe"))
    with open(os.path.join(target, "list.txt"), "w", newline="\r\n") as file:
        file.write("\n".join(lines) + "\n")
    print("%d programs in %s" % (len(lines), target))
    for name, reason in skipped:
        print("not used: %s (%s)" % (name, reason))


def host_fpcmp(suite, target):
    program = os.path.join(target, "fpcmp-host")
    if not os.path.exists(program):
        subprocess.run([os.environ.get("CC", "cc"), "-O1", "-o", program, os.path.join(suite, "tools", "fpcmp.c"),
                        "-lm"], check=True)
    return program


def check(name, directory, verify, target, fpcmp):
    """None if the output is as the test-suite expects it, or the reason."""
    output = os.path.join(target, name + ".out")
    if not os.path.exists(output):
        return "no output"
    with open(output, "rb") as file:
        data = file.read()
    last = data.rstrip().rsplit(b"\n", 1)[-1].strip()
    if last == b"exit timeout":
        return "timeout"
    checked = os.path.join(target, name + ".checked")
    for command in verify:
        words = shlex.split(command.replace("%S", directory).replace("%o", checked))
        if words[0].endswith("HashProgramOutput.sh"):
            data = hashlib.md5(data.replace(b"\r\n", b"\n")).hexdigest().encode() + b"\n"
            continue
        if not words[0].endswith("fpcmp-target"):
            return "check not known: " + words[0]
        with open(checked, "wb") as file:
            file.write(data.replace(b"\r\n", b"\n"))
        result = subprocess.run([fpcmp] + words[1:], capture_output=True, text=True, errors="replace")
        os.remove(checked)
        if result.returncode != 0:
            return (last.decode(errors="replace") + "; " if last != b"exit 0" else "") + \
                (result.stdout + result.stderr).strip().split("\n")[0][:150]
    if not verify and last != b"exit 0":
        return last.decode(errors="replace")
    return None


def verify(build, target, report, expected_file):
    suite = None
    with open(os.path.join(build, "CMakeCache.txt")) as file:
        for line in file:
            if line.startswith("NT31_TEST_SUITE:"):
                suite = line.split("=", 1)[1].strip()
    fpcmp = host_fpcmp(suite, target)
    expected = set()
    if expected_file:
        with open(expected_file) as file:
            expected = {line.split("#")[0].strip() for line in file} - {""}
    passed, failed, not_built = [], [], []
    for test_file, name in find_tests(build):
        parsed = parse(test_file)
        if parsed is None:
            continue
        if not os.path.exists(test_file[:-len(".test")]):
            not_built.append(name)
            continue
        reason = check(name, os.path.dirname(test_file), parsed[1], target, fpcmp)
        if reason is None:
            passed.append(name)
        else:
            failed.append((name, reason))
    new = [entry for entry in failed if entry[0] not in expected]
    out = ["passed %d, failed %d (%d not expected), not built %d" % (len(passed), len(failed), len(new),
                                                                     len(not_built)), ""]
    out += ["FAIL %s: %s" % entry for entry in failed]
    out += ["", "Not built: " + " ".join(not_built)]
    out += ["", "Passes but is in the list of expected failures: " +
            " ".join(sorted(expected & set(passed)))]
    text = "\n".join(out) + "\n"
    if report:
        with open(report, "w") as file:
            file.write(text)
    print(out[0])
    for entry in new[:40]:
        print("FAIL %s: %s" % entry)
    return 1 if new else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("action", choices=("stage", "verify"))
    parser.add_argument("build")
    parser.add_argument("stage")
    parser.add_argument("--report")
    parser.add_argument("--expected")
    arguments = parser.parse_args()
    if arguments.action == "stage":
        stage(arguments.build, arguments.stage)
        return 0
    return verify(arguments.build, arguments.stage, arguments.report, arguments.expected)


if __name__ == "__main__":
    sys.exit(main())
