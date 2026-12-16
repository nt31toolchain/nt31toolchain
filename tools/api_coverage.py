#!/usr/bin/env python3
"""Writes docs/api-coverage.md: which functions of the Windows API a program
can use with this SDK, compared with the API of later Windows versions.

Usage: api_coverage.py --sdk <prefix> --metadata <win32json>/api
                       --winapi <repository>/winapi/api --output <file>

<prefix> is a complete SDK (with the imported Microsoft SDK). The metadata is
the directory "api" of https://github.com/marlersoft/win32json, the JSON form
of Microsoft's win32metadata: for each function its DLL and the first Windows
version that has it.

A function counts as available if a program can call it by its name and
link:
  sdk     an import library of the Windows NT 3.1 SDK has it
  added   the run-time library or the Windows API layer has it, and it does
          its work on Windows NT 3.x (own code, or a result that is correct
          on a system without the function)
  stub    the Windows API layer has it; on Windows NT 3.x it reports that
          the function is not available
"""
import argparse
import collections
import glob
import json
import os
import re
import subprocess

# Name, directory of the imported SDK libraries, triple of the toolchain.
ARCHITECTURES = (
    ("Intel 386", "i386", "i686-pc-windows-msvc"),
    ("MIPS", "mips", "mipsel-windows-msvc"),
    ("PowerPC", "ppc", "powerpcle-windows-msvc"),
    ("Alpha", "alpha", "alpha-windows-msvc"),
)
VERSIONS = ("2000", "XP", "Vista", "7", "8", "10", "11")
# The metadata names the first version of a function; "None" is "no statement",
# which is usual for the functions of the first systems.
FIRST_VERSION = (
    (r"^$", "2000"),
    (r"^windows5\.0|^windowsServer2000", "2000"),
    (r"^windows5\.1|^windowsServer2003", "XP"),
    (r"^windows6\.0|^windowsServer2008", "Vista"),
    (r"^windows6\.1", "7"),
    (r"^windows8\.|^windowsServer2012", "8"),
    (r"^windows10\.|^windowsServer2016", "10"),
)
NOT_AVAILABLE = re.compile(r"ERROR_CALL_NOT_IMPLEMENTED|E_NOTIMPL|ERROR_NOT_SUPPORTED|REGDB_E_CLASSNOTREG")


def first_version(platform):
    for pattern, version in FIRST_VERSION:
        if re.search(pattern, platform or ""):
            return version
    raise SystemExit("unknown platform in the metadata: %r" % platform)


def read_metadata(directory):
    """name -> (dll, first version), for the functions that 32-bit x86 has."""
    functions = {}
    for path in sorted(glob.glob(os.path.join(directory, "*.json"))):
        with open(path, encoding="utf-8-sig") as file:
            for function in json.load(file)["Functions"]:
                architectures = function.get("Architectures") or []
                if architectures and "X86" not in architectures:
                    continue
                dll = (function.get("DllImport") or "").lower()
                dll = re.sub(r"\.(dll|drv|cpl|ocx)$", "", dll)
                if not dll or dll.startswith("api-ms-") or dll.startswith("ext-ms-"):
                    continue
                functions.setdefault(function["Name"], (dll, first_version(function.get("Platform"))))
    return functions


def library_symbols(nm, libraries, imports_only=False):
    """The names that the libraries define, without the decoration of x86;
    imports_only: the names that the libraries import from a DLL."""
    names = set()
    for library in libraries:
        output = subprocess.run([nm, "--defined-only", "--extern-only", "--format=posix", library],
                                capture_output=True, text=True).stdout
        for line in output.splitlines():
            name = line.split(" ", 1)[0]
            if imports_only and not name.startswith("__imp_"):
                continue
            name = re.sub(r"^__imp_", "", name)
            names.add(name)
            names.add(re.sub(r"@\d+$", "", name[1:] if name.startswith("_") else name))
    return names


def header_macros(directories):
    names = set()
    for directory in directories:
        for path in glob.glob(os.path.join(directory, "**", "*.h"), recursive=True):
            with open(path, errors="replace") as file:
                names.update(re.findall(r"^[ \t]*#[ \t]*define[ \t]+(\w+)", file.read(), re.M))
    return names


def table_stubs(directory):
    """The functions of the tables whose fallback is "not available"."""
    stubs = set()
    for path in glob.glob(os.path.join(directory, "*.txt")):
        with open(path) as file:
            for line in file:
                fields = [field.strip() for field in line.split("|")]
                if len(fields) == 5 and not line.startswith("#") and NOT_AVAILABLE.search(fields[4]):
                    stubs.add(fields[2])
    return stubs


def percent(part, whole):
    return "%.1f %%" % (100.0 * part / whole) if whole else "-"


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--sdk", required=True)
    parser.add_argument("--metadata", required=True)
    parser.add_argument("--winapi", required=True)
    parser.add_argument("--output", required=True)
    arguments = parser.parse_args()
    sdk = arguments.sdk
    nm = os.path.join(sdk, "bin", "llvm-nm")

    functions = read_metadata(arguments.metadata)
    macros = header_macros([os.path.join(sdk, "include", "nt31"), os.path.join(sdk, "msdk", "include", "overlay")])
    stubs = table_stubs(arguments.winapi)
    # For each architecture: the functions of its SDK import libraries, and
    # those of the libraries of the toolchain for its triple.
    native = {}
    own = {}
    for title, directory, triple in ARCHITECTURES:
        native[title] = library_symbols(nm, glob.glob(os.path.join(sdk, "msdk", "lib", directory, "*.lib")),
                                        imports_only=True)
        names = library_symbols(nm, glob.glob(os.path.join(sdk, "lib", "nt31", triple, "nt31_*.lib")))
        own[title] = names | {name[5:] for name in names if name.startswith("nt31_")} | macros

    def state(name, titles):
        if any(name in native[title] for title in titles):
            return "sdk"
        if name in stubs:
            return "stub"
        if any(name in own[title] for title in titles):
            return "added"
        return None

    all_titles = [title for title, _, _ in ARCHITECTURES]
    by_dll = collections.defaultdict(list)
    # The state of each function for each architecture.
    states = {}
    for name, (dll, version) in functions.items():
        by_dll[dll].append((name, VERSIONS.index(version), state(name, all_titles)))
        states[name] = {title: state(name, [title]) for title in all_titles}

    def count(entries, version_index, states):
        entries = [entry for entry in entries if entry[1] <= version_index]
        return sum(1 for entry in entries if entry[2] in states), len(entries)

    covered = sorted(dll for dll, entries in by_dll.items() if any(entry[2] for entry in entries))
    missing = sorted((dll for dll in by_dll if dll not in covered), key=lambda dll: (-len(by_dll[dll]), dll))
    covered_entries = [entry for dll in covered for entry in by_dll[dll]]
    all_entries = [entry for entries in by_dll.values() for entry in entries]

    with open(os.path.join(arguments.metadata, "..", "version.txt")) as file:
        metadata_version = file.read().strip()
    out = []
    out.append("# Windows API coverage\n")
    out.append("Generated by `tools/api_coverage.py` (CMake target `api-coverage`); do not edit.\n")
    out.append("This file compares the functions that a program can call with this SDK with the\n"
               "functions of later Windows versions. The source of the function lists is\n"
               "Microsoft's win32metadata %s in the JSON form of the project win32json.\n" % metadata_version)
    out.append("How to read the numbers:\n")
    out.append("- A function counts for a Windows version if the metadata gives that version or\n"
               "  an earlier one as its first version. Windows 2000 is the earliest version that\n"
               "  the metadata names, and the metadata names no function that is new in\n"
               "  Windows 11: that column is equal to Windows 10. The column 8 includes 8.1.\n"
               "- **SDK**: an import library of the Windows NT 3.1 SDK has the function.\n"
               "- **Added**: the run-time library or the Windows API layer of this toolchain has\n"
               "  it, and it does its work on Windows NT 3.x.\n"
               "- **Stub**: the Windows API layer has it so that a program builds and starts; on\n"
               "  Windows NT 3.x it reports that the function is not available.\n"
               "- The percentage is (SDK + Added) of all functions of that version; the value in\n"
               "  parentheses includes the stubs.\n"
               "- Only functions are counted. COM interfaces, structures, constants and\n"
               "  messages are not: the layer declares those that the ports need.\n"
               "- A function of the SDK is not always in the system: Windows NT 3.1 does not\n"
               "  have each function that its SDK declares, and Windows NT 3.51 has more than\n"
               "  the SDK of Windows NT 3.1. The numbers are about what links.\n"
               "- The metadata gives the first version that Microsoft supports today. For some\n"
               "  old functions that is a later version than the first one with the function;\n"
               "  thus a percentage can be higher for a later version.\n"
               "- The summary has a row for each target processor: each has its own SDK import\n"
               "  libraries and its own libraries of the toolchain. The other sections count a\n"
               "  function if one of the processors has it; the last section lists the\n"
               "  differences.\n")

    out.append("## Summary\n")
    for scope, entries in (("Libraries of which the SDK has a part", covered_entries),
                           ("All libraries of the metadata", all_entries)):
        out.append("%s:\n" % scope)
        out.append("| Processor | " + " | ".join(VERSIONS) + " |")
        out.append("|---|" + "---:|" * len(VERSIONS))
        for title in all_titles:
            per_architecture = [(name, version, states[name][title]) for name, version, _ in entries]
            cells = []
            for index in range(len(VERSIONS)):
                works, total = count(per_architecture, index, ("sdk", "added"))
                links, _ = count(per_architecture, index, ("sdk", "added", "stub"))
                cells.append("%s (%s) of %d" % (percent(works, total), percent(links, total), total))
            out.append("| %s | %s |" % (title, " | ".join(cells)))
        out.append("")

    out.append("## Libraries of which the SDK has a part\n")
    out.append("Functions: SDK / added / stub / all functions of Windows 10.\n")
    out.append("| Library | Functions | " + " | ".join(VERSIONS) + " |")
    out.append("|---|---|" + "---:|" * len(VERSIONS))
    for dll in covered:
        entries = by_dll[dll]
        numbers = [sum(1 for entry in entries if entry[2] == wanted) for wanted in ("sdk", "added", "stub")]
        cells = []
        for index in range(len(VERSIONS)):
            works, total = count(entries, index, ("sdk", "added"))
            links, _ = count(entries, index, ("sdk", "added", "stub"))
            cells.append("%s (%s)" % (percent(works, total), percent(links, total)))
        out.append("| %s | %d / %d / %d / %d | %s |" % (dll, *numbers, len(entries), " | ".join(cells)))
    out.append("")

    out.append("## Functions that the toolchain adds\n")
    out.append("Functions of later systems that the Windows NT 3.1 SDK does not have. *Italic*:\n"
               "a stub.\n")
    for dll in covered:
        added = sorted((entry for entry in by_dll[dll] if entry[2] in ("added", "stub")), key=lambda entry: entry[0])
        if added:
            names = ", ".join(("*%s*" if entry[2] == "stub" else "%s") % entry[0] for entry in added)
            out.append("**%s** (%d): %s\n" % (dll, len(added), names))

    out.append("## Functions that are not available\n")
    out.append("For the libraries above: the functions of Windows 2000 and Windows XP that a\n"
               "program cannot use. Later versions: the numbers only.\n")
    for dll in covered:
        lacking = sorted((entry for entry in by_dll[dll] if entry[2] is None), key=lambda entry: entry[0])
        if not lacking:
            continue
        old = [entry[0] for entry in lacking if entry[1] <= VERSIONS.index("XP")]
        later = len(lacking) - len(old)
        out.append("**%s** (%d of Windows 2000 and XP, %d later)%s\n"
                   % (dll, len(old), later, ": " + ", ".join(old) if old else ""))

    out.append("## Differences between the processors\n")
    out.append("Functions that some processors have (SDK, added or stub) and the processors\n"
               "below do not.\n")
    available = ("sdk", "added", "stub")
    for title in all_titles:
        lacking = sorted(name for name, per in states.items()
                         if per[title] not in available and any(per[other] in available for other in all_titles))
        if lacking:
            out.append("**%s** (%d): %s\n" % (title, len(lacking), ", ".join(lacking)))
        else:
            out.append("**%s**: none\n" % title)

    out.append("## Libraries that are not available\n")
    out.append("The SDK has no function of these libraries (%d libraries, %d functions of\n"
               "Windows 10). Number of functions in parentheses.\n"
               % (len(missing), sum(len(by_dll[dll]) for dll in missing)))
    out.append(", ".join("%s (%d)" % (dll, len(by_dll[dll])) for dll in missing) + "\n")

    with open(arguments.output, "w") as file:
        file.write("\n".join(out))


if __name__ == "__main__":
    main()
