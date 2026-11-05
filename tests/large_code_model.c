/* The large code model (PowerPC only): a module whose own globals and
 * taken function addresses do not fit the 64 KB TOC. large_code_model_gen.py
 * generates lcm_globals.c with LCM_GLOBAL_COUNT distinct globals, well past
 * the TOC's 16384-slot limit under the small code model, summed by
 * lcm_sum(). This file also takes the address of an imported function
 * (GetTickCount) as a value, instead of calling it directly: the __imp_
 * slot address computation hits the same large-TOC selection as an
 * ordinary global, by a different path (see PPCISelLowering.cpp,
 * LowerGlobalAddress's dllimport case). */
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
