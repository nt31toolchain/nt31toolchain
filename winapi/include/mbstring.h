#ifndef NT31_WINAPI_MBSTRING_H
#define NT31_WINAPI_MBSTRING_H
/* The two multibyte string functions that NSPR uses, on IsDBCSLeadByte. */
#include <windows.h>

static __inline unsigned char *nt31_mbsinc(const unsigned char *current) {
    return (unsigned char *)current + (IsDBCSLeadByte(current[0]) && current[1] ? 2 : 1);
}

static __inline unsigned char *nt31_mbsdec(const unsigned char *start, const unsigned char *current) {
    const unsigned char *previous = NULL;
    while (start < current) {
        previous = start;
        start = nt31_mbsinc(start);
    }
    return (unsigned char *)previous;
}

#define _mbsinc(current) ((void *)nt31_mbsinc((const unsigned char *)(current)))
#define _mbsdec(start, current) ((void *)nt31_mbsdec((const unsigned char *)(start), (const unsigned char *)(current)))
#endif
