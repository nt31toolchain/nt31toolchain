# Tools

Helpers for the development of the toolchain. They are not a part of an
installation.

| Path | Function |
| --- | --- |
| `test-launcher-wine.sh`, `test-launcher-ssh.sh` | Launchers for the tests; see `tests/README.md`. |
| `api_coverage.py` | Makes `docs/api-coverage.md` (target `api-coverage`, see `docs/building.md`). |
| `make_icon.py` | Makes `cmake/nt31-toolchain.ico`, the icon of the installer for Windows hosts, from `docs/nt31-toolchain-icon.svg`. Run it after a change of the SVG file; it needs CairoSVG and Pillow. |
| `target/quiet.c` | `quiet <command line>` runs a program on the target system without the error boxes of the system. A program that stops with an unhandled exception then ends with the exception code; without this, a box waits for a key on the console. |
| `target/runlist.c` | `runlist <list> [seconds]` runs the commands of a list file (`<name><TAB><command>` on each line) with a time limit for each. |
| `target/dbgrun.c` | `dbgrun <command line>` runs a program under the debug interface and reports an unhandled exception with module offsets and the words of the stack that are code addresses; look them up in a linker map (`-Wl,/map:<file>`). `DBGRUN_SNAPSHOT=<seconds>` also prints the stack of each thread of a program that still runs after that time. On x86, `DBGRUN_WATCH=<hex address>` reports each write to 4 bytes at that address, with the new value and the stack. `DBGRUN_FIRST=<hex code>` also reports each first-chance exception with that code. `DBGRUN_DLLS=1` prints each loaded DLL and the exit code (a failed DLL initialization, 0xc0000142). Under a debugger the system does not call the filter of `SetUnhandledExceptionFilter`: on Alpha the IEEE completion of the run-time library does not work under `dbgrun`. |
| `target/pagef.c` | `pagef <file> <minimum MB> <maximum MB>` adds a paging file to the running system, for a test system with little memory. |

Build a target tool with the installed SDK, for example:

```
mipsel-windows-msvc-clang tools/target/dbgrun.c -o dbgrun.exe
```
