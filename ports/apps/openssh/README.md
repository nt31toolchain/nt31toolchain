# OpenSSH for Windows NT 3.x

The client and server programs of the Windows port of OpenSSH
(<https://github.com/PowerShell/openssh-portable>) for Windows NT 3.x:
`ssh`, `scp`, `sftp`, `ssh-keygen`, `ssh-add`, `ssh-keyscan`, `sshd`,
`sshd-session`, `sftp-server` and `ssh-shellhost`. Submodule `src`: tag
v9.8.3.0 with the changes below; OpenSSL and zlib from `ports/libs`.

Build (see [../../README.md](../../README.md)):

```
cmake --build <ports build directory> --target openssh
```

The programs are in `<build>/dist/openssh`, with an installer in
`<build>/dist/installers`. They run on Windows NT 3.1 and later.

The server:

- Run the installer, or copy the directory `dist/openssh` to the target,
  for example to `C:\ssh`.
- For a test, run `sshd -d` in a command prompt. It serves one
  connection, for the user who started it, with public key
  authentication (`%HOMEDRIVE%%HOMEPATH%\.ssh\authorized_keys`).
- For normal use, make it a service of the system account. The
  installer has an option for this ("Server as a service"; `/SERVICE`
  for an installation with `/S`). Without the installer:
  `sshd-service install`, then `sshd-service start` (`sshd-service.exe`
  is a program of this port: `install [<path of sshd.exe>]`, `start`,
  `stop`, `remove`, `status`). The removal program removes the service
  if it runs the `sshd.exe` of its directory. The installer option
  "Foreground and background programs equally responsive" (`/TASKING`)
  sets the Tasking setting of the same name (`Win32PrioritySeparation`
  0), from the next start of the system: otherwise the program in the
  foreground gets most of the processor, and sessions become slow. On
  its first start the service makes the directory `%SystemRoot%\ssh`
  with `sshd_config` (a copy of `sshd_config_default`), the host keys
  and `logs\sshd.log`. Windows NT 3.x has no `%ProgramData%`: the
  Windows directory takes its place.
- As a service, sshd accepts password authentication (`LogonUser`) for
  all accounts, and public key authentication for the accounts of the
  computer. The system has no logon without a password, so sshd makes
  the token of the user itself (`NtCreateToken`, which the system
  account may call), with the groups and privileges that the account
  database gives the user (`nt31_createtoken.c`). An account of a
  domain must use its password. Windows NT 3.1 has no `LogonUser` and
  no `CreateProcessAsUser`: there sshd uses those of the Windows API
  layer (`winapi/src/nt31_winapi_logon.c`).
- With the default configuration, the keys of a member of the group
  Administrators are in
  `%SystemRoot%\ssh\administrators_authorized_keys`.
- Sessions with and without a terminal, `scp` and `sftp` work.
- `ssh-shellhost.exe` is the pseudo terminal (`nt31_shellhost.c`, in
  place of the program of OpenSSH, which needs window events of later
  systems). The command runs in a hidden console with a screen buffer
  of 2000 rows. The program reads the console window some 10 to 60
  times a second and sends the changes as terminal sequences; each row
  that leaves the window goes into the scroll-back store of the client
  terminal. It follows the window size of the client, up to the
  largest console window that the display of the target allows.

State of the service:

- Windows NT 3.1 for i386 and Windows NT 3.51 for MIPS and PowerPC:
  public key and password authentication, `scp` in both directions and
  many connections in sequence work.
- Windows NT 3.1 for Alpha: the service starts with the system; public
  key authentication and `scp` in both directions work, and the test
  runs of the toolchain use this server. The installer (`/S /TASKING`)
  installs the service and starts it again. Password authentication is
  not tested there.

How it is done:

- The file lists come from the Visual Studio projects of the port.
  The submodule changes the Windows layer in about 20 places, all under
  `__NT31_SDK__`: accept without `AcceptEx`, the home directory, the
  log file in place of event tracing, the hidden console of the pseudo
  terminal, 32-bit `time_t`, the end of a session, and pipe names with
  a locally unique ID.
- The names of the pipes have a locally unique ID beside the process
  ID: Windows NT 3.x gives the ID of an ended process to the next
  process at once, and a program that a session started (`start`) keeps
  the pipes that it inherited from `sshd-session`.
- `nt31_usertoken.c` and `nt31_createtoken.c` replace the logon code
  (S4U, user profiles). The session process starts with
  `CreateProcessAsUser`; on Windows NT 3.x the Windows API layer gives
  the user access to the window station and desktop of the service
  first, which a console program needs.
- Windows NT 3.1 has one control pipe for all services. A program that
  calls `StartServiceCtrlDispatcher` there waits 15 seconds for the
  pipe, and it takes the connection of a service that starts in that
  time. Thus on Windows NT 3.1 `sshd` asks the service controller only
  if it has no arguments and runs with the system account
  (`nt31_can_be_service`).
- The functions and headers of later Windows versions and C runtimes
  come from the toolchain (`winapi/`, `runtime/`). `nt31_openssh.c` has
  only the functions of this port: the service start rule, the wait for
  a connection without `AcceptEx`, the `PATH` of a session, the end of
  the session jobs and the telemetry functions, which do nothing.
- OpenSSH puts the command of a session into a job object. Before
  Windows 2000 a job is a list of the Windows API layer, which the
  system does not end with the process: `sshd-session` ends the jobs of
  its sessions when it ends (`nt31_end_session_jobs`).
- `struct w32_stat` of the Windows layer must equal `struct _stat64`.
  `_dev_t` of the C runtime of 1993 has 16 bits, the device numbers of
  `struct _stat64` have 32: `dev_t` has 32 bits in this port.
- The home directory of a user is `%HOMEDRIVE%%HOMEPATH%` for the user
  of the process, and the home directory of the account
  (`NetUserGetInfo`) for another user; an account without one gets
  `\users\default` on the system drive.
- Windows NT 3.1 has no `NetUserGetLocalGroups` (it fails with
  `ERROR_INVALID_PARAMETER`): the local groups of the token come from
  the member lists of all local groups (`NetLocalGroupGetMembers`).
- An exception that no handler takes is written to
  `%SystemRoot%\ssh\logs\crash.log`, with the code addresses of the
  stack; the linker map files are in `<build directory>/obj`.

Limits:

- No GSSAPI/Kerberos, no PKCS#11, no FIDO keys, no `ssh-agent`.
- Access lists that OpenSSH writes for "authenticated users" have no
  effect: the system does not have that group. A user who is not an
  administrator cannot read the files in `%SystemRoot%\ssh`.
- End all sessions before you start sshd again. A new sshd gets no
  connections while a process of a session of the former sshd runs.
- The interactive `ssh` client in a command prompt uses the terminal
  emulation of the OpenSSH port for systems before Windows 10. It is
  tested only with a command prompt session of another Windows NT 3.51.
- Under Wine only the client programs run (Wine does not accept a
  duplicated socket handle). Windows NT 3.51 for i386 is not tested.
- sshd runs a command with `cmd.exe /c`. The `cmd.exe` of Windows NT 3.1
  uses only about the first 1024 characters of its command line (the
  system itself starts programs with 32000 characters): put a longer
  command into a batch file.
- Windows NT 3.1 (i386): the service must run with the system account
  and without arguments (see above). The system does not record the
  parent of a process: when a session ends, the command of the session
  ends, but a program that the command started continues.
- A session that a public key opened has a token that sshd made, without
  a logon session of the system: commands that need one (for example
  `net user ... /add` on Windows NT 3.51) fail with error 1312. A
  session with password authentication has a logon session.
