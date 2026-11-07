/* <io.h> as in later C runtimes: with the sharing modes (_SH_DENYNO, ...)
   that _sopen_s and _wsopen_s take. They are defined here and not through
   <share.h>, because programs can have an own share.h in their path. */
#include_next <io.h>

#ifndef _SH_DENYRW
#define _SH_DENYRW 0x10
#define _SH_DENYWR 0x20
#define _SH_DENYRD 0x30
#define _SH_DENYNO 0x40
#endif
