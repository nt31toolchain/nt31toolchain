#!/usr/bin/env python3
"""Converts an import library of the Windows NT 3.1 SDK into one that lld
links.

All members of such a library have the same name, so they are read by
position. Objects with code are corrected in place (_fix_object). The
import members (.idata$2 to .idata$6 without COMDATs) are replaced with an
import library of llvm-dlltool: lld mixes up their address tables when
hundreds of them come from one archive.
"""
import os
import re
import struct
import subprocess
import sys
import tempfile

# The program llvm-dlltool; nt31_sdk_import.py sets the path of the one in
# the SDK.
DLLTOOL = "llvm-dlltool"

IMAGE_FILE_MACHINE_R3000 = 0x0162
IMAGE_FILE_MACHINE_R4000 = 0x0166
IMAGE_FILE_MACHINE_POWERPC = 0x01F0
IMAGE_FILE_MACHINE_ALPHA = 0x0184
IMAGE_SCN_CNT_CODE = 0x00000020
IMAGE_SCN_CNT_INITIALIZED_DATA = 0x00000040
IMAGE_SCN_CNT_UNINITIALIZED_DATA = 0x00000080
IMAGE_SCN_MEM_EXECUTE = 0x20000000
IMAGE_SCN_MEM_READ = 0x40000000
IMAGE_SCN_MEM_WRITE = 0x80000000
IMAGE_SCN_TYPE_NO_PAD = 0x00000008
IMAGE_SCN_LNK_INFO = 0x00000200
IMAGE_SCN_LNK_REMOVE = 0x00000800
IMAGE_SCN_ALIGN_4BYTES = 0x00300000
IMAGE_SCN_ALIGN_16BYTES = 0x00500000
IMAGE_SCN_ALIGN_MASK = 0x00F00000


def _sections(member, base, nsec):
    secs = []
    for i in range(nsec):
        off = base + i * 40
        name, vsize, vaddr, rawsz, rawptr, relptr, lineptr, nrel, nline, schars = \
            struct.unpack_from("<8sIIIIIIHHI", member, off)
        secs.append(dict(hdr_off=off, name=name.rstrip(b"\x00"), vaddr=vaddr,
                          rawsz=rawsz, rawptr=rawptr, relptr=relptr, nrel=nrel,
                          schars=schars))
    return secs


def _symbols(member, symptr, nsyms):
    strtab_off = symptr + nsyms * 18
    syms = []
    off = symptr
    i = 0
    while i < nsyms:
        name8, value, secnum, typ, sclass, naux = struct.unpack_from(
            "<8sIhHBB", member, off)
        if name8[:4] == b"\x00\x00\x00\x00":
            strofs = struct.unpack_from("<I", name8, 4)[0]
            end = member.index(b"\x00", strtab_off + strofs)
            name = member[strtab_off + strofs:end].decode("ascii", "replace")
        else:
            name = name8.rstrip(b"\x00").decode("ascii", "replace")
        syms.append(dict(name=name, value=value, secnum=secnum, sclass=sclass))
        off += 18 * (1 + naux)
        i += 1 + naux
    return syms


def _header(member):
    if len(member) < 20:
        return None
    _, nsec, _, symptr, nsyms, opthdr, _ = struct.unpack_from("<HHIIIHH", member, 0)
    base = 20 + opthdr
    if base + nsec * 40 > len(member):
        return None
    return base, nsec, symptr, nsyms


def _classify_ppc(member, secs, symbols):
    """The import members of the Visual C++ 4.0 RISC libraries (PowerPC):
    a function has its glue code "..name", its descriptor "name" and the
    slot __imp_name; a data export has only the slot. An import by ordinal
    (wsock32.lib) has no name in .idata$6; its .idata$4 entry holds
    0x80000000 + the ordinal."""
    names = [s["name"] for s in secs]
    if b".idata$5" not in names or b".idata$4" not in names:
        return None
    imps = [s["name"][len("__imp_"):] for s in symbols
            if s["name"].startswith("__imp_") and s["sclass"] == 2 and s["secnum"] > 0]
    if len(imps) != 1:
        return None
    name = imps[0]
    if b".idata$6" not in names:
        lookup = secs[names.index(b".idata$4")]
        (entry,) = struct.unpack_from("<I", member, lookup["rawptr"])
        if not entry & 0x80000000:
            return None
        name = "%s @%d NONAME" % (name, entry & 0xFFFF)
    if b".text" in names:
        return ("function_thunk", name)
    return ("data_import", name)


def _classify(member, machine="i386"):
    """Return ("descriptor_head", dll_name), ("null", None),
    ("function_thunk", func_name), ("data_thunk", data_name),
    ("data_import", data_name) or ("object", None)."""
    hdr = _header(member)
    if hdr is None:
        return ("object", None)
    base, nsec, symptr, nsyms = hdr
    secs = _sections(member, base, nsec)
    names = [s["name"] for s in secs]
    if machine == "ppc" and names not in ([b".idata$2", b".idata$6"], [b".idata$5", b".idata$4"]):
        kind = _classify_ppc(member, secs, _symbols(member, symptr, nsyms))
        if kind:
            return kind

    if names == [b".idata$2", b".idata$6"]:
        s6 = secs[1]
        dll = member[s6["rawptr"]:s6["rawptr"] + s6["rawsz"]]
        dll = dll.split(b"\x00", 1)[0].decode("ascii", "replace")
        return ("descriptor_head", dll)
    if names == [b".idata$3"]:
        return ("null", None)
    if names == [b".idata$5", b".idata$4"]:
        return ("null", None)
    if names == [b".idata$6", b".idata$5", b".idata$4"]:
        for s in _symbols(member, symptr, nsyms):
            if s["name"].startswith("__imp_") and "NULL" not in s["name"]:
                name = s["name"][len("__imp_"):]
                # Only i386 decorates C names with an underscore; on the
                # other processors __imp___GetMainArgs is __GetMainArgs.
                if machine == "i386" and name.startswith("_"):
                    name = name[1:]
                return ("function_thunk", name)
        # A data export has no __imp_ symbol: its external symbol is the
        # address table slot in .idata$5.
        for s in _symbols(member, symptr, nsyms):
            if s["sclass"] == 2 and s["secnum"] == 2:
                name = s["name"]
                if machine == "i386" and name.startswith("_"):
                    name = name[1:]
                return ("data_thunk", name)
        return ("null", None)
    return ("object", None)


def _is_superseded_call_thunk(member, func_names, machine="i386"):
    """A "jmp [__imp_X]" thunk of a function that the import library of
    llvm-dlltool gives: it has the same symbol name."""
    hdr = _header(member)
    if hdr is None:
        return False
    base, nsec, symptr, nsyms = hdr
    secs = _sections(member, base, nsec)
    if {s["name"] for s in secs} != {b".text", b".debug$S"}:
        return False
    for s in _symbols(member, symptr, nsyms):
        name = s["name"]
        # Only i386 decorates C names with one extra leading underscore.
        if machine == "i386" and name.startswith("_"):
            name = name[1:]
        if name in func_names:
            return True
    return False


def _fix_object(member):
    # The objects have relocation offsets relative to the object, not to
    # the section (and the VirtualAddress of each section is the offset),
    # and code sections without MEM_EXECUTE and MEM_READ: the linker of the
    # SDK did not need them.
    hdr = _header(member)
    if hdr is None:
        return member
    base, nsec, symptr, nsyms = hdr
    if nsec == 0:
        return member

    sections = []
    for i in range(nsec):
        hdr_off = base + i * 40
        (sname, _, vaddr, _, _, relptr, _, nrel, _, schars) = struct.unpack_from(
            "<8sIIIIIIHHI", member, hdr_off
        )
        sections.append((hdr_off, vaddr, relptr, nrel, schars,
                         sname.rstrip(b"\x00")))

    buf = bytearray(member)

    # Some MIPS members are R3000 objects, which llvm does not read; the
    # code is the same.
    (machine,) = struct.unpack_from("<H", buf, 0)
    if machine == IMAGE_FILE_MACHINE_R3000:
        struct.pack_into("<H", buf, 0, IMAGE_FILE_MACHINE_R4000)
    is_mips = machine in (IMAGE_FILE_MACHINE_R3000, IMAGE_FILE_MACHINE_R4000)
    is_ppc = machine == IMAGE_FILE_MACHINE_POWERPC
    # Alpha has the same alignment rules as MIPS.
    is_risc = is_mips or machine == IMAGE_FILE_MACHINE_ALPHA

    for hdr_off, vaddr, relptr, nrel, schars, sname in sections:
        for r in range(nrel):
            reloc_off = relptr + r * 10
            (orig_reloc_vaddr,) = struct.unpack_from("<I", buf, reloc_off)
            struct.pack_into("<I", buf, reloc_off, orig_reloc_vaddr - vaddr)
        struct.pack_into("<I", buf, hdr_off + 12, 0)  # section VirtualAddress

        # Linker options of the Microsoft linker that lld does not accept in
        # a directive section ("-ignore:4078" in the C runtime of the
        # Windows NT 3.51 SDK) become spaces.
        if sname == b".drectve":
            (size, rawptr) = struct.unpack_from("<II", buf, hdr_off + 16)
            text = bytes(buf[rawptr:rawptr + size])
            cleaned = re.sub(rb"[-/]ignore:\S*", lambda m: b" " * len(m.group(0)), text, flags=re.I)
            buf[rawptr:rawptr + size] = cleaned

        # The PowerPC objects of Visual C++ 4.0 have CodeView 4 debug
        # information, which lld does not read: it gave a warning for each.
        if is_ppc and sname == b".debug$S":
            struct.pack_into("<I", buf, hdr_off + 36, schars | IMAGE_SCN_LNK_REMOVE)
            continue
        if schars & IMAGE_SCN_CNT_CODE:
            schars |= IMAGE_SCN_MEM_EXECUTE | IMAGE_SCN_MEM_READ
            struct.pack_into("<I", buf, hdr_off + 36, schars)  # Characteristics

        # Data sections without MEM_READ and MEM_WRITE as well. Read-only
        # tables stay read-only: lld merges .pdata only with the same
        # permissions, and registers only its own .pdata.
        if schars & (IMAGE_SCN_CNT_INITIALIZED_DATA | IMAGE_SCN_CNT_UNINITIALIZED_DATA):
            if sname.split(b"$")[0] in (b".pdata", b".xdata", b".rdata"):
                schars = (schars | IMAGE_SCN_MEM_READ) & ~IMAGE_SCN_MEM_WRITE
            elif not schars & (IMAGE_SCN_MEM_READ | IMAGE_SCN_MEM_WRITE):
                schars |= IMAGE_SCN_MEM_READ | IMAGE_SCN_MEM_WRITE
            struct.pack_into("<I", buf, hdr_off + 36, schars)  # Characteristics

        # The objects have no alignment flags, which lld takes as byte
        # alignment; on MIPS and Alpha unaligned data faults. Tables that the
        # linker concatenates get the pointer alignment (no padding between
        # entries).
        if is_risc and not schars & (IMAGE_SCN_ALIGN_MASK | IMAGE_SCN_LNK_INFO
                                     | IMAGE_SCN_LNK_REMOVE):
            if (schars & IMAGE_SCN_TYPE_NO_PAD or sname.split(b"$")[0]
                    not in (b".text", b".data", b".rdata", b".bss")):
                schars = (schars & ~IMAGE_SCN_TYPE_NO_PAD) | IMAGE_SCN_ALIGN_4BYTES
            else:
                schars |= IMAGE_SCN_ALIGN_16BYTES
            struct.pack_into("<I", buf, hdr_off + 36, schars)  # Characteristics

    # .bf/.lf/.ef and .file symbols (line numbers of the old debug format)
    # are in section 0 or -2, which lld rejects or discards although
    # relocations refer to them: they move to section 1 (.text).
    IMAGE_SYM_CLASS_FUNCTION = 101
    IMAGE_SYM_CLASS_FILE = 103
    off = symptr
    i = 0
    while i < nsyms:
        _, _, secnum, _, sclass, naux = struct.unpack_from("<8sIhHBB", buf, off)
        if sclass in (IMAGE_SYM_CLASS_FUNCTION, IMAGE_SYM_CLASS_FILE) and (
            secnum == 0 or secnum == -2
        ):
            struct.pack_into("<h", buf, off + 12, 1)
        off += 18 * (1 + naux)
        i += 1 + naux

    return bytes(buf)


# The static C runtime (libcmt.lib) has one start-up member for programs
# with main, one for programs with WinMain and one for DLLs, and each one
# defines the same _amsg_exit and _aexit_rtn. The linker of the SDK took the
# entry point first and so only one of them; lld-link takes the entry point
# last, after code that needs _amsg_exit has loaded the member for main, and
# then has both. The members for WinMain and DLLs get other names for their
# copies; the member for main gives them to all programs.
CONSOLE_ENTRIES = {"_mainCRTStartup", "mainCRTStartup"}
OTHER_ENTRIES = {"_WinMainCRTStartup", "WinMainCRTStartup", "__DllMainCRTStartup@12", "_DllMainCRTStartup"}


def _symbol_entries(member):
    """(offset of the entry, name, value, section, storage class) of each
    symbol of an object."""
    hdr = _header(member)
    if hdr is None:
        return []
    _, _, symptr, nsyms = hdr
    strtab = symptr + nsyms * 18
    entries = []
    off, i = symptr, 0
    while i < nsyms:
        name8, value, secnum, _, sclass, naux = struct.unpack_from("<8sIhHBB", member, off)
        if name8[:4] == b"\x00\x00\x00\x00":
            start = strtab + struct.unpack_from("<I", name8, 4)[0]
            name = member[start:member.index(b"\x00", start)].decode("ascii", "replace")
        else:
            name = name8.rstrip(b"\x00").decode("ascii", "replace")
        entries.append((off, name, value, secnum, sclass))
        off += 18 * (1 + naux)
        i += 1 + naux
    return entries


def _external_definitions(member):
    return {name: (off, value, secnum) for off, name, value, secnum, sclass in _symbol_entries(member)
            if sclass == 2 and secnum > 0}


# Alpha relocations whose symbol field is not a symbol index: ABSOLUTE,
# PAIR and MATCH (a displacement).
ALPHA_NO_SYMBOL_RELOCATIONS = (0, 12, 13)


def _definition_bytes(member, value, secnum):
    """The bytes of a definition (to the next symbol of its section) with
    the places of relocations cleared, and the names of the relocation
    targets (or the field, for a relocation without a symbol): equal for
    two copies of the same code at other offsets."""
    base, nsec, symptr, nsyms = _header(member)
    sec = _sections(member, base, nsec)[secnum - 1]
    entries = _symbol_entries(member)
    ends = sorted(v for _, _, v, n, _ in entries if n == secnum and v > value)
    end = ends[0] if ends else sec["rawsz"]
    data = bytearray(member[sec["rawptr"] + value:sec["rawptr"] + end])
    names = {}
    for off, name, _, _, _ in entries:
        names[(off - symptr) // 18] = name
    targets = []
    for r in range(sec["nrel"]):
        offset, symbol, kind = struct.unpack_from("<IIH", member, sec["relptr"] + 10 * r)
        if value <= offset < end:
            for k in range(offset - value, min(offset - value + 4, len(data))):
                data[k] = 0
            if (struct.unpack_from("<H", member, 0)[0] == IMAGE_FILE_MACHINE_ALPHA
                    and kind in ALPHA_NO_SYMBOL_RELOCATIONS):
                targets.append((offset - value, kind, "#%d" % symbol))
            else:
                targets.append((offset - value, kind, names.get(symbol, "")))
    return bytes(data), sorted(targets)


def _rename_symbol(member, entry_off, name):
    """Changes the last character of a symbol name to "$" (same length)."""
    buf = bytearray(member)
    hdr = _header(buf)
    strtab = hdr[2] + hdr[3] * 18
    if buf[entry_off:entry_off + 4] == b"\x00\x00\x00\x00":
        start = strtab + struct.unpack_from("<I", buf, entry_off + 4)[0]
        buf[start + len(name) - 1] = ord("$")
    else:
        buf[entry_off + len(name) - 1] = ord("$")
    return bytes(buf)


def _plain_definitions(member):
    """The external definitions of a member outside COMDAT sections (the
    linker takes one copy of a COMDAT)."""
    base, nsec, _, _ = _header(member)
    definitions = {}
    for name, (off, value, secnum) in _external_definitions(member).items():
        characteristics, = struct.unpack_from("<I", member, base + 40 * (secnum - 1) + 36)
        if not characteristics & 0x1000:
            definitions[name] = (off, value, secnum)
    return definitions


def _private_library_duplicates(members):
    """Gives the copy of a function a private name in a member that defines
    other functions too, if another member defines that function alone
    (strcpy in the member of strcat of the C runtime for Alpha): the linker
    of the SDK took the first definition, lld reports a duplicate. The
    member reaches its copy through the symbol index, which stays."""
    definitions = [_plain_definitions(m) for m in members]
    alone = {name for d in definitions if len(d) == 1 for name in d}
    members = list(members)
    for i, d in enumerate(definitions):
        if len(d) > 1:
            for name in sorted(d.keys() & alone):
                members[i] = _rename_symbol(members[i], d[name][0], name)
    return members


STARTUP_ENTRIES = {"_mainCRTStartup", "mainCRTStartup", "_WinMainCRTStartup", "WinMainCRTStartup"}
# The data of the start-up code that the toolchain has too
# (nt31_crtdll_startup.c): the C++ initializer table and the TLS directory.
STARTUP_DATA = {"__xc_a", "__xc_z", "_tls_start", "_tls_end", "__xl_a", "__xl_z", "_tls_index", "_tls_used"}


def _is_startup(member):
    return (_header(member) is not None and member[:4] != b"\x00\x00\xff\xff"
            and bool(STARTUP_ENTRIES & _external_definitions(member).keys()))


def startup_runs_cxx_initializers(path):
    """Whether the start-up code of programs in a library names the C++
    initializer table (__xc_a). That of crtdll.lib of the Windows NT 3.1 SDK
    for Alpha does not: that SDK has no C++ compiler."""
    for member in _raw_members(path):
        if _is_startup(member) and any(sclass == 2 and secnum == 0 and name.lstrip("_") == "xc_a"
                                       for _, name, _, secnum, sclass in _symbol_entries(member)):
            return True
    return False


def _private_startup_duplicates(members):
    """Renames the copies of the definitions that the start-up members for
    WinMain and DLLs share with the one for main; they must be identical."""
    definitions = [_external_definitions(m) for m in members]
    console = [i for i, d in enumerate(definitions) if CONSOLE_ENTRIES & d.keys()]
    others = [i for i, d in enumerate(definitions) if OTHER_ENTRIES & d.keys()]
    if len(console) != 1 or not others:
        return members
    main = console[0]
    members = list(members)
    for i in others:
        shared = sorted((definitions[i].keys() & definitions[main].keys()) - CONSOLE_ENTRIES - OTHER_ENTRIES)
        for name in shared:
            _, value, secnum = definitions[i][name]
            _, main_value, main_secnum = definitions[main][name]
            if _definition_bytes(members[i], value, secnum) != _definition_bytes(members[main], main_value,
                                                                                   main_secnum):
                raise SystemExit("convert_lib.py: the start-up members define %s differently" % name)
        # Names can share their bytes in the string table (".._amsg_exit"
        # ends with "_amsg_exit"): rename after all comparisons.
        for name in shared:
            members[i] = _rename_symbol(members[i], definitions[i][name][0], name)
    return members


def _raw_members(path):
    with open(path, "rb") as f:
        data = f.read()
    if data[:8] != b"!<arch>\n":
        raise ValueError(f"{path}: not an ar archive")
    off = 8
    members = []
    while off + 60 <= len(data):
        header = data[off:off + 60]
        name_field = header[0:16].decode("ascii", "replace").rstrip()
        size_field = header[48:58].decode("ascii", "replace")
        size = int("".join(c for c in size_field if c.isdigit()))
        member = data[off + 60:off + 60 + size]
        # "/" is the archive symbol table, "//" the GNU long-name
        # table. Neither is a real object; everything else is.
        if name_field not in ("/", "//"):
            members.append(member)
        off += 60 + size
        if off % 2:
            off += 1  # members are padded to an even offset
    return members


def _generate_import_lib(dll_name, func_names, data_names, outdir,
                         start_count, machine, data_imports=()):
    workdir = tempfile.mkdtemp()
    try:
        def_path = os.path.join(workdir, "gen.def")
        lib_path = os.path.join(workdir, "gen.lib")
        with open(def_path, "w") as f:
            f.write(f"LIBRARY {dll_name}\nEXPORTS\n")
            for name in func_names:
                f.write(f"{name}\n")
            # CONSTANT makes the plain name an alias of the import address
            # table slot, which is what the old data thunks provided.
            for name in data_names:
                f.write(f"{name} CONSTANT\n")
            # Only the __imp_ slot, as in the original library.
            for name in data_imports:
                f.write(f"{name} DATA\n")
        # -k (truncate leading underscore / strip decoration) is an
        # i386-only convention; MIPS symbol names are never decorated
        # this way, so passing -k there would wrongly mangle them.
        dlltool_args = [DLLTOOL, "-d", def_path, "-l", lib_path,
                        "-D", dll_name, "-m", machine]
        if machine == "i386":
            dlltool_args.insert(1, "-k")
        subprocess.run(dlltool_args, check=True, capture_output=True)
        count = start_count
        for member in _raw_members(lib_path):
            count += 1
            with open(os.path.join(outdir, f"member_{count:05d}.obj"), "wb") as out:
                out.write(member)
        return count
    finally:
        for f in os.listdir(workdir):
            os.remove(os.path.join(workdir, f))
        os.rmdir(workdir)


def _collect(members, machine):
    dll_name = None
    func_names = []
    data_names = []
    data_imports = []
    kept = []
    for member in members:
        kind, value = _classify(member, machine)
        if kind == "descriptor_head":
            dll_name = value
        elif kind == "function_thunk":
            func_names.append(value)
        elif kind == "data_thunk":
            data_names.append(value)
        elif kind == "data_import":
            data_imports.append(value)
        elif kind == "null":
            pass
        else:
            kept.append(member)
    return dll_name, func_names, data_names, data_imports, kept


def import_names(path, machine):
    """The DLL name and the function, data (CONSTANT) and data (DATA)
    imports of an import library."""
    dll_name, func_names, data_names, data_imports, _ = _collect(_raw_members(path), machine)
    return dll_name, func_names, data_names, data_imports


def generate(dll_name, func_names, data_names, outdir, machine, data_imports=()):
    """Writes the members of a new import library to outdir."""
    os.makedirs(outdir, exist_ok=True)
    return _generate_import_lib(dll_name, func_names, data_names, outdir, 0, machine, data_imports)


def convert_object(path, target):
    """Converts a single object file (binmode.obj, setargv.obj, ...) as the
    members of a library."""
    with open(path, "rb") as f:
        data = f.read()
    with open(target, "wb") as f:
        f.write(_fix_object(data))


def objects(path, outdir, machine):
    """Writes the members of a library that are not a part of an import
    (for example the start-up code in crtdll.lib) to outdir, converted as
    split does; returns their paths."""
    os.makedirs(outdir, exist_ok=True)
    dll_name, func_names, _, _, kept = _collect(_raw_members(path), machine)
    if func_names:
        kept = [m for m in kept if not _is_superseded_call_thunk(m, set(func_names), machine)]
    paths = []
    for index, member in enumerate(kept, 1):
        paths.append(os.path.join(outdir, "object_%05d.obj" % index))
        with open(paths[-1], "wb") as out:
            out.write(_fix_object(member))
    return paths


MACHINES = {0x014C: "i386", 0x0162: "mips", 0x0166: "mips", 0x01F0: "ppc", 0x0184: "alpha"}


def library_machine(path):
    """The architecture of the first object member of a library (i386,
    mips, ppc), or None."""
    for member in _raw_members(path):
        if member[:4] == b"\x00\x00\xff\xff":
            value = int.from_bytes(member[6:8], "little")
        else:
            value = int.from_bytes(member[0:2], "little")
        if value in MACHINES:
            return MACHINES[value]
    return None


def split(path, outdir, machine="i386", without_startup=False):
    """without_startup: leave out the start-up code of programs and its
    data, which the toolchain then gives."""
    os.makedirs(outdir, exist_ok=True)
    dll_name, func_names, data_names, data_imports, kept = _collect(_raw_members(path), machine)
    if without_startup:
        kept = [m for m in kept if not _is_startup(m) and not (
            _header(m) is not None and m[:4] != b"\x00\x00\xff\xff"
            and STARTUP_DATA & _external_definitions(m).keys())]

    func_name_set = set(func_names)
    if func_name_set:
        kept = [m for m in kept
                if not _is_superseded_call_thunk(m, func_name_set, machine)]

    count = 0
    for member in _private_library_duplicates(_private_startup_duplicates([_fix_object(m) for m in kept])):
        count += 1
        with open(os.path.join(outdir, f"member_{count:05d}.obj"), "wb") as out:
            out.write(member)

    if dll_name and (func_names or data_names or data_imports):
        count = _generate_import_lib(dll_name, func_names, data_names, outdir,
                                     count, machine, data_imports)

    return count


if __name__ == "__main__":
    lib_path, out_dir = sys.argv[1], sys.argv[2]
    machine = sys.argv[3] if len(sys.argv) > 3 else "i386"
    print(split(lib_path, out_dir, machine))
