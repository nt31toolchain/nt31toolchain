# VNC server for Windows NT 3.x

`nt31vnc.exe`, a VNC server for the desktop of Windows NT 3.x, with
LibVNCServer 0.9.15 (`ports/libs/libvncserver`, unchanged, built with
the ports zlib, libjpeg and libpng and without its other optional
libraries and without thread support).

Build (see [../../README.md](../../README.md)):

```
cmake --build <ports build directory> --target vnc
```

The result is `<build>/dist/vnc/nt31vnc.exe`, and an installer in
`<build>/dist/installers`.

```
nt31vnc -passwd <password> [-rfbport <port>] [-poll <milliseconds>]
nt31vnc -stop
```

The installer can start the server at the logon of a user (the group
"Startup" of the Program Manager, minimized). A page then asks for the
password, the port and the poll interval, which the item gives to the
server on its command line (the password is visible in the properties of
the item). For an installation without questions, the command line
selects the item: `/S /STARTUP /PASSWORD=<password>`, optional
`/PORT=<port>` and `/POLL=<milliseconds>`. On Windows NT 3.1 the
components page of the installer is empty (`comctl32.dll` of that
version has no tree view): there
`/STARTUP` is the way to make the item.
The server is not a service of the system: it reads the screen of the
user who is logged on.

- `nt31vnc.c` reads the screen with GDI at an interval (default 200 ms),
  compares it with the last state and sends the changed areas. It needs
  no hook DLL and no driver. Displays with a palette are converted with
  a copy of the system palette.
- Pointer and keyboard events of the viewer go to the system with
  `SetCursorPos`, `mouse_event` and `keybd_event`. A character is
  translated with the keyboard layout of the server system, so the
  layout of the viewer does not matter.
- Windows NT 3.1: a double-click from the viewer on the icon of a
  minimized console window would stop the system. The console code of
  CSRSS restores the window and then waits, in a polling loop at a high
  priority, until its mouse capture ends, which no button event of
  `mouse_event` does; until a local click, no other thread runs, not even
  the network. The server restores such a window itself
  (`WM_SYSCOMMAND`, `SC_RESTORE`) and does not give the second click to
  the system.
- Encodings: raw, RRE, CoRRE, hextile, Zlib, ZRLE, Tight (with JPEG) and
  TightPNG.
- Limits: the pointer shape of the system is not sent; Ctrl+Alt+Del
  cannot be sent; one server for each system (default port 5900).
- If the port cannot be opened (at the logon, TCP/IP can start after the
  Startup group), the server tries again every 5 seconds for 2 minutes.
- Security: a password is necessary, but VNC authentication protects
  only the password (8 characters, DES), not the session. Use the
  server on a trusted network only.
- LibVNCServer has the GNU General Public License, version 2; a
  `nt31vnc.exe` that you give to others is under that license.

State on Windows NT 3.51 for MIPS (QEMU, 1280x1024): a full frame
arrives in about 1 s raw and 0.5 s hextile; pointer clicks and text
input work, also the characters of a German keyboard layout that need
AltGr. Under Wine (i386), only the protocol and the authentication are
tested.
