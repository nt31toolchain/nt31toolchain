# Conformance tests

Test suites of other projects, built with this toolchain and run on a
target system. They examine the code that the compiler makes and the
libraries of the toolchain with many small programs. The tests of
[tests/](../README.md) are for the special parts of the toolchain; these
are for the breadth.

| Suite | Source | What |
| --- | --- | --- |
| LLVM test-suite, `SingleSource` | `third_party/llvm-test-suite` | About 1800 C and C++ programs: unit tests, regression tests (with the C torture tests of GCC), small benchmarks; each has a reference output |
| libc++ tests | `llvm-project/libcxx/test/std` | About 7900 tests of the C++ standard library; a program that returns 0 passed |

A test program cannot run on the build host. The method is the same for
both suites: build all programs, put them into one directory with a list,
run `runtests.exe list.txt` in that directory on the target system, and
compare the results on the build host.

`runtests.exe` (`runtests.c`) runs each program of the list with a time
limit, writes its output to `<name>.out` with the line `exit <code>` at the
end, and writes one line for each finished program to `progress.txt`. A
program that fails does not stop the run, and the system shows no message
window for it.

## LLVM test-suite

```
git submodule update --init --depth 1 third_party/llvm-test-suite
git -C third_party/llvm-test-suite sparse-checkout set SingleSource tools cmake litsupport
cmake -G Ninja -S tests/conformance -B build-conformance \
  -DCMAKE_TOOLCHAIN_FILE=<prefix>/share/nt31/cmake/nt31-mipsel.cmake -DNT31_CRT=static
cmake --build build-conformance -- -k 0
tests/conformance/conformance.py stage build-conformance stage
```

In the build of the toolchain, the target `conformance` does these steps
for each target (`conformance-<target>/stage`).

`CMakeLists.txt` is in the place of the top-level file of the test-suite
and uses its modules and directory lists as they are. For PowerPC
(`nt31-powerpcle.cmake`) and Alpha (`nt31-alpha.cmake`) it adds the C
torture tests of GCC, which the test-suite has only for other processors,
and no AltiVec programs (the processors of Windows NT do not have
AltiVec). Some programs do not
build (`-k 0` goes on): they need headers of POSIX systems or processor
extensions that the target does not have. `conformance.py verify` names
them.

Copy the directory `stage` to the target system and run there:

```
runtests.exe list.txt
```

A program that runs too long is ended (a second argument gives the time
limit in seconds). For i686 the programs run under Wine too (`wine
runtests.exe list.txt` in the stage directory). Copy the files `*.out`
back into `stage`, then:

```
tests/conformance/conformance.py verify build-conformance stage \
  --expected tests/conformance/expected-i686.txt --report report.txt
```

The result is 0 if no program fails that the list of expected failures
does not have. `expected-<target>.txt` has the programs that do not give
the reference output for a known cause that is not a defect of the
toolchain (the arithmetic of the 80387, rules of the Microsoft ABI, the
frame size of PowerPC and Alpha, the C runtime of the system, the IEEE
exceptions of Windows NT 3.1 for Alpha), with the cause.

## libc++ tests

The test suite of libc++ runs with `lit`. `libcxx/lit.site.cfg` is a
configuration for this toolchain: the compiler builds each test, and in
the place of a program that runs a test, `libcxx/collect.py` puts the
program into `<stage>/programs` under a short name (`names.txt` has the
test of each name) and adds it to `list.txt` there. A test with data
files runs in a directory of its own (`<name>.d`); the standard input of
a test is in `<name>.in`.

```
llvm-lit -s --param sdk=<prefix> --param target_triple=mipsel-windows-msvc \
  --param stage=<stage> tests/conformance/libcxx/std > lit.log
```

`lit` reports the tests that do not build (or that are not for this
target: "unsupported"). Run `runtests.exe list.txt` in
`<stage>/programs` on the target system as above, and copy the results
(`*.out`, `*.err`, `progress.txt`) back into `<stage>/programs`.

Some tests compare the output of their program on the host (`.sh.cpp`).
A second run of `lit` for these tests gives them the output and the exit
code of the target system (`--param replay`; `collect.py` writes them in
place of a program run), and lit does the comparison:

```
llvm-lit -s --param sdk=<prefix> --param target_triple=mipsel-windows-msvc \
  --param stage=<other stage> --param replay=<stage>/programs \
  <the .sh.cpp tests of names.txt> > replay.log
python3 tests/conformance/libcxx/report.py lit.log <stage>/programs \
  tests/conformance/libcxx/expected-<target>.txt replay.log
```

`report.py` lists the programs that failed. `libcxx/expected-<target>.txt`
has the tests that fail for a known cause that is not a defect of the
toolchain (a function of the runtime of 1993, a function of the system),
with the cause. lit cannot see the results
of the target system, so it reports the tests that libc++ expects to fail
on Windows (XFAIL) as "unexpectedly passed"; `report.py` takes this list
from the output of lit and shows these tests apart.

## Results

`conformance.py verify ... --report <file>` writes the report of a run.
The reports are not kept in the repository; `expected-<target>.txt` has
the known failures with their causes.
