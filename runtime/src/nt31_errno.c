/* _errno() for the single-thread C runtime (libc.lib), which has errno only
   as a variable. See nt31_runtime.c. */

extern int errno;

int *__nt31_errno_fallback(void) { return &errno; }
