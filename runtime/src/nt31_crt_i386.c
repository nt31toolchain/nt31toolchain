/* C-level run-time support for i686-pc-windows-msvc that the SDK C runtime
   does not have: the 64-bit integer helpers that clang calls by their
   Visual C++ names, and the unwind function of setjmp in C++. Part of
   nt31_crt.lib, which every i386 link uses (C and C++); MIPS gets the
   equivalent functions from the compiler-rt builtins.

   The prototypes with their assembler names are in nt31_runtime.h. */

#include "nt31_runtime.h"

static void __nt31_u64_divmod(unsigned long long numer, unsigned long long denom,
                               unsigned long long *quot, unsigned long long *rem) {
    unsigned long long q = 0, r = 0;
    int i;
    if (denom == 0) { *quot = 0; *rem = 0; return; }
    for (i = 0; i < 64; i++) {
        unsigned long long top_bit = (numer & 0x8000000000000000ULL) ? 1 : 0;
        r = (r << 1) | top_bit;
        numer <<= 1;
        q <<= 1;
        if (r >= denom) {
            r -= denom;
            q |= 1;
        }
    }
    *quot = q;
    *rem = r;
}

unsigned long long __stdcall _aulldiv(unsigned long long a, unsigned long long b) {
    unsigned long long q, r;
    __nt31_u64_divmod(a, b, &q, &r);
    return q;
}

unsigned long long __stdcall _aullrem(unsigned long long a, unsigned long long b) {
    unsigned long long q, r;
    __nt31_u64_divmod(a, b, &q, &r);
    return r;
}

long long __stdcall _alldiv(long long a, long long b) {
    int neg = (a < 0) != (b < 0);
    unsigned long long ua = a < 0 ? (unsigned long long)(-a) : (unsigned long long)a;
    unsigned long long ub = b < 0 ? (unsigned long long)(-b) : (unsigned long long)b;
    unsigned long long q, r;
    __nt31_u64_divmod(ua, ub, &q, &r);
    return neg ? -(long long)q : (long long)q;
}

long long __stdcall _allrem(long long a, long long b) {
    int neg = a < 0;
    unsigned long long ua = a < 0 ? (unsigned long long)(-a) : (unsigned long long)a;
    unsigned long long ub = b < 0 ? (unsigned long long)(-b) : (unsigned long long)b;
    unsigned long long q, r;
    __nt31_u64_divmod(ua, ub, &q, &r);
    return neg ? -(long long)r : (long long)r;
}

long long __stdcall _allmul(long long a, long long b) {
    /* 64x64->64 multiply needs no division; safe via 32-bit partial products. */
    unsigned long long ua = (unsigned long long)a, ub = (unsigned long long)b;
    unsigned int a_lo = (unsigned int)ua, a_hi = (unsigned int)(ua >> 32);
    unsigned int b_lo = (unsigned int)ub, b_hi = (unsigned int)(ub >> 32);
    unsigned long long lo_lo = (unsigned long long)a_lo * b_lo;
    unsigned long long cross = (unsigned long long)a_lo * b_hi + (unsigned long long)a_hi * b_lo;
    return (long long)(lo_lo + (cross << 32));
}

/* The unwind function that clang passes to _setjmp3 for a C++ function with
   objects that have destructors. longjmp of the SDK C runtime does not call
   it: a jump does not run the destructors of the frames that it leaves, as
   with the C runtime of Visual C++ 4.0 and as in C. */
void __stdcall __CxxLongjmpUnwind(void *jump_buffer) { (void)jump_buffer; }
