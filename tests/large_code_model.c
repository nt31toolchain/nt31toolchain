/* The large code model (PowerPC only): lcm_globals.c, made by
 * large_code_model_gen.py, has more globals than the 64 KB TOC holds, and
 * lcm_sum() adds them. The address of an imported function (GetTickCount)
 * as a value goes through the large TOC on the path for dllimport. */
#include <stdio.h>
#include <windows.h>

extern long lcm_sum(void);
extern long lcm_expected(void);

typedef DWORD(WINAPI *GetTickCountFn)(void);

int main(void) {
    int pass = 0;

    long got = lcm_sum();
    long expect = lcm_expected();
    pass += got == expect;

    GetTickCountFn fn = GetTickCount;
    pass += fn != NULL;
    if (fn != NULL)
        fn(); /* must not crash: __imp_GetTickCount addressed via the TOC */

    printf("large code model test: sum %ld (expect %ld): pass %d of 2\n", got, expect, pass);
    return pass == 2 ? 42 : 1;
}
