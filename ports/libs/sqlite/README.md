# SQLite for Windows NT 3.x

SQLite 3.45.1 from the unchanged source (submodule `src`). The build of
SQLite makes the one-file form (`sqlite3.c`, `shell.c`) on the build host;
`CMakeLists.txt` in this directory builds from it:

- `lib/sqlite3.lib`, a static library with the file system layer of
  SQLite for Windows (`os_win.c`): file locks, shared memory (WAL mode),
  memory-mapped files. Options: thread-safe, FTS4, FTS5, R-Tree, the math
  functions, column metadata.
- `bin/sqlite3.exe`, the command-line shell.
- `sqltest.exe`, a small test program.

SQLite uses functions of later systems; they come from `winapi/`, so a
program with the library links `nt31_winapi.lib` too (CMake:
`nt31::winapi`).

Tested: tables, indexes, FTS5, JSON functions, a recursive query, WAL mode
and `integrity_check` with `sqlite3.exe` under Wine (i686).

An earlier state of this port had its own small file layer
(`SQLITE_OS_OTHER`, no locks, no WAL). The layer of SQLite itself works
since the libraries of the toolchain have what it needs; it showed one
defect of the run-time headers (the calling convention of the inline
`Interlocked...` functions), which is corrected.
