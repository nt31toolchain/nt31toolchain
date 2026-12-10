/* signal(SIGFPE) in a thread whose copy of the exception-action table is
   the last block of the committed heap memory (see nt31_signal.c). On
   Windows NT 3.51 the read past a copy without an end entry faults there.
   Where the heap does not allow the placement (Windows NT 3.1), the test
   only checks signal() and raise(). */
#include <windows.h>

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>

static int fpe_calls;

static void __cdecl on_fpe(int sig)
{
    if (sig == SIGFPE)
        fpe_calls++;
}

static char *commit_end(void *p)
{
    MEMORY_BASIC_INFORMATION m;
    VirtualQuery(p, &m, sizeof m);
    return (char *)m.BaseAddress + m.RegionSize;
}

/* Leaves a free block of the given size as the last block of the committed
   memory; returns 0 if the heap does not allow that. */
static int free_block_at_end(size_t size)
{
    static void *keep[2000];
    char *p = NULL;
    long gap = -1, stride;
    int i;

    for (i = 0; i < 2000; i++)
        keep[i] = malloc(size);
    stride = (long)((char *)keep[1999] - (char *)keep[1998]);
    for (i = 0; i < 400; i++) {
        p = malloc(size);
        gap = (long)(commit_end(p) - (p + size));
        if (gap < stride - (long)size)
            break;
        malloc(gap >= stride + 32 ? gap - stride - 8 - 8 * (i % 2) : gap + 4096);
    }
    if (gap >= stride - (long)size)
        return 0;
    free(p);
    return 1;
}

static DWORD WINAPI run(void *size)
{
    int placed;

    errno = 0; /* the data of the thread in the runtime, before the placement */
    placed = free_block_at_end((size_t)size);
    if (signal(SIGFPE, on_fpe) != SIG_DFL)
        return 1;
    if (signal(SIGFPE, on_fpe) != on_fpe)
        return 2;
    if (raise(SIGFPE) != 0 || fpe_calls != 1)
        return 3;
    printf("copy of %lu bytes %s\n", (unsigned long)(size_t)size,
           placed ? "at the end of the committed memory" : "not at the end of the committed memory");
    return 0;
}

int main(void)
{
    static const size_t sizes[] = {120, 132};
    int i;

    /* The output buffer and the locks of the runtime, before the placement. */
    printf("signal table\n");
    fflush(stdout);
    signal(SIGTERM, SIG_DFL);
    for (i = 0; i < 2; i++) {
        DWORD id, code = 9;
        HANDLE thread = CreateThread(NULL, 0, run, (void *)sizes[i], 0, &id);

        WaitForSingleObject(thread, INFINITE);
        GetExitCodeThread(thread, &code);
        CloseHandle(thread);
        fflush(stdout);
        if (code != 0) {
            printf("failed: check %lu\n", code);
            return 1;
        }
        fpe_calls = 0;
    }
    return 42;
}
