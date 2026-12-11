# CPython for Windows NT 3.x

CPython in the layout of the standard Windows build: `python.exe`,
`python313.dll`, extension modules (`.pyd`) and the standard library in
`python313.zip`. Submodule `src`: CPython 3.13.7 with the changes below;
zlib, libffi, OpenSSL, bzip2, XZ Utils, SQLite and Tcl/Tk from
`ports/libs`.

Build (see [../../README.md](../../README.md)):

```
cmake --build <ports build directory> --target python
```

The result is `<build>/dist/python` (copy it to the target system as it
is), and an installer in `<build>/dist/installers`.

The build first makes `_bootstrap_python` of the submodule for the build
host (with the C compiler and `make` of the host). It compiles the frozen
modules and the standard library, so the target does not have to, and its
bytecode always matches the source.

State:

- Windows NT 3.51 for MIPS: pip installs Django in a venv;
  `django-admin startproject`, `manage.py check` and `manage.py
  runserver` work (the start page in a browser). Tk and IDLE work
  (`results/python-tk-nt351-mips.png`, `results/idle-nt351-mips.png`).
- Windows NT 3.51 for PowerPC: the installer, `ctypes` (also a callback
  from `qsort`), `hashlib`, `sqlite3`, `zlib` and `json` work; `ctypes`
  uses the libffi target of `ports/libs/libffi/ppc_nt`.
- Windows NT 3.1 for Alpha: `ssl`, `sqlite3`, `ctypes` (with
  `ports/libs/libffi/alpha_nt`), `lzma`, `bz2` and `decimal` work.

What is in the program:

- All built-in modules of the standard Windows build (`math`, `_io`,
  `_winapi`, `winreg`, `msvcrt`, `mmap`, the `_sha*` family, ...), and
  those that the standard build has as DLLs: `_socket`, `select`,
  `unicodedata`, `pyexpat`, `_elementtree`, `_queue`, `zlib`, `_ssl`,
  `_hashlib`, `_ctypes`, `_bz2`, `_lzma`, `_sqlite3`, `_decimal`,
  `_zoneinfo`, `_multiprocessing`, `_overlapped`, `_asyncio`, `winsound`
  and `_tkinter` (with Tcl/Tk
  8.6 in `DLLs/` and `tcl/`, IDLE and `turtle`).
- Not included: `_uuid` (the `uuid` module works without it), `_wmi`.

The built-in modules are in `python313.dll`. The other ones are
extension modules (`.pyd`) in the directory `DLLs`, each with its own
address in the address space. This Python loads other extension modules
too: `hello_ext.c` is an example with its command line; link with
`libs/python313.lib` of the installation.

- An extension module needs `nt31_python.h` as its first header
  (`-include`), as the core does.
- `_ssl.pyd` and `_hashlib.pyd` each have their own copy of OpenSSL.
  `cacert.pem` beside `python.exe` has the CA certificates of Mozilla
  of 2026-09-25 in the form of curl.se (MPL 2.0), as in the curl port:
  `ssl` uses them together with the certificate store of the system,
  so TLS also works on Windows NT 3.x, which has no store.
  `os.urandom` uses the random generator of `winapi/` (the system
  generator of later systems; on Windows NT 3.x its own generator).
- All modules use the DLL C runtime (`crtdll.dll`) and thus share one
  heap and one set of files. Compile an extension module with
  `-fms-runtime-lib=dll` too.

How it is done:

- What CPython expects from Windows 8.1 and the Universal C runtime comes
  from the run-time library and from `winapi/` of the toolchain (headers
  and library): UTF-8 conversion, wide-character file names for the 1993
  runtime, the `PathCch` functions, waitable timers,
  `GetFileAttributesEx`, process attribute lists, and more. A function
  that the system cannot do fails with `ERROR_CALL_NOT_IMPLEMENTED`.
- `nt31_python.h` is included ahead of every CPython source file, and
  `nt31_python.c` is in each program and module. They have what only
  CPython needs: the application data directories of this Python, for
  ctypes callers that look `SHGetFolderPathW` up by name. All other
  functions of later systems that ctypes looks up by name come from the
  Windows API layer (`nt31_winapi_GetProcAddress`).
- The submodule changes CPython where a declaration is not enough
  (about 15 places, all under `MS_WINDOWS_NT3`): socket creation,
  the certificate store, `sys.winver`.
- `ctypes` uses libffi. For i386, libffi's own sources build as they
  are. For MIPS, `ports/libs/libffi/ffi_mips_o32.S` replaces libffi's assembly file,
  which is for ELF; it has function table entries so that exception
  handling can unwind through a foreign call.
- `nt31_venvlauncher.c` is the program that `venv` copies into an
  environment as `python.exe`.
- `pythonw.exe` is `python.exe` without a console. The installer makes
  the program item "IDLE" (`pythonw.exe -m idlelib`); `idlelib` is a
  directory in `Lib`, not in the zip file, as IDLE reads its
  configuration files and icons by path.
- `python.exe` and `pythonw.exe` have the icons of CPython
  (`python.rc`, `pythonw.rc`; the second icon of `pythonw.exe` is that of
  IDLE, for its program item). The submodule adds to these icons the
  32x32 and 16x16 images with 16 colours of earlier CPython versions,
  which the Program Manager of Windows NT 3.x shows.

Installation on the target: run the installer, or copy the directory
`dist/python`.

`pip` and `venv`: `python -m ensurepip` installs pip; after that,
`python -m pip` and `python -m venv` work as on other systems. These
things make that possible:

- pip's console output needs `ctypes` on Windows; that is why `_ctypes`
  is part of the program.
- pip asks the system for the application data directories with
  `SHGetFolderPathW`, which Windows NT 3.x does not have. For `ctypes`
  callers, `GetProcAddress` finds the function of the port
  (`nt31_python.c`), which gives each application data directory its
  own directory (the Windows API layer gives the home directory for all
  of them). The directories of the user are below the home directory
  `%HOMEDRIVE%%HOMEPATH%`.
- `CommonAppData\pip\pip.ini` in the directory of `python.exe` is
  pip's configuration for this
  Python and its environments. It selects pip's own CA list
  (`use-deprecated = legacy-certs`): the default is the certificate
  store of Windows, which Windows NT 3.x does not have.

- The programs `<name>.exe` that pip makes in `Scripts` (`pip.exe`, ...)
  are launchers of distlib with the script appended. distlib has only
  launchers for x86 and later systems: `site.py` imports
  `nt31_launchers.py`, which gives distlib (pip's copy and the package
  `distlib`) the launchers `Lib\nt31\t32.exe` and `w32.exe` of this
  port, built from the submodule `launcher` (simple_launcher, the source
  of the distlib launchers; without job objects on Windows NT 3.x and
  4.0). This also applies in a virtual environment and after
  `pip install -U pip`.
- `venv` writes `activate.bat` and `deactivate.bat` for the command
  processor of Windows NT 3.x (`Lib/venv/scripts/nt3`: no `for /f`, no
  code page 65001) on that system.

Limits:

- File names go to the 1993 runtime in the ANSI code page.
- `os.urandom` and `secrets` use OpenSSL's generator with the entropy
  source of `rand_nt31.c` of the OpenSSL port (an estimate, see there);
  without OpenSSL, a generator that is not cryptographic.
- A new process with a handle list gets all inheritable handles
  (`subprocess` with redirected streams).
- `time.sleep` uses a helper thread for each call.
- `asyncio` uses the selector event loop (`select`) by default: the
  proactor event loop needs Windows Sockets 2 and I/O completion ports.
  As on other Windows systems with that loop, it has no subprocesses
  and no pipes. In `_overlapped`, the functions that the system does not
  have (`AcceptEx`, `DisconnectEx`; overlapped datagrams) fail with an
  `OSError`.
