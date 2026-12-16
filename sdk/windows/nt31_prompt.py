"""Opens a command prompt for one target processor of the NT 3.1 Toolchain:
the programs of the installation, and Ninja, CMake and NMake if they are
there, in PATH, and the variables for CMake, Meson and makefiles. The items of
the toolchain group start it (program_items.py of the SDK import).

Usage: python nt31_prompt.py <i686|mipsel|powerpcle|alpha>
"""
import ctypes
import os
import shutil
import signal
import subprocess
import sys
import winreg

# target: triple, processor, library directory of msdk, oldest system, the
# sources of the static C runtime if the NT 3.1 SDK does not give it.
TARGETS = {
    "i686": ("i686-pc-windows-msvc", "Intel 386", "i386", "Windows NT 3.1", None),
    "mipsel": ("mipsel-windows-msvc", "MIPS R4000", "mips", "Windows NT 3.1", None),
    "powerpcle": ("powerpcle-windows-msvc", "PowerPC", "ppc", "Windows NT 3.5",
                  "the Win32 SDK for Windows NT 3.51 or Visual C++ 4.0 for PowerPC"),
    "alpha": ("alpha-windows-msvc", "Alpha AXP", "alpha", "Windows NT 3.1", "the Windows NT 3.1 SDK for Alpha AXP"),
}
# <prefix>\share\nt31\nt31_prompt.py
PREFIX = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))


def registry_value(root, path, name):
    try:
        with winreg.OpenKey(root, path) as key:
            return winreg.QueryValueEx(key, name)[0]
    except OSError:
        return None


def program_directory(program, candidates):
    """The directory of a program: from PATH, else the first candidate
    directory that has it, or None."""
    found = shutil.which(program)
    if found:
        return os.path.dirname(found)
    for directory in candidates:
        if directory and os.path.isfile(os.path.join(directory, program)):
            return directory
    return None


def port_directories(name, subdirectory):
    """The installation directory of a port (its installer writes it into
    the registry)."""
    for root in (winreg.HKEY_LOCAL_MACHINE, winreg.HKEY_CURRENT_USER):
        directory = registry_value(root, "Software\\NT 3.x ports\\" + name, "InstallDir")
        if directory:
            yield os.path.join(directory, subdirectory)


def nmake_directories():
    """Where Visual C++ and the Microsoft SDKs of the import have NMake."""
    # Visual C++ 4.0, and 1.x and 2.x.
    for root, path, name in ((winreg.HKEY_LOCAL_MACHINE, "Software\\Microsoft\\Developer\\Directories", "Install Dirs"),
                             (winreg.HKEY_CURRENT_USER, "Software\\Microsoft\\Developer\\Directories", "Install Dirs"),
                             (winreg.HKEY_CURRENT_USER, "Software\\Microsoft\\Visual C++", "Path32Bit1")):
        value = registry_value(root, path, name)
        if value:
            yield from value.split(";")
    try:
        with open(os.path.join(PREFIX, "msdk", "SOURCES")) as f:
            for root in f:
                yield os.path.join(root.strip(), "bin")
    except OSError:
        pass


def c_runtime(arch, static_sources):
    lib = os.path.join(PREFIX, "msdk", "lib", arch)
    if not os.path.isfile(os.path.join(lib, "crtdll.lib")):
        return "none: import the Windows NT 3.1 SDK (item Import SDKs)"
    if os.path.isfile(os.path.join(lib, "libcmt.lib")):
        return "crtdll.dll (default of CMake), static libcmt (default of clang)"
    return "crtdll.dll only; the static libcmt needs %s" % static_sources


def main():
    if len(sys.argv) != 2 or sys.argv[1] not in TARGETS:
        sys.exit(__doc__)
    target = sys.argv[1]
    triple, processor, arch, system, static_sources = TARGETS[target]
    ninja = program_directory("ninja.exe", port_directories("Ninja", ""))
    cmake = program_directory("cmake.exe", port_directories("CMake", "bin"))
    nmake = program_directory("nmake.exe", nmake_directories())
    environment = os.environ
    path = [os.path.join(PREFIX, "bin")] + [directory for directory in (ninja, cmake, nmake) if directory]
    environment["PATH"] = ";".join(path + [environment.get("PATH", "")])
    environment["NT31_SDK"] = PREFIX
    environment["NT31_TARGET"] = target
    environment["NT31_TRIPLE"] = triple
    environment["CMAKE_TOOLCHAIN_FILE"] = os.path.join(PREFIX, "share", "nt31", "cmake", "nt31-%s.cmake" % target)
    environment["NT31_MESON_CROSS_FILE"] = os.path.join(PREFIX, "share", "nt31", "meson", "nt31-%s.ini" % arch)
    if ninja:
        environment["CMAKE_GENERATOR"] = "Ninja"
    elif nmake:
        environment["CMAKE_GENERATOR"] = "NMake Makefiles"
    environment["CC"] = "clang --target=" + triple
    environment["CXX"] = "clang++ --target=" + triple
    environment["AR"] = "llvm-ar"
    environment["RC"] = "llvm-rc"

    try:
        with open(os.path.join(PREFIX, "share", "nt31", "VERSION")) as f:
            version = f.readline().strip()
    except OSError:
        version = ""
    ctypes.windll.kernel32.SetConsoleTitleW("NT 3.1 Toolchain: %s" % processor)
    tools = ["clang", "lld"] + [name for name, found in (("CMake", cmake), ("Ninja", ninja), ("NMake", nmake))
                                if found]
    lines = [
        ("NT 3.1 Toolchain %s" % version).strip(),
        "Target arch  %s (%s)" % (processor, triple),
        "Target OS    %s and later" % system,
        "C runtime    %s" % c_runtime(arch, static_sources),
        "Tools        %s" % ", ".join(tools),
        "",
        "Examples     %CC% hello.c -o hello.exe",
    ]
    if cmake:
        lines += ["             cmake -S %NT31_SDK%\\share\\nt31\\examples\\hello -B hello",
                  "             cmake --build hello"]
    print("\n".join(lines) + "\n", flush=True)
    # The Program Manager starts the prompt in the directory of python.exe.
    home = environment.get("HOMEDRIVE", "") + environment.get("HOMEPATH", "")
    if home and os.path.isdir(home):
        os.chdir(home)
    # Ctrl+C is for the programs in the prompt.
    signal.signal(signal.SIGINT, signal.SIG_IGN)
    sys.exit(subprocess.call([environment.get("COMSPEC", "cmd.exe")]))


if __name__ == "__main__":
    main()
