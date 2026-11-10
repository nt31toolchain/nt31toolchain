/*
 * Port header of CPython for Windows NT 3.x: included ahead of every
 * CPython source file (-include). The names of Windows 8.1 and of the
 * Universal C runtime that CPython uses come from the run-time library and
 * the Windows API layer (winapi/) of the toolchain; this header has what
 * only CPython needs. The implementations are in nt31_python.c.
 *
 */
#ifndef NT31_PYTHON_H
#define NT31_PYTHON_H

/* Selects the changes for Windows NT 3.x in the CPython sources (submodule src). */
#define MS_WINDOWS_NT3 1

#if !defined(RC_INVOKED) && !defined(__ASSEMBLER__)

#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <io.h>
#include <float.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <winsock2.h>
#include <windows.h>

/* The UTF-8 code page, from the run-time library. */
#include <nt31_utf8.h>

/* GetProcAddress for ctypes callers: also the functions of later Windows
   versions that the Windows API layer has, and the application data
   directories of this Python; see nt31_python.c. */
FARPROC WINAPI nt31_python_GetProcAddress(HMODULE module, LPCSTR name);
#undef GetProcAddress
#define GetProcAddress nt31_python_GetProcAddress

#endif /* !RC_INVOKED && !__ASSEMBLER__ */
#endif
