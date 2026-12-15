# Ninja for Windows NT 3.x

Ninja (<https://ninja-build.org>, release 1.13.2), the build system:
`ninja.exe`. The submodule `src` is the source of Ninja with small changes
for these systems (see [../../CHANGES.md](../../CHANGES.md)).

Build (see [../../README.md](../../README.md)):

```
cmake --build <ports build directory> --target ninja
```

The result is in `<build>/dist/ninja`, and an installer in
`<build>/dist/installers`. The installer can add its directory to the
`PATH` of the user (selected by default; the option is active at the next
logon).

## State

| System | Works |
| --- | --- |
| Windows NT 3.1, i386 and Alpha | parallel jobs, captured output of the commands, exit code of a failed command, no rebuild of up-to-date files |
| Windows NT 3.51, MIPS (RM300 with 2 processors, Magnum) and PowerPC | the same |
| Wine (i386) | the same |

The `exit` command of `cmd.exe` of Windows NT 3.x has no exit code: a
build rule with `cmd /c exit 3` does not fail.

## How it is done

- The CMake build of Ninja with the toolchain file of the SDK.
- Ninja reads the output of each command through a named pipe and an I/O
  completion port. Windows NT 3.5 and later have completion ports; on
  Windows NT 3.1 the Windows API layer (`winapi/`) gives the packets of
  the pipes.
- The load limit (`-l`) needs `GetSystemTimes`, which Windows NT 3.x does
  not have: it has no effect.
- No manifest: the linker of the toolchain cannot merge manifests yet.
  Its settings (UTF-8 code page, long paths) are for Windows 10.
