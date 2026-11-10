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

/* The C runtime of 1993 has no text mode for UTF-16. OpenSSH sets it for
   a password from the console: _setmode refuses the unknown mode, and
   the text is read in the code page of the console. */
#define _O_U16TEXT 0x20000

/* The headers of OpenSSH name these structures in function declarations
   before they define them; the compiler of the original build accepts
   that. */
struct w32_stat;
struct w32_timeval;
struct passwd;

/* The functions of this port (nt31_openssh.c, nt31_usertoken.c) that the
   changed places of the Windows layer call. */
int nt31_home_directory(const wchar_t *user, const wchar_t *domain, wchar_t *home, size_t size);
int nt31_accept_wait(unsigned int listener, void *event);
void nt31_prepend_path(const wchar_t *directory);
int nt31_can_be_service(int argc);
void nt31_session_job(void *job);
void nt31_end_session_jobs(void);

#endif /* !RC_INVOKED && !__ASSEMBLER__ */
#endif
