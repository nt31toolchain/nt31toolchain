#!/usr/bin/env python3
"""Makes THIRD-PARTY-NOTICES.txt of the run-time library: the copyright
notices of the OpenLibm files that runtime/CMakeLists.txt compiles. A
program that links one of these math functions must carry these notices
with each copy of the program.
Usage: notices.py <runtime/CMakeLists.txt> <OpenLibm directory> <output>
       notices.py --check <runtime/CMakeLists.txt> <OpenLibm directory> <file>
With --check the result is compared with the file (a test on the build
host): the file of the repository must match the list of the build."""
import re
import sys

HEAD = """Third-party notices of the run-time library of the NT 3.1 SDK toolchain

A program that the toolchain links can contain math functions of OpenLibm
(https://github.com/JuliaMath/openlibm), which the run-time library adds
to the C runtime of 1993 (the C99 functions that the runtime does not
have, and atan2, hypot and pow; see docs/using-details.md). The licences
of these files require that a copy of the program carries the notices
below. Give this file with each copy of such a program.

The other parts of the run-time library (the files of this toolchain, MIT;
Ryu, Apache 2.0 or Boost 1.0; libc++ and compiler-rt, Apache 2.0 with LLVM
exceptions) have no such condition for a program in binary form.
"""


def used_files(cmake_lists):
    text = open(cmake_lists).read()
    files = []
    for variable, directory in (("openlibm_double", "src"), ("openlibm_float", "src"), ("openlibm_bsd", "bsdsrc")):
        match = re.search(r"set\(%s\s+([^)]*)\)" % variable, text)
        files += ["%s/%s.c" % (directory, name) for name in match.group(1).split()]
    return files


def notice(path):
    """The comment block of the file with the copyright, without the comment
    marks; for a file that includes another file, the notice of that one;
    None for a file of the OpenLibm project itself (MIT notice of the
    library)."""
    text = open(path, errors="replace").read()
    for block in re.findall(r"/\*(.*?)\*/", text, re.S):
        if re.search(r"(?i)copyright", block):
            lines = [re.sub(r"^\s*\*? ?", "", line).rstrip() for line in block.split("\n")]
            while lines and not lines[0]:
                lines.pop(0)
            while lines and not lines[-1]:
                lines.pop()
            return "\n".join(lines)
    included = re.search(r'#include\s+"(s_\w+\.c)"', text)
    if included:
        return notice(path.rsplit("/", 1)[0] + "/" + included.group(1))
    return None


def make(cmake_lists, openlibm):
    groups = {}
    for name in used_files(cmake_lists):
        groups.setdefault(notice("%s/%s" % (openlibm, name)), []).append(name.split("/")[1])
    out = [HEAD]
    license_text = open("%s/LICENSE.md" % openlibm).read()
    julia = re.search(r"## Parts copyrighted by the Julia project.*?\n\n(.*?)\n\n##", license_text, re.S).group(1)
    own = sorted(groups.pop(None, []))
    out.append("-" * 72 + "\nOpenLibm as a library (the headers that the files include"
               + (", and " + ", ".join(own) if own else "") + "):\n\n"
               + "\n".join(line.lstrip("> ").rstrip() if line.startswith(">") else line for line in julia.split("\n"))
               .replace("      ", "") + "\n")
    for text, names in sorted(groups.items(), key=lambda item: sorted(item[1])[0]):
        out.append("-" * 72 + "\n" + "Files: " + ", ".join(sorted(names)) + "\n\n" + text + "\n")
    return "\n".join(out)


def main():
    if sys.argv[1] == "--check":
        expected = make(sys.argv[2], sys.argv[3])
        if open(sys.argv[4]).read() != expected:
            print("%s does not match the OpenLibm files of the build: make it again with runtime/notices.py"
                  % sys.argv[4])
            sys.exit(1)
        print("The notices match the OpenLibm files of the build.")
        return
    with open(sys.argv[3], "w", newline="\n") as output:
        output.write(make(sys.argv[1], sys.argv[2]))


if __name__ == "__main__":
    main()
