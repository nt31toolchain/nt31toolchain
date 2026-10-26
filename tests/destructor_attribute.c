/* Functions with __attribute__((constructor)) and __attribute__((destructor)):
   the first runs before main, the second after main returned, when the
   output files are still open. The destructor function gives the exit code
   of a passed test. */
#include <windows.h>

#include <stdio.h>
#include <stdlib.h>

static int g_constructed, g_main_returned, g_atexit_ran;

__attribute__((constructor)) static void before_main(void) { g_constructed = 1; }

/* Registered later than the destructor function, so it runs first. */
static void at_exit(void) { g_atexit_ran = 1; }

__attribute__((destructor)) static void after_main(void)
{
    int passed = g_constructed && g_main_returned && g_atexit_ran;

    printf("destructor_attribute: %s\n", passed ? "OK" : "FAILED");
    fflush(stdout);
    ExitProcess(passed ? 42 : 1);
}

int main(void)
{
    if (!g_constructed)
        return 2;
    atexit(at_exit);
    g_main_returned = 1;
    return 3;
}
