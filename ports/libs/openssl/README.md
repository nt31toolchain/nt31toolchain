# OpenSSL for Windows NT 3.x

Static `libcrypto.a` and `libssl.a`, the `openssl` program and the
self-test `tlstest.exe`. Submodule `src`: OpenSSL 3.5.9 with the changes
below.

Build (see [../../README.md](../../README.md)):

```
cmake --build <ports build directory> --target openssl
```

The libraries are in `<build>/prefix/openssl`, the programs in
`<build>/dist/openssl`.

- `Configurations/50-nt31.conf` (new file in the submodule) has the
  build targets (`nt31-i386`, `nt31-mips`, `nt31-ppc`, `nt31-alpha`) for
  the `Configure` of OpenSSL. The compiler is the plain `<triple>-clang`
  command.
- `providers/implementations/rands/seeding/rand_nt31.c` (new file in the
  submodule) is used in place of the Windows entropy source of OpenSSL. Windows NT
  3.x has no system random number generator (the CryptoAPI came with
  Windows NT 4.0). The file takes the seed from `RtlGenRandom` of the
  Windows API layer of the toolchain (`winapi/`), the one source of
  random numbers for all ports: the generator of the system if it has
  one; if not, a generator that collects system counters, timing
  variations and memory and input state. Its entropy is an estimate.
  A program that links `libcrypto` thus links `nt31_winapi` (and
  `gdi32`) too. Do not use keys that were
  generated on Windows NT 3.x where the quality of the random numbers
  is critical.
- Options: no assembler modules (the perlasm output for MIPS is for
  other assemblers and ABIs), static libraries only, no loadable code,
  no asynchronous jobs and no QUIC (they need functions that the system
  does not have). The socket BIOs are built
  (on the Windows Sockets 2 layer of the toolchain, IPv4 only), and
  thread support (the locks of OpenSSL for old Windows versions, which
  need only critical sections and semaphores).
- The libraries are for programs with the DLL C runtime
  (`-fms-runtime-lib=dll`), as all ports.
- Two more changes in the submodule: the thread support for this system
  version (`include/internal/thread_arch.h`), and one file list of the
  `openssl` program (`apps/lib/build.info`).
- `tlstest.c` checks SHA-2/SHA-3, AES-256-GCM, random numbers, an ECDSA
  P-256 signature, and a complete TLS 1.3 connection (certificate
  check included) between a client and a server in one process.
