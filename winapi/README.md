# Windows API layer: `winapi`

The SDK of this toolchain is that of Windows NT 3.1 (1993). Programs of
today expect the headers and the functions of Windows 95 and later
systems. This directory adds them, for programs that run on Windows
NT 3.x:

- `include/`: headers with the names of later SDK versions (`commctrl.h`,
  `shlobj.h`, `shellapi.h`, `shlwapi.h`, `uxtheme.h`, `dwmapi.h`, the COM
  headers, ...). `windows.h` of this directory includes the SDK header and
  then adds the declarations of later versions.
- `api/*.txt`: one line for each function that the layer looks up in the
  system at run time, with the result for a system that does not have it.
  `gen_shims.py` makes the code.
- `src/`: functions with own code (monitors, special folders, path
  functions of `shlwapi`, glyph index functions, random numbers).

The run-time library (`runtime/`) does the same for the functions that
libc++ and almost every C program need (threads, files, sockets, UTF-8);
those are always present. This layer is optional.

[docs/api-coverage.md](../docs/api-coverage.md) lists the functions that
are available and those that are not, with a percentage for each later
Windows version.

## Use

With CMake and a toolchain file of the SDK:

```cmake
include(NT31WinAPI)
target_link_libraries(app PRIVATE nt31::winapi)
```

Without CMake:

```
clang -isystem <prefix>/include/nt31/winapi app.c -o app.exe \
  -fms-runtime-lib=dll -lnt31_winapi -ladvapi32 -luser32 -lgdi32
```

- The headers of the layer must be ahead of the SDK headers (`-isystem`
  or `-I`).
- The layer is built for the DLL C runtime (`crtdll.dll`).
- The compiler of the toolchain predefines `__NT31_SDK__`, for source
  changes of a port (`#ifdef __NT31_SDK__`); the layer itself does not
  need it.
- A build definition that names `shlwapi.lib` (or `userenv`, `imm32`,
  `bcrypt`, `crypt32`, `setupapi`, `cfgmgr32`) finds an import library
  without imports in `<prefix>/lib/nt31/<triple>/winapi`: the functions
  are in `nt31_winapi.lib`.

## How a function works

A program has no import that Windows NT 3.1 does not have: it loads on
each version. A function `Name` of a later system is the function
`nt31_Name` of the layer, and a macro gives it its name:

```c
#define GetMonitorInfoW nt31_GetMonitorInfoW
```

There are three kinds:

| Kind | Example | On Windows NT 3.x |
| --- | --- | --- |
| Looked up, with a result | `IsDebuggerPresent` → `FALSE` | The fixed result is a correct answer. |
| Looked up, not available | `CreateIoCompletionPort` | Fails with `ERROR_CALL_NOT_IMPLEMENTED` (or `E_NOTIMPL`). The program must have another way. |
| Own code | `SHGetFolderPathW`, `PathCombineW` | Does its work with the functions that the system has. |

A function that is looked up calls the function of the system if the
system has it: the same program uses the real function on Windows NT 4.0
or Windows 10.

Some functions of Windows NT 3.1 also have a wrapper for arguments of
later systems: `LoadLibraryEx` and `CreateProcess` remove the flags that
Windows NT 3.x does not know, and the functions that create or open a
named mutex, event, semaphore or file mapping remove the object
namespace `Local\` or `Global\` from the name before Windows 2000.
`GetEnvironmentVariable` sets `ERROR_ENVVAR_NOT_FOUND` for a missing
variable, which Windows NT 3.x does not do. Before Windows NT 4.0,
`SHBrowseForFolder` shows a folder dialog of the layer
(`nt31_winapi_browse.c`); `SHGetPathFromIDList` reads its result.

With a `comctl32.dll` older than version 4.70 (Windows NT 3.x, Windows
NT 4.0 without Internet Explorer 3), `InitCommonControls`,
`InitCommonControlsEx` and `CreateToolbarEx` add what later versions have
(`nt31_winapi_comctl.c`): an extended combo box (`ComboBoxEx32`) drawn as
a combo box of Windows NT 3.x, and toolbars that take image lists, text
pointers of buttons and the Unicode messages. A newer `comctl32.dll`
gives its own controls.

## Add a function

1. **A function that a later system has, with a simple answer for a system
   without it.** Add a line to the table of its library in `api/`:

   ```
   kernel32 | BOOL | IsWow64Process | HANDLE process, PBOOL result | *result = FALSE; TRUE
   ```

   The fields: DLL, result type, name, parameters, fallback. The fallback
   is a list of C statements; the last one is the result. `error(N)` sets
   the last error. `kernel32@4` uses the function of the system only from
   major version 4 on (for an export that an older system has but that
   does not work there). A pair `NameA` and `NameW` also gets the macro
   `Name`. The head of `gen_shims.py` has the full description.

2. **A function with own code.** Write `nt31_<Name>` in a file of `src/`
   (new file: add it to `CMakeLists.txt`), declare it in the header that
   later SDK versions use for it, and add `#define <Name> nt31_<Name>`.
   The fallback of a table line can call such a function.

3. **A type, a constant or a message.** Add it to the header of later SDK
   versions, in `#ifndef` if the SDK of a later Windows NT 3.x version
   could have it. `nt31_winapi_win.h` (kernel), `nt31_winapi_user.h`
   (windows and messages) and `nt31_winapi_gui.h` (GDI) have what later
   versions declare in `<windows.h>`.

4. **A new table.** Add it to the list `tables` in `CMakeLists.txt`, with
   the header that has the types of its parameters.

Then build the target `winapi` of the top-level build, and make the
overview again (target `api-coverage`, see
[docs/building.md](../docs/building.md)).

Rules:

- A function must not report success for work that it did not do. If the
  system cannot do it, the function fails with the error code that the
  documentation of Microsoft gives for "not supported".
- No import of a function that Windows NT 3.1 does not have. Look it up
  (`GetProcAddress`), as the generated code does.
- Test on Windows NT 3.51, and on a later system if the function is
  looked up: there the function of the system runs.

## Limits

- The layer is not a complete Windows 95 SDK: it has the functions that
  the ports use. The overview gives the numbers.
- COM: the functions of `ole32.dll` are looked up at run time. Windows
  NT 3.51 has OLE 2; a system without it gives "class not registered".
  The classes of later shells (file dialogs, task bar, ...) do not
  exist: `CoCreateInstance` fails for them, and the interfaces are only
  declared so that sources compile.
- The controls of `comctl32.dll` of Windows 95 and Internet Explorer 4
  (list view, tree view, toolbar, rebar, property sheets, ...) are
  declared. Windows NT 3.51 has a `comctl32.dll` with the controls of
  Windows 95 and their look; Windows NT 3.1 has none, and `CreateWindow`
  fails for their classes. A rebar has no replacement.
- The random numbers (`RtlGenRandom`, `CryptGenRandom`) come from a
  generator of this layer, because Windows NT 3.x has none; see
  `src/nt31_winapi_random.c` for its limits.
