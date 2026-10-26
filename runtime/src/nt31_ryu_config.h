/* Ahead of the sources of Ryu (third_party/ryu) in the run-time library:
   Ryu takes a compiler with _MSC_VER for the Microsoft compiler for x64 and
   uses a 64-bit intrinsic function, which clang has for 64-bit targets
   only. */
#ifndef NT31_RYU_CONFIG_H
#define NT31_RYU_CONFIG_H
static __inline__ unsigned char nt31_ryu_bit_scan_reverse_64(long *index, unsigned long long value)
{
    if (value == 0)
        return 0;
    *index = 63 - __builtin_clzll(value);
    return 1;
}
#define _BitScanReverse64 nt31_ryu_bit_scan_reverse_64
#endif
