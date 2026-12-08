# curl for Windows NT 3.x

`curl.exe` and a static libcurl with HTTPS (OpenSSL from
`ports/libs/openssl`) and the content encodings gzip, deflate (zlib) and
zstd (`ports/libs/zlib`, `ports/libs/zstd`). Submodule `src`: curl
8.14.1, unchanged.

Build (see [../../README.md](../../README.md)):

```
cmake --build <ports build directory> --target curl
```

The result is `<build>/dist/curl/curl.exe`, and an installer in
`<build>/dist/installers`.

- curl needs Windows XP or later, and its build stops for an older
  system: the port builds it with `_WIN32_WINNT=0x0501`. The functions
  of later systems that curl then uses are in the libraries of the
  toolchain (`winapi/`): the version query, the certificate store
  (empty on this system), random numbers, Toolhelp, and the conversion
  of UTF-8 for console output.
- curl does the socket I/O and gives OpenSSL its own BIO.
- Windows NT 3.x has no certificate store. The installation has
  `curl-ca-bundle.crt` beside `curl.exe` (the CA certificates of Mozilla
  of 2026-09-25 in the form of curl.se, MPL 2.0), which curl reads by
  itself; `--cacert` gives another file.
- Not included: IPv6, HTTP/2, NTLM, LDAP, threaded name resolution.

State: on Windows NT 3.51 for MIPS and for i386 under Wine, HTTP and
HTTPS downloads work (with name resolution), a server certificate is
verified against a CA file, and an expired certificate is refused. curl
also runs on Windows NT 3.51 for PowerPC. On Windows NT 3.1 for Alpha,
`curl --version` works; the downloads are not tested there.
