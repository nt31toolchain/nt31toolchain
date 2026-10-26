"""Packs the standard library of CPython as python<XY>.zip, where the
interpreter looks for it beside python.exe: compiled modules only (the
compiler of the build host is much faster than the target), without the
tests. ensurepip and venv are not in the archive: they use their data
files by path, which a zip does not allow.

Usage: pack_stdlib.py <Lib directory of CPython> <output zip>
Run it with a Python of the same minor version as the source.
"""
import os
import py_compile
import sys
import tempfile
import zipfile

source, target = sys.argv[1:3]
skip = {"test", "tests", "__pycache__",
        "site-packages", "ensurepip", "venv", "idlelib"}
with tempfile.TemporaryDirectory() as work, \
        zipfile.ZipFile(target, "w", zipfile.ZIP_DEFLATED) as archive:
    for directory, names, files in os.walk(source):
        names[:] = sorted(name for name in names if name not in skip)
        for name in sorted(files):
            path = os.path.join(directory, name)
            relative = os.path.relpath(path, source)
            if name.endswith(".py"):
                compiled = os.path.join(work, "module.pyc")
                try:
                    py_compile.compile(path, compiled, dfile=relative, doraise=True)
                except py_compile.PyCompileError:
                    continue  # templates and examples of other versions
                archive.write(compiled, relative + "c")
            elif not name.endswith((".pyc", ".exe")):
                archive.write(path, relative)
