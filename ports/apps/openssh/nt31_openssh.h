/*
 * Port header of OpenSSH (PowerShell/openssh-portable) for Windows NT 3.x:
 * included ahead of every source file (-include). It declares what the
 * Windows layer of that project expects from Windows 7 and the Universal C
 * runtime and what the NT 3.1 SDK and its C runtime of 1993 do not have.
 * The functions of later Windows versions and C runtimes come from the
 * toolchain (winapi/, runtime/); nt31_openssh.c has only what is specific
 * to this port.
 *
 */
#ifndef NT31_OPENSSH_H
#define NT31_OPENSSH_H
#if !defined(RC_INVOKED) && !defined(__ASSEMBLER__)

/* <stdio.h> first: the POSIX layer of OpenSSH has its own FILE for the
   case that the C runtime has not defined one. */
#include <stdio.h>
#include <limits.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include <errno.h>
#include <malloc.h>
#include <process.h>
#include <io.h>
#include <direct.h>
#include <share.h>

/* The headers of OpenSSH name these structures in function declarations
   before they define them; the compiler of the original build accepts
   that. */
struct w32_stat;
struct w32_timeval;
struct passwd;

#endif /* !RC_INVOKED && !__ASSEMBLER__ */
#endif
