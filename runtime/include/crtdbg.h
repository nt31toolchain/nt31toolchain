#ifndef NT31_CRTDBG_H
#define NT31_CRTDBG_H
/* Header of later C runtimes: the reports of the debug runtime. The C
   runtime of 1993 has no report modes; the functions have no effect. The
   C++ library of Visual C++ gives this header to each C++ file
   (nt31_runtime.h does the same). */
#define _CRT_WARN 0
#define _CRT_ERROR 1
#define _CRT_ASSERT 2
#define _CRTDBG_MODE_FILE 0x1
#define _CRTDBG_MODE_DEBUG 0x2
#define _CRTDBG_MODE_WNDW 0x4
#define _CRTDBG_REPORT_MODE (-1)
#define _CRTDBG_INVALID_HFILE ((void *)-1)
#define _CRTDBG_HFILE_ERROR ((void *)-2)
#define _CRTDBG_FILE_STDOUT ((void *)-4)
#define _CRTDBG_FILE_STDERR ((void *)-5)
#define _CRTDBG_REPORT_FILE ((void *)-6)
#define _CrtSetReportMode(type, mode) 0
#define _CrtSetReportFile(type, file) ((void *)0)
#define _CrtSetDbgFlag(flag) 0
#define _CrtDbgReport(...) 0
typedef int(__cdecl *_CRT_REPORT_HOOK)(int type, char *message, int *result);
static __inline _CRT_REPORT_HOOK _CrtSetReportHook(_CRT_REPORT_HOOK hook) {
    (void)hook;
    return 0;
}
/* The assertion macros of the debug runtime: no check in this runtime. */
#define _ASSERT(expression) ((void)0)
#define _ASSERTE(expression) ((void)0)
#endif
