#!/usr/bin/env python3
"""Writes corrected copies of SDK headers into an overlay directory.

Usage: overlay.py <mstools/h> <output directory>

The SDK stays unchanged; the overlay directory comes before it in the
include search order. Each fix_* function corrects one header.
"""
import os
import re
import sys


STDC_BLOCK = re.compile(r"^#if\s*!\s*\(?\s*__STDC__")
OLDNAME = re.compile(r"^#define\s+([a-z]\w*)\s+(_\w+)\s*$")
RUNTIME_NAMES = {"hypot"}


WCSFTIME = re.compile(r"^size_t\s+_CRTAPI1\s+wcsftime\(wchar_t \*, size_t, const char \*,\s*const struct tm \*\);",
                      re.M)


def fix_wcsftime(text):
    """wcsftime with the wide format of C95: the function of the run-time
    library (the runtime of 1993 has a narrow format)."""
    return WCSFTIME.sub(
        "size_t __nt31_wcsftime(wchar_t *, size_t, const wchar_t *, const struct tm *);\n"
        "#define wcsftime __nt31_wcsftime", text)


TMPFILE = re.compile(r"^FILE \* _CRTAPI1 tmpfile\(void\);", re.M)
TMPNAM = re.compile(r"^char \* _CRTAPI1 tmpnam\(char \*\);", re.M)
L_TMPNAM = re.compile(r"^#define L_tmpnam sizeof\(_P_tmpdir\)\+12", re.M)


ASSERT = re.compile(r"^void _CRTAPI1 _assert\(void \*, void \*, unsigned\);", re.M)


def fix_assert(text):
    """_assert that C++ can call with string literals."""
    return ASSERT.sub("void _CRTAPI1 _assert(const void *, const void *, unsigned);", text)


def fix_temporary_names(text):
    """tmpfile and tmpnam of the run-time library (the directory for
    temporary files; the runtime of 1993 has the root directory)."""
    text = TMPFILE.sub("FILE *__nt31_tmpfile(void);\n#define tmpfile __nt31_tmpfile", text)
    text = TMPNAM.sub("char *__nt31_tmpnam(char *);\n#define tmpnam __nt31_tmpnam", text)
    return L_TMPNAM.sub("#define L_tmpnam 260", text)


CONST_PARAMETERS = {
    "winbase.h": [("WriteProcessMemory", "LPVOID", "lpBuffer", "LPCVOID")],
    "winnetwk.h": [("WNetAddConnection2A", "LPSTR", "lpPassword", "LPCSTR"),
                   ("WNetAddConnection2A", "LPSTR", "lpUserName", "LPCSTR"),
                   ("WNetAddConnection2W", "LPWSTR", "lpPassword", "LPCWSTR"),
                   ("WNetAddConnection2W", "LPWSTR", "lpUserName", "LPCWSTR")],
}


def fix_const_parameters(name, text):
    """Parameters that point to data that the function only reads get the
    pointer to const of later SDK versions."""
    for function, old, parameter, new in CONST_PARAMETERS.get(name, ()):
        pattern = re.compile(r"(\b%s\s*\([^;]*?)\b%s(\s+%s\b)" % (function, old, parameter), re.S)
        text, count = pattern.subn(r"\g<1>%s\g<2>" % new, text)
        if count != 1:
            sys.exit("overlay.py: %s does not have the expected content (%s %s)" % (name, function, parameter))
    return text


def fix_utime(text):
    """_utime only reads the file name: const char *, as in later runtimes."""
    text, count = re.subn(r"\b_utime\(char \*", "_utime(const char *", text)
    if count != 1:
        sys.exit("overlay.py: sys/utime.h does not have the expected content (_utime)")
    return text


DEVMODE_PRINTER = re.compile(
    r"( +)short dmOrientation;\n"
    r"\s*short dmPaperSize;\n\s*short dmPaperLength;\n\s*short dmPaperWidth;\n"
    r"\s*short dmScale;\n\s*short dmCopies;\n\s*short dmDefaultSource;\n"
    r"\s*short dmPrintQuality;\n")


def fix_devmode(text):
    """DEVMODE with the display members of later SDK versions in a union
    with the printer members (the same 16 bytes)."""
    def union(match):
        indent = match.group(1)
        inner = indent * 3
        printer = "".join("%sshort %s;\n" % (inner, name) for name in (
            "dmOrientation", "dmPaperSize", "dmPaperLength", "dmPaperWidth",
            "dmScale", "dmCopies", "dmDefaultSource", "dmPrintQuality"))
        return ("%sunion {\n%sstruct {\n%s%s};\n%sstruct {\n"
                "%sPOINTL dmPosition;\n%sDWORD dmDisplayOrientation;\n%sDWORD dmDisplayFixedOutput;\n"
                "%s};\n%s};\n") % (indent, indent * 2, printer, indent * 2, indent * 2,
                                     inner, inner, inner, indent * 2, indent)
    text, count = DEVMODE_PRINTER.subn(union, text)
    if count != 2:
        sys.exit("overlay.py: wingdi.h does not have the expected content (DEVMODE)")
    return text


def fix_oldnames(text):
    """Returns the header text with function declarations for the non-ANSI
    names, or None if the header has no such name."""
    lines = text.split("\n")
    code = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    out = []
    declarations = []
    renamed_structs = {}
    depth = 0
    for line in lines:
        if depth == 0:
            out.append(line)
            if STDC_BLOCK.match(line):
                depth = 1
            continue
        if re.match(r"^#\s*if", line):
            depth += 1
        elif re.match(r"^#\s*endif", line):
            depth -= 1
        match = OLDNAME.match(line)
        if match:
            name, target = match.groups()
            prototype = re.search(
                r"^[^\n#;{}()]*\b%s\s*\([^;{}#]*\)\s*;" % re.escape(target), code, re.M)
            is_struct = re.search(r"\bstruct\s+%s\b" % re.escape(target), code)
            body = re.search(r"\bstruct\s+%s\s*(\{[^{}]*\})\s*;" % re.escape(target), code)
            # A name for a structure and a function (stat): a structure of
            # its own with the same members, as in the C runtime of Visual
            # C++, so that "struct stat" means the same before and after
            # the header.
            if target == "_" + name and prototype and body:
                declaration = prototype.group(0).rstrip()[:-1].rstrip()
                declaration = re.sub(r"\b%s(\s*\()" % re.escape(target),
                                     "(" + name + r")\1", declaration, count=1)
                declaration = re.sub(r"\bstruct\s+%s\b" % re.escape(target),
                                     "struct " + name, declaration)
                declarations.append("struct %s %s;" % (name, body.group(1)))
                declarations.append("%s NT31_OLDNAME(%s);" % (declaration, target))
                renamed_structs[target] = name
                continue
            # alloca stays a macro: _alloca is a built-in function of the
            # compiler, and a declaration with another name is not.
            if (target == "_" + name and prototype and not is_struct
                    and name != "alloca"):
                declaration = prototype.group(0).rstrip()[:-1].rstrip()
                # The name in parentheses: a program can define it as a
                # macro (#define fileno _fileno, as for Visual C++), and
                # the function-like macro of the underscore name (_fileno
                # of stdio.h) is then not expanded here.
                declaration = re.sub(r"\b%s(\s*\()" % re.escape(target),
                                     "(" + name + r")\1", declaration, count=1)
                if name in RUNTIME_NAMES:
                    declarations.append("%s;" % declaration)
                else:
                    declarations.append("%s NT31_OLDNAME(%s);" % (declaration, target))
                continue
        out.append(line)
        if depth == 0 and declarations:
            for target, name in renamed_structs.items():
                declarations = [re.sub(r"\bstruct\s+%s\b" % re.escape(target), "struct " + name, d)
                                for d in declarations]
            # The structures before the functions that use them.
            declarations.sort(key=lambda d: not d.startswith("struct "))
            out.extend(declarations)
            declarations = []
    if out == lines:
        return None
    return '#include <nt31_sdk.h>\n' + "\n".join(out)


def fix_winnt(text):
    """LONGLONG as long long (the SDK compiler had no 64-bit integer) and
    LARGE_INTEGER::u."""
    text, n1 = re.subn(r"typedef double LONGLONG;", "typedef long long LONGLONG;", text)
    text, n2 = re.subn(r"typedef double DWORDLONG;",
                       "typedef unsigned long long DWORDLONG;", text)
    pattern = re.compile(
        r"#if defined\(_CFRONT_PASS_\)\s*\n"
        r"(\s*struct \{\s*\n\s*DWORD LowPart;\s*\n\s*(?:LONG|DWORD) HighPart;\s*\n\s*\}) u;\s*\n"
        r"#else\s*\n"
        r"\s*struct \{\s*\n\s*DWORD LowPart;\s*\n\s*(?:LONG|DWORD) HighPart;\s*\n\s*\};\s*\n"
        r"#endif\s*\n")
    text, n3 = pattern.subn(lambda m: m.group(1) + ";\n" + m.group(1) + " u;\n", text)
    # 3 definitions in the SDK of 1993; 4 in the one of October 1994 (one
    # more for _M_MRX000).
    if n1 not in (3, 4) or n2 != n1 or n3 != 2:
        sys.exit("overlay.py: winnt.h does not have the expected "
                 "content (%d, %d, %d replacements)" % (n1, n2, n3))
    return text


def fix_import_tables(text):
    """The import descriptor, the thunk and the export directory of later SDK
    versions: the same bytes, with relative addresses as numbers and the
    member OriginalFirstThunk."""
    text, n1 = re.subn(
        r"typedef struct _IMAGE_THUNK_DATA \{.*?\} IMAGE_THUNK_DATA, \*PIMAGE_THUNK_DATA;",
        "typedef struct _IMAGE_THUNK_DATA {\n"
        "    union {\n"
        "        DWORD ForwarderString;\n"
        "        DWORD Function;\n"
        "        DWORD Ordinal;\n"
        "        DWORD AddressOfData;\n"
        "    } u1;\n"
        "} IMAGE_THUNK_DATA, *PIMAGE_THUNK_DATA;", text, flags=re.S)
    text, n2 = re.subn(
        r"typedef struct _IMAGE_IMPORT_DESCRIPTOR \{.*?\} IMAGE_IMPORT_DESCRIPTOR, \*PIMAGE_IMPORT_DESCRIPTOR;",
        "typedef struct _IMAGE_IMPORT_DESCRIPTOR {\n"
        "    union {\n"
        "        DWORD Characteristics;\n"
        "        DWORD OriginalFirstThunk;\n"
        "    };\n"
        "    DWORD TimeDateStamp;\n"
        "    DWORD ForwarderChain;\n"
        "    DWORD Name;\n"
        "    DWORD FirstThunk;\n"
        "} IMAGE_IMPORT_DESCRIPTOR, *PIMAGE_IMPORT_DESCRIPTOR;", text, flags=re.S)
    text, n3 = re.subn(
        r"PDWORD\s+\*AddressOfFunctions;\s*PDWORD\s+\*AddressOfNames;\s*PWORD\s+\*AddressOfNameOrdinals;",
        "DWORD   AddressOfFunctions;\n"
        "    DWORD   AddressOfNames;\n"
        "    DWORD   AddressOfNameOrdinals;", text)
    if n1 != 1 or n2 != 1 or n3 != 1:
        sys.exit("overlay.py: winnt.h does not have the expected content (import and export tables)")
    return text


def fix_winuser(text):
    """Plain numbers for the standard icons and cursors in resource scripts."""
    pattern = re.compile(r"^#define (ID[IC]_\w+)(\s+)MAKEINTRESOURCE\((\d+)\)(.*)$", re.M)
    text, count = pattern.subn(
        lambda m: "#ifdef RC_INVOKED\n#define %s%s%s\n#else\n%s\n#endif"
        % (m.group(1), m.group(2), m.group(3), m.group(0)), text)
    if count < 10:
        sys.exit("overlay.py: winuser.h does not have the expected "
                 "content (%d icon and cursor numbers)" % count)
    return text


def fix_winbase(text):
    """SYSTEM_INFO with the member names of later SDK versions."""
    old = re.compile(r"typedef struct _SYSTEM_INFO \{\s*DWORD dwOemId;(.*?)DWORD dwReserved;\s*\} SYSTEM_INFO",
                     re.S)
    text, count = old.subn(
        lambda m: "typedef struct _SYSTEM_INFO {\n"
                  "    union {\n"
                  "        DWORD dwOemId;\n"
                  "        struct {\n"
                  "            WORD wProcessorArchitecture;\n"
                  "            WORD wReserved;\n"
                  "        };\n"
                  "    };" + m.group(1) +
                  "union {\n"
                  "        DWORD dwReserved;\n"
                  "        struct {\n"
                  "            WORD wProcessorLevel;\n"
                  "            WORD wProcessorRevision;\n"
                  "        };\n"
                  "    };\n"
                  "} SYSTEM_INFO", text)
    if count != 1:
        sys.exit("overlay.py: winbase.h does not have the expected content (SYSTEM_INFO)")
    return text


def fix_errno(text):
    """errno of the C runtime (the function _errno) sets the last error of
    the system: TlsGetValue in it clears the error code of GetLastError.
    The run-time library has __nt31_errno, which keeps that error code."""
    return re.sub(r"#define(\s+)errno(\s+)\(\*_errno\(\)\)",
                  r"extern int * __cdecl __nt31_errno(void);\n#define\1errno\2(*__nt31_errno())", text)


CTYPE_MACROS = re.compile(r"^#define is(alpha|upper|lower|digit|xdigit|space|punct|alnum|print|graph)\(_c\).*\n"
                          r"(?:#define is\w+\(_c\).*\n)*", re.M)


def fix_ctype(text):
    """The classification macros only for C: C++ calls the functions, as
    the C library of libc++ requires (libc++ 19 removed the macros in its
    own ctype.h)."""
    text, count = CTYPE_MACROS.subn(lambda m: "#ifndef __cplusplus\n" + m.group(0) + "#endif\n", text, count=1)
    if count != 1:
        sys.exit("overlay.py: ctype.h does not have the expected content (isalpha)")
    return text


def _insert_before(text, pattern, block, what):
    match = re.search(pattern, text, re.M)
    if not match:
        sys.exit("overlay.py: unexpected %s" % what)
    return text[:match.start()] + block + "\n" + text[match.start():]


def _fields(kind, names):
    return "".join("    %s %s;\n" % (kind, name) for name in names)


# The register save area of Windows NT for PowerPC, as RtlCaptureContext,
# the exception dispatcher and GetThreadContext use it.
PPC_CONTEXT = (
    "#if defined(_PPC_)\n"
    "#if !defined(RC_INVOKED)\n"
    "#define CONTEXT_CONTROL         0x00000001L\n"
    "#define CONTEXT_FLOATING_POINT  0x00000002L\n"
    "#define CONTEXT_INTEGER         0x00000004L\n"
    "#define CONTEXT_DEBUG_REGISTERS 0x00000008L\n"
    "#define CONTEXT_FULL (CONTEXT_CONTROL | CONTEXT_FLOATING_POINT | CONTEXT_INTEGER)\n"
    "#endif\n"
    "typedef struct _CONTEXT {\n"
    + _fields("double", ["Fpr%d" % i for i in range(32)] + ["Fpscr"])
    + _fields("DWORD", ["Gpr%d" % i for i in range(32)]
              + ["Cr", "Xer", "Msr", "Iar", "Lr", "Ctr", "ContextFlags", "Fill[3]"]
              + ["Dr%d" % i for i in range(8)])
    + "} CONTEXT, *PCONTEXT;\n"
    "typedef struct _STACK_FRAME_HEADER {\n"
    + _fields("DWORD", ["BackChain", "GlueSaved1", "GlueSaved2", "Reserved1", "Spare1", "Spare2"]
              + ["Parameter%d" % i for i in range(8)])
    + "} STACK_FRAME_HEADER, *PSTACK_FRAME_HEADER;\n"
    "VOID __jump_unwind(PVOID Fp, PVOID TargetPc);\n"
    "#endif\n")

# The jump buffer of setjmp for PowerPC: the nonvolatile registers.
PPC_JUMP_BUFFER = (
    "#if defined(_PPC_)\n"
    "#define _JBLEN  32\n"
    "#define _JBTYPE double\n"
    "typedef struct __JUMP_BUFFER {\n"
    + _fields("double", ["Fpr%d" % i for i in range(14, 32)])
    + _fields("unsigned long", ["Gpr1", "Gpr2"] + ["Gpr%d" % i for i in range(13, 32)]
              + ["Cr", "Iar", "Type"])
    + "} _JUMP_BUFFER;\n"
    "#endif\n")


def fix_ppc_winnt(text):
    """CONTEXT, STACK_FRAME_HEADER and __jump_unwind for PowerPC, in front
    of the MIPS part."""
    text = _insert_before(text, r"^#if defined\(_MIPS_\)\s*$", PPC_CONTEXT, "winnt.h")
    return text.replace("#if defined(_MIPS_) || defined(_ALPHA_)",
                        "#if defined(_MIPS_) || defined(_ALPHA_) || defined(_PPC_)", 1)


def fix_ppc_setjmp(text):
    """The jump buffer for PowerPC; setjmp is a function of the C runtime,
    as on MIPS."""
    return _insert_before(text, r"^#if defined\(_ALPHA_\)\s*$", PPC_JUMP_BUFFER, "setjmp.h")


# The Alpha setjmp of the C runtime stores 152 bytes (the nonvolatile
# registers), but setjmp.h of the SDK declares 16; later SDKs have 24.
ALPHA_JBLEN = re.compile(r"(#if defined\(_ALPHA_\)[^#]*)#define _JBLEN\s+2\b")


def fix_alpha_setjmp(text):
    return ALPHA_JBLEN.sub(r"\1#define _JBLEN  24", text, 1)


def fix_ppc_mips_parts(text):
    """Declarations of the MIPS part that PowerPC has as well."""
    return (text.replace("defined(_M_MRX000) || defined(_MIPS_) || defined(_ALPHA_)",
                         "defined(_M_MRX000) || defined(_MIPS_) || defined(_ALPHA_) || defined(_PPC_)")
            .replace("#elif   defined(_M_MRX000) || defined(_MIPS_)\n",
                     "#elif   defined(_M_MRX000) || defined(_MIPS_) || defined(_PPC_)\n"))


ALPHA_VA_LIST = re.compile(
    r"typedef struct \{\s*char \*a0;[^}]*\bint offset;[^}]*\} va_list;")


def fix_alpha_va_list(text):
    """Declares the va_list of Alpha as the built-in type of clang.

    The SDK headers declare the same structure ({char *a0; int offset;})
    as an unnamed type of their own, which conflicts with the va_list of
    clang's stdarg.h."""
    return ALPHA_VA_LIST.sub("typedef __builtin_va_list va_list;", text)


def generate(src, out):
    """Writes the corrected copies of the headers in src to out."""
    os.makedirs(out, exist_ok=True)
    with open(os.path.join(src, "winnt.h"), encoding="latin-1", newline="") as f:
        text = f.read()
    crlf = "\r\n" in text
    text = fix_ppc_winnt(fix_import_tables(fix_winnt(text.replace("\r\n", "\n"))))
    if crlf:
        text = text.replace("\n", "\r\n")
    with open(os.path.join(out, "winnt.h"), "w", encoding="latin-1", newline="") as f:
        f.write(text)

    with open(os.path.join(src, "winuser.h"), encoding="latin-1", newline="") as f:
        text = f.read()
    crlf = "\r\n" in text
    text = fix_winuser(text.replace("\r\n", "\n"))
    with open(os.path.join(out, "winuser.h"), "w", encoding="latin-1", newline="") as f:
        f.write(text.replace("\n", "\r\n") if crlf else text)

    with open(os.path.join(src, "winbase.h"), encoding="latin-1", newline="") as f:
        text = f.read()
    crlf = "\r\n" in text
    text = fix_const_parameters("winbase.h", fix_winbase(text.replace("\r\n", "\n")))
    with open(os.path.join(out, "winbase.h"), "w", encoding="latin-1", newline="") as f:
        f.write(text.replace("\n", "\r\n") if crlf else text)

    for directory in ("", "sys"):
        for name in sorted(os.listdir(os.path.join(src, directory))):
            path = os.path.join(src, directory, name)
            if not name.endswith(".h") or not os.path.isfile(path):
                continue
            if directory == "" and name in ("winnt.h", "winuser.h", "winbase.h"):
                continue
            with open(path, encoding="latin-1", newline="") as f:
                text = f.read()
            plain = text.replace("\r\n", "\n")
            with_wcsftime = fix_alpha_va_list(fix_const_parameters(
                name, fix_errno(fix_assert(fix_temporary_names(fix_wcsftime(plain))))))
            if directory == "":
                if name == "setjmp.h":
                    with_wcsftime = fix_alpha_setjmp(fix_ppc_setjmp(with_wcsftime))
                elif name in ("excpt.h", "float.h"):
                    with_wcsftime = fix_ppc_mips_parts(with_wcsftime)
                elif name == "ctype.h":
                    with_wcsftime = fix_ctype(with_wcsftime)
            if directory == "" and name == "wingdi.h":
                with_wcsftime = fix_devmode(with_wcsftime)
            if directory == "sys" and name == "utime.h":
                with_wcsftime = fix_utime(with_wcsftime)
            fixed = fix_oldnames(with_wcsftime)
            if fixed is None:
                if with_wcsftime == plain:
                    continue
                fixed = with_wcsftime
            os.makedirs(os.path.join(out, directory), exist_ok=True)
            with open(os.path.join(out, directory, name), "w", encoding="latin-1",
                      newline="") as f:
                f.write(fixed.replace("\n", "\r\n") if "\r\n" in text else fixed)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    generate(sys.argv[1], sys.argv[2])
