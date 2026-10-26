#ifndef NT31_WINAPI_CRTDBG_H
#define NT31_WINAPI_CRTDBG_H
/* Header of later C runtimes. The C runtime of 1993 has no report modes. */
#include <stdint.h>

#define _CRT_WARN 0
#define _CRT_ERROR 1
#define _CRT_ASSERT 2
#define _CrtSetReportMode(type, mode) 0
#define _CrtSetReportFile(type, file) 0
/* The assertion macros of the debug runtime: no check in this runtime. */
#define _ASSERT(expression) ((void)0)
#define _ASSERTE(expression) ((void)0)
#endif
