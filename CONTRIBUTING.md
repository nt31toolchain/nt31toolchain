# Contribute

Thank you for your interest in the project. The NT 3.1 Toolchain lets
you write programs for Windows NT 3.1 and later with a current compiler:
clang and lld build them for the Intel 386, MIPS, PowerPC and Alpha AXP
versions of the system. The ports in `ports/` show what is possible today,
and they are also a good test: a port often finds a defect of the
toolchain.

[README.md](README.md) shows the parts of the repository, and
[docs/internals.md](docs/internals.md) tells how the toolchain works. Read
them before your first change.

## Compatibility

- Programs must run on Windows NT 3.1 (Intel 486 and later, MIPS and
  Alpha) and on Windows NT 3.51 (also PowerPC). If you use a function of a later Windows
  version, it must have a fallback for Windows NT 3.1.
- Objects and libraries of Visual C++ 4.x must stay linkable with the code
  of the toolchain, and exceptions must pass between both. Thus the C++
  exception tables use the formats of Visual C++.
- On Windows NT 4.0 and later, programs must look and work as before. The
  toolchain gives the functions of later Windows versions. A program on
  Windows NT 3.x keeps the look of Windows NT 3.x.

## Where a change goes

- **Fix a defect where its cause is.** Find the root cause first. The
  place where a defect shows is often not the place of the cause. For
  example, a wrong result of a floating-point division in OpenSSL can show
  in OpenLibm through `runtime/`, but the cause can be the compiler, and
  the compiler can be correct while the clang configuration selects a
  wrong processor. Do not work around a defect of the toolchain in a port.
- **A missing Windows API function** goes into `winapi/`, with a run-time
  lookup and a fallback (see [winapi/README.md](winapi/README.md)). Ports
  must not have their own copies of such functions.
- **A missing C runtime function** goes into `runtime/` (see
  [runtime/README.md](runtime/README.md)).
- **A change in a port** is small and could go upstream: the build of the
  upstream project for other systems stays the same, and the changes for
  Windows NT 3.x are only in the code paths for this system. List each
  change in [ports/CHANGES.md](ports/CHANGES.md).
- **A library that more than one port needs** (for example libffi, zlib)
  is a port in `ports/libs/`, and the applications use it, not their own
  copies. Most build systems can use an external copy (pkg-config, a
  `--with-system-*` option); look for that first. If an application's
  copy has changes that the shared port does not have, move them to the
  shared port.
- **The parts depend in one direction:** the ports use the toolchain. The
  build and the tests of the toolchain must work without the port
  submodules.
- The Microsoft SDKs must not be a part of the repository or of a package.

## Work on a defect

1. **Compare with a known good state first.** If something worked before,
   find what is different now: the last release build, `git diff`,
   generated files (for example an old `configure` script), stale files
   in build directories, the environment.
2. **Find the root cause and keep the evidence:** a minimal test, the
   generated code, a log line, or a comparison with another target or
   with Visual C++. A guess is not a cause until a test shows it.
3. **Change the source, not a copy or a generated file,** and give flags
   and exceptions the smallest scope (one file, one target, one step).
4. **Think of all four targets.** A defect on one processor often exists
   on the others, and a solution for one should fit all.
5. **Write a test that fails without the fix,** then check that it passes
   with it.

## Tests

If a change can have an effect on the code that the toolchain makes, or on
the run-time libraries, it must pass the tests on all four targets, each
with the static C runtime and with `crtdll.dll`: Intel 386 with Wine, MIPS
and PowerPC on Windows NT 3.51, Alpha on Windows NT 3.1. Before a release,
the Intel 386 tests also run on Windows NT 3.1, and a build with only the
Windows NT 3.1 SDK passes the tests too. [tests/README.md](tests/README.md)
tells how to run them; the known failures are in
[docs/internals.md](docs/internals.md#known-limits) and in
`tests/conformance`.

- A change in `llvm-project/` must have a lit test in the test directory of
  the changed project (`llvm/test`, `clang/test`, `lld/test`). If the
  behaviour on the target system changes, it must also have a test in
  `tests/`.
- A change in `runtime/` or `winapi/` must have a test in `runtime/tests`
  or `winapi/tests`.
- If you cannot test on a target, say which targets are not tested.

## Code

- Use the code style and the comment style of the surrounding code. If
  that style prevents a good change (for example a test of a function),
  discuss the change of style first.
- Code should be clear without many comments. A comment tells why; the
  commit message tells the history of a change.
- A new source file starts with a comment that tells what the file
  contains. Files have no licence lines: [LICENSE](LICENSE) (MIT) applies.
- New shell scripts must run with `/bin/sh` (POSIX).
- `sdk-import/` runs with the minimal Python port of the Windows package,
  so it uses only the standard library.
- Do not change the base image of the build environment
  (`debian/eol:bullseye` in `docker/Dockerfile`) without a discussion: its
  glibc 2.31 sets the oldest Linux system that can run the packages.

## Documentation

- Update the documentation that your change affects (README.md, `docs/`,
  the README of the directory, `ports/CHANGES.md`) in the same commit.
- If you change `winapi/` or `runtime/`, make the compatibility table
  [docs/api-coverage.md](docs/api-coverage.md) again (target
  `api-coverage`, see [docs/building.md](docs/building.md)) and commit it
  with the change.
- If users can see the change, add a line under `## [Unreleased]` in
  [CHANGELOG.md](CHANGELOG.md) (format of
  [Keep a Changelog](https://keepachangelog.com/en/1.1.0/)). Tell the
  result for the user, not the technical details or the intermediate
  steps.
- The documentation uses ASD-STE100 Simplified Technical English: short
  sentences, one meaning for each word.

## Commits

- Put one logical change in each commit.
- The subject has 50 characters or less, is in the imperative, starts with
  a capital letter and has no period at the end.
- After a blank line, the body tells what changes and why. Wrap it at 72
  characters.
- A change in a submodule is a commit on the default branch of its fork
  in <https://github.com/nt31toolchain>; the superproject then records
  the new commit.
- Before you commit, read your own diff: no debug output, no temporary
  files, no comments that tell the history.
- The description of a pull request tells what you tested, on which
  targets, with the results, and what you did not test.

## Releases

The version is in `CMakeLists.txt` and follows
[Semantic Versioning](https://semver.org/). A release is:

1. In the build environment of `docker/Dockerfile`, with new build
   directories: the preset `release`, then the presets of `hosts/` for
   each Windows host (see [docs/building.md](docs/building.md)).
2. The tests of the installed package on all four targets.
3. The section `## [Unreleased]` of the changelog becomes
   `## [<version>] - <date>`.
4. An annotated tag `v<version>`. Its push makes a draft release with the
   package and the installers (`.github/workflows/build.yml`).
