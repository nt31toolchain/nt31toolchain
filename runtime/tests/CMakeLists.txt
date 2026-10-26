# The tests of the run-time library: the functions that it adds to the C
# runtime and the system of 1993. A part of the test project of the
# toolchain (tests/CMakeLists.txt), which has the function nt31_test.

# Functions of later C runtimes and systems for C programs.
nt31_test(compat compat.c MUNIT LIBRARIES ws2_32)
nt31_test(snprintf snprintf.c MUNIT)
nt31_test(c99math c99math.c MUNIT)
nt31_test(crt_names crt_names.c MUNIT)
nt31_test(system_names system_names.c MUNIT LIBRARIES advapi32)
nt31_test(widepath widepath.c)
# The entry points for wide characters.
nt31_test(wmain wmain.c)
nt31_test(wwinmain wwinmain.c WIN32)
