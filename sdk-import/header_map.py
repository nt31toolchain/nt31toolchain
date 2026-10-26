#!/usr/bin/env python3
"""Writes <prefix>/msdk/headers.yaml: the names of the headers of the SDK,
for a header search that ignores the letter case.

Usage: header_map.py <prefix>

Sources for the compilers of Microsoft name a header in any letter case
(<Windows.h>, <WINDOWSX.H>, <ShlObj.h>): file names on Windows have no
case. On a build host with case-sensitive names, clang reads this file
(-ivfsoverlay in the configuration files) and then finds a header of the
directories below by a name in any case.

The paths in the file are relative to its directory: the installation can
be moved. A header that is added to a directory later is found by its exact
name; run "nt31-sdk-import --header-map" to add it to the list.
"""
import json
import os
import sys

# Relative to <prefix>.
HEADER_DIRECTORIES = (
    "include/nt31/runtime",
    "include/nt31/winapi",
    "msdk/include/overlay",
    "msdk/include/sdk",
)


def entries(prefix, directory):
    """The files and directories of one directory in the form of the file."""
    result = []
    names = sorted(os.listdir(os.path.join(prefix, directory)))
    # Of two names that differ only in case, the one in small letters.
    small = {name for name in names if name == name.lower()}
    seen = set()
    for name in names:
        if name.lower() in seen or (name != name.lower() and name.lower() in small):
            continue
        seen.add(name.lower())
        path = directory + "/" + name
        if os.path.isdir(os.path.join(prefix, path)):
            result.append({"name": name, "type": "directory", "contents": entries(prefix, path)})
        else:
            result.append({"name": name, "type": "file", "external-contents": "../" + path})
    return result


def write(prefix):
    roots = [{"name": "../" + directory, "type": "directory", "contents": entries(prefix, directory)}
             for directory in HEADER_DIRECTORIES if os.path.isdir(os.path.join(prefix, directory))]
    content = {"version": 0, "case-sensitive": "false", "overlay-relative": True,
               "root-relative": "overlay-dir", "roots": roots}
    os.makedirs(os.path.join(prefix, "msdk"), exist_ok=True)
    with open(os.path.join(prefix, "msdk", "headers.yaml"), "w") as file:
        json.dump(content, file, indent=1)
        file.write("\n")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    write(sys.argv[1])
