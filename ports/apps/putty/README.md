# PuTTY for Windows NT 3.x

PuTTY (<https://www.chiark.greenend.org.uk/~sgtatham/putty/>, release
0.85), the SSH and Telnet client, built for Windows NT 3.1 and later: the
terminal `putty.exe` (and `puttytel.exe` without SSH), `plink.exe`,
`pscp.exe`, `psftp.exe`, the key agent `pageant.exe` and the key
generator `puttygen.exe`. The submodule `src` is the source of PuTTY with
small changes for these systems (see [../../CHANGES.md](../../CHANGES.md)).

Build (see [../../README.md](../../README.md)):

```
cmake --build <ports build directory> --target putty
```

The results are in `<build>/dist/putty`, and an installer in
`<build>/dist/installers`. The installer makes items for PuTTY, PuTTYgen,
Pageant and PSFTP in a group of the Program Manager.

## State

Tested 2026-11-12 in QEMU, against the OpenSSH server of
`ports/apps/openssh` on the same system:

| System | Tested |
| --- | --- |
| Windows NT 3.1, i386 | settings dialog, terminal session (password), `plink` command, `pscp` upload, `psftp` |
| Windows NT 3.51, MIPS | `plink` command (password), `pscp` upload, `psftp` download (files compared) |
| Windows NT 3.51, PowerPC | `plink` command and `pscp` upload with a key file (`-i key.ppk`) |
| Windows NT 3.1, Alpha | `plink -V` (2026-11-19; the other programs built only) |

Screens: `results/putty-config-nt31-i386.png`,
`results/putty-session-nt31-i386.png`.

Not tested: `pageant`, `puttygen` (built only), serial lines, port
forwarding, X11 forwarding, printing, connections to other servers.

## How it is done

- The CMake build of PuTTY with the toolchain file of the SDK.
  `toolchain.cmake` of this directory changes the resource compiler to
  `llvm-windres`: PuTTY gives the options of windres to a resource
  compiler when the C compiler is not like MSVC.
- No GSSAPI (Windows NT 3.x has no Kerberos and no SSPI), and no code for
  AES-NI, SHA-NI and carry-less multiplication: Windows NT 3.x does not
  keep the SSE registers in a thread switch.
- PuTTY loads the functions of later systems at run time by name.
  `GetProcAddress` is the one of the Windows API layer
  ([winapi/README.md](../../../winapi/README.md)), which also gives the
  functions that the layer and the run-time library have for a system
  without them: `WSAEventSelect` and the other functions of Windows
  Sockets 2 for `wsock32.dll`, `SetEntriesInAcl`, `GetSecurityInfo`,
  `SetSecurityInfo`, the menu and keyboard functions of Windows NT 4.0.
- Windows NT 3.1: the settings dialog uses a tree view, which
  `comctl32.dll` of Windows NT 3.1 does not have. `windows/nt31tree.c`
  registers a replacement there: a list box with the categories,
  indented by their level. Windows NT 3.51 has the tree view.

## Limits on Windows NT 3.x

- No jump list and no other COM (Windows NT 3.1 has no 32-bit COM).
- No HTML help (no HTML Help viewer).
- No system tray: Pageant runs, but has no icon in a tray.
- No IPv6.
- `CryptProtectMemory` does not exist before Windows Vista: the names of
  the Pageant pipe are not obfuscated (as on Windows XP).
- Windows NT 3.1: a session of the OpenSSH server of this system can stay
  open after its end (a defect of that port, not of PuTTY).
