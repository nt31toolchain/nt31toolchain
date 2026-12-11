"""Compiles the standard library of CPython for python<XY>.zip, where the
interpreter looks for it beside python.exe: compiled modules only (the
compiler of the build host is much faster than the target), without the
tests. ensurepip and venv are not in the archive: they use their data
files by path, which a zip does not allow.

Usage: compile_stdlib.py <Lib directory of CPython> <output directory> <list>
The list names the files of the output directory for cmake -E tar. Run it
with the _bootstrap_python of the same source (port.cmake).
"""
import os
import py_compile
import shutil
import sys

source, target, listing = sys.argv[1:4]
skip = {"test", "tests", "__pycache__",
        "site-packages", "ensurepip", "venv", "idlelib"}
shutil.rmtree(target, ignore_errors=True)
entries = []
for directory, names, files in os.walk(source):
    names[:] = sorted(name for name in names if name not in skip)
    for name in sorted(files):
        path = os.path.join(directory, name)
        relative = os.path.relpath(path, source)
        if name.endswith(".py"):
            compiled = os.path.join(target, relative + "c")
            try:
                py_compile.compile(path, compiled, dfile=relative, doraise=True)
            except py_compile.PyCompileError:
                continue  # templates and examples of other versions
            entries.append(relative + "c")
        elif not name.endswith((".pyc", ".exe")):
            os.makedirs(os.path.join(target, os.path.dirname(relative)), exist_ok=True)
            shutil.copyfile(path, os.path.join(target, relative))
            entries.append(relative)
with open(listing, "w") as output:
    output.write("".join(entry.replace(os.sep, "/") + "\n" for entry in entries))
