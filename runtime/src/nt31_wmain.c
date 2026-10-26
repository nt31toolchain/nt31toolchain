/* Programs with wmain: the C runtime of 1993 has no start-up code for it.
   The linker asks for wmainCRTStartup; that function here goes to the
   start-up code for main, and the main of this file calls wmain with the
   wide command line.

   This main has another name, and a linker directive gives it to the
   reference of the start-up code. With the name main in the library, the
   linker would take every program that has WinMain for a console program. */

#include "nt31_runtime.h"

#include <windows.h>

#include <stdlib.h>
#include <string.h>
#include <wchar.h>

int wmain(int argc, wchar_t **argv, wchar_t **envp);
void mainCRTStartup(void);

/* Windows NT 3.1 has only the ANSI form of the environment block. */
static wchar_t **wide_environment(void)
{
    const char *block = (const char *)GetEnvironmentStrings(), *p;
    wchar_t **envp, *strings;
    int count = 0, characters = 0, i = 0;

    if (block == NULL)
        return NULL;
    for (p = block; *p != 0; p += strlen(p) + 1) {
        ++count;
        characters += MultiByteToWideChar(CP_ACP, 0, p, -1, NULL, 0);
    }
    envp = malloc((count + 1) * sizeof(wchar_t *) + characters * sizeof(wchar_t));
    if (envp == NULL)
        return NULL;
    strings = (wchar_t *)(envp + count + 1);
    for (p = block; *p != 0; p += strlen(p) + 1) {
        envp[i++] = strings;
        strings += MultiByteToWideChar(CP_ACP, 0, p, -1, strings, characters);
    }
    envp[i] = NULL;
    return envp;
}

/* On i386 the library has such a directive for main already
   (nt31_runtime.c): its function calls the hook. */
#ifdef _M_IX86
extern int (*__nt31_main_hook)(void);
#else
#pragma comment(linker, "/alternatename:main=nt31_main_for_wmain")
#endif
#ifdef _M_PPC
/* The code symbol; the line above is for the function descriptor. */
#pragma comment(linker, "/alternatename:..main=..nt31_main_for_wmain")
#endif

int nt31_main_for_wmain(void)
{
    int argc;
    wchar_t **argv = __nt31_wargv(&argc);

    if (argv == NULL)
        return 255;
    return wmain(argc, argv, wide_environment());
}

NT31_CRT_WEAK void wmainCRTStartup(void)
{
#ifdef _M_IX86
    __nt31_main_hook = nt31_main_for_wmain;
#endif
    mainCRTStartup();
}
