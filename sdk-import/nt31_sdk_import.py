#!/usr/bin/env python3
"""Imports Microsoft SDKs into an installation of the NT 3.1 SDK toolchain.

Usage: nt31-sdk-import [options] <source> [<source> ...]
       nt31-sdk-import [options] --download [<image>,...] [<source> ...]

A source is an SDK or compiler directory (MSTOOLS, MSDEV), the root of a
CD-ROM with one, or an .iso image of a known version; it is only read. The
import writes <prefix>/msdk: the SDK headers, corrected copies of some
headers (overlay.py), the libraries in a form that lld links
(convert_lib.py), the header names (header_map.py) and the report IMPORTED.
See docs/using.md and docs/internals.md, "SDK import".

Sources:
  The first one of this list that has a part gives it.
  Windows NT 3.1 SDK         necessary: headers and import libraries for all
                             targets, the C runtime for i686 and mipsel
  Windows NT 3.1 SDK for Alpha AXP
                             the libraries for alpha
  Win32 SDK for Windows NT 3.51
                             the C runtime and libraries for powerpcle
  Visual C++ (MSDEV)         the libraries for its processor
Without the optional sources, powerpcle and alpha get import libraries made
from those of mipsel and no static C runtime.
--download takes the files that the import reads from the images nt31sdk,
nt31alpha and nt351sdk on archive.org (default: all three). The CD-ROMs are
the property of Microsoft: a licence for their use is the matter of the user.

Options:
  --prefix <dir>   the installation (default: the one with this program)
  --no-verify      do not compare the files with the lists of known files
  --check          only examine the sources and show the report
  --sources <dir>  the directory for the files from images
                   (default: <prefix>/msdk-sources)
  --header-map     only write msdk/headers.yaml again
  --quiet          no progress messages (the report is shown)
  --interactive    (Windows) ask for more sources, import them together with
                   those of msdk/SOURCES, and wait for Enter at the end
  --program-items  (Windows) only give the group of the toolchain the command
                   prompt items of the imported targets
After an import on Windows, the group of the toolchain gets a command prompt
item for each target that the imported SDKs support (program_items.py).
"""
import argparse
import hashlib
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import convert_lib  # noqa: E402
import header_map  # noqa: E402
import overlay  # noqa: E402
import sdk_download  # noqa: E402

# SDK library directory -> target triple, and the macro that the compiler
# predefines for it.
TARGETS = (("i386", "i686-pc-windows-msvc", "_M_IX86"),
           ("mips", "mipsel-windows-msvc", "_MIPS_"),
           ("ppc", "powerpcle-windows-msvc", "_M_PPC"),
           ("alpha", "alpha-windows-msvc", "_M_ALPHA"))
# The targets whose import libraries are made from the function lists for
# MIPS. The lists of the Windows NT 3.1 SDK match the DLLs of Windows NT 3.1
# for Alpha, except for the changes in DERIVED_CHANGES.
DERIVED = ("ppc", "alpha")
# For each derived target and import library: the names that its DLL does
# not have, and a pattern of the names that only it has (the run-time
# routines of the Alpha compilers in crtdll.dll, and the unwind functions of
# kernel32.dll that they call).
DERIVED_CHANGES = {
    "alpha": {
        "crtdll": ({"_dtoul"}, ["_OtsCSpecificHandler", "_OtsDivide32", "_OtsDivide32Overflow",
                               "_OtsDivide32Unsigned", "_OtsDivide64", "_OtsDivide64Overflow",
                               "_OtsDivide64Unsigned", "_OtsFill", "_OtsLocalFinallyUnwind",
                               "_OtsModulus32", "_OtsModulus64", "_OtsMove", "_OtsMoveMinimum",
                               "_OtsRemainder32", "_OtsRemainder32Unsigned", "_OtsRemainder64",
                               "_OtsRemainder64Unsigned", "_OtsUnwindRfp", "_OtsZero",
                               "_Otssetjmp3", "_Otssetjmpex3", "_Otsstrcmp", "_Otsstrcpy",
                               "_Otsstrlen", "__2divl", "__2divlu", "__2divq", "__2divqu",
                               "__2reml", "__2remlu", "__2remq", "__2remqu", "strtoq",
                               "strtouq"]),
        "kernel32": (set(), ["RtlUnwindReturn", "RtlUnwindRfp"]),
    },
}

# The kinds of sources, in the order of their priority.
KINDS = ("nt31", "nt31alpha", "nt351", "vc")
KIND_NAMES = {"nt31": "Windows NT 3.1 SDK", "nt31alpha": "Windows NT 3.1 SDK for Alpha AXP",
              "nt351": "Win32 SDK for Windows NT 3.51", "vc": "Visual C++"}
# The names in the lines of the targets in the report.
SHORT_NAMES = {"nt31": "NT 3.1 SDK", "nt31alpha": "NT 3.1 SDK for Alpha", "nt351": "NT 3.51 SDK",
               "vc": "Visual C++"}
MANIFESTS = {"nt31": "mstools.sha256", "nt31alpha": "mstools-alpha.sha256", "nt351": "nt351sdk.sha256",
             "vc": "vc40risc-ppc.sha256"}

# Library names for lib/<arch>/alias.
# Empty libraries: clang names oldnames.lib in every object; CMake links
# ole32, oleaut32 and uuid by default (the SDK has only OLE 1); compilers and
# build systems put the runtime names libcmt, libcmtd, msvcrt and msvcrtd
# into object files, and the runtime comes from the libraries that the
# prefix header nt31_sdk.h names.
EMPTY_LIBRARIES = ["oldnames", "ole32", "oleaut32", "uuid", "libcmt", "libcmtd", "msvcrt", "msvcrtd"]
# The static and the DLL C runtime under the names of nt31_sdk.h, without
# "operator new" and "operator delete": these come from the C++ library of
# the toolchain, whatever the order of the libraries.
RUNTIME_LIBRARIES = {"libcmt": "nt31_libcmt", "crtdll": "nt31_crtdll"}
OPERATOR_SYMBOLS = ("??2@YAPAXI@Z", "??3@YAXPAX@Z")
# Windows Sockets 1.1 for programs that name the version 2 library; see
# winsock2.h of the runtime.
COPIED_LIBRARIES = {"wsock32": "ws2_32"}
# The 64-bit helpers of the Microsoft compilers for PowerPC, which the C
# runtime of these compilers calls.
HELPER_LIBRARIES = ("int64",)


def tool(prefix, name):
    """The LLVM tool of the installation, or the one in PATH."""
    for candidate in (os.path.join(prefix, "bin", name), os.path.join(prefix, "bin", name + ".exe")):
        if os.path.isfile(candidate):
            return candidate
    found = shutil.which(name)
    if not found:
        sys.exit("nt31-sdk-import: %s not found in %s or PATH" % (name, os.path.join(prefix, "bin")))
    return found


def find(root, *names):
    """The path of root/names..., whatever the case of the names on the
    disk; None if it does not exist."""
    path = root
    for name in names:
        try:
            entries = os.listdir(path)
        except OSError:
            return None
        match = [entry for entry in entries if entry.lower() == name.lower()]
        if not match:
            return None
        path = os.path.join(path, name if name in match else match[0])
    return path


def sha256(path):
    digest = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def verify(root, manifest, say):
    """Compares the files with a list of known files. Returns the product
    name of the list and the number of files that are missing or
    different."""
    problems = 0
    product = None
    with open(manifest) as f:
        for line in f:
            line = line.rstrip("\n")
            if line.startswith("# product: "):
                product = line[len("# product: "):]
            if not line or line.startswith("#"):
                continue
            expected, name = line.split("  ", 1)
            path = find(root, *name.split("/"))
            if path is None or not os.path.isfile(path):
                say("  missing: %s" % name)
                problems += 1
            elif sha256(path) != expected:
                say("  different: %s" % name)
                problems += 1
    return product, problems


class Source:
    """An SDK or compiler directory: its headers (directories, and their
    place below include/sdk), its library directories for each
    architecture, and the directories with a C runtime."""

    def __init__(self, kind, root):
        self.kind = kind
        self.root = root
        self.name = KIND_NAMES[kind]
        self.short = SHORT_NAMES[kind]
        self.known = None
        self.headers = []
        self.libraries = {}
        self.crt = {}

    def label(self):
        # None: not compared with the lists of known files.
        return "%s (not a known version)" % self.name if self.known is False else self.name


def detect(path):
    """The source in path, or None."""
    for root in (path, find(path, "mstools"), find(path, "msdev")):
        if root is None:
            continue
        lib = find(root, "lib")
        # The SDK for Alpha has the layout of the Windows NT 3.1 SDK, with
        # lib/alpha only; its headers are not used (those of the Windows NT
        # 3.1 SDK have the Alpha parts too).
        if lib and find(lib, "alpha", "crtdll.lib") and not (find(lib, "i386") or find(lib, "mips")):
            source = Source("nt31alpha", root)
            source.libraries["alpha"] = find(lib, "alpha")
            if find(lib, "alpha", "libcmt.lib"):
                source.crt["alpha"] = source.libraries["alpha"]
            return source
        if find(root, "h", "windows.h") and lib:
            source = Source("nt31", root)
            source.headers = [(find(root, "h"), "", True)]
            for arch in ("i386", "mips"):
                directory = find(lib, arch)
                if directory:
                    source.libraries[arch] = directory
                    if find(directory, "libcmt.lib"):
                        source.crt[arch] = directory
            return source
        include = find(root, "include")
        if include and find(include, "windows.h") and find(include, "crt", "stdio.h") and lib:
            source = Source("nt351", root)
            source.headers = [(include, "", False), (find(include, "crt"), "", True),
                              (find(include, "winnt"), "", False)]
            for arch in ("i386", "mips", "ppc"):
                directory = find(lib, arch)
                if directory:
                    source.libraries[arch] = directory
            if find(lib, "crt", "ppc"):
                source.crt["ppc"] = find(lib, "crt", "ppc")
            return source
        if include and find(include, "windows.h") and lib and find(lib, "libcmt.lib"):
            arch = convert_lib.library_machine(find(lib, "libcmt.lib"))
            if arch:
                source = Source("vc", root)
                source.name = "Visual C++ for %s" % {"i386": "i386", "mips": "MIPS", "ppc": "PowerPC"}[arch]
                source.headers = [(include, "", True)]
                source.libraries[arch] = lib
                source.crt[arch] = lib
                return source
    return None


def copy_headers(sources, target):
    """Copies header directories with names in lower case, as the #include
    lines of the headers and of programs have them. sources: (directory,
    place below target, with subdirectories)."""
    if os.path.isdir(target):
        shutil.rmtree(target)
    for source, place, recursive in sources:
        for directory, subdirectories, files in os.walk(source):
            if not recursive:
                subdirectories[:] = []
            relative = os.path.relpath(directory, source).lower()
            out = os.path.normpath(os.path.join(target, place, relative))
            os.makedirs(out, exist_ok=True)
            for name in files:
                # copyfile: the SDK CD-ROM has read-only files.
                shutil.copyfile(os.path.join(directory, name), os.path.join(out, name.lower()))


def archive(ar, library, objects):
    if os.path.exists(library):
        os.remove(library)
    # In parts: a command line has a length limit on Windows.
    subprocess.run([ar, "rc", library], check=True)
    for start in range(0, len(objects), 200):
        subprocess.run([ar, "q", library] + objects[start:start + 200], check=True)


def convert_library(path, target, arch, ar, without_startup=False):
    """Converts one library; returns the number of members."""
    work = tempfile.mkdtemp()
    try:
        count = convert_lib.split(path, work, arch, without_startup)
        archive(ar, target, [os.path.join(work, member) for member in sorted(os.listdir(work))])
        return count
    finally:
        shutil.rmtree(work)


def libraries(directory, extension=".lib"):
    """The .lib (or .obj) files of a directory: name in small letters ->
    path."""
    return {name.lower()[:-4]: os.path.join(directory, name) for name in sorted(os.listdir(directory))
            if name.lower().endswith(extension)}


def _undefined_imports(paths, nm):
    """The functions and data that the code libraries import: the names
    behind __imp_ and the code symbols ("..name") that none of them
    defines."""
    listing = subprocess.run([nm, "--undefined-only"] + paths, check=True,
                             capture_output=True, text=True, errors="surrogateescape").stdout
    defined = subprocess.run([nm, "--defined-only"] + paths, check=True,
                             capture_output=True, text=True, errors="surrogateescape").stdout
    defined = set(line.split(" ")[-1] for line in defined.splitlines() if line.strip())
    names = set()
    for line in listing.splitlines():
        symbol = line.split(" ")[-1]
        if symbol in defined:
            continue
        for prefix in ("__imp_", ".."):
            if symbol.startswith(prefix):
                names.add(symbol[len(prefix):])
    return names


class Target:
    """What the import has for one architecture, for the report and for
    nt31_msdk.h."""

    def __init__(self, arch, triple, macro):
        self.arch, self.triple, self.macro = arch, triple, macro
        self.imports = None
        self.derived = False
        self.crtdll = None
        self.startup = None
        self.static = None
        self.code = {}
        self.objects = {}
        self.added = {}
        self.missing = None


def plan(sources):
    """The source of each part, for each target."""
    api = next(source for source in sources if source.headers)
    targets = []
    for arch, triple, macro in TARGETS:
        target = Target(arch, triple, macro)
        targets.append(target)
        # An SDK of the processor (the Windows NT 3.1 SDK, or that for
        # Alpha) gives its import libraries and C runtime.
        native = next((source for source in sources if source.kind in ("nt31", "nt31alpha")
                       and arch in source.libraries), None)
        if native:
            target.imports = native
        elif arch in DERIVED and "mips" in api.libraries:
            target.imports, target.derived = api, True
        else:
            target.missing = "%s has no import libraries for it" % api.name
            continue
        if not target.derived:
            native = target.imports
            if arch not in native.crt:
                target.imports = None
                target.missing = "%s has no C runtime for it" % native.name
                continue
            target.crtdll = target.static = native
            # The toolchain gives start-up code that runs the C++
            # initializers where that of the SDK does not (Alpha).
            crtdll = libraries(native.libraries[arch]).get("crtdll")
            if crtdll and convert_lib.startup_runs_cxx_initializers(crtdll):
                target.startup = native
            target.code = {name: native for name, path in libraries(native.libraries[arch]).items()
                           if not convert_lib.import_names(path, arch)[0] and name not in ("libcmt", "crtdll")}
            target.objects = {name: native for name in libraries(native.libraries[arch], ".obj")}
            continue
        mips = libraries(api.libraries["mips"])
        target.crtdll = api if "crtdll" in mips else None
        wanted = [name for name, path in mips.items() if not convert_lib.import_names(path, "mips")[0]]
        wanted += [name for name in HELPER_LIBRARIES if name not in wanted]
        for source in sources:
            if source is api:
                continue
            for directory in (source.crt.get(arch), source.libraries.get(arch)):
                if directory is None:
                    continue
                available = libraries(directory)
                if target.startup is None and "crtdll" in available:
                    target.startup = source
                for name in wanted:
                    if name in available and name not in target.code:
                        if not convert_lib.import_names(available[name], arch)[0]:
                            target.code[name] = source
                for name in libraries(directory, ".obj"):
                    target.objects.setdefault(name, source)
        target.static = target.code.pop("libcmt", None)
    return targets


def import_derived(target, api, sources, converted, ar, nm, say):
    """lib/ppc or lib/alpha from the import lists of lib/mips of the API
    source and the libraries with code of the other sources."""
    arch = target.arch
    imports = {}
    for name, path in libraries(api.libraries["mips"]).items():
        dll_name, func_names, data_names, data_imports = convert_lib.import_names(path, "mips")
        if dll_name:
            removed, added = DERIVED_CHANGES.get(arch, {}).get(name, (set(), []))
            func_names = [n for n in func_names if n.split(" ")[0] not in removed] + added
            imports[name] = (dll_name, func_names, data_names, list(data_imports))
    code = []
    owners = dict(target.code)
    if target.static:
        owners["libcmt"] = target.static
    for name, source in sorted(owners.items()):
        path = libraries(source.crt.get(arch) or source.libraries[arch]).get(name) \
            or libraries(source.libraries[arch])[name]
        code.append(os.path.join(converted, name + ".lib"))
        say("  %s/%s.lib (%s): %d members" % (arch, name, source.name, convert_library(path, code[-1], arch, ar)))
    work = tempfile.mkdtemp()
    try:
        startup = []
        if target.startup:
            crtdll = libraries(target.startup.crt.get(arch) or target.startup.libraries[arch])["crtdll"]
            startup = convert_lib.objects(crtdll, os.path.join(work, "startup"), arch)
        known = set()
        for _, func_names, data_names, data_imports in imports.values():
            known.update(n.split(" ")[0] for n in func_names + data_names + data_imports)
        missing = (_undefined_imports(code + startup, nm) - known) if code or startup else set()
        for source in sources:
            if source is api or not missing:
                continue
            found = {}
            for directory in (source.libraries.get(arch), source.crt.get(arch)):
                if directory:
                    found.update(libraries(directory))
            for name, path in sorted(found.items()):
                if name not in imports:
                    continue
                _, func_names, data_names, data_imports = convert_lib.import_names(path, arch)
                entry = imports[name]
                for names, extra in ((entry[1], func_names), (entry[2], data_names), (entry[3], data_imports)):
                    for added in [n for n in extra if n.split(" ")[0] in missing]:
                        names.append(added)
                        missing.discard(added.split(" ")[0])
                        target.added.setdefault(name, []).append(added.split(" ")[0])
        for name, (dll_name, func_names, data_names, data_imports) in sorted(imports.items()):
            members = os.path.join(work, name)
            count = convert_lib.generate(dll_name, func_names, data_names, members, arch, data_imports)
            objects = [os.path.join(members, member) for member in sorted(os.listdir(members))]
            if name == "crtdll":
                objects += startup
            archive(ar, os.path.join(converted, name + ".lib"), objects)
            say("  %s/%s.lib: %d members" % (arch, name, count + (len(startup) if name == "crtdll" else 0)))
    finally:
        shutil.rmtree(work)


def alias_libraries(converted, target, ar, nm, runtime_libraries=RUNTIME_LIBRARIES):
    os.makedirs(target, exist_ok=True)
    for name in EMPTY_LIBRARIES:
        # An empty library does not hide one of the SDK, except for the
        # names of the C runtime.
        if os.path.exists(os.path.join(converted, name + ".lib")) and name not in (
                "libcmt", "libcmtd", "msvcrt", "msvcrtd"):
            continue
        archive(ar, os.path.join(target, name + ".lib"), [])
    for source, name in runtime_libraries.items():
        if not os.path.exists(os.path.join(converted, source + ".lib")):
            continue
        library = os.path.join(target, name + ".lib")
        shutil.copyfile(os.path.join(converted, source + ".lib"), library)
        # For the DLL the operators are import objects, which also define
        # the __imp_ name.
        # Symbol names can have bytes that are not UTF-8 (PowerPC C++
        # runtime).
        listing = subprocess.run([nm, "-A", "--defined-only", library], check=False,
                                 capture_output=True, text=True,
                                 errors="surrogateescape").stdout
        members = set()
        for line in listing.splitlines():
            if line.split(" ")[-1] in OPERATOR_SYMBOLS:
                # "<library>:<member>: <symbol>"; the library name can have a
                # drive letter.
                members.add(line.split(": ", 1)[0].rsplit(":", 1)[1])
        if not members:
            sys.exit("nt31-sdk-import: no operator new in %s" % library)
        subprocess.run([ar, "d", library] + sorted(members), check=True)
    for source, name in COPIED_LIBRARIES.items():
        if os.path.exists(os.path.join(converted, source + ".lib")):
            shutil.copyfile(os.path.join(converted, source + ".lib"), os.path.join(target, name + ".lib"))


def write_msdk_header(targets, path):
    """nt31_msdk.h: for the prefix header nt31_sdk.h, what the import has
    for each target."""
    lines = ["/* Made by nt31-sdk-import: what the imported SDK has for each target.",
             "   NT31_MSDK_STATIC_CRT: the static C runtime (libcmt.lib);",
             "   NT31_MSDK_CRTDLL_STARTUP: the start-up code in crtdll.lib (0: the",
             "   toolchain has it, nt31_crtdll_startup.lib). */"]
    keyword = "#if"
    for target in targets:
        lines.append("%s defined(%s)" % (keyword, target.macro))
        keyword = "#elif"
        if target.missing:
            lines.append('#error "The imported SDK has no libraries for %s: %s."' % (target.triple, target.missing))
            continue
        lines.append("#define NT31_MSDK_STATIC_CRT %d" % (1 if target.static else 0))
        lines.append("#define NT31_MSDK_CRTDLL_STARTUP %d" % (1 if target.startup else 0))
    lines.append("#endif")
    with open(path, "w") as f:
        f.write("\n".join(lines) + "\n")


def report(sources, api, targets):
    """The report: the sources, and what each target has."""
    out = ["Sources:"]
    for source in sources:
        out.append("  %-12s %s: %s" % (source.short, source.label(), source.root))
    out.append("Headers and API: %s. Programs for i686, mipsel and alpha run on Windows NT 3.1 and "
               "later, programs for powerpcle on Windows NT 3.51 and later." % api.short)
    for target in targets:
        out.append("")
        out.append("%s:" % target.triple)
        if target.missing:
            out.append("  not available: %s" % target.missing)
            continue
        imports = target.imports.short + (" (made from the function lists for MIPS)" if target.derived else "")
        out.append("  import libraries   %s" % imports)
        for name, added in sorted(target.added.items()):
            out.append("                     %s.lib: %d functions of Windows NT 3.51 that the libraries "
                       "below call" % (name, len(added)))
        startup = target.startup.short if target.startup else "the toolchain"
        out.append("  crtdll.dll         import library: %s; start-up code: %s" % (target.crtdll.short, startup))
        if target.static:
            out.append("  static C runtime   %s (libcmt.lib)" % target.static.short)
        else:
            out.append("  static C runtime   not available: a program that selects it gets crtdll.dll")
        for label, parts, suffix in (("other libraries", target.code, ""),
                                     ("object files", target.objects, ".obj")):
            by_source = {}
            for name, source in sorted(parts.items()):
                by_source.setdefault(source.short, []).append(name + suffix)
            if suffix and target.derived:
                # lib/nt31/<triple>/fallback of the toolchain.
                own = [name + suffix for name in ("binmode", "commode", "setargv") if name not in parts]
                if own:
                    by_source.setdefault("the toolchain", []).extend(own)
            text = "; ".join("%s (%s)" % (", ".join(names), name) for name, names in by_source.items())
            out.append("  %-18s %s" % (label, text or "none"))
    available = [t.triple for t in targets if not t.missing]
    static = [t.triple for t in targets if not t.missing and t.static]
    out.append("")
    out.append("You can build programs and DLLs:")
    out.append("  with crtdll.dll (-fms-runtime-lib=dll, the default of CMake): %s"
               % (", ".join(available) or "no target"))
    out.append("  with the static C runtime (the default of clang): %s" % (", ".join(static) or "no target"))
    if any(t.arch == "ppc" and not t.missing and not t.static for t in targets):
        out.append("For the static C runtime of powerpcle, add the Win32 SDK for Windows NT 3.51 or "
                   "Visual C++ 4.0 RISC Edition for PowerPC.")
    if any(t.arch == "alpha" and not t.missing and not t.static for t in targets):
        out.append("For the static C runtime and the start-up code of the SDK for alpha, add the Windows "
                   "NT 3.1 SDK for Alpha AXP (--download nt31alpha).")
    return "\n".join(out)


def previous_sources(prefix):
    """The sources of the last import (msdk/SOURCES) that are still there."""
    try:
        with open(os.path.join(prefix, "msdk", "SOURCES")) as f:
            return [line.strip() for line in f if line.strip() and os.path.isdir(line.strip())]
    except OSError:
        return []


def writable(directory):
    try:
        os.makedirs(directory, exist_ok=True)
        with tempfile.TemporaryFile(dir=directory):
            return True
    except OSError:
        return False


def interactive(prefix):
    """The import of the item "Import SDKs": shows what the last import
    gives, asks for more sources and imports all of them again."""
    def finish(text=None):
        if text:
            print(text)
        input("Press Enter to close this window.")

    print("Import of Microsoft SDKs into %s\n" % prefix)
    previous = previous_sources(prefix)
    sources = [source for source in map(detect, previous) if source is not None]
    if sources:
        sources.sort(key=lambda source: KINDS.index(source.kind))
        targets = plan(sources)
        print(report(sources, sources[0], targets) + "\n")
        if all(not target.missing and target.static for target in targets):
            return finish("Each target processor is there, also with the static C runtime: there is "
                          "nothing more to import.")
    else:
        print("No SDK is imported. The Windows NT 3.1 SDK is necessary (the directory MSTOOLS of its "
              "CD-ROM, or its image).\n")
    if not writable(os.path.join(prefix, "msdk")):
        if sys.getwindowsversion().major >= 6:
            print("The installation is not writable for this user: the import starts as administrator.")
            arguments = '"%s" --prefix "%s" --interactive' % (os.path.abspath(__file__), prefix)
            import ctypes
            if ctypes.windll.shell32.ShellExecuteW(None, "runas", sys.executable, arguments, None, 1) > 32:
                return
        return finish("nt31-sdk-import: %s is not writable for this user. An administrator must import the "
                      "SDKs." % os.path.join(prefix, "msdk"))
    added = []
    while True:
        answer = input("A directory or image file of an SDK, d for the images of archive.org, "
                       "or Enter to start: ").strip().strip('"')
        if not answer:
            break
        if answer.lower() == "d":
            added.append("--download")
        elif os.path.isfile(answer) and answer.lower().endswith((".iso", ".zip")):
            added.append(answer)
        elif os.path.isdir(answer) and detect(os.path.abspath(answer)) is not None:
            added.append(answer)
        else:
            print("%s is not an image file or a known SDK or compiler directory." % answer)
    if not added:
        return finish()
    # --download takes a value: it comes last.
    added.sort(key=lambda entry: entry == "--download")
    command = [sys.executable, os.path.abspath(__file__), "--prefix", prefix] + previous + added
    finish(None if subprocess.call(command) == 0 else "The import failed (see above).")


def main():
    sources_help = __doc__[__doc__.index("Sources:"):__doc__.index("\nOptions:")]
    parser = argparse.ArgumentParser(prog="nt31-sdk-import", description=__doc__.split("\n\n")[0],
                                     epilog=sources_help, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("directories", nargs="*", metavar="source",
                        help="an SDK or compiler directory (MSTOOLS, MSDEV), a CD-ROM with one, or an .iso image")
    parser.add_argument("--download", nargs="?", const="recommended", default=None, metavar="IMAGES")
    parser.add_argument("--sources", default=None, metavar="DIR")
    parser.add_argument("--prefix", default=None)
    parser.add_argument("--no-verify", action="store_true")
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--header-map", action="store_true")
    parser.add_argument("--quiet", action="store_true")
    parser.add_argument("--interactive", action="store_true")
    parser.add_argument("--program-items", action="store_true")
    # For the CMake build: with --check, two lines with the targets and the
    # targets with a static C runtime, as CMake lists.
    parser.add_argument("--cmake-summary", action="store_true", help=argparse.SUPPRESS)
    arguments = parser.parse_args()

    def say(text):
        if not arguments.quiet:
            print(text, flush=True)

    # <prefix>/share/nt31/sdk-import/nt31_sdk_import.py
    prefix = os.path.abspath(arguments.prefix or os.path.join(HERE, "..", "..", ".."))
    if arguments.header_map:
        header_map.write(prefix)
        return
    if arguments.program_items:
        import program_items
        sys.exit(0 if program_items.update(prefix, say) else 1)
    if arguments.interactive:
        interactive(prefix)
        return
    cache = os.path.abspath(arguments.sources or os.path.join(prefix, "msdk-sources"))
    directories = []
    if arguments.download:
        names = arguments.download.split(",")
        if names == ["recommended"]:
            names = list(sdk_download.RECOMMENDED)
        for name in names:
            if name not in sdk_download.IMAGES:
                parser.error("--download: unknown image %s (%s)" % (name, ", ".join(sdk_download.IMAGES)))
        directories += names
    directories += arguments.directories
    if not directories:
        parser.error("at least one SDK directory is necessary")
    resolved = []
    for directory in directories:
        if directory in sdk_download.IMAGES or (os.path.isfile(directory) and
                                               directory.lower().endswith((".iso", ".zip"))):
            try:
                resolved.append(sdk_download.take_image(directory, cache, say))
            except (OSError, ValueError) as error:
                sys.exit("nt31-sdk-import: %s" % error)
        else:
            resolved.append(directory)
    sources = []
    for directory in resolved:
        source = detect(os.path.abspath(directory))
        if source is None:
            sys.exit("nt31-sdk-import: %s is not a known SDK or compiler directory (the Windows NT 3.1 "
                     "SDK, the Win32 SDK for Windows NT 3.51, or Visual C++)" % directory)
        if any(other.kind == source.kind and other.libraries.keys() & source.libraries.keys()
               for other in sources):
            sys.exit("nt31-sdk-import: %s: two sources of the same kind (%s)" % (directory, source.name))
        sources.append(source)
    sources.sort(key=lambda source: KINDS.index(source.kind))
    for source in sources:
        if arguments.no_verify:
            continue
        say("Examining %s" % source.root)
        product, problems = verify(source.root, os.path.join(HERE, MANIFESTS[source.kind]),
                                   lambda text: say(text))
        source.known = problems == 0
        if source.known and product:
            source.name = product
        elif problems:
            print("nt31-sdk-import: warning: %d files of %s are not those of the version that the "
                  "toolchain is tested with (%s). The import continues." % (problems, source.root, product),
                  file=sys.stderr)
    if arguments.no_verify:
        for source in sources:
            source.known = True
    api = sources[0]
    if api.kind != "nt31":
        sys.exit("nt31-sdk-import: the Windows NT 3.1 SDK is necessary: the toolchain uses its headers "
                 "and import libraries for all targets")
    targets = plan(sources)
    if arguments.check:
        print(report(sources, api, targets))
        if arguments.cmake_summary:
            names = {"i386": "i686", "mips": "mipsel", "ppc": "powerpcle", "alpha": "alpha"}
            print("NT31_AVAILABLE_TARGETS=%s" % ";".join(names[t.arch] for t in targets if not t.missing))
            print("NT31_STATIC_CRT_TARGETS=%s" % ";".join(names[t.arch] for t in targets
                                                          if not t.missing and t.static))
        return

    ar, nm = tool(prefix, "llvm-ar"), tool(prefix, "llvm-nm")
    convert_lib.DLLTOOL = tool(prefix, "llvm-dlltool")
    msdk = os.path.join(prefix, "msdk")
    say("Copying the headers")
    copy_headers(api.headers, os.path.join(msdk, "include", "sdk"))
    say("Making the corrected headers")
    overlay_dir = os.path.join(msdk, "include", "overlay")
    if os.path.isdir(overlay_dir):
        shutil.rmtree(overlay_dir)
    # From the copy: its names are in lower case.
    overlay.generate(os.path.join(msdk, "include", "sdk"), overlay_dir)
    write_msdk_header(targets, os.path.join(overlay_dir, "nt31_msdk.h"))
    for target in targets:
        converted = os.path.join(msdk, "lib", target.arch)
        if os.path.isdir(converted):
            shutil.rmtree(converted)
        if target.missing:
            continue
        say("Making the libraries for %s" % target.triple)
        os.makedirs(converted)
        for name, source in sorted(target.objects.items()):
            directory = source.crt.get(target.arch) or source.libraries[target.arch]
            path = libraries(directory, ".obj").get(name) or libraries(source.libraries[target.arch], ".obj")[name]
            convert_lib.convert_object(path, os.path.join(converted, name + ".obj"))
        if target.derived:
            import_derived(target, api, sources, converted, ar, nm, say)
        else:
            for name, path in libraries(target.imports.libraries[target.arch]).items():
                without_startup = name == "crtdll" and target.startup is None
                say("  %s/%s.lib: %d members" % (target.arch, name,
                                                 convert_library(path, os.path.join(converted, name + ".lib"),
                                                                 target.arch, ar, without_startup)))
        alias_libraries(converted, os.path.join(converted, "alias"), ar, nm)
    header_map.write(prefix)
    text = report(sources, api, targets)
    with open(os.path.join(msdk, "IMPORTED"), "w") as f:
        f.write("Made by nt31-sdk-import. The files in this directory are derived from the\n"
                "sources below and are subject to their licences; they are not a part of the\n"
                "toolchain.\n\n" + text + "\n")
    with open(os.path.join(msdk, "SOURCES"), "w") as f:
        f.write("".join(source.root + "\n" for source in sources))
    say("The SDK is imported into %s" % msdk)
    print(text)
    if os.name == "nt":
        import program_items
        program_items.update(prefix, say)


if __name__ == "__main__":
    main()
