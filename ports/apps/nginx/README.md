# nginx for Windows NT 3.x

nginx (<https://nginx.org>, version 1.31.8), the web server, reverse proxy
and mail and stream proxy, built for Windows NT 3.1 and later with HTTP/2,
TLS (the OpenSSL port), regular expressions (the PCRE2 port) and gzip (the
zlib port). The submodule `src` is the source of nginx with one change for
the build (see [../../CHANGES.md](../../CHANGES.md)).

Build (see [../../README.md](../../README.md)):

```
cmake --build <ports build directory> --target nginx
```

The result is in `<build>/dist/nginx` (`nginx.exe`, `nginx-service.exe`,
`conf`, `html`, `logs`, `temp`), and an installer in
`<build>/dist/installers`.

## Use

In the directory of the installation:

```
nginx.exe -p .\            start (the console stays with the master process)
nginx.exe -p .\ -s reload  read the configuration again
nginx.exe -p .\ -s quit    end after the open requests
nginx.exe -p .\ -t         test the configuration
```

nginx as a service of the system, which starts with the system: the
installer option "nginx as a service" (`/SERVICE` for an installation
without questions), or

```
nginx-service install       the service "nginx" runs nginx-service.exe
nginx-service start | stop | status | remove
```

The service starts `nginx.exe -p <directory>` from its directory. A stop
of the service ends nginx with `nginx -s quit`; after 20 seconds with
`nginx -s stop`, and then ends the process.

## State

Tested 2026-11-12 in QEMU on Windows NT 3.1 (i386): static files, a
regular expression location, `stub_status`, a 5 MB download (SHA-256
compared), TLS 1.3 on port 8443 with a self-signed certificate, `-s
reload` with a new server, `-s stop`, 100 requests in a row (100 times
status 200), a request with the short name of a file (`LONGFI~1.TXT`:
status 404, as nginx refuses such names), the service with the installer
(`/SERVICE`): start, request, stop in 4 seconds. On Windows NT 3.51 for
MIPS and PowerPC: 50 requests in a row, TLS, the 5 MB download (files
compared).

## How it is done

- The configure script of nginx with `--crossbuild=win32` and the clang of
  the SDK. nginx for Windows uses `select` for the events and one worker
  process (the master process starts it with `CreateProcess`).
- The libraries are the ports of this project. The change in the
  submodule lets configure find installed libraries for Windows with gcc
  or clang (before: only the sources of the libraries for a build by
  nginx itself).
- nginx defines its own 64-bit `off_t` on Windows and `_WIN32_WINNT`;
  `port.cmake` tells why its options are as they are.
- Functions of later systems come from the run-time library and the
  Windows API layer: `WSASend` with several buffers, the file functions
  with 64-bit sizes, `GetLongPathNameW` (the check for short names), the
  shared memory of the master and the worker.
- `nginx-service.exe` (`nt31_nginx_service.c`): nginx for Windows is not a
  service itself.

## Limits on Windows NT 3.x

- One worker process; no `sendfile`, no asynchronous file I/O, no IPv6
  (as nginx for Windows on all systems, and the system has no IPv6).
- `listen` with a backlog after `-s reload`: Windows NT 3.1 refuses the
  call for a socket that listens already; nginx writes an alert to the
  log and goes on.
- The error texts of Windows Sockets: Windows NT 3.1 has none
  (`FormatMessage() error:(317)` in the log).
- Not tested yet: `proxy_pass`, many connections at the same time, the
  mail module, the service on Windows NT 3.51.
