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
  functions of `shlwapi`, glyph index functions, random numbers, logon,
  job objects, Base64 text).

The run-time library (`runtime/`) does the same for the functions that
libc++ and almost every C program need (threads, files, sockets, UTF-8);
those are always present. This layer is optional.

[docs/api-coverage.md](../docs/api-coverage.md) lists the functions that
are available and those that are not, with a percentage for each later
Windows version.

## Use

With CMake and a toolchain file of the SDK, for one target:

```cmake
include(NT31WinAPI)
target_link_libraries(app PRIVATE nt31::winapi)
```

or for all targets of a project, also of one that does not know the
layer: `cmake -DNT31_WINAPI=ON ...`.

Without CMake:

```
clang -isystem <prefix>/include/nt31/winapi app.c -o app.exe \
  -fms-runtime-lib=dll -lnt31_winapi -ladvapi32 -luser32 -lgdi32
```

- The headers of the layer must be ahead of the SDK headers (`-isystem`
  or `-I`).
- The layer has a library for each C runtime: `nt31_winapi.lib` for the
  DLL C runtime (`crtdll.dll`), `nt31_winapi_static.lib` for the static
  one. `nt31::winapi` and `NT31_WINAPI=ON` take the library for the C
  runtime of the program.
- The compiler of the toolchain predefines `__NT31_SDK__`, for source
  changes of a port (`#ifdef __NT31_SDK__`); the layer itself does not
  need it.
- A build definition that names `shlwapi.lib` (or `userenv`, `imm32`,
  `bcrypt`, `crypt32`, `setupapi`, `cfgmgr32`, `iphlpapi`, `secur32`,
  `usp10`, `psapi`, `winhttp`, `ntdll`, `dbghelp`, `powrprof`) finds an
  import library without imports in `<prefix>/lib/nt31/<triple>/winapi`:
  the functions are in the library of the layer.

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
| Looked up, not available | `ReadDirectoryChangesW` | Fails with `ERROR_CALL_NOT_IMPLEMENTED` (or `E_NOTIMPL`). The program must have another way. |
| Own code | `SHGetFolderPathW`, `PathCombineW` | Does its work with the functions that the system has. |

A function that is looked up calls the function of the system if the
system has it: the same program uses the real function on Windows NT 4.0
or Windows 10.

A program that looks a function up by its name (`GetProcAddress`) gets
the function of the system. `nt31_winapi_GetProcAddress` gives the
functions of the tables instead, and where the system does not have them,
some functions with own code: `RtlGenRandom` (`SystemFunction036`), the
access control functions of the run-time library (`GetSecurityInfo`,
`SetSecurityInfo`, `SetEntriesInAcl`), and for `wsock32.dll` the
functions of Windows Sockets 2 that the run-time library makes
(`getaddrinfo`, `WSAEventSelect`, ...). A port can call it, or define
`GetProcAddress` as `nt31_winapi_GetProcAddress` for its build.

Some functions of Windows NT 3.1 also have a wrapper for arguments or
behaviour of later systems:

- **Libraries and processes.** `LoadLibraryEx` and `CreateProcess`
  remove the flags that Windows NT 3.x does not know. Windows NT 3.1
  ignores `LOAD_WITH_ALTERED_SEARCH_PATH`: there `LoadLibraryEx` puts the
  directory of the DLL in front of `PATH` during the call, so that the
  DLLs that it needs are found there. On Windows NT 3.x `CreateProcess`
  gives a process that inherits no handles copies of the standard
  handles of the caller (files and pipes), as later systems do; the
  system gives it only the handle values.
- **Named objects.** Before Windows 2000, the functions that create or
  open a named mutex, event, semaphore or file mapping remove the object
  namespace `Local\` or `Global\` from the name.
- **Registry and environment.** On Windows NT 3.x, `RegQueryInfoKey`
  gives the system its own variables for the results that are NULL,
  which the system does not allow. `GetEnvironmentVariable` sets
  `ERROR_ENVVAR_NOT_FOUND` for a missing variable, which Windows NT 3.x
  does not do.
- **Windows and drawing.** On Windows NT 3.x, `CreateWindowEx` gives a
  child window with a sunken edge of later versions (`WS_EX_CLIENTEDGE`)
  the frame of Windows NT 3.x. `FillRect` of Windows NT 3.1 does not
  take a system colour index (`COLOR_WINDOW + 1`) in place of a brush:
  use `GetSysColorBrush`.
- **Locales.** Windows NT 3.x has locale identifiers only.
  `LCIDToLocaleName`, `LocaleNameToLCID`, `GetLocaleInfoEx` and the
  default locale names have a table of the identifiers and names
  (language tags) that Windows uses (`nt31_locale_names.c` of the
  run-time library); a name or an identifier that is not in it fails with
  `ERROR_INVALID_PARAMETER`. The other functions with a locale name take
  each name as the locale of the user. `GetLocaleInfo` takes the ISO
  names of Windows NT 4.0 (`LOCALE_SISO639LANGNAME`,
  `LOCALE_SISO3166CTRYNAME`) from the same table.
- **Dialogs and menus.** Before Windows NT 3.51, `DialogBoxParam`,
  `CreateDialogParam` and their `Indirect` forms change an extended
  dialog template (`DIALOGEX`) into a `DIALOG` template, the only format
  that Windows NT 3.1 reads (`nt31_winapi_dialog.c`); help identifiers,
  the weight, italic flag and character set of the font, and the upper
  16 bits of control identifiers are lost. On Windows NT 3.x,
  `TrackPopupMenu` removes the flags that the system does not know and
  gives the command for `TPM_RETURNCMD`; the window gets the
  notifications of the menu also with `TPM_NONOTIFY`. Before Windows NT
  4.0, `SHBrowseForFolder` shows a folder dialog of the layer
  (`nt31_winapi_browse.c`); `SHGetPathFromIDList` reads its result.
- **Job objects.** Before Windows 2000, job objects are lists in the
  process (`nt31_winapi_job.c`): `TerminateJobObject`, and the normal end
  of the process that made a job with
  `JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE`, end the processes of the job and
  the processes that they started. Windows NT 3.1 does not record the
  parent of a process: there only the processes of the job end.
  `JOB_OBJECT_LIMIT_DIE_ON_UNHANDLED_EXCEPTION` sets
  `SEM_NOGPFAULTERRORBOX` in the error mode of the process that puts
  itself into the job, which its child processes inherit. The system does
  not enforce a job, and other limits fail with `ERROR_NOT_SUPPORTED`.
- **I/O completion ports.** Before Windows NT 3.5, an I/O completion
  port is a queue of the layer (`nt31_winapi_iocp.c`) for
  `PostQueuedCompletionStatus` and `GetQueuedCompletionStatus`. When a
  handle goes to a port, the import table of the program (not that of its
  DLLs) gets the layer's `ReadFile`, `WriteFile`, `ConnectNamedPipe`,
  `GetOverlappedResult` and `CloseHandle`. They start each overlapped
  operation of a handle of a port with an event of the layer, and
  `GetQueuedCompletionStatus` gives its end as a packet. A wait takes 62
  operations at a time; with more, the waits take turns. Windows NT 3.5
  and later have their own ports: there the layer changes nothing.

Windows NT 3.1 has no `LogonUser` and no `CreateProcessAsUser`
(`nt31_winapi_logon.c`). `LogonUser` there is a client of the local
security authority, as the logon program of the system: it sends the
name and the password to the authentication package of the system
(MSV1_0) through the port `\LsaAuthenticationPort`. The logon types are
interactive, batch and service; a network logon and other providers
fail with `ERROR_NOT_SUPPORTED`. The caller needs the privilege "Act as
part of the operating system" (a service of the system account has it);
without it the function fails with `ERROR_PRIVILEGE_NOT_HELD`.
`CreateProcessAsUser` creates the process suspended, gives it a copy of
the token and lets it run; the process, its thread and its token get an
access list for the user, the caller and the system, if the caller gave
none. The caller needs the privilege "Replace a process level token";
the token of the calling process itself needs no privilege. On Windows
NT 3.x (also with the function of Windows NT 3.51) the user of the
token gets full access to the window station and the desktop of the
caller, and keeps it: a console program of another user cannot start
from a service without it.

With a `comctl32.dll` older than version 4.70 (Windows NT 3.x, Windows
NT 4.0 without Internet Explorer 3), `InitCommonControls`,
`InitCommonControlsEx` and `CreateToolbarEx` add what later versions have
(`nt31_winapi_comctl.c`): an extended combo box (`ComboBoxEx32`) drawn as
a combo box of Windows NT 3.x, and toolbars that take image lists, text
pointers of buttons and the Unicode messages. A newer `comctl32.dll`
gives its own controls. `comctl32.dll` of Windows NT 3.1 has
only `CreateToolbar` and `CreateStatusWindow` (ANSI), buttons without
data and text, and other numbers for the toolbar messages from
`TB_BUTTONCOUNT` on: `CreateToolbarEx` and `CreateStatusWindowW` use
them, and the layer translates the messages (the messages that this
toolbar does not have fail).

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
  Windows 95 and their look; that of Windows NT 3.1 has only toolbar,
  status bar, header, track bar, up-down control and drag list, under
  other class names, and `CreateWindow` fails for the classes of later
  versions. A rebar has no replacement.
- The controls that the layer adds to an old `comctl32.dll` are window
  classes of the program (`GetModuleHandle(NULL)`): the toolbar class
  replaces the one of the system for the program. A DLL that has the
  layer and uses them must stay loaded until the process ends.
- The random numbers (`RtlGenRandom`, `CryptGenRandom`) come from a
  generator of this layer, because Windows NT 3.x has none; see
  `src/nt31_winapi_random.c` for its limits. It collects system data
  that an attacker cannot easily know (the counters of the whole system,
  timing variations, memory and input state). The entropy is an
  estimate, not a measured value: do not use it where the quality of
  the random numbers is critical. OpenSSL of `ports/libs/openssl` takes
  its seed from this generator.
