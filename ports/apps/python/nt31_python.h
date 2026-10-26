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

/*
 * Later Windows versions give the standard handles of the parent to a new
 * process also when it inherits no handles; Windows NT 3.x gives it only
 * the handle values, which are then not valid there (console handles are
 * the exception). See nt31_python.c.
 */
BOOL WINAPI nt31_python_CreateProcessW(LPCWSTR application, LPWSTR commandLine,
                                       LPSECURITY_ATTRIBUTES processSecurity,
                                       LPSECURITY_ATTRIBUTES threadSecurity,
                                       BOOL inheritHandles, DWORD flags,
                                       LPVOID environment, LPCWSTR directory,
                                       LPSTARTUPINFOW startup,
                                       LPPROCESS_INFORMATION information);
#undef CreateProcessW
#define CreateProcessW nt31_python_CreateProcessW

/* --- for ctypes callers --- */

/* GetProcAddress also finds the functions of later Windows versions that
   this port implements for programs which call them by name (pip's
   console and directory code does); see the table in nt31_python.c. */
FARPROC WINAPI nt31_GetProcAddress(HMODULE module, LPCSTR name);
#define GetProcAddress nt31_GetProcAddress

#endif /* !RC_INVOKED && !__ASSEMBLER__ */
#endif
